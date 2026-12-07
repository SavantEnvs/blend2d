// Shared body of the per-codec image decoder harnesses: decode the input with ONE named
// codec through the public BLImageCodec / BLImageDecoder API (read_info, then read_frame
// repeatedly for animated formats such as APNG).
#pragma once
#include <blend2d/blend2d.h>
#include <stddef.h>
#include <stdint.h>

static int fuzz_decode_with_codec(const char* codec_name, const uint8_t* data, size_t size) {
  BLImageCodec codec;
  if (codec.find_by_name(codec_name) != BL_SUCCESS)
    __builtin_trap();  // built-in codec must exist

  BLImageDecoder decoder;
  if (codec.create_decoder(&decoder) != BL_SUCCESS)
    return 0;

  BLImageInfo info;
  if (decoder.read_info(info, data, size) != BL_SUCCESS)
    return 0;

  // Keep allocations bounded; frames are allocated as w*h*4 bytes.
  if (uint64_t(info.size.w) * uint64_t(info.size.h) > (uint64_t(1) << 24))
    return 0;

  BLImage img;
  for (int i = 0; i < 8; i++) {
    if (decoder.read_frame(img, data, size) != BL_SUCCESS)
      break;
  }

  // Round-trip the decoded image through the same codec's encoder (if it has one).
  if (!img.is_empty() && (codec.features() & BL_IMAGE_CODEC_FEATURE_WRITE)) {
    BLArray<uint8_t> out;
    img.write_to_data(out, codec);
  }
  return 0;
}
