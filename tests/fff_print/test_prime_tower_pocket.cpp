#include <catch2/catch.hpp>

#include "libslic3r/Print.hpp"
#include "libslic3r/Layer.hpp"

#include "test_data.hpp"

using namespace Slic3r;
using namespace Slic3r::Test;

namespace {

// 60 mm cube at (100, 100) printing one filament. With `changes` empty the tower is forced on every layer by smooth
// timelapse; otherwise those are per-layer colour changes to filaments 2, 3, ... in turn, timelapse off. The tower corner sits at
// (90, 78) so the pocket stays inside the cube's 70..130 span. Set up like test_support_material_on_wipe_tower.cpp:
// no arrange, no validate.
void init_pocket_print(Print &print, Model &model, bool pocket, const std::vector<double> &changes = {}, const Vec2d &tower_pos = Vec2d(90., 78.))
{
    DynamicPrintConfig config = DynamicPrintConfig::full_print_config();
    config.set_num_filaments(3);
    // Like test_support_material_on_wipe_tower.cpp: the filament vectors have to be sized explicitly.
    config.set_key_value("filament_diameter", new ConfigOptionFloats({1.75, 1.75, 1.75}));
    config.set_key_value("filament_colour", new ConfigOptionStrings({"#FF0000", "#00FF00", "#0000FF"}));
    config.set_key_value("filament_type", new ConfigOptionStrings({"PLA", "PLA", "PLA"}));
    config.set_key_value("filament_map", new ConfigOptionInts({1, 1, 1}));
    config.set_key_value("filament_prime_volume", new ConfigOptionFloats({45., 45., 45.}));
    config.set_key_value("filament_prime_volume_nc", new ConfigOptionFloats({45., 45., 45.}));
    config.set_key_value("printable_area", new ConfigOptionPoints({Vec2d(0., 0.), Vec2d(256., 0.), Vec2d(256., 256.), Vec2d(0., 256.)}));
    config.set_key_value("printable_height", new ConfigOptionFloat(256.));
    config.set_key_value("enable_prime_tower", new ConfigOptionBool(true));
    config.set_key_value("timelapse_type", new ConfigOptionEnum<TimelapseType>(changes.empty() ? TimelapseType::tlSmooth : TimelapseType::tlTraditional));
    config.set_key_value("prime_tower_rib_wall", new ConfigOptionBool(false));
    config.set_key_value("prime_tower_width", new ConfigOptionFloat(10.));
    config.set_key_value("prime_tower_in_object", new ConfigOptionBool(pocket));
    config.set_key_value("wipe_tower_x", new ConfigOptionFloats({tower_pos.x()}));
    config.set_key_value("wipe_tower_y", new ConfigOptionFloats({tower_pos.y()}));

    TriangleMesh cube = mesh(TestMesh::cube_20x20x20);
    cube.scale(3.f);
    ModelObject *object = model.add_object();
    object->add_volume(std::move(cube));
    object->add_instance();
    object->instances.front()->set_offset(Vec3d(100., 100., 0.));
    object->ensure_on_bed();
    print.auto_assign_extruders(object);

    CustomGCode::Info &custom = model.plates_custom_gcodes[model.curr_plate_index];
    custom.mode              = CustomGCode::MultiAsSingle;
    for (double z : changes) {
        CustomGCode::Item item;
        item.print_z  = z;
        item.type     = CustomGCode::Type::ToolChange;
        item.extruder = 2 + int(custom.gcodes.size());
        item.color    = "#FF0000";
        custom.gcodes.push_back(item);
    }

    print.apply(model, config);
    print.set_status_silent();
    // The conflict check stays on: a tower standing on the object must not be seen as crossing it.
    print.process();
}

// Real tower box (bbx already includes the brim) in bed coordinates, scaled.
BoundingBox real_tower_box(const Print &print)
{
    const WipeTowerData &wtd = print.wipe_tower_data();
    const Vec2d min = wtd.bbx.min + wtd.rib_offset.cast<double>() +
                      Vec2d(print.config().wipe_tower_x.get_at(0), print.config().wipe_tower_y.get_at(0)) + print.get_plate_origin().head<2>();
    const Vec2d max = min + wtd.bbx.size();
    return BoundingBox(Point::new_scale(min.x(), min.y()), Point::new_scale(max.x(), max.y()));
}

// The layer has exactly one hole and it is the tower's box: encloses it, with at most a line of slack around.
void require_hole_is_tower(const Layer &layer, const PrintObject &object, const BoundingBox &tower)
{
    REQUIRE(layer.lslices.size() == 1);
    REQUIRE(layer.lslices.front().holes.size() == 1);
    BoundingBox hole = get_extents(layer.lslices.front().holes.front());
    const Point to_bed = object.instances().front().shift - object.center_offset();
    hole.min += to_bed;
    hole.max += to_bed;
    hole.offset(scale_(0.01)); // the hole is the tower box itself, so its edges fall on the tower's corners up to rounding
    INFO("hole " << unscale(hole.min).transpose() << " .. " << unscale(hole.max).transpose() << " tower " << unscale(tower.min).transpose() << " .. "
                 << unscale(tower.max).transpose());
    REQUIRE(hole.contains(tower.min));
    REQUIRE(hole.contains(tower.max));
    REQUIRE(hole.size().x() < tower.size().x() + scale_(1.5));
    REQUIRE(hole.size().y() < tower.size().y() + scale_(1.5));
}

} // namespace

TEST_CASE("prime_tower_in_object: a tower on every layer fills a shaft from the bed, brimless", "[PrimeTowerPocket]")
{
    Print print;
    Model model;
    init_pocket_print(print, model, true);

    const PrintObject &object = *print.objects().front();
    REQUIRE(!print.wipe_tower_data().tool_changes.empty());
    REQUIRE(print.wipe_tower_data().brim_width == Approx(0.));
    REQUIRE(print.get_conflict_string().empty());
    const BoundingBox tower = real_tower_box(print);
    INFO("tower " << unscale<double>(tower.size().x()) << " x " << unscale<double>(tower.size().y()) << " mm, tower layers "
                  << print.wipe_tower_data().tool_changes.size() << ", object layers " << object.layers().size());
    for (const Layer *layer : object.layers()) {
        INFO("layer " << layer->id() << " z " << layer->print_z);
        require_hole_is_tower(*layer, object, tower);
    }
}

TEST_CASE("prime_tower_in_object: per-layer colour changes stand the tower on the object", "[PrimeTowerPocket]")
{
    Print print;
    Model model;
    init_pocket_print(print, model, true, {10., 30.});

    const PrintObject   &object = *print.objects().front();
    const WipeTowerData &wtd    = print.wipe_tower_data();
    size_t tower_layers = 0, change_layers = 0;
    for (const LayerTools &lt : wtd.tool_ordering.layer_tools()) {
        tower_layers += lt.has_wipe_tower;
        change_layers += lt.extruders.size() > 1 || (lt.extruders.size() == 1 && lt.extruders.front() != wtd.tool_ordering.first_extruder());
    }
    INFO("has_wipe_tower " << print.has_wipe_tower() << ", layer_tools " << wtd.tool_ordering.layer_tools().size() << ", with tower " << tower_layers
                           << ", with other filament " << change_layers << ", z range " << print.wipe_tower_pocket_z_range().first << ".."
                           << print.wipe_tower_pocket_z_range().second << ", est depth " << wtd.depth);
    REQUIRE(!wtd.tool_changes.empty());
    REQUIRE(wtd.brim_width == Approx(0.));
    REQUIRE(print.get_conflict_string().empty());
    REQUIRE(print.wipe_tower_pocket_z_range() == std::make_pair(10., 30.));
    // The tower's first layer is the first colour change, not the bed.
    auto first = std::find_if(wtd.tool_changes.begin(), wtd.tool_changes.end(), [](const auto &layer) { return !layer.empty(); });
    REQUIRE(first != wtd.tool_changes.end());
    REQUIRE(first->front().print_z == Approx(10.).margin(0.01));
    const BoundingBox tower = real_tower_box(print);
    INFO("tower " << unscale<double>(tower.size().x()) << " x " << unscale<double>(tower.size().y()) << " mm, tower layers "
                  << wtd.tool_changes.size() << ", object layers " << object.layers().size());
    for (const Layer *layer : object.layers()) {
        INFO("layer " << layer->id() << " z " << layer->print_z);
        if (layer->print_z < 10. - EPSILON || layer->print_z > 30. + EPSILON)
            REQUIRE(layer->lslices.front().holes.empty());
        else
            require_hole_is_tower(*layer, object, tower);
    }
}

TEST_CASE("prime_tower_in_object: a tower the object does not enclose is refused", "[PrimeTowerPocket]")
{
    Print print;
    Model model;
    // Tower x 125..135 pokes out of the cube's 70..130.
    REQUIRE_THROWS_AS(init_pocket_print(print, model, true, {10., 30.}, Vec2d(125., 78.)), Slic3r::SlicingError);
}

TEST_CASE("without prime_tower_in_object the object is left untouched", "[PrimeTowerPocket]")
{
    Print print;
    Model model;
    init_pocket_print(print, model, false);
    for (const Layer *layer : print.objects().front()->layers())
        REQUIRE(layer->lslices.front().holes.empty());
}
