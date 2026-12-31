# Release Notes — Horse Track (1995-05-09) — Worldgroup 3.x NT Port (`TTIHOR.DLL`)

## What's Fixed / New in This Release

- **New Worldgroup 3.x NT Port:** Added a native 32-bit Worldgroup 3.x NT build of `TTIHOR.DLL` (69,632 bytes, exporting `_init__horini`) using Borland C++ 5.0 (`BCC32` + `TLINK32`) along with `nt/build.py`, `nt/BUILD.BAT`, `nt/TTIHOR.DEF`, `nt/TTIHOR.H`, and `nt/wg3_compat.c`.
- **Freshly Compiled Message Catalog:** Built `TTIHOR.MCV` (42,768 bytes) from the original `TTIHOR.MSG` using `WGSMSX.EXE`.
- **Unified Single-Source Tree:** Minimal `#ifdef GCWINNT` guards in `SRC/HORTRACK.H` and `SRC/TTIHOR.C` keep the original MajorBBS 6 DOS `TTIHOR.DLL` (84,629 bytes) 100% byte-identical (`cmp -s` exit 0).

## DOS vs NT Behavioral & Compatibility Choices

- **256-Line Safety:** Uses `usroff()` / `uacoff()` (via `USR(n)` and loop guards) on Worldgroup 3.x NT instead of direct `user[]` array indexing or pointer arithmetic (`othusp++`), and maps `struct user::class` to `usrcls` on NT (`USRCLS()`).
- **Btrieve / DFA Compatibility:** `nt/wg3_compat.c` maps legacy DOS Btrieve calls (`opnbtv`, `setbtv`, `qeqbtv`, `geqbtv`, `gabbtv`, `alobtv`, `qnxbtv`, `insbtv`, `updbtv`, `delbtv`, `clsbtv`, etc.) to Worldgroup 3.x DFA APIs (`dfaOpen`, `dfaSetBlk`, `dfaQueryEQ`, `dfaGetEQ`, `dfaGetAbs`, etc.), including safe scratch-buffer handling when `NULL` is passed as the destination buffer (e.g., `gabbtv(NULL, absbtv(), 0)` and `geqbtv(NULL, &number, 0)`).
- **Exact On-Disk Record Layouts:** All four Btrieve record structs in `SRC/HORTRACK.H` use `#pragma pack(push, 1)` with 16-bit `BTVINT` (`short`) fields on NT, verified at compile time in `nt/wg3_compat.c` to match the original on-disk sizes without database conversion:
  - `struct system` (`TTIHORSY.DAT`): 502 bytes (`SYSTEM_SIZE`)
  - `struct bet` (`TTIHORBT.DAT`): 100 bytes (`BET_SIZE`)
  - `struct player` (`TTIHORPL.DAT`): 152 bytes (`PLAYER_SIZE`)
  - `struct horse` (`TTIHORSS.DAT`): 350 bytes (`HORSE_SIZE`)
- **Message Handle & Allocation:** Uses `HMCVFILE` for `messages` and `malloc` (`_galmalloc`) instead of `farmalloc` on Worldgroup 3.x NT.
- **Activation Check Preserved:** `is_activated()` in `SRC/LICENSE.H` is preserved verbatim from the original 1995-05-09 release.

## Built-vs-Copied Asset Manifest (`horse-track-nt-port-nt.zip`)

### Built from Source
| File | Size (bytes) | Origin |
|---|---:|---|
| `TTIHOR.DLL` | 69,632 | Freshly compiled from `SRC/TTIHOR.C` + `nt/wg3_compat.c` (Borland C++ 5.0 `BCC32` + `TLINK32`) |
| `TTIHOR.MCV` | 42,768 | Freshly compiled from `TTIHOR.MSG` via `WGSMSX.EXE` |

### Copied Unaltered from Original `Horse Track unknown (1995-05-09) DOS.zip` (`ttihor.zip`)
| File | Size (bytes) | Purpose |
|---|---:|---|
| `TTIHOR.MDF` | 320 | Worldgroup / MajorBBS module definition file |
| `TTIHOR.MSG` | 49,735 | Message & configuration catalog source |
| `TTIHORBT.DAT` | 6,144 | Btrieve betting tickets database |
| `TTIHORBT.VIR` | 6,144 | Virgin Btrieve betting tickets database template |
| `TTIHORPL.DAT` | 5,120 | Btrieve player scores/records database |
| `TTIHORPL.VIR` | 5,120 | Virgin Btrieve player scores/records template |
| `TTIHORSS.DAT` | 259,072 | Btrieve horse roster and past-performance database |
| `TTIHORSS.VIR` | 259,072 | Virgin Btrieve horse roster template |
| `TTIHORSY.DAT` | 1,536 | Btrieve track system state database |
| `TTIHORSY.VIR` | 1,536 | Virgin Btrieve track system state template |
| `HORICON.ZIP` | 2,734 | Original RIP graphics icons (`TTIHOR.ICN`, `TTIHOR0.ICN`–`TTIHOR9.ICN`) |

### Documentation
| File | Purpose |
|---|---|
| `RELEASE_NOTES.md` | This changelog, compatibility notes, manifest, and install guide |

## Sysop Installation

1. Back up any existing `TTIHOR.*` and `TTIHOR*.DAT` files in your Worldgroup server directory.
2. Unzip `horse-track-nt-port-nt.zip` into your Worldgroup 3.x NT server directory (do not overwrite existing `TTIHOR*.DAT` files if upgrading an active installation).
3. Run Worldgroup Configuration (`WGSETUP` / `CNF`) to verify module options and activation code (`ACTCOD`), then add Horse Track to your menu tree and restart the BBS.
4. To reproduce the original unmodified DOS 1995-05-09 shipping binary, check out the frozen `byte-exact-1995-05-09` tag in this Git repository.
