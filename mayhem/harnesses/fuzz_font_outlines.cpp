// libFuzzer harness: Blend2D glyph outline decoding (TrueType glyf, CFF/CFF2 charstrings)
// and glyph rendering.
//
// Input layout: [glyph_count:u8][glyph ids: glyph_count % 16 x u16][font file ...]
// Glyph ids are taken from the input directly (not through cmap), so any glyph in the
// font, simple or compound, is decoded by get_glyph_bounds / get_glyph_run_outlines and
// rasterized by BLContext::fill_glyph_run.
#include <blend2d/blend2d.h>
#include "fuzz_common.h"

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
  if (size < 1) return -1;
  size_t count = data[0] % 16u;
  size_t hdr = 1 + count * 2;
  if (size < hdr) return -1;

  uint32_t glyphs[16];
  for (size_t i = 0; i < count; i++)
    glyphs[i] = uint32_t(data[1 + i * 2]) | (uint32_t(data[2 + i * 2]) << 8);

  BLFontData fd;
  if (fd.create_from_data(data + hdr, size - hdr) != BL_SUCCESS)
    return 0;

  uint32_t faces = fd.face_count();
  if (faces > 2) faces = 2;

  BLImage img(64, 64, BL_FORMAT_PRGB32);
  for (uint32_t i = 0; i < faces; i++) {
    BLFontFace face;
    if (face.create_from_data(fd, i) != BL_SUCCESS)
      continue;
    BLFont font;
    if (font.create_from_face(face, 24.0f) != BL_SUCCESS)
      continue;

    BLBoxI boxes[16];
    BLGlyphPlacement placements[16];
    font.get_glyph_bounds(glyphs, sizeof(uint32_t), boxes, count);
    font.get_glyph_advances(glyphs, sizeof(uint32_t), placements, count);

    BLGlyphBuffer gb;
    // set_glyphs_from_struct (4-byte ids, 4-byte stride): BLGlyphBuffer::set_glyphs() at this
    // upstream revision walks its uint32_t input with a 2-byte stride (glyphbuffer.cpp,
    // bl_glyph_buffer_set_glyphs), which UBSan reports as a misaligned load on every input.
    if (gb.set_glyphs_from_struct(glyphs, count, sizeof(uint32_t), sizeof(uint32_t)) != BL_SUCCESS)
      continue;
    font.position_glyphs(gb);

    BLPath path;
    font.get_glyph_run_outlines(gb.glyph_run(), path);

    BLContext ctx(img);
    ctx.fill_glyph_run(BLPoint(4, 40), font, gb.glyph_run(), BLRgba32(0xFFFFFFFFu));
    ctx.end();
  }
  return 0;
}
