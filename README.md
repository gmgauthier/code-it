# Code-It

**Vended by Grok Build**

A **programmer's editor** for The Lunduke Computer Operating System (LCOS). The window is a file list, an editor, and a utility panel. Traditional mode is the first release. 8-bit Atari, 68000 (Atari ST first), ANSI C, and the Macintosh 128/512 follow as later majors.

Binary: `code-it`. Unlicense.

LCOS itself: [https://github.com/BryanLunduke/LCOS](https://github.com/BryanLunduke/LCOS)

Lunduke-Notepad remains the plain-text editor. Code-It opens when the file is a program.

## Window

The samples are in [examples/](examples/README.md).

![Traditional mode. hello.c is open, and the file list is that folder.](docs/images/traditional.png)

Traditional mode.

![8-bit mode on the Atari pin. greet.aba is open.](docs/images/eight-bit.png)

8-bit, Atari pin.

![16-bit mode on the Atari ST pin. hello.s68 is open.](docs/images/sixteen-bit.png)

16-bit, Atari ST pin.

![Night theme. hello.c is open.](docs/images/night.png)

Night, from View → Theme. Paper is the default.

## Status

**14.2.3** is the published release. Every file that was open is restored, and the selected file stays selected. **14.2.2** is the previous release. The collapsed file list is the width of the caret, and the last project folder is restored. **14.2.1.** The last opened file is restored, and `None` means every file was closed. **14.2.0.** The Name button collapses the file list, and it starts collapsed when no file is open. **14.1.2.** The editor theme is stored beside the user ini, so an older Code-It does not drop it. **14.1.1.** View → Toolbar, File List, Utility Panel, and Status Bar show or hide that part of the window. Each one starts checked. **14.1.0.** View → Theme colours the editor. Paper keeps the colours from 14.0.1. The name is stored in the user ini. **14.0.1.** The minimap marks are smaller than the editor text, a project tool sits between Build and Options, a CR line draws its own marks, Edit and Search use distinct mnemonics, and a catalog keeps an open project's file list. The Mode menu offers Traditional, 8-bit, and 16-bit. A new 8-bit file on the Atari pin is ATASCII and ends lines with `$9B`. On the Commodore pin it is PETSCII and ends lines with CR. On the Apple II pin it is high-bit text and ends lines with `$8D`. The status can read `8-bit · Atari`, `8-bit · Commodore`, or `8-bit · Apple II`. A new 16-bit file is 68000, and the status can read `16-bit · Atari ST`, `16-bit · Amiga`, `16-bit · Macintosh`, or `16-bit · 8086`. Tools → Check reads an Atari BASIC listing, 6502 assembly, Action!, 68000 assembly, or a C89 file. On the Macintosh pin, C uses a 32-bit `int` and a 32-bit pointer, and a flag in the high byte of a pointer is reported. On the Atari ST pin, a line `#pragma gst` selects a 32-bit `int` and a 32-bit pointer for that file, with the Amiga's natural alignment. A 68010 or 68020 ask, `OPT P=` or `MACHINE`, covers the whole listing, including the lines above it. On the Atari ST pin, `$A000` through `$A00F` are Line-A opcodes. `$A010` stays unknown, and the Amiga keeps an A-line word illegal. A MacBinary file opens as a list of resources: type, id, and name. An Atari `.atr`, a Commodore `.d64`, and an Apple `.dsk` open as a list of names. The editor does not take those bytes. Tools → Debug runs `gdb -batch -ex quit` on a saved file. gdb is not in the package, and it does not listen on a socket. Check still does not run the program. Edit → Add Caret holds more than one caret. A minimap in the margin draws one mark for every eight columns. A `.aba` file opens as Atari BASIC. A `.s65` or `.m65` file opens as 6502. A `.act` or `.action` file opens as Action!. A `.s68` file opens as 68000. A `.r` file opens as RMaker. A `.cb2` file opens as Commodore BASIC. A `.aps` file opens as Applesoft. A `.tbx` file opens as Turbo-BASIC XL. A `.cb35` file opens as BASIC 3.5. A `.cb7` file opens as BASIC 7.0. A `.prg`, `.apt`, `.abt`, or `.tbt` file is a tokenized program and opens as the listing. Saving writes that text. Sample listings for the three modes are in [examples/](examples/README.md). On the 8-bit Atari pin, Tools → Assemble runs `effectus name.act -o:xex -target:a8` and Effectus writes `name.xex` beside the source. Tools → Assemble, in 16-bit, runs `vasmm68k_mot` on a saved 68000 file when that program is on `PATH`. The Atari ST preset writes a `.tos` executable. The Amiga preset asks for a hunk object. The Macintosh preset runs `vasmm68k_mot -Fbin` and then `macstream -d`, and writes `name.bin`. Those programs are not in the package. Mini vMac imports that file. `scripts/release.sh` builds the source tarball, the amd64 `.deb`, and the AppImage. Install notes are in [INSTALL.md](INSTALL.md). The specification and the milestone plan are in [DEVELOPMENT.md](DEVELOPMENT.md). [docs/user-guide.md](docs/user-guide.md) is the programmer's guide. [docs/external-tools.md](docs/external-tools.md) explains Check, Assemble, Debug, Build, and a project's own tools.

| Doc | What |
|---|---|
| [DEVELOPMENT.md](DEVELOPMENT.md) | Specification, window, and the milestone plan |
| [docs/user-guide.md](docs/user-guide.md) | Programmer's guide |
| [docs/external-tools.md](docs/external-tools.md) | Check, Assemble, Debug, Build, and project tools |

## Build

```
sudo apt install build-essential meson ninja-build pkg-config g++ libgtkmm-3.0-dev clang-format cppcheck
meson setup build
meson compile -C build
meson test -C build
./build/code-it
```

PR lint gate: `./scripts/lint.sh` (CI runs this; no `--fix`). Format `src/` locally with `./scripts/lint.sh --fix`.

## License

[The Unlicense](https://unlicense.org). See [UNLICENSE](UNLICENSE).

Scintilla 5.7.0 is vendored in `third_party/scintilla/`. Its terms are in [third_party/scintilla/License.txt](third_party/scintilla/License.txt).
