#include <catch2/catch.hpp>

#include <fstream>

#include <boost/filesystem.hpp>

#include "libslic3r/Inlay.hpp"
#include "libslic3r/Print.hpp"
#include "libslic3r/Layer.hpp"
#include "libslic3r/ClipperUtils.hpp"

#include "test_data.hpp"

using namespace Slic3r;
using namespace Slic3r::Test;

namespace {

double area_mm2(const ExPolygons &e) { return unscaled(unscaled(std::abs(area(e)))); }

// 10 x 5 mm rectangle at (2, 3) of a 20 x 20 mm svg.
std::string write_svg(const char *name)
{
    const std::string path = (boost::filesystem::temp_directory_path() / name).string();
    std::ofstream(path) << R"(<svg xmlns="http://www.w3.org/2000/svg" width="20mm" height="20mm" viewBox="0 0 20 20"><rect x="2" y="3" width="10" height="5"/></svg>)";
    return path;
}

} // namespace

TEST_CASE("inlay layout: the nozzle stays above the wood, a layer boundary lands on the print height", "[Inlay]")
{
    InlayParams p; // 3 mm blank, 0.2 layers, 0.1 deep
    InlayLayout l;
    REQUIRE(inlay_layout(p, l).empty());
    CHECK(l.proud == Approx(0.1));
    CHECK(l.pause_z == Approx(p.blank_h + l.proud));
    CHECK(l.floor_z + l.layer_height == Approx(l.pause_z));
    CHECK((l.pause_z - p.first_layer) / l.layer_height == Approx(std::round((l.pause_z - p.first_layer) / l.layer_height)));
    CHECK(l.layer_height == Approx(p.layer_height).epsilon(0.05));
    CHECK(l.depth == Approx(l.layer_height - l.proud));

    p.depth = 0.2; // as deep as the layer: the nozzle tip would sit on the wood
    CHECK_FALSE(inlay_layout(p, l).empty());
    p.depth = 0.1;
    p.blank_h = 0.8;
    CHECK_FALSE(inlay_layout(p, l).empty());
}

TEST_CASE("inlay art: svg shapes come out in mm, y up", "[Inlay]")
{
    const ExPolygons art = inlay_art_from_svg(write_svg("inlay_test.svg"));
    REQUIRE(art.size() == 1);
    CHECK(area_mm2(art) == Approx(50.).epsilon(0.01));
    const BoundingBox bb = get_extents(art);
    CHECK(unscaled(bb.size().x()) == Approx(10.).epsilon(0.01));
    CHECK(unscaled(bb.max.y()) > 0.); // the image's y goes down, the print's up
}

TEST_CASE("inlay jig: fence prints to the pocket floor, the last layer is the art alone", "[Inlay]")
{
    InlayParams p;
    p.blank_w = 60.;
    p.blank_d = 40.;
    const ExPolygons art = inlay_art_from_svg(write_svg("inlay_test2.svg"));
    Model            model;
    InlayLayout      l;
    REQUIRE(build_inlay_jig(model, p, art, l).empty());
    REQUIRE(model.objects.size() == 1);
    ModelObject *object = model.objects.front();
    object->instances.front()->set_offset(Vec3d(100., 100., 0.));
    object->ensure_on_bed();
    const BoundingBoxf3 bb = object->instance_bounding_box(0);
    CHECK(bb.min.z() == Approx(0.).margin(1e-6));
    CHECK(bb.max.z() == Approx(l.pause_z).margin(1e-3));
    CHECK(bb.min.x() == Approx(100. - p.fence_wall));

    DynamicPrintConfig config = DynamicPrintConfig::full_print_config();
    config.set_key_value("printable_area", new ConfigOptionPoints({Vec2d(0., 0.), Vec2d(256., 0.), Vec2d(256., 256.), Vec2d(0., 256.)}));
    config.set_key_value("printable_height", new ConfigOptionFloat(256.));
    config.set_key_value("skirt_loops", new ConfigOptionInt(0));
    config.set_key_value("initial_layer_print_height", new ConfigOptionFloat(p.first_layer));
    Print print;
    print.apply(model, config);
    print.set_status_silent();
    print.process();

    const PrintObject &po = *print.objects().front();
    REQUIRE(po.layers().size() > 3);
    const Layer *last = po.layers().back();
    const Layer *fence = po.layers()[po.layers().size() - 2];
    CHECK(last->print_z == Approx(l.pause_z).margin(1e-3));
    CHECK(fence->print_z == Approx(l.floor_z).margin(1e-3));
    CHECK(po.layers().size() == size_t(std::lround((l.pause_z - p.first_layer) / l.layer_height)) + 1);

    // Last layer: the art, nothing else. Layer below: the fence, which does not touch the art's area.
    ExPolygons top;
    for (const ExPolygon &e : last->lslices) top.push_back(e);
    CHECK(area_mm2(top) == Approx(50.).epsilon(0.05));
    CHECK(print.skirt().empty());
    ExPolygons below;
    for (const ExPolygon &e : fence->lslices) below.push_back(e);
    CHECK(area_mm2(below) == Approx((p.blank_w + p.blank_d + p.fence_wall) * p.fence_wall).epsilon(0.02));
    CHECK(area_mm2(intersection_ex(below, top)) < 1e-3);
}
