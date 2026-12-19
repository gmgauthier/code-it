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

## Docs

| Doc | What |
|---|---|
| [STATUS.md](STATUS.md) | Release status |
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
