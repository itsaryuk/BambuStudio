#ifndef slic3r_Inlay_hpp_
#define slic3r_Inlay_hpp_

#include <string>
#include "ExPolygon.hpp"
#include "Model.hpp"

namespace Slic3r {

// Print into a laser engraved pocket. The blank is NOT on the bed while the first layers print: an L shaped
// fence prints on the bare bed, the printer pauses, you drop the blank into the corner of the fence, and one
// layer prints into the pocket, floating in the air with nothing under it.
//
// The nozzle tip is about 1 mm across, so it cannot go below the surface of the wood: the layer prints with
// its top `proud` above the surface, and the pocket is the layer height minus `proud` deep.
// The blank's lower left corner is the origin of the engraving job, so the same SVG engraved with its centre
// at (blank_w/2 + offset) lands exactly under the print.
struct InlayParams
{
    double blank_w      = 100.; // blank size on the bed (x), mm
    double blank_d      = 100.; // (y)
    double blank_h      = 3.;   // measured thickness of the blank, mm
    double layer_height = 0.2;  // nominal, the real one is nudged so a layer boundary lands on the print height
    double depth        = 0.1;  // engraved depth, mm
    double fence_wall   = 3.;   // thickness of the two fence arms
    double first_layer  = 0.2;  // initial_layer_print_height of the print preset
    double scale        = 1.;   // of the svg, 1 = its own millimetres
    Vec2d  offset       = Vec2d::Zero(); // of the art's centre from the blank's centre
};

struct InlayLayout
{
    double layer_height = 0.; // real, uniform over the whole object
    double proud        = 0.; // print top above the surface = how far the nozzle stays above the wood
    double depth        = 0.; // pocket depth the print is made for, layer_height - proud
    double floor_z      = 0.; // top of the fence = bottom of the inlay layer
    double pause_z      = 0.; // print_z of the inlay layer, the pause goes in before it
};

// Where the layers fall. Empty string = ok.
std::string inlay_layout(const InlayParams &p, InlayLayout &out);

// All shapes of an svg file, unioned, scaled coordinates, y up. Empty on failure.
ExPolygons inlay_art_from_svg(const std::string &svg_path);

// One object: fence arms and inlay as volumes, supports, brim and raft off. Its instance sits at the origin =
// the blank's lower left corner, the fence is on the bed. Move the instance to place it.
std::string build_inlay_jig(Model &out, const InlayParams &p, const ExPolygons &art, InlayLayout &layout);

} // namespace Slic3r

#endif
