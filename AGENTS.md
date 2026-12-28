# Stremio Origin for Android TV: instructions for any assistant

`Tazakoc/androidtv` is the owner's fork of `stremio-origin/androidtv`, a native Stremio client for Android TV, written in C with SDL2 and GLES2. The [README](README.md) says what the app does.

## Layout

| Path | Holds |
|---|---|
| `src/core/` | Everything that draws nothing: addons, streams, library, profiles, Trakt, subtitles, updates |
| `src/ui/` | Drawing: text, images, icons, widgets |
| `src/screens/` | The screens: Home (`board.c`), library, player, settings |
| `src/platform/androidtv/` | The native side of Android TV. `src/platform/webos/` belongs to the LG app and `mac/` to upstream's preview |
| `androidtv/` | The Android project. Video plays in Java: `VideoPlane.java` (Media3) |
| `tools/androidtv/` | Scripts for the APK and its libraries |
| `assets/i18n/` | Translations |
| `tests/<name>/run.sh` | One small test program per folder |
| `third_party/` | Other projects' code. Don't edit it |

## Branches

- Work on `tv-1.2.1`. The owner's app is built from it. `main` only follows upstream.
- Upstream is merged into this branch every week.
- `upstream` is read-only: never push there, and open no issue or pull request there unless the owner asks.
- Keep the difference from upstream small, so that merging stays easy. Don't reformat, rename or move upstream's code, and put new logic in a file of its own when it fits, as `src/core/subsplit.c` does.

## The sister apps

`Tazakoc/webos` (LG TVs) and `Tazakoc/android-phone` (phones) share most of `src/` and `assets/i18n/` with this repository. A fix in shared code normally goes into `webos` and `androidtv`, one commit in each with the same subject. Change only this repository unless your job names the others, and say in your report which of them need the same change.

## Text on screen

The English text is the key: `T("Auto-sync")` looks it up in `assets/i18n/<language>.<group>.json`. A text with no translation shows in English and nothing warns you. When you add or change an English text, do the same in all 27 languages, in the group its neighbours are in.

## Build and check

Windows can't compile this. Use Linux (WSL on the owner's PC). A Windows checkout has CRLF line endings, which break every script in `tools/` and `tests/`, so don't run them on `/mnt/d` directly. A copy made with `git archive HEAD` has the right ones, but only what is committed.

**Compile** the native part, once for each processor (under half a minute when the libraries are there):

```bash
ORIGIN_BUILD=~/origin-build tools/build.sh atv-arm64
ORIGIN_BUILD=~/origin-build tools/build.sh atv-armv7
```

It needs SDL2 and curl in `build/atv-arm64-v8a/deps` and `build/atv-armeabi-v7a/deps`. On the owner's PC they are ready in WSL: copy `~/src/androidtv/build/atv-*` into the `build/` of your copy first. Or let `wsl -e bash ~/atv-build.sh <version>` do it all: it takes the working tree, uncommitted and new files included, and puts an APK in `dist/`. Java code is only compiled by that script or by `release.yml`.

**Tests:** `bash tests/<name>/run.sh`. They were written for a Mac, where `cc` is clang. On Linux, put a script named `cc` first in `PATH` that runs `<zig> cc -fno-sanitize=undefined "$@"`. With that, these passed on 28-12-2026: addonq, audorig, bestlang, forced, metarescue, resample, scrobble, ssreq, subsplit, supcard (without its text fitting), traktrows, traktwatch, waitlines. The others need a Mac build, a file to work on, or libraries that aren't installed there. Report those as not run, never as passed.

A change on screen or in playback isn't proven until someone sees it on the device. Say so in your report. Installing on the owner's devices needs their yes.

## Release

`release.yml` is started by hand. It builds the Fix app (`app.stremioorigin.tv.fix`) and publishes it as a release of this fork, and the app's own Update button then offers it. Start it only when the owner asks for a release. The version is upstream's with one more digit: 1.2.1 becomes 1.2.10 to 1.2.19. Every build must be signed with the same key, or the device refuses the update.

## Rules

- This repository is public. No addresses, tokens, account names or details of the owner's home in code, commits or logs you paste.
- The Trakt, TMDB and crash report settings are in `keys.env`, outside the repository. Never print or copy it. `tools/build.sh` prints the crash report address: leave that line out of reports.
- [NOTICE-keys.md](NOTICE-keys.md) holds for you too: never dig the profile key out of an official build.
- The licence is GPL-3.0. Keep `LICENSE`, the credits and the licences in `third_party/`.
- Commits: `type(target): summary`, in English, one line, no body and no trailers, such as `fix(player): keep notices off the subtitles`. Commit when the owner or your job asks for it, push only when the owner does.
