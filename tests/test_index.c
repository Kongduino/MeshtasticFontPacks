// The reader's lookup index (fp_load_index) against its search of the file: the same glyph for every code point, and
// how many reads each takes (metrics in RAM, as on a device).
//
//   test_index pack.mfp...
#include "../c/fontpack.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
typedef struct { unsigned char *b; unsigned n; unsigned long reads; } St;
static bool rd(void *c, uint32_t off, void *buf, uint32_t len) { St *s = c; s->reads++; if (off > s->n || len > s->n - off) return false; memcpy(buf, s->b + off, len); return true; }
int main(int argc, char **argv) {
  int bad = 0;
  for (int a = 1; a < argc; a++) {
    FILE *f = fopen(argv[a], "rb"); fseek(f, 0, SEEK_END); long n = ftell(f); rewind(f);
    St s = { malloc(n), (unsigned)n, 0 }; fread(s.b, 1, n, f); fclose(f);
    fp_pack p1, p2;
    if (fp_open(&p1, rd, &s, s.n) != FP_OK || fp_open(&p2, rd, &s, s.n) != FP_OK) { printf("%s: open failed\n", argv[a]); return 1; }
    uint32_t ms = fp_metrics_size(&p1); uint8_t *m1 = malloc(ms), *m2 = malloc(ms); fp_load_metrics(&p1, m1, ms); fp_load_metrics(&p2, m2, ms);
    uint32_t isz = fp_index_size(&p2); uint8_t *ix = malloc(isz);
    s.reads = 0;
    if (!fp_load_index(&p2, ix, isz)) { printf("load index failed\n"); return 1; }
    unsigned long loadReads = s.reads;
    unsigned long r1 = 0, r2 = 0, found = 0, r1hit = 0, r2hit = 0;
    for (uint32_t cp = 0; cp <= 0x10FFFF; cp++) {
      fp_glyph g1, g2; memset(&g1, 0, sizeof g1); memset(&g2, 0, sizeof g2);
      s.reads = 0; bool f1 = fp_find(&p1, cp, &g1); unsigned long a1 = s.reads;
      s.reads = 0; bool f2 = fp_find(&p2, cp, &g2); unsigned long a2 = s.reads;
      r1 += a1; r2 += a2;
      if (f1) { found++; r1hit += a1; r2hit += a2; }
      if (f1 != f2 || (f1 && (g1.bitmap_offset != g2.bitmap_offset || g1.advance != g2.advance || g1.width != g2.width || g1.height != g2.height || g1.x_offset != g2.x_offset || g1.y_offset != g2.y_offset))) {
        if (bad++ < 5) printf("  MISMATCH U+%04X: %d vs %d\n", cp, f1, f2);
      }
    }
    printf("%-14s index %5u B (%lu reads to build); %6lu glyphs: reads per found glyph %.1f -> %.1f; per code point %.2f -> %.2f\n",
           strrchr(argv[a], '/') + 1, isz, loadReads, found, (double)r1hit / found, (double)r2hit / found, (double)r1 / 0x110000, (double)r2 / 0x110000);
  }
  printf(bad ? "FAIL: %d mismatches\n" : "OK: identical results\n", bad);
  return bad != 0;
}
