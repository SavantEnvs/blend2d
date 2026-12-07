// Small byte reader shared by the blend2d fuzz harnesses.
#pragma once
#include <stddef.h>
#include <stdint.h>
#include <string.h>

struct FuzzReader {
  const uint8_t* p;
  size_t n;
  FuzzReader(const uint8_t* data, size_t size) : p(data), n(size) {}
  bool empty() const { return n == 0; }
  uint8_t u8() { if (!n) return 0; uint8_t v = *p++; n--; return v; }
  uint16_t u16() { return uint16_t(u8() | (uint16_t(u8()) << 8)); }
  uint32_t u32() { uint32_t v = 0; for (int i = 0; i < 4; i++) v |= uint32_t(u8()) << (8 * i); return v; }
  // Raw double: NaN / Inf / huge values are deliberately allowed.
  double raw_double() {
    uint64_t v = 0;
    for (int i = 0; i < 8; i++) v |= uint64_t(u8()) << (8 * i);
    double d; memcpy(&d, &v, sizeof(d)); return d;
  }
  // Mostly "reasonable" coordinates; a selector byte of 0 yields a raw bit pattern
  // (NaN/Inf/huge), rare enough that most inputs exercise normal geometry.
  double coord() {
    uint8_t sel = u8();
    if (sel == 0) return raw_double();
    return double(int16_t(u16())) / 64.0 + double(sel >> 3) / 32.0;
  }
};
