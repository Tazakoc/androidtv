/* The stream pick with audio set to Original: the title's own language first, a dub naming only other languages
   ("Multi" or not) last, and nothing changed while the title's language isn't known. */
#include "core/best.h"
#include <stdio.h>
#include <string.h>

static char tbuf[4][256]; static int tn;
const char *T(const char *en) { return en; }
const char *T1(const char *en, const char *k, const char *v) { (void)k; (void)v; char *o = tbuf[tn++ & 3]; snprintf(o, 256, "%s", en); return o; }
const TvCaps *best_caps(void) { return NULL; }
double best_net_mbps(void) { return 0; }

static int fails;
static void stream(Stream *s, const char *title) { memset(s, 0, sizeof *s); snprintf(s->name, sizeof s->name, "RD+ Torrentio"); snprintf(s->title, sizeof s->title, "%s", title); snprintf(s->url, sizeof s->url, "https://x/%p", (void *)s); }
static void expect(const char *what, const Stream *got, const Stream *want) {
  if (got != want) { fails++; printf("FAIL %s: picked %.60s\n", what, got ? got->title : "(none)"); } else printf("ok   %s\n", what); }

int main(void) {
  static Stream ko, ru; const TvCaps tv = { 2160, 1, 1, 0, 0, 0 };
  stream(&ko, "Show.S01E01.1080p.WEB-DL.KOR.AAC 5.1.H.264\n\xf0\x9f\x92\xbe 2.1 GB");
  stream(&ru, "Show.S01E01.2160p.WEB-DL.Multi.RUS.EAC3.H.265\n\xf0\x9f\x92\xbe 9.4 GB");
  const Stream *two[] = { &ru, &ko };

  best_set_langs("orig", ""); best_set_orig("KO"); /* (either case) */
  expect("Original, Korean show: the Korean 1080p over a Russian Multi 4K", best_pick(two, 2, 60, &tv, 100, NULL), &ko);

  best_set_orig(""); /* the title's language not known yet: as before, the 4K */
  expect("Original, language unknown: unchanged", best_pick(two, 2, 60, &tv, 100, NULL), &ru);

  best_set_langs("gre", ""); best_set_orig("ko"); /* a language picked in the settings: a Multi may still carry it */
  expect("Greek picked: the Multi keeps its small cost", best_pick(two, 2, 60, &tv, 100, NULL), &ru);


  printf("%s\n", fails ? "FAILED" : "all passed"); return fails != 0;
}
