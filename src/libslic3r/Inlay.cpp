#include "Inlay.hpp"

#include <cmath>

#include "ClipperUtils.hpp"
#include "Emboss.hpp"
#include "NSVGUtils.hpp"
#include "PrintConfig.hpp"
#include "TriangleMesh.hpp"

namespace Slic3r {

// The nozzle must stay at least this far above the wood, mm.
static constexpr double min_proud = 0.05;

std::string inlay_layout(const InlayParams &p, InlayLayout &out)
{
    if (p.layer_height <= 0. || p.first_layer <= 0. || p.blank_w <= 0. || p.blank_d <= 0. || p.fence_wall <= 0.)
        return "Sizes and layer heights must be positive.";
    if (p.depth < 0.)
        return "The engraved depth cannot be negative.";
    const double proud = p.layer_height - p.depth;
    if (proud < min_proud)
        return "The engraved depth must be at least " + float_to_string_decimal_point(min_proud, 2) +
               " mm less than the layer height: the nozzle tip is wider than the pocket and must stay above the wood.";
    // Top of the print, and the number of layers up to it with the first layer as the print preset has it.
    const double top = p.blank_h + proud;
    const int    k   = int(std::lround((top - p.first_layer) / p.layer_height)) + 1;
    if (k < 2)
        return "The blank is too thin.";
    out.layer_height = (top - p.first_layer) / (k - 1);
    out.proud        = proud;
    out.depth        = out.layer_height - proud;
    out.pause_z      = top;
    out.floor_z      = top - out.layer_height;
    if (out.floor_z < 1.)
        return "The blank is too thin for a fence that holds it (1 mm at least under the pocket floor).";
    if (out.depth < 0.02)
        return "The layer height this blank needs comes out too thin for that depth, use a thicker layer height.";
    return {};
}

ExPolygons inlay_art_from_svg(const std::string &svg_path)
{
    NSVGimage_ptr image = nsvgParseFromFile(svg_path, "mm", 96.f);
    if (!image) return {};
    // 0.02 mm, squared and in scaled units like the svg gizmo does
    const NSVGLineParams params{0.02 * 0.02 / SCALING_FACTOR / SCALING_FACTOR};
    ExPolygons           all;
    for (const ExPolygonsWithId &s : create_shape_with_ids(*image, params))
        append(all, s.expoly);
    return union_ex(all);
}

std::string build_inlay_jig(Model &out, const InlayParams &p, const ExPolygons &art, InlayLayout &layout)
{
    if (std::string err = inlay_layout(p, layout); !err.empty()) return err;
    if (art.empty()) return "The SVG has no shapes to print.";

    // Art: scaled, centre on the blank's centre plus offset.
    ExPolygons shape = art;
    for (ExPolygon &e : shape) e.scale(p.scale);
    const BoundingBox bb = get_extents(shape);
    const Vec2d       c  = Vec2d(p.blank_w / 2. + p.offset.x(), p.blank_d / 2. + p.offset.y());
    const Point       d(scale_(c.x()) - bb.center().x(), scale_(c.y()) - bb.center().y());
    translate(shape, d);
    const BoundingBoxf art_box(unscaled(get_extents(shape).min), unscaled(get_extents(shape).max));
    if (art_box.min.x() < 0. || art_box.min.y() < 0. || art_box.max.x() > p.blank_w || art_box.max.y() > p.blank_d)
        return "The art does not fit on the blank.";

    indexed_triangle_set its = Emboss::polygons2model(shape, Emboss::ProjectScale(std::make_unique<Emboss::ProjectZ>(layout.layer_height / SCALING_FACTOR), SCALING_FACTOR));
    if (its.indices.empty()) return "The art could not be turned into a shape.";
    // polygons2model puts the front face at z = 0 and the back at -depth or +depth, put it from floor to pause.
    float z_min = std::numeric_limits<float>::max();
    for (const Vec3f &v : its.vertices) z_min = std::min(z_min, v.z());
    for (Vec3f &v : its.vertices) v.z() += float(layout.floor_z) - z_min;

    ModelObject *o = out.add_object();
    o->name        = "Inlay jig";
    // Arms: the front one along x and the left one along y share the corner square, they are separate volumes.
    const double t = p.fence_wall;
    auto arm = [&](double x, double y, double w, double h, const char *name) {
        TriangleMesh m = make_cube(w, h, layout.floor_z);
        m.translate(Vec3f(float(x), float(y), 0.f));
        o->add_volume(std::move(m))->name = name;
    };
    arm(-t, -t, p.blank_w + t, t, "Fence front");
    arm(-t, -t, t, p.blank_d + t, "Fence left");
    o->add_volume(TriangleMesh(std::move(its)))->name = "Inlay";
    o->add_instance();

    o->config.set_key_value("layer_height", new ConfigOptionFloat(layout.layer_height));
    o->config.set_key_value("enable_support", new ConfigOptionBool(false));
    o->config.set_key_value("raft_layers", new ConfigOptionInt(0));
    o->config.set_key_value("brim_type", new ConfigOptionEnum<BrimType>(btNoBrim));
    o->config.set_key_value("detect_thin_wall", new ConfigOptionBool(true));
    return {};
}

} // namespace Slic3r
