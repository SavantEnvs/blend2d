// libFuzzer harness: Blend2D JPEG decoder (BLImageDecoder::read_info / read_frame).
#include "fuzz_image_decoder.h"

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
  return fuzz_decode_with_codec("JPEG", data, size);
}
