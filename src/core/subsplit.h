/* subsplit: a subtitle made for another cut of the film fits it with one shift only in parts: an ad break, a recap or a
   studio card added or left out moves every line after it. From the pairs of lines with the same words on both sides
   (the subtitle's own start and the reference's), across the whole film: where the shift jumps, a break is put in the
   widest silence between the last line of one shift and the first of the next, and each part gets its own shift (one
   frame-rate ratio for the film). Only when the breaks clearly explain more lines than one shift does; else nothing
   (one shift is the caller's). Pure: no threads, no I/O (tests/subsplit). */
#ifndef SB_SUBSPLIT_H
#define SB_SUBSPLIT_H
#define SPLIT_MAX 8
typedef struct { double xs, rs; } SplitPair;   /* a line's start in the subtitle (its own time) and in the reference */
typedef struct { double s, e; } SplitSpan;     /* the subtitle's lines, own times, by start */
typedef struct { int n; double f, at[SPLIT_MAX], d[SPLIT_MAX], gs[SPLIT_MAX], ge[SPLIT_MAX]; } SplitMap; /* part k: own times from at[k] on (at[0]: unused, all before at[1]) become t * f + d[k]; gs[k]..ge[k]: the silence the break before it is in (at[k] its middle) */
/* 1: two parts or more, checked (out filled); 0: none found, or not clearly better than one shift */
int subsplit_find(const SplitPair *p, int np, const SplitSpan *x, int nx, const double *scales, int nscales, double range, SplitMap *out);
int subsplit_seg(const SplitMap *m, double t);        /* the part an own time is in */
double subsplit_unmap(const SplitMap *m, double t);   /* a film time back on the subtitle's own timeline */
#endif
