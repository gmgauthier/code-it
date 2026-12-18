# Using external tools

Check runs inside Code-It. Assemble, Debug, Build, and any tool you add start a program that is already on `PATH`. vasm, a C compiler, an emulator, and gdb are not in the package. A program that cannot be started says `That tool could not be run.`

[toolchain.md](toolchain.md) is a note about what it would mean to ship those programs later. It is not how the editor works, and it is not a milestone.

The window is described in [user-guide.md](user-guide.md).

## Check

Tools → Check reads the current buffer. It does not run the program, and it does not write an object file.

It accepts Atari BASIC, 6502, Action!, 68000, Commodore BASIC 2.0, Applesoft, Turbo-BASIC XL, BASIC 3.5, BASIC 7.0, and C89. Any other language returns without a run.

68000 Check follows the 16-bit machine. On the Atari ST pin, `$A000` through `$A00F` are Line-A opcodes and `$A010` stays unknown. On the Macintosh pin, `$A000` through `$AFFF` and a `_Name` trap are accepted, and an A5 `DS` that has no A5 says `That needs A5.` The Amiga pin and the 8086 pin keep every A-line word illegal. A `68010` or `68020` ask, `OPT P=` or `MACHINE`, covers the whole listing.

C89 Check follows the same machine menu. The models are 8086, Atari ST, Amiga, and Macintosh. On the Atari ST pin, a line `#pragma gst` selects a 32-bit `int` and a 32-bit pointer for that file.

Notes are listed on the Output page. The status says `Done.` when there are none, `1 note.` when there is one, and `N notes.` when there are more.

## Assemble

Tools → Assemble is available for two cases, and the buffer must already have a path.

On the 8-bit Atari pin, an Action! file runs:

```
effectus path -o:xex -target:a8
```

Effectus writes `name.xex` beside the source.

On the 16-bit Atari ST, Amiga, or Macintosh pin, a 68000 file runs `vasmm68k_mot`. The 8086 pin does not assemble.

- Atari ST is `vasmm68k_mot -Ftos -o name.tos path`.
- Amiga is `vasmm68k_mot -Fhunk -o name.o path`.
- Macintosh is `vasmm68k_mot -Fbin -o name.binraw path`, then `macstream -d` on that image. The MacBinary bytes are written to `name.bin`, and the raw image is removed.

Put `effectus`, `vasmm68k_mot`, and `macstream` on `PATH` yourself. The editor searches `PATH` and does not ship the binaries. Assembler notes land on the Output page. A line it can read as `file:line` can be opened from that list. The same three status sentences as Check are used for located lines.

## Debug

Tools → Debug runs this on a saved file:

```
gdb -batch -ex quit path
```

gdb is not in the package. The command does not listen on a socket. It starts, prints, and exits. Output is listed on the Output page the same way Assemble lists it.

## Build

Tools → Build runs the `build` line from the project file. It is available when a project is open and that line is set. The working directory is `build-directory`, and an empty value means the project folder. A missing working directory says `That folder is missing.`

`build-pattern` is the regular expression for a note. An empty pattern reads `file:line`. The first group is the file and the second group is the line. A line number below 1 stays ordinary text. A pattern that is not a regular expression still lists the text. A relative path is resolved from the project folder. Choosing a located row opens that file and moves to the line. A missing file says `That file is missing.`

## A tool of your own

The project file is `code-it.ini` in the folder you opened. It is not the user file in `~/.config/code-it/`. The user file remembers the window and the theme. The project file names tools.

The `code-it` group holds the project settings:

```
[code-it]
build=make
build-directory=
build-pattern=
includes=
extensions=
```

`includes` is loaded with the project. It is not a tool. `extensions` is a `;` list of suffixes without a leading dot. The match is case-sensitive. An empty list shows every regular file. A file with no extension stays hidden while a list is set.

Any other group that has a `command` key becomes an item on the Tools menu, between Build and Options. The group name is the label. `directory` and `pattern` are optional. An empty directory means the project folder. An empty pattern reads `file:line`.

```
[lint]
command=cppcheck --enable=warning %FILE%
directory=%PROJECT%
pattern=([^:]+):([0-9]+)
```

The command is parsed as a shell command and started with `PATH` search. It is not run through a shell, so a pipeline or a redirect is not a command. Quote a path that contains spaces the way a shell command would.

Three placeholders are replaced once, in the command and in the directory:

- `%FILE%` is the current buffer's path. It is empty when the buffer has no path.
- `%DIR%` is that file's directory, or the project folder when the buffer has no path.
- `%PROJECT%` is the project folder.

Text that arrives by substitution is not scanned for further placeholders.

Tools → Options stays idle. A project does not gain a settings dialog there.
