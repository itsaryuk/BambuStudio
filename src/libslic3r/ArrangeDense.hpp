#ifndef slic3r_ArrangeDense_hpp_
#define slic3r_ArrangeDense_hpp_

#include "Arrange.hpp"

namespace Slic3r {

class ModelInstance;

namespace arrangement {

// Packs the items as tightly as possible. Works on each item's real outline
// (ArrangePolygon::outline, the convex hull when empty), so parts can nest into
// each other's recesses and holes. With params.allow_rotations every item may also
// turn by 90, 180 and 270 degrees and to its minimum-area angle. Several orderings
// are packed and the one that fits the most onto the first bed wins; when everything
// fits, the pile is kept close to square and centred on params.align_center.
// An item flagged is_wipe_tower is never turned and keeps WIPE_TOWER_MARGIN to the bed edge.
//
// Same contract as arrange(): fixed items (with bed_idx) are obstacles, results go to
// translation / rotation / bed_idx (0 = first bed, 1.. = overflow beds, -1 = fits
// nowhere). Not meant for sequential printing.
// Returns false, leaving the items untouched, when it is stopped or runs past time_limit
// seconds before it has a result; the caller then falls back to arrange().
bool arrange_dense(ArrangePolygons &items, const ArrangePolygons &fixed, const Points &bed, const ArrangeParams &params,
                   double time_limit = 15.);

// The instance's real footprint: every model part projected onto the bed, in the same
// frame as ArrangePolygon::poly (instance transformation without the XY offset).
ExPolygons instance_outline(const ModelInstance &instance);

}} // namespace Slic3r::arrangement

#endif
