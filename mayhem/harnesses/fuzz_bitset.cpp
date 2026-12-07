// libFuzzer harness: BLBitSet public API (core/bitset.cpp: SSO/dynamic segments, ranges,
// chop/truncate, builder, word iterator, words, shrink/optimize). Two bit sets are driven by an op
// stream; cardinality is cross-checked against has_bit on a small window.
#include <blend2d/blend2d.h>
#include "fuzz_common.h"

static uint32_t idx(FuzzReader& r) {
  // Mostly small/clustered indices (exercise segment merging), sometimes full-range.
  uint8_t sel = r.u8();
  if ((sel & 3) == 0) return r.u32();
  return uint32_t(r.u16()) * ((sel >> 2) & 0x7 ? 1u : 4096u);
}

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
  FuzzReader r(data, size);
  BLBitSet sets[2];
  unsigned ops = 0;
  while (!r.empty() && ops++ < 256) {
    uint8_t op = r.u8();
    BLBitSet& a = sets[op & 1];
    BLBitSet& b = sets[(op & 1) ^ 1];
    switch ((op >> 1) % 24) {
      case 0: a.add_bit(idx(r)); break;
      case 1: { uint32_t s = idx(r), e = idx(r); a.add_range(s, e); break; }
      case 2: a.clear_bit(idx(r)); break;
      case 3: { uint32_t s = idx(r), e = idx(r); a.clear_range(s, e); break; }
      case 4: { uint32_t s = idx(r), e = idx(r); a.chop(s, e); break; }
      case 5: a.truncate(idx(r)); break;
      case 6: { uint32_t w[8]; uint32_t start = idx(r) / 32u, n = r.u8() % 9; for (uint32_t i = 0; i < n; i++) w[i] = r.u32(); a.assign_words(start, w, n); break; }
      case 7: { uint32_t w[8]; uint32_t start = idx(r) / 32u, n = r.u8() % 9; for (uint32_t i = 0; i < n; i++) w[i] = r.u32(); a.add_words(start, w, n); break; }
      case 8: case 9: {
        // BLBitSetBuilder: bits/ranges must be added in increasing order (builder contract),
        // so indices are built from non-negative deltas.
        BLBitSetBuilder builder(&a);
        uint32_t pos = idx(r) & 0x00FFFFFFu;
        unsigned n = r.u8() % 32;
        for (unsigned i = 0; i < n; i++) {
          uint32_t d = r.u16();
          if (pos + d < pos || pos + d >= 0xFFFFFF00u) break;
          pos += d;
          if (r.u8() & 1) {
            uint32_t len = 1u + r.u8();
            builder.add_range(pos, pos + len);
            pos += len;
          } else {
            builder.add_bit(pos);
            pos++;
          }
        }
        builder.commit();
        break;
      }
      case 10: {
        // Word iterator must agree with cardinality().
        BLBitSetWordIterator it(a);
        uint32_t total = 0;
        unsigned guard = 0;
        while (uint32_t w = it.next_word()) {
          total += uint32_t(__builtin_popcount(w));
          if (++guard > 4096) { total = UINT32_MAX; break; }
        }
        if (total != UINT32_MAX && total != a.cardinality()) __builtin_trap();
        break;
      }
      case 11: a.swap(b); break;
      case 12: { uint32_t s = 0, e = 0; (void)a.get_range(&s, &e); (void)a.is_empty(); break; }
      case 13: (void)a.equals(b); (void)a.compare(b); break;
      case 14: (void)a.subsumes(b); (void)a.intersects(b); break;
      case 15: (void)a.cardinality(); break;
      case 16: a.shrink(); break;
      case 17: a.optimize(); break;
      case 18: { uint32_t s = idx(r), e = idx(r); a.assign_range(s, e); break; }
      case 19: a.assign_deep(b); break;
      case 20: a.assign(b); break;
      case 21: a.clear(); break;
      case 22: { uint32_t s = idx(r), e = idx(r); (void)a.has_bits_in_range(s, e); (void)a.cardinality_in_range(s, e); break; }
      case 23: {
        // Cross-check: cardinality_in_range must equal the number of has_bit() hits.
        uint32_t s = idx(r);
        uint32_t e = s + (r.u8() % 128u);
        if (e < s) break;
        uint32_t c = 0;
        for (uint32_t i = s; i < e; i++) c += a.has_bit(i);
        if (c != a.cardinality_in_range(s, e)) __builtin_trap();
        break;
      }
    }
  }
  return 0;
}
