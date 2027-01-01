# BIOSLIB notes

Owner: Jeremy; Claude keeps it current at the end of each session. Read `claude/claude-agreement.md` first.

## Handover (1 Jan 2027): a keyboard handler, 0.11.1

- **`bios_keyboard_handler.h` / `.c` (Jeremy: "both, and put the handler in bioslib"; Claude wrote it at Jeremy's request):** an INT 9 handler, for ACTORLIB's keyboard mover. `bios_is_key_down` is held now. `bios_keyboard_flush` stops the BIOS buffer filling and beeping, unless the program reads the keys.
- **Lean (Jeremy, 1 Jan: "lets keep it lean for now"):** 0.10.x also had `bios_is_key_pressed` (true once per press) and `bios_keyboard_next_frame`; removed in 0.11.0, as INT 16h does for most uses. What it did that INT 16h does not: no repeats while held, and several askers each get the answer. The code is in git, 7af27ec.
- **Keys still reach the BIOS,** so INT 16h works as before.
- **Removal:** hooks the terminate address in the PSP (offset 0Ah), which DOS jumps to however a program ends. `atexit` and INT 23h were tried first, and a failed `assert` got past both. This is the library's one use of DOS (INT 21h, function 51h, for the PSP).
- **No `conio.h`, `dos.h` or `i86.h` (Jeremy):** Claude's first version used them. The handler is now 8086 assembly, as the rest of the library.
- **Checked in DOSBox-X (Claude, throwaway test):** return, `exit`, `_exit` and a failed assert all leave INT 9 as it was; checks of sent scan codes passed (held, repeats, two at once, AT prefixes). Not tested: Ctrl-Break, a divide error, 86Box, the XT.
- **0.10.1 fixes a bad bug in 0.10.0 (Claude's):** `install`, `remove` and `next_frame` named our variables without loading DS. Watcom treats DS as scratch here (its own code uses `ss:`), so they wrote to whatever memory DS pointed at. It showed when ACTORLIB's keyboard mover hung. Any `__asm` that names a variable must load DS first. A disassembly scan of every library's .lib found no other case. Don't use 0.10.0.
- **0.11.1 shares the terminate address:** `remove` put back the address it had saved, which would have cut out MOUSELIB's `mouse_handler` if that was installed later. Now it only does so if the address is still ours; otherwise its hook stays in the chain, and does nothing.
- **To try by hand:** `test_bios_keyboard_handler`, which `main.c` runs at present in place of `test_bios`.
- **Approved by Jeremy, released, and vendored in ACTORLIB** (1 Jan 2027). The other libraries still vendor 0.9.2.

## Audit (24 Dec 2026)

Audit against `claude/retrolib-new-repo.md` (Claude, at Jeremy's request, 24 Dec 2026); committed 25 Dec.
- historiography started: chapter 1, a reconstruction
- README: Jeremy's GitHub edit of README.md (0dd86eb, the Progress section) moved into README.md.in, which had fallen behind; the Claude note updated to the current wording; Dependencies: None; the banner's copyright line normalised, year 2024 kept
- `MAKE_LIB` is an option, default ON as before
- `@author` added to 6 files
- The default build gives exactly the same warnings as the committed code (built from HEAD to compare).
- Jeremy's decisions on the audit (24 Dec): ignore the generated Makefile everywhere, one standard .gitignore, tidy up (except *.old), bump CGALIB, fix the warnings, the unified description in DSALIB, and the guide and audit script referenced from the agreement. `claude/retrolib-audit.sh --github --build` now prints ok for all eight repos.
- the standard .gitignore; the stale root BIOS.lib (7 Nov build, superseded by lib/BIOS.lib) removed; 4 W107 warnings quieted with `#pragma disable_message(107)` around each function, generated code unchanged
- `transfer.sh` and `vendor.sh` (Claude, at Jeremy's request, 24 Dec), identical in every repo: transfer.sh releases the library to lib/ and include/ from its own MAKE_LIB=ON build, refusing on any warning; vendor.sh copies a sibling's release in and updates the README table. Tested end to end in a scratch copy of all eight repos. replaces the old transfer.sh. The release is now behind the source in 1 header (the @author block only): re-run transfer.sh when happy (the audit flags it).
- Style fixes to the draft C style guide (DSALIB/claude/retrolib-c-style.md, Jeremy's decisions of 25 Dec), across all eight repos: 200 `if(` / `for(` / `while(` / `switch(` to `if (`, 19 `f(void)` to `f()`, 2 `void *p` to `void* p`, tabs expanded (465 lines, tab stop 4), one `} else {` joined. Machine code checked identical before and after for every changed file that builds, apart from assert line numbers in DOSLIB's test. The audit now checks these rules.
- Legacy names and include guards (25 Dec): every header's guard is now named after its file (13 fixed; DOSLIB `test_dos.h` and ENVLIB `TEMP/env_detect_npx.h` had none). Names without the library prefix renamed with it: DOSLIB's file enums (`ATTR_`, `ACCESS_`, `CREATE_`, `DENY_`, `FIND_`, `FSEEK_`, `SHARE_`, `PRIVATE`, `GET/SET_DEVICE_INFO` → `DOS_...`) and interrupt vectors (`IVIDEO` → `DOS_IVIDEO` etc.), ENVLIB's `*_CRTC_STATUS_PORT` → `ENV_*`, BIOSLIB's `keyboard_scan_code_t` → `bios_keyboard_scan_code_t`. Code identical before and after, apart from assert strings in DOSLIB's file test. TEST_ and BENCH_ macros in test headers left as they are. ENVLIB TEMP/ names not renamed (not built). Vendored copies elsewhere still hold the old names until each library is released and re-vendored.
- Releases and style guide (25 Dec): BIOSLIB 0.9.1, DOSLIB 0.8.5, ENVLIB 0.0.2 and MEMLIB 0.6.2 re-released with transfer.sh at Jeremy's request, and every consumer re-vendored from them (ENV←BIOS, MEM←DOS, CGA/MOUSE/ACTOR←BIOS+ENV), so vendored copies carry the renamed names. `retrolib-c-style.md` signed off by Jeremy and copied to every claude/ folder and the cspjst root; the agreement, setup guide and CLAUDE.md point to it, and the audit checks it is identical everywhere. The audit's vendored check now compares the files and the .lib, not only the version string.

## State

- Version 0.9.1 (`project()` in `src/CMakeLists.txt`). Vendored dependencies: none.
- No session notes yet: earlier sessions' notes, if any, weren't kept in this repo.

## Legacy: Claude's code before 13 Dec 2026

Before 13 Dec 2026, commits didn't have to say when Claude wrote library code, or why, so `git blame` can't show Claude's part in older lines. Not audited, and no commit carries a Claude trailer. Commits before 13 Dec 2026 may contain code Claude wrote without one.
