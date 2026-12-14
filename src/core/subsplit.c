#include "core/subsplit.h"
#include <stdlib.h>
#include <string.h>
#include <math.h>

/* Starting thresholds, to be tuned on real pairs of releases (no break is better than a wrong one) */
#define WIN_S 90.0     /* the film is looked at in stretches of this much (the subtitle's own time) */
#define BAND_S 0.6     /* votes this close are one shift */
#define WIN_MIN 6      /* a stretch has a shift with this many votes at least... */
#define WIN_OVER 2.5   /* ...and this many times more than any shift clearly apart (APART_S) */
#define APART_S 1.5
#define RUN_WINS 2     /* a part of the film with one shift: this many stretches... */
#define RUN_SPAN 180.0 /* ...and lines with the same words over this much of it, at least */
#define JUMP_S 2.0     /* a break moves the lines this much at least (less, and more than BAND_S: unsure, none) */
#define GAP_MIN 1.0    /* and lies in a silence of the subtitle this long at least */
#define CROSS_MAX 0.2  /* a part with more votes than this share for another part's shift is mixed up: none */
#define GAIN_MIN 12    /* the breaks must explain this many more lines than one shift, and GAIN_RATIO as many */
#define GAIN_RATIO 1.15
#define RUNS_MAX 64

typedef struct { double xs, v; } PV;                     /* a pair: the subtitle's own time and the shift it votes for */
typedef struct { double w0, w1, d; } Win;                /* a stretch with a clear shift */
typedef struct { double d, t0, t1, a, b; int w0, w1, nw, sup; } Run; /* t0..t1: its stretches; a, b: its first and last vote */

static int cmp_d(const void *a, const void *b) { double x = *(const double *)a, y = *(const double *)b; return x < y ? -1 : x > y; }
static int cmp_pv(const void *a, const void *b) { double x = ((const PV *)a)->xs, y = ((const PV *)b)->xs; return x < y ? -1 : x > y; }
/* the densest BAND_S of sorted votes: how many and its middle; *second: the most in a band clearly apart from it */
static int densest(const double *v, int n, double *mid, int *second) {
  int best = 0, bk = 0;
  for (int i = 0, k = 0; i < n; i++) { while (v[i] - v[k] > BAND_S) k++; if (i - k + 1 > best) { best = i - k + 1; bk = k; } }
  *second = 0; if (!best) return 0;
  *mid = v[bk + (best - 1) / 2];
  for (int i = 0, k = 0; i < n; i++) { while (v[i] - v[k] > BAND_S) k++; if (fabs(v[k + (i - k) / 2] - *mid) > APART_S && i - k + 1 > *second) *second = i - k + 1; }
  return best;
}
static int seg_of(const double *at, int n, double t) { int k = 0; for (int i = 1; i < n; i++) if (t >= at[i]) k = i; return k; }

/* one shift for the whole film at one frame-rate ratio: how many pairs it explains */
static int one_shift(const SplitPair *p, int np, double fs, double range, double *tmp) {
  int n = 0; for (int i = 0; i < np; i++) { double v = p[i].rs - p[i].xs * fs; if (fabs(v) <= range) tmp[n++] = v; }
  qsort(tmp, n, sizeof *tmp, cmp_d); double mid; int sec; return densest(tmp, n, &mid, &sec);
}
/* one frame-rate ratio: the map with breaks and how many more lines it explains than lin, the best single shift at any ratio (*gain), or 0 */
static int at_scale(const SplitPair *p, int np, const SplitSpan *x, int nx, double fs, double range, int lin, SplitMap *out, int *gain) {
  int ok = 0, n = 0, nw = 0, nr = 0; PV *pv = malloc((size_t)(np ? np : 1) * sizeof *pv); double *tmp = malloc((size_t)(np ? np : 1) * sizeof *tmp); Win *w = NULL; Run r[RUNS_MAX];
  if (!pv || !tmp) goto out;
  for (int i = 0; i < np; i++) { double v = p[i].rs - p[i].xs * fs; if (fabs(v) <= range) { pv[n].xs = p[i].xs; pv[n].v = v; n++; } }
  if (n < 2 * RUN_WINS * WIN_MIN) goto out;
  qsort(pv, n, sizeof *pv, cmp_pv);
  /* the stretches with a clear shift of their own */
  int cap = (int)((pv[n - 1].xs - pv[0].xs) / WIN_S) + 2; w = malloc((size_t)cap * sizeof *w); if (!w) goto out;
  for (int i = 0; i < n && nw < cap;) { double w0 = pv[i].xs, w1 = w0 + WIN_S; int m = 0; while (i < n && pv[i].xs < w1) tmp[m++] = pv[i++].v;
    qsort(tmp, m, sizeof *tmp, cmp_d); double mid; int s2, c = densest(tmp, m, &mid, &s2);
    if (c >= WIN_MIN && c >= WIN_OVER * (s2 > 1 ? s2 : 1)) { w[nw].w0 = w0; w[nw].w1 = w1; w[nw].d = mid; nw++; } }
  /* parts: neighbouring stretches with one shift; a part of fewer than RUN_WINS stretches is dropped (a stray, or too
     short to trust), and the parts either side of it joined again if they agree */
  for (int i = 0; i < nw; i++) { if (nr && fabs(w[i].d - r[nr - 1].d) <= BAND_S) { r[nr - 1].w1 = i; r[nr - 1].nw++; continue; }
    if (nr == RUNS_MAX) { goto out; } memset(&r[nr], 0, sizeof r[nr]); r[nr].d = w[i].d; r[nr].w0 = r[nr].w1 = i; r[nr].nw = 1; nr++; }
  { int k = 0; for (int i = 0; i < nr; i++) { if (r[i].nw < RUN_WINS) continue; if (k && fabs(r[i].d - r[k - 1].d) <= BAND_S) { r[k - 1].w1 = r[i].w1; r[k - 1].nw += r[i].nw; } else r[k++] = r[i]; } nr = k; }
  if (nr < 2 || nr > SPLIT_MAX) goto out;
  for (int k = 0; k + 1 < nr; k++) if (fabs(r[k + 1].d - r[k].d) < JUMP_S) goto out; /* (a small step: not a break, and not one shift either) */
  /* each part: its votes (in its stretches), its shift (their middle), where they start and end; none mixed up */
  for (int k = 0; k < nr; k++) { Run *q = &r[k]; q->t0 = w[q->w0].w0; q->t1 = w[q->w1].w1; q->a = 1e18; q->b = -1e18; int m = 0;
    for (int i = 0; i < n; i++) if (pv[i].xs >= q->t0 && pv[i].xs < q->t1 && fabs(pv[i].v - q->d) <= BAND_S) { tmp[m++] = pv[i].v; if (pv[i].xs < q->a) q->a = pv[i].xs; if (pv[i].xs > q->b) q->b = pv[i].xs; }
    if (m < GAIN_MIN || q->b - q->a < RUN_SPAN) goto out;
    qsort(tmp, m, sizeof *tmp, cmp_d); q->d = tmp[(m - 1) / 2]; q->sup = m;
    int cross = 0; for (int i = 0; i < n; i++) if (pv[i].xs >= q->t0 && pv[i].xs < q->t1) for (int o = 0; o < nr; o++) if (fabs(r[o].d - q->d) > BAND_S && fabs(pv[i].v - r[o].d) <= BAND_S) { cross++; break; } /* (a part back on this one's shift, A B A: not another) */
    if (cross > CROSS_MAX * m) goto out; }
  /* the breaks: the widest silence of the subtitle between the last line of one part and the first of the next */
  SplitMap mp; memset(&mp, 0, sizeof mp); mp.n = nr; mp.f = fs;
  for (int k = 0; k < nr; k++) mp.d[k] = round(r[k].d * 100) / 100;
  for (int k = 0; k + 1 < nr; k++) { double a = -1e18, b = 1e18; /* the last line on this part's shift and the first on the next's, every pair between the two counted (a stretch too mixed for a shift of its own too) */
    for (int i = 0; i < n; i++) if (pv[i].xs >= r[k].t0 && pv[i].xs < r[k + 1].t1) { if (fabs(pv[i].v - mp.d[k]) <= BAND_S && pv[i].xs > a && pv[i].xs < r[k + 1].a) a = pv[i].xs; if (fabs(pv[i].v - mp.d[k + 1]) <= BAND_S && pv[i].xs < b && pv[i].xs > r[k].b) b = pv[i].xs; }
    if (a >= b) goto out; /* (the two shifts mixed: no clear place for a break) */
    int i = 0; double end = -1e18, ga = 0, gb = 0, widest = -1;
    for (; i < nx && x[i].s < a; i++) if (x[i].e > end) end = x[i].e; /* (a long line from before, a sign, still on: no silence under it) */
    for (; i + 1 < nx && x[i + 1].s <= b; i++) { if (x[i].e > end) end = x[i].e; double g = x[i + 1].s - end; if (g > widest) { widest = g; ga = end; gb = x[i + 1].s; } }
    if (widest < GAP_MIN) goto out;
    if (fs * ga + mp.d[k] >= fs * gb + mp.d[k + 1]) goto out; /* (more film left out than the silence holds: lines of it would have to go) */
    mp.at[k + 1] = (ga + gb) / 2; mp.gs[k + 1] = ga; mp.ge[k + 1] = gb; }
  /* how many lines the map explains, against one shift */
  int all = 0; for (int i = 0; i < n; i++) if (fabs(pv[i].v - mp.d[seg_of(mp.at, nr, pv[i].xs)]) <= BAND_S) all++;
  if (all < lin + GAIN_MIN || all < GAIN_RATIO * lin) goto out;
  *out = mp; *gain = all - lin; ok = 1;
out:
  free(pv); free(tmp); free(w); return ok;
}

int subsplit_find(const SplitPair *p, int np, const SplitSpan *x, int nx, const double *scales, int nscales, double range, SplitMap *out) {
  int found = 0, best = 0, lin = 0; double *tmp = malloc((size_t)(np ? np : 1) * sizeof *tmp); if (!tmp) return 0;
  for (int si = 0; si < nscales; si++) { int c = one_shift(p, np, scales[si], range, tmp); if (c > lin) lin = c; } /* (one shift at another ratio can explain it all: then no breaks) */
  free(tmp);
  for (int si = 0; si < nscales; si++) { SplitMap m; int g; if (at_scale(p, np, x, nx, scales[si], range, lin, &m, &g) && g > best) { best = g; *out = m; found = 1; } } /* (a tie: the ratio listed first) */
  return found;
}
int subsplit_seg(const SplitMap *m, double t) { return seg_of(m->at, m->n, t); }
double subsplit_unmap(const SplitMap *m, double t) {
  for (int k = m->n - 1; k > 0; k--) { if (t >= m->ge[k] * m->f + m->d[k]) return (t - m->d[k]) / m->f; /* (part k begins where its silence ends) */
    if (t > m->gs[k] * m->f + m->d[k - 1]) return m->at[k]; } /* (between the parts: the silence, nothing said twice) */
  return (t - m->d[0]) / m->f;
}
