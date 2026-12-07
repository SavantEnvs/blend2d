// Builds a BLPath from a byte-driven op stream (shared by fuzz_path_stroke and fuzz_render).
#pragma once
#include <blend2d/blend2d.h>
#include "fuzz_common.h"

static void fuzz_build_path(FuzzReader& r, BLPath& path, unsigned max_ops) {
  unsigned ops = r.u8() % (max_ops + 1);
  for (unsigned i = 0; i < ops && !r.empty(); i++) {
    switch (r.u8() % 12) {
      case 0: path.move_to(r.coord(), r.coord()); break;
      case 1: path.line_to(r.coord(), r.coord()); break;
      case 2: { double a = r.coord(), b = r.coord(), c = r.coord(), d = r.coord(); path.quad_to(a, b, c, d); break; }
      case 3: { double a = r.coord(), b = r.coord(), c = r.coord(), d = r.coord(), e = r.coord(), f = r.coord(); path.cubic_to(a, b, c, d, e, f); break; }
      case 4: { double a = r.coord(), b = r.coord(); path.smooth_quad_to(a, b); break; }
      case 5: { double cx = r.coord(), cy = r.coord(), rx = r.coord(), ry = r.coord(), s = r.coord(), w = r.coord(); path.arc_to(cx, cy, rx, ry, s, w, r.u8() & 1); break; }
      case 6: { double rx = r.coord(), ry = r.coord(), rot = r.coord(); uint8_t f = r.u8(); double x = r.coord(), y = r.coord(); path.elliptic_arc_to(rx, ry, rot, f & 1, f & 2, x, y); break; }
      case 7: path.close(); break;
      case 8: { double a = r.coord(), b = r.coord(), c = r.coord(), d = r.coord(); path.add_box(a, b, c, d); break; }
      case 9: { double cx = r.coord(), cy = r.coord(), rr = r.coord(); path.add_circle(BLCircle(cx, cy, rr)); break; }
      case 10: { double cx = r.coord(), cy = r.coord(), rr = r.coord(); path.add_round_rect(BLRoundRect(cx, cy, rr, rr * 0.5, 2, 2)); break; }
      case 11: { double a = r.coord(), b = r.coord(), c = r.coord(), d = r.coord(); path.add_line(BLLine(a, b, c, d)); break; }
    }
  }
}
