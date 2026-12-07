// libFuzzer harness: Blend2D OpenType loading + text shaping.
//
// Input layout:  [flags:u8][text_len:u8][text bytes (text_len % 64)][font file ...]
// The font goes through BLFontData::create_from_data -> BLFontFace::create_from_data
// (otface/otcore/otcmap/otname/otmetrics/otkern/otlayout) and the text through
// BLFont::shape (cmap mapping, GSUB substitution, GPOS / kern positioning).
#include <blend2d/blend2d.h>
#include "fuzz_common.h"

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
  if (size < 2) return -1;
  uint8_t flags = data[0];
  size_t text_len = data[1] % 64u;
  if (size < 2 + text_len) return -1;
  const uint8_t* text = data + 2;
  const uint8_t* font_ptr = text + text_len;
  size_t font_size = size - 2 - text_len;

  // create_from_data does not copy; the buffer outlives fd within this call.
  BLFontData fd;
  if (fd.create_from_data(font_ptr, font_size) != BL_SUCCESS)
    return 0;

  uint32_t faces = fd.face_count();
  if (faces > 4) faces = 4;

  for (uint32_t i = 0; i < faces; i++) {
    BLFontFace face;
    if (face.create_from_data(fd, i) != BL_SUCCESS)
      continue;

    BLBitSet coverage;
    face.get_character_coverage(&coverage);
    BLArray<BLTag> tags;
    face.get_script_tags(&tags);
    face.get_feature_tags(&tags);

    BLFontFeatureSettings fs;
    if (flags & 0x04) fs.set_value(BL_MAKE_TAG('k','e','r','n'), 0);
    if (flags & 0x08) fs.set_value(BL_MAKE_TAG('l','i','g','a'), 0);
    if (flags & 0x10) fs.set_value(BL_MAKE_TAG('s','m','c','p'), 1);
    if (flags & 0x20) fs.set_value(BL_MAKE_TAG('c','a','l','t'), 1);

    BLFont font;
    if (font.create_from_face(face, 20.0f, fs) != BL_SUCCESS)
      continue;

    BLGlyphBuffer gb;
    switch (flags & 0x3) {
      case 0:
      case 1:
        gb.set_utf8_text(text, text_len);
        break;
      case 2: {
        uint16_t u16[32];
        size_t n = text_len / 2;
        memcpy(u16, text, n * 2);
        gb.set_utf16_text(u16, n);
        break;
      }
      case 3:
        gb.set_latin1_text(reinterpret_cast<const char*>(text), text_len);
        break;
    }

    if (font.shape(gb) != BL_SUCCESS)
      continue;

    BLTextMetrics tm;
    font.get_text_metrics(gb, tm);

    BLPath path;
    font.get_glyph_run_outlines(gb.glyph_run(), path);
  }
  return 0;
}
