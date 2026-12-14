/* subsplit: breaks found where a release added or left out a stretch, and none where one shift (or a frame rate) fits */
#include "core/subsplit.h"
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
static int bad;
static void t(int ok, const char *what) { if (!ok) { bad++; printf("FAIL %s\n", what); } }
static const double SCALES[7] = { 1, 25 / 23.976, 23.976 / 25, 24 / 23.976, 23.976 / 24, 25.0 / 24, 24.0 / 25 };
static unsigned seed;
static double rnd(void) { seed = seed * 1103515245u + 12345u; return (seed >> 8) / 16777216.0; }
#define NMAX 3000
static SplitPair P[NMAX * 2]; static SplitSpan X[NMAX]; static int np, nx;
/* a film of len s with a line every 4 s, silences (no lines) at gaps[], the reference's start for each line by ref();
   noise: share of extra pairs voting for any shift (the same short line said twice) */
typedef double (*RefFn)(double);
static void film(double len, const double *gaps, int ngaps, double gapLen, RefFn ref, double noise) {
  np = nx = 0;
  for (double s = 5; s < len && nx < NMAX; s += 4) { int in = 0; for (int g = 0; g < ngaps; g++) { if (s > gaps[g] - 2 && s < gaps[g] + gapLen) in = 1; } if (in) continue;
    X[nx].s = s; X[nx].e = s + 2.5; nx++; P[np].xs = s; P[np].rs = ref(s); np++;
    if (rnd() < noise) { P[np].xs = s; P[np].rs = s + (rnd() * 600 - 300); np++; } }
}
static int near_(double a, double b) { return fabs(a - b) < 0.05; }
static double late(double s) { return s < 5000 ? s + 1 : s + 31; }
static double cut(double s) { return s < 2500 ? s + 5 : s - 20; }
static double two(double s) { return s < 1800 ? s - 2 : s < 3900 ? s + 28 : s + 58; }
static double fps(double s) { return s * (25 / 23.976) + 2; }
static double flat(double s) { return s + 3; }
static double small(double s) { return s < 3000 ? s : s + 1.2; }
static double tail(double s) { return s < 5900 ? s + 1 : s + 31; }
static double aba(double s) { return s < 1800 ? s + 3 : s < 3900 ? s + 33 : s + 3; }
static double mixed(double s) { return s < 980 ? s + 3 : s + 33; }
static double junk(double s) { (void)s; return rnd() * 6000; }
int main(void) {
  SplitMap m;
  { seed = 1; double g[1] = { 5000 }; film(6000, g, 1, 20, late, .1); int f = subsplit_find(P, np, X, nx, SCALES, 7, 300, &m); t(f, "late break: found");
    if (f) { t(m.n == 2 && near_(m.d[0], 1) && near_(m.d[1], 31) && m.f == 1, "late break: two parts, +1 and +31");
      t(m.at[1] > 4998 && m.at[1] < 5020, "late break: in the silence");
      t(subsplit_seg(&m, 4990) == 0 && subsplit_seg(&m, 5030) == 1, "late break: lines either side");
      t(near_(subsplit_unmap(&m, 5030 + 31), 5030) && near_(subsplit_unmap(&m, 100 + 1), 100), "late break: film time back");
      /* the 30 s the release added: film time there stays in the silence, so no line after the break is drawn early too */
      for (double ft = m.ge[1] + 1; ft < m.ge[1] + 30; ft += 1) { double o = subsplit_unmap(&m, ft); if (o > m.gs[1] && o < m.ge[1]) continue; t(0, "late break: an added stretch shows nothing twice"); break; } } }
  { seed = 2; double g[1] = { 2500 }; film(5400, g, 1, 40, cut, .1); t(subsplit_find(P, np, X, nx, SCALES, 7, 300, &m) && m.n == 2 && near_(m.d[0], 5) && near_(m.d[1], -20), "a stretch left out: found, +5 then -20"); }
  { seed = 3; double g[1] = { 2500 }; film(5400, g, 1, 10, cut, .1); t(!subsplit_find(P, np, X, nx, SCALES, 7, 300, &m), "more left out than the silence holds: none"); }
  { seed = 4; double g[2] = { 1800, 3900 }; film(6000, g, 2, 15, two, .1); t(subsplit_find(P, np, X, nx, SCALES, 7, 300, &m) && m.n == 3 && near_(m.d[2], 58), "two breaks: three parts"); }
  { seed = 5; film(6000, NULL, 0, 0, fps, .1); t(!subsplit_find(P, np, X, nx, SCALES, 7, 300, &m), "a frame rate only: no break"); }
  { seed = 6; film(6000, NULL, 0, 0, flat, .1); t(!subsplit_find(P, np, X, nx, SCALES, 7, 300, &m), "one shift: no break"); }
  { seed = 7; film(6000, NULL, 0, 0, junk, 0); t(!subsplit_find(P, np, X, nx, SCALES, 7, 300, &m), "noise: no break"); }
  { seed = 8; double g[1] = { 3000 }; film(6000, g, 1, 20, small, .1); t(!subsplit_find(P, np, X, nx, SCALES, 7, 300, &m), "a step under 2 s: no break"); }
  { seed = 9; double g[1] = { 5900 }; film(6000, g, 1, 20, tail, .1); t(!subsplit_find(P, np, X, nx, SCALES, 7, 300, &m), "a last part too short to trust: no break"); }
  { seed = 10; np = nx = 0; /* dialogue only in the first and last 5 minutes, one shift fits it all: no break at another frame rate */
    for (double s = 5; s < 4500; s += 4) { if (s > 300 && s < 4200) continue; X[nx].s = s; X[nx].e = s + 2.5; nx++; P[np].xs = s; P[np].rs = s + 3; np++; }
    t(!subsplit_find(P, np, X, nx, SCALES, 7, 300, &m), "one shift across a long quiet middle: no break"); }
  { seed = 11; double g[2] = { 1800, 3900 }; film(6000, g, 2, 40, aba, .1); int f = subsplit_find(P, np, X, nx, SCALES, 7, 300, &m);
    t(f && m.n == 3 && near_(m.d[0], 3) && near_(m.d[1], 33) && near_(m.d[2], 3), "a stretch added then the same taken out: three parts"); }
  { seed = 12; double g[1] = { 932 }; film(3000, g, 1, 12, mixed, .05); int f = subsplit_find(P, np, X, nx, SCALES, 7, 300, &m);
    t(!f || (m.n == 2 && subsplit_seg(&m, 950) == 0 && subsplit_seg(&m, 990) == 1), "a break later than a silence: lines matched before it stay on the first shift"); }
  printf(bad ? "%d failed\n" : "all ok\n", bad); return bad != 0;
}
