# Code-It development plan

A gtkmm-3 programmer's editor for LCOS. Traditional mode is a file list, an editor, and a utility panel. Later majors add 8-bit Atari, 68000 (Atari ST first), ANSI C across three machines, and the Macintosh 128/512.

Display name: **Code-It**  
Binary / repo / package: `code-it`  
APP_ID: `org.gmgauthier.CodeIt`  
License: The Unlicense (`UNLICENSE`)

## Status (2026-12-13)

**M3 — Language.** Syntax for C89, C++, Make, and Markdown. Clips. A symbol list and jump to a definition the scan knows. Scintilla 5.7.0 is the editor. The library is compiled as C++20; the application stays C++17 and uses the C API. No release yet. 1.0 is M0 through M5. Tag `v1.0.0` at M5. Live with that release before 2.0.

## 1. Locked decisions

| Decision | Choice |
|---|---|
| Product | A programmer's editor. Lunduke-Notepad stays the plain-text editor |
| Name | Code-It. Binary `code-it` |
| Suite | An LCOS guest. Retro-Office stays Write-It, Count-It, Show-It, and Pay-It |
| Toolkit | C++17, gtkmm-3.0, GTK3 CSS, Meson (`warning_level=2`) |
| Editor | Scintilla 5.7.0, vendored, its license notice kept. The library is C++20. The application stays C++17 and uses the C API |
| Look | One decorated window. Clearlooks-Phenix draws the controls. The window manager draws the title bar |
| Modes | Traditional in 1.0. 8-bit and 16-bit are later majors. The status bar names both the mode and the machine |
| 8-bit default | Atari. New files use ATASCII and end lines with `$9B` |
| 16-bit default | Atari ST. Motorola / Devpac syntax. The Amiga is the second machine. The Macintosh 128/512 is the third |
| Check | A checker inside Code-It. It does not run the program |
| Assemble | A tool on `PATH`. vasm, a C compiler, and emulators are not in the package |
| High-level language | ANSI C (C89), after the 68000 table. GFA Basic, Amiga E, AMOS, Blitz, and Pascal stay out |
| Init | No systemd. Config `~/.config/code-it/code-it.ini` |
| License | The Unlicense |
| Versioning | Semantic (`MAJOR.MINOR.PATCH`). `meson.build` is the source of truth. The Debian changelog and git tag `vX.Y.Z` match it when they exist |

## 2. Place in the suite

Code-It is its own repository, the way the other guests are. This file is the specification.

Lunduke-Notepad fills plain text. A hex editor stays a separate guest. FTP stays out. The house rules still hold: no AI, no daemon, no online account, local files only.

## 3. House rules

- Devuan Excalibur / LCOS, XLibre, XFCE, Clearlooks-Phenix
- No systemd, no PackageKit, no custom title bar, no daemon, no online account, no AI
- Local files only
- Borrow the LCOS palette. Do not use Bryan's seal
- Ship `.deb`, source tarball, and AppImage at M5
- Tests headless and offline. Lint covers `src/` only
- If `GTK_THEME` is set, leave it. Otherwise Clearlooks-Phenix, then Clearlooks, then Adwaita:light
- Force the X11 backend when `GDK_BACKEND` is unset

## 4. Window

One window. The title is `Code-It - Untitled` until a file has a name. A dirty buffer adds a trailing `*`. The first launch is 960×700, not maximized. The ini keys `window-width` and `window-height` remember the size. A missing file, or a broken pair, is 960×700. A saved pair is kept when both numbers fall between 640×480 and 8000×8000.

The file list is full height on the left. The editor is the top right. The utility panel sits under the editor, and only under the editor.

```
+------------------------------------------------------------------+
| File  Edit  Search  View  Project  Tools  Help                   |
+------------------------------------------------------------------+
| [New] [Open] [Save] | [Cut] [Copy] [Paste] | [Undo] [Redo] | [Build]
+------------------+-----------------------------------------------+
| Name             |                                               |
|                  |          editor                               |
|                  |                                               |
|                  +-----------------------------------------------+
|                  | Output | Find | Symbols | Clips               |
+------------------+-----------------------------------------------+
| Ready                                                            |
+------------------------------------------------------------------+
```

Icons come from the desktop icon theme: `document-new`, `document-open`, `document-save`, `edit-cut`, `edit-copy`, `edit-paste`, `edit-undo`, `edit-redo`, `system-run`. Toolbars are icons. The menu's words are the tooltip.

At M0 every editing command is insensitive. Exit and About work. The View checks are on and insensitive, because the panes are always shown.

### Menus

Mnemonics: **F**ile, **E**dit, **S**earch, **V**iew, **P**roject, **T**ools, **H**elp. A menu item that opens a dialog ends with `…`. Accelerators are visible.

**File.** New (Ctrl+N), Open… (Ctrl+O), Save (Ctrl+S), Save As…, Close (Ctrl+W), Exit (Ctrl+Q).

**Edit.** Undo (Ctrl+Z), Redo (Ctrl+Y and Ctrl+Shift+Z), Cut (Ctrl+X), Copy (Ctrl+C), Paste (Ctrl+V), Delete, Select All (Ctrl+A), Column Select, Toggle Bookmark (Ctrl+F2), Next Bookmark (F2), Previous Bookmark (Shift+F2).

**Search.** Find… (Ctrl+F), Replace… (Ctrl+H), Find in Files… (Ctrl+Shift+F), Go to Line… (Ctrl+G).

**View.** Toolbar, File List, Utility Panel, Status Bar. Checks. On.

**Project.** Open Folder…, Close Project.

**Tools.** Build, Options….

**Help.** About Code-It. The dialog shows the program name, the version, one sentence, the guest line, the Unlicense, and Close.

### Config

`~/.config/code-it/code-it.ini`

M0 keys: `window-width`, `window-height`.

M1 keys: `recent` (up to eight paths, newest first) and `last-dir`. A new file is UTF-8 with LF. The menu shows the file name. The tooltip is the full path.

## 5. Work plan

1.0 is M0 through M5, in this order. The next milestone starts when the current done line is true. M5 tags `v1.0.0`. There is no mode switch in 1.0. The language on a buffer, the diagnostic list, and the tool runner are the seams 2.0 and 3.0 reuse.

Each milestone is a branch `feature/mN-short-name` from `master`. M1 through M4 each bring a headless offline test. Lint covers `src/` only.

| Milestone | Done when |
|---|---|
| **M0 — Window** | Three panes, menus, toolbar, status bar, About. The editor pane is empty. First launch is 960×700. |
| **M1 — File** | New, Open, Save, tabs, undo. UTF-8 and Latin-1. CR, LF, and CRLF kept as read. Scintilla is the editor. |
| **M2 — Edit** | Line numbers, go to line, find and replace, find in files, column select, brace match, bookmarks, a column guide at 80. |
| **M3 — Language** | Syntax for C89, C++, Make, and Markdown. Clips. A symbol list and jump to a definition the scan knows. |
| **M4 — Project** | Open a folder. Optional `code-it.ini` in that folder for the build line and include paths. A user tool's output jumps to `file:line`. |
| **M5 — 1.0** | `debian/`, `scripts/release.sh`, source tarball, amd64 `.deb`, AppImage. Tag `v1.0.0`. |

### M0 — Window

Shipped. M1 replaces the empty editor view.

The Meson tree, `scripts/lint.sh`, and the gtkmm window. No file on disk.

- Menus in the order above. Editing commands are insensitive. Exit quits. About opens.
- The toolbar groups are New Open Save, Cut Copy Paste, Undo Redo, Build. Every button is insensitive.
- The file list is an empty name column. The editor pane is an empty monospace view. The utility notebook is Output, Find, Symbols, Clips.
- Title `Code-It - Untitled`. First launch 960×700. The ini remembers `window-width` and `window-height`.
- The status message is "Ready".
- A headless test loads a missing ini, a good size pair, a broken pair, a pair below 640×480, and a round trip.

**Done when** the M0 line in the table is true.

### M1 — File

Scintilla 5.7.0 replaces the empty view. The library is compiled as C++20. The application stays C++17 and uses the C API. New, Open, Save, and Save As. Tabs. Undo. Dirty state is a trailing `*`. Closing a dirty buffer asks Save, Don't Save, Cancel, and Save is the default. Recent files, up to eight, show the file name. The tooltip is the full path. A missing file says "That file is missing." UTF-8 and Latin-1. CR, LF, and CRLF stay as they were read. A new file is UTF-8 with LF. Line-number margins stay at width 0 until M2. Closing the last tab opens a new untitled file. Quitting asks about each dirty buffer.

**Done when** the M1 line in the table is true. A headless test round-trips a buffer's bytes and its line ending.

### M2 — Edit

Line numbers in the margin. Go to Line… moves to that line. A line that is not in the file says "There is no such line." and the caret stays. Find… and Replace… stay open. Find Next, Replace, and Replace All. An empty query says "Type the text to find." A miss says "Not found." A hit says "Found." Replace says "Replaced 1." Replace All says "Replaced N." and is one undo. Match case is a check. Find in Files… searches a folder, or one file, and lists the hits on the Find page: "N matches.", "No matches.", or "500 matches. The rest were left out." A missing folder says "That folder is missing." The walk skips symlinks, NUL bytes, files over 1 MiB, and directories named `.git`, `build`, and `.cache`. Column Select makes Shift plus the arrows a rectangle. Brace match highlights the pair. A brace with no pair is marked unmatched. Bookmarks are per buffer and are not saved. A column guide sits at column 80. Headless test `m2-find-files`. The window test `m2-window` runs under `xvfb-run`.

**Done when** the M2 line in the table is true.

### M3 — Language

The status bar names the language: Plain, C89, C++, Make, or Markdown. The name comes from the path. `.c` and `.h` are C89. `.cpp`, `.cc`, `.cxx`, `.hh`, `.hpp`, `.hxx`, and `.C` are C++. `Makefile`, `makefile`, `GNUmakefile`, and `.mk` are Make. `.md` and `.markdown` are Markdown. Anything else, including an untitled buffer, is Plain. There is no language menu in 1.0.

Highlighting is an in-process pass. Comments, strings, keywords, numbers, preprocessor lines, headings, and code spans each have a colour. C89 and C++ share a scan. `//` is a comment in both. A `#` with only whitespace before it paints that line, and a `\` continues the line. Make paints a tabbed recipe as code, `#` as a comment, a directive as a keyword, text before a rule `:` as a heading, and `$(...)` as a preprocessor span. `:=` is not a rule. Markdown paints an ATX heading, a fence, and inline backticks.

Clips are UTF-8 files in `~/.config/code-it/clips`. The list shows the file name. A name that starts with `.` is hidden. Choosing a clip inserts it at the caret. A missing clip says "That clip is missing." The list refreshes when the Clips page is shown.

The Symbols page lists a name, a kind, and a line. Choosing a row jumps to that line. The built-in scan reads the highlight styles, so a name inside a comment or a string is not listed. C and C++ contribute a function, a `#define` macro, and the name after `struct`, `enum`, `union`, `class`, or `namespace`. A declaration that ends in `;` is not a function. Make contributes the first word of a target. Markdown contributes the heading text. Universal Ctags is used when it is on `PATH`, the buffer has a path, and the buffer is unmodified. A missing `ctags`, or output that is not tags, falls back to the scan. The three size models wait for 4.0.

Headless test `m3-language`. The window test `m3-window` runs under `xvfb-run`.

**Done when** the M3 line in the table is true.

### M4 — Project

Open a folder. The file list shows that folder. An optional `code-it.ini` in the folder holds the build line and include paths. A tool is a name, a command line with `%FILE%`, `%DIR%`, and `%PROJECT%`, a working directory, and an error pattern. No assembler or compiler is required.

**Done when** the M4 line in the table is true.

### M5 — 1.0

`debian/`, a desktop file for `org.gmgauthier.CodeIt`, and `scripts/release.sh`. The script produces the source tarball, the amd64 `.deb`, and the AppImage. Tag `v1.0.0` after `meson test` and lint are green.

**Done when** `v1.0.0` is tagged and the three artifacts are on both remotes. Live with that release before 2.0.

## 6. Later majors

### 2.0 — 8-bit, Atari

The mode control gains Traditional and 8-bit. 16-bit is not offered yet. A new 8-bit file uses ATASCII, and the line ending is `$9B`. The language menu is Atari BASIC, 6502 assembly, and Action!. Commodore and Apple are absent. A project `code-it.ini` can pin the mode and the machine. The status bar reads `8-bit · Atari`.

| Milestone | Done when |
|---|---|
| **M0 — Mode** | The status bar reads `8-bit · Atari`. A new file gets ATASCII and `$9B`. Switching back to Traditional leaves the open buffer's language alone. |
| **M1 — Atari BASIC** | Check reports an unknown keyword, a broken statement, a `FOR` without `NEXT`, a `GOTO` with no such line, and a line over the dialect's length. |
| **M2 — 6502** | Check knows the 6502 mnemonic table and its addressing modes. A 65C02-only mode is an error until the file asks for the 65C02. Atari directives are accepted. A macro is marked unchecked. |
| **M3 — Action!** | Action! is highlighted, and Check understands `PROC` and `FUNC`, `BYTE` / `CARD` / `INT`, `IF` / `ELSEIF` / `FI`, and `DO` / `OD`. |

Check never runs the program. The buffer is an ASCII listing. Tag `v2.0.0` at M3.

### 3.0 — 16-bit, 68000

The mode control gains 16-bit. The default machine is the Atari ST. The Amiga is the second machine and uses the same instruction table. A new 16-bit file is 68000, Motorola / Devpac syntax. The status bar can read `16-bit · Atari ST`.

| Milestone | Done when |
|---|---|
| **M0 — Mode** | The status bar can read `16-bit · Atari ST`. The Amiga pin is selectable. |
| **M1 — Table** | Check rejects a bad size suffix, an illegal effective address, and a 68010 or 68020 form on a plain 68000 file. `ADDQ #9` fails. Branch distance is left to the assembler. |
| **M2 — Assemble** | The ST preset calls `vasmm68k_mot` for a TOS executable when that program is on `PATH`. The Amiga preset asks for an Amiga hunk. A missing tool is a status-bar sentence, and Check still runs. |

ST system calls are `TRAP` instructions. Amiga library calls are `JSR`s through A6. vasm is not part of the package. Tag `v3.0.0` at M2.

### 4.0 — ANSI C

C89 highlighting is already in 1.0. This major is the migration lint for source that has to mean the same thing on an 8086, an Atari ST, and an Amiga. Prototypes, `void`, `enum`, `const`, and `volatile` are ordinary C89. `//` comments are rejected.

| Model | `int` | pointer |
|---|---|---|
| 8086 small, Lattice | 16 | 16 |
| ST, Alcyon and Megamax | 16 | 32 |
| Amiga, SAS/C default | 32 | 32 |

`short` is 16 on all three. `long` is 32. Portable Check reports a pointer stored in an `int`, and a `struct` whose size differs once each machine's padding is applied. `far`, `near`, and `huge` are legal only on an 8086 pin. Amiga extensions such as `__chip` and `__saveds` are legal only on an Amiga pin.

The 8086 is a C target in this major. It has no 68000 checker. An installed C89 compiler can be a Build preset. The lint is the checker Code-It owns. Tag `v4.0.0` when a headless test covers one pointer-in-`int` diagnostic and one struct whose size differs across the three models.

### 5.0 — Macintosh 128/512

The third 16-bit machine. The 68000 table from 3.0 stays the instruction checker.

| Milestone | Done when |
|---|---|
| **M0 — Traps and A5** | On the Mac pin, a word from `$A000` through `$AFFF` is a Toolbox or OS trap, and a name such as `_GetNewWindow` is that word. `DS` storage is the A5 world. The same word remains illegal on the Amiga pin. |
| **M1 — Resources** | An RMaker script is highlighted. |
| **M2 — MacBinary** | Assemble calls an external tool that writes a MacBinary file when that tool is on `PATH`. Mini vMac is the documented machine that runs it. The tool is not in the package. |

The C lint gains the Mac model here: a 32-bit `int`, a 32-bit pointer, and a warning for flags stored in the high byte of a pointer. Tag `v5.0.0` at M2.

## 7. Parked

- Commodore BASIC, Applesoft, and Turbo-BASIC XL
- A tokenized BASIC open filter
- Effectus, or any Action! compiler, as an Assemble preset
- The ST Lattice / GST 32-bit `int` model
- ST Line-A
- A resource-fork browser, and a disk-image root in the file list
- A read-only hex dump of a build product
- A debugger, for any machine
- 68010 and 68020 as anything but a later file pin
- A language server, multiple carets, a minimap, and a package system

## 8. Traps

- A second notepad, or a hex editor
- Shipping vasm, a C compiler, or an emulator inside the package
- Treating the 8-bit Atari and the Atari ST as one machine
- Letting Check mean "run this program"
- Turning A-line words into legal instructions on the Amiga, or into errors on the Macintosh pin once 5.0 has landed
- GFA Basic, Amiga E, AMOS, Blitz, or Pascal as a way around ANSI C

## Process

Do not commit to `master`. A feature goes on `feature/…`. A fix goes on `fix/…`. Do not push or open a pull request unless asked.
