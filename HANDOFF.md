# Horse Track, 1995-05-09 (The Major BBS 6 DOS) / horse-track-dos: HANDOFF (2026-12-23)

**Status: byte-identical.** `TTIHOR.DLL` is TLINK's own output, 84,629 bytes, `cmp -s` exit 0. No post-link step.
SHA-256, built and released: `89a1a4999b66eef3e48348a194a2efa30fbbc63e8c0bd96b5f4523161cdcebb2`.

    python3 build.py        # deletes obj/, ref/ and the DLL, rebuilds everything, compares; exit 0 = identical
    python3 compare.py      # whole file against a fresh extraction, then segment by segment

- Archive (only read): `2 Modules/Games/Horse Track/Horse Track unknown (1995-05-09) DOS.zip`. Its files are Shrunk
  (method 1), which Python cannot unpack; `prepare.py` calls `unzip`.

## Files

- `SRC/TTIHOR.C`, `SRC/HORTRACK.H`, `SRC/TTIHOR.DEF`: the game, in C, no inline assembly.
- `SRC/LICENSE.H`: the activation check, included by `TTIHOR.C`. **Do not publish or commit it.** The same goes for
  `TTIHOR.DLL`, `ref/` and `obj/` (vendor files).
- `prepare.py` (staging), `dos.py` (DOSBox runner), `ne.py` (NE reader). `obj/` holds the last build and the link map.
- `analysis/`: `asm.py N` lists function N of the original, `fold.py N` folds it into pseudo-C, `fdiff.py` compares
  function by function. None of them shows the activation check.

The message numbers (`TTIHOR.H`) come from the release's `TTIHOR.MSG`, through the SDK's `BBSMSX`.

## Toolchain

All vendor tools, run in DOSBox Staging from the read-only kit `research/point-patches-fromtag/work/td/build/drive`.

| | |
|---|---|
| Compiler | Borland C++ 3.1 `BCC.EXE` (`87c6dfbad817`), options of the SDK's `MAKDLL.CFG` (`prepare.py`, `CFG`) |
| Linker | TLINK 5.1 (`ab8b8b96c1bd`), `/Twd /s /n` |
| Start-up object | Phar Lap 286 `C0PHDLL.OBJ` (`6a22aed8ab93`), the vendor's own file; no reconstructed `C0WGDLL` is involved |
| Libraries | Phar Lap `PHAPI.LIB` (`9a3858381611`); Major BBS 6.2 `GALIMP.LIB` (`f2dbdf67b221`), `GSBLIMP.LIB` (`b2d1d7eba42b`) |
| SDK | The Major BBS 6.2 headers and `BBSMSX.EXE` (`dec916da1c16`) |

Flags: `-2 -P-c -d -mh! -h -Tt -O -DTSC_C -DPHARLAP -K -c -Ob -Oe -Os -k- -Ol -Op`, plus warning switches and `-g255`.
Unlike BBSopoly, no `FPDMY.OBJ` and no `MATHH.LIB`. Other Borland versions were not tried.

## What is certain and what is not

The match proves code and data, not names, comments, layout or the split into files. Some spellings only follow the
compiler: one test per line in `is_tri_super()`, one early return per test in the `*_tickets()` functions, `*=` and `/=`
in `figure_payoffs()`, and in `rank_horses()` two variables that serve twice.

## Found in the original, and kept (marked "Original:" in the source)

- `make_races`: a race for maidens lowers the count of grade A horses, not of maidens.
- `load_player` counts a bet found in the file for the next race's slot.
- `in_range` checks only the first horse of a ticket (`< 0 && > 9` is never true).
- `figure_payoffs` pays doubles by horses of the current race, not of the one before; half of the superfecta sum is
  always 0.
- `is_fading` uses variables that are not set for a horse with fewer than three races.
- A sysop who hangs up in the sysop menu leaves `sysop_busy` on.
- A quiniela box with too few horses gets the message "Horse(s) out of range!".

Not done: the DLL was not run on a BBS. Nothing outside this directory was changed, apart from scratch files. Nothing committed.
