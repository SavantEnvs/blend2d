// libFuzzer harness: Blend2D rendering context (raster/rastercontext.cpp, edge builder,
// clipping, transforms, gradients, patterns, composition ops, static pipelines).
// The input is a command stream applied to a 64x64 PRGB32 image with a synchronous
// BLContext (no worker threads), so each input is deterministic.
#include <blend2d/blend2d.h>
#include "fuzz_common.h"
#include "fuzz_path_build.h"

static BLGradient make_gradient(FuzzReader& r) {
  BLGradient g;
  switch (r.u8() % 3) {
    case 0: { double a = r.coord(), b = r.coord(), c = r.coord(), d = r.coord(); g.create(BLLinearGradientValues(a, b, c, d)); break; }
    case 1: { double a = r.coord(), b = r.coord(), c = r.coord(), d = r.coord(), e = r.coord(); g.create(BLRadialGradientValues(a, b, c, d, e)); break; }
    default: { double a = r.coord(), b = r.coord(), c = r.coord(); g.create(BLConicGradientValues(a, b, c)); break; }
  }
  g.set_extend_mode(BLExtendMode(r.u8() % 3));
  unsigned stops = r.u8() % 5;
  for (unsigned i = 0; i < stops; i++) {
    double off = r.coord();
    g.add_stop(off, BLRgba32(r.u32()));
  }
  return g;
}

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
  FuzzReader r(data, size);

  BLImage img(64, 64, BL_FORMAT_PRGB32);
  BLImage sprite(8, 8, BL_FORMAT_PRGB32);
  {
    BLContext sctx(sprite);
    sctx.fill_all(BLRgba32(0xFF3366CCu));
    sctx.end();
  }

  BLContext ctx(img);
  unsigned ops = 0;
  while (!r.empty() && ops++ < 128) {
    switch (r.u8() % 24) {
      case 0: { BLMatrix2D m(r.coord(), r.coord(), r.coord(), r.coord(), r.coord(), r.coord()); ctx.set_transform(m); break; }
      case 1: { double x = r.coord(), y = r.coord(); ctx.scale(x, y); break; }
      case 2: ctx.rotate(r.coord()); break;
      case 3: { double x = r.coord(), y = r.coord(); ctx.translate(x, y); break; }
      case 4: { double x = r.coord(), y = r.coord(); ctx.skew(x, y); break; }
      case 5: ctx.set_comp_op(BLCompOp(r.u8() % (BL_COMP_OP_MAX_VALUE + 1))); break;
      case 6: ctx.set_fill_style(BLRgba32(r.u32())); break;
      case 7: ctx.set_fill_style(make_gradient(r)); break;
      case 8: { BLPattern p(sprite); p.set_extend_mode(BLExtendMode(r.u8() % (BL_EXTEND_MODE_MAX_VALUE + 1))); ctx.set_fill_style(p); break; }
      case 9: { double a = r.coord(), b = r.coord(), c = r.coord(), d = r.coord(); ctx.fill_rect(a, b, c, d); break; }
      case 10: { double a = r.coord(), b = r.coord(), c = r.coord(), d = r.coord(); ctx.fill_box(a, b, c, d); break; }
      case 11: { BLPath p; fuzz_build_path(r, p, 16); ctx.fill_path(p); break; }
      case 12: { BLPath p; fuzz_build_path(r, p, 16); ctx.stroke_path(p); break; }
      case 13: { double a = r.coord(), b = r.coord(), c = r.coord(), d = r.coord(); ctx.stroke_line(a, b, c, d); break; }
      case 14: { double a = r.coord(), b = r.coord(), c = r.coord(), d = r.coord(); ctx.clip_to_rect(a, b, c, d); break; }
      case 15: { double x = r.coord(), y = r.coord(); ctx.blit_image(BLPoint(x, y), sprite); break; }
      case 16: { double a = r.coord(), b = r.coord(), c = r.coord(), d = r.coord(); ctx.blit_image(BLRect(a, b, c, d), sprite); break; }
      case 17: ctx.save(); break;
      case 18: ctx.restore(); break;
      case 19: ctx.set_stroke_width(r.coord()); break;
      case 20: ctx.set_global_alpha(r.coord()); break;
      case 21: ctx.set_fill_rule(BLFillRule(r.u8() & 1)); break;
      case 22: { double a = r.coord(), b = r.coord(), c = r.coord(); ctx.fill_circle(a, b, c); break; }
      case 23: { double a = r.coord(), b = r.coord(), c = r.coord(), d = r.coord(); ctx.stroke_rect(a, b, c, d); break; }
    }
  }
  ctx.end();
  return 0;
}
