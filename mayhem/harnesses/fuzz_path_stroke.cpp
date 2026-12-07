// libFuzzer harness: Blend2D path geometry + stroker (pathstroke.cpp curve offsetting,
// cubic-to-quad approximation, flattening, transforms, bounding box, hit-test).
// The input is an op stream that builds a path (raw doubles allowed: NaN/Inf/huge),
// then stroke options + approximation options, then a transform.
#include <blend2d/blend2d.h>
#include "fuzz_common.h"
#include "fuzz_path_build.h"

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
  FuzzReader r(data, size);
  BLPath path;
  fuzz_build_path(r, path, 64);

  BLStrokeOptions so;
  so.start_cap = uint8_t(r.u8() % (BL_STROKE_CAP_MAX_VALUE + 1));
  so.end_cap = uint8_t(r.u8() % (BL_STROKE_CAP_MAX_VALUE + 1));
  so.join = uint8_t(r.u8() % (BL_STROKE_JOIN_MAX_VALUE + 1));
  so.transform_order = uint8_t(r.u8() & 1);
  so.width = r.coord();
  so.miter_limit = r.coord();
  so.dash_offset = r.coord();
  unsigned dashes = r.u8() % 9;
  for (unsigned i = 0; i < dashes; i++)
    so.dash_array.append(r.coord());

  BLApproximationOptions ao = bl_default_approximation_options;
  uint8_t amode = r.u8();
  ao.flatten_mode = uint8_t(amode & 1);
  if (amode & 2) ao.flatten_tolerance = r.coord();
  if (amode & 4) ao.simplify_tolerance = r.coord();
  if (amode & 8) ao.offset_parameter = r.coord();

  BLPath out;
  out.add_stroked_path(path, so, ao);

  BLBox box;
  out.get_bounding_box(&box);
  path.get_bounding_box(&box);
  out.hit_test(BLPoint(r.coord(), r.coord()), BL_FILL_RULE_NON_ZERO);
  path.hit_test(BLPoint(r.coord(), r.coord()), BL_FILL_RULE_EVEN_ODD);

  BLMatrix2D m(r.coord(), r.coord(), r.coord(), r.coord(), r.coord(), r.coord());
  out.transform(m);
  out.get_bounding_box(&box);
  return 0;
}
