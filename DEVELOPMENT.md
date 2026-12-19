# Code-It development plan

A gtkmm-3 programmer's editor for LCOS. Traditional mode is a file list, an editor, and a utility panel. Later majors add 8-bit Atari, 68000 (Atari ST first), ANSI C across three machines, and the Macintosh 128/512.

Display name: **Code-It**  
Binary / repo / package: `code-it`  
APP_ID: `org.gmgauthier.CodeIt`  
License: The Unlicense (`UNLICENSE`)

## Status (2026-12-19)

The release history is in [STATUS.md](STATUS.md).

**14.2.3** restores every file that was open, and keeps the selected file selected. Tag `v14.2.3`. **14.2.2** shrinks the collapsed file list to the caret, and reopens the last project folder. Tag `v14.2.2`. **14.2.1** reopens the last file, or starts untitled when that value is `None`. Tag `v14.2.1`. **14.2.0** collapses the file list from the Name button when no file is open. Tag `v14.2.0`. **14.1.2** keeps the editor theme in `code-it.ini.theme` beside the user ini, so an older Code-It does not drop it. Tag `v14.1.2`. **14.1.1** lets View → Toolbar, File List, Utility Panel, and Status Bar show or hide that pane. Each check starts on. Tag `v14.1.1`. **14.1.0** colours the editor from View → Theme and adds the programmer's guide and the external-tools how-to. Paper keeps the 14.0.1 colours. The name is `theme` in the user ini. Tag `v14.1.0`. **14.0.1** narrows the minimap, puts a project tool between Build and Options, draws minimap marks for a CR line, gives Edit and Search unique mnemonics, and keeps a project's file list when a catalog opens. Tag `v14.0.1`. **14.0.0** is the release Sideboard installs. **14.0** holds more than one caret, and draws a minimap in the margin. Tag `v14.0.0`. **13.0** runs `gdb -batch -ex quit` on a saved file. Tag `v13.0.0`. **12.0** opens a MacBinary file as a list of resources, and an Atari `.atr`, a Commodore `.d64`, and an Apple `.dsk` as a list of names. Tag `v12.0.0`. **11.0** accepts `$A000` through `$A00F` on the Atari ST pin. Tag `v11.0.0`. **10.0** pins a 68010 or 68020 ask to the whole listing, including the lines above it. Tag `v10.0.0`. **9.0** selects a 32-bit `int` and a 32-bit pointer for one Atari ST file with `#pragma gst`. Tag `v9.0.0`. **8.0** assembles a saved Action! file with `effectus` on the 8-bit Atari pin and writes `name.xex`. Tag `v8.0.0`. **7.0** opens a tokenized Commodore BASIC 2.0, Applesoft, Atari BASIC, or Turbo-BASIC XL file as a listing and saves text. Tag `v7.0.0`. **6.0** adds Commodore and Apple II, and Check for Commodore BASIC 2.0, Applesoft, Turbo-BASIC XL, BASIC 3.5, and BASIC 7.0. Tag `v6.0.0`. **5.0** adds the Macintosh 128/512: A-line traps and A5 `DS` storage, RMaker, MacBinary assemble, and a 32-bit C model. Tag `v5.0.0`. `debian/`, `data/org.gmgauthier.CodeIt.desktop`, and `scripts/release.sh` produce the source tarball, the amd64 `.deb`, and the AppImage. The repository carries the GitHub topics `lcos-guest` and `lcos-project`. Sideboard 0.5.0 lists a repo from `lcos-guest`, `sideboard.ini`, and that `.deb`. Scintilla 5.7.0 is the editor. The library is compiled as C++20; the application stays C++17 and uses the C API. **1.0.0** shipped Traditional mode. **2.0** adds the Mode menu, ATASCII, Atari BASIC, 6502, and Action!. Tag `v2.0.0`. **3.0** adds 16-bit Atari ST and Amiga, the 68000 check, and assemble with `vasmm68k_mot`. Tag `v3.0.0`. **4.0** checks a C89 buffer against the 8086, Atari ST, and Amiga models. Tag `v4.0.0`.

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
| 8-bit default | Atari. Commodore and Apple II are the other 8-bit machines. A new Atari file uses ATASCII and ends lines with `$9B` |
| 16-bit default | Atari ST. Motorola / Devpac syntax. The Amiga is the second machine. The Macintosh 128/512 is the third |
| Check | A checker inside Code-It. It does not run the program |
| Assemble | A tool on `PATH`. vasm, a C compiler, and emulators are not in the package |
| Debug | A tool on `PATH`. The command is `gdb -batch -ex quit` on the saved file. gdb is not in the package, and it does not listen on a socket |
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

**View.** Toolbar, File List, Utility Panel, Status Bar. Each check starts on and shows or hides that pane. The status check hides the status line and the rule above it. The Name button collapses the file names. Collapsed, the well is the width of the caret that expands it. It starts collapsed when no buffer has a path and no project folder is open. Theme is a submenu of radios: Paper, Warm, Draft, Green bar, Ink, Night, Phosphor, and Amber. Paper is the default. A missing or unknown name is Paper. The choice is kept in the user ini and in `code-it.ini.theme` beside it, and it is not a project setting. An older Code-It rewrites the ini without `theme`. The copy is the name the next launch uses. The open files are `open` in that ini, in tab order, and `open-current` is the selected file. The same list is `code-it.ini.open` beside the ini. `None` means every file was closed. A launch reopens those files and keeps the selected file selected. `None` starts untitled, and the file list stays collapsed. The project folder is `project` in that ini and `code-it.ini.project` beside it. `None` means the project was closed. A path reopens that folder and expands the file list.

**Project.** Open Folder…, Close Project.

**Tools.** Build, Options….

**Help.** About Code-It. The dialog shows the program name, the version, one sentence, the guest line, the Unlicense, and Close.

### Config

`~/.config/code-it/code-it.ini`

M0 keys: `window-width`, `window-height`.

M1 keys: `recent` (up to eight paths, newest first) and `last-dir`. A new file is UTF-8 with LF. The menu shows the file name. The tooltip is the full path. `theme` is the editor theme. Paper is omitted. An unknown name is Paper. Mode and machine are not stored.

## 5. Work plan

1.0 is M0 through M5, in this order. The next milestone starts when the current done line is true. M5 tags `v1.0.0`. There is no mode switch in 1.0. The language on a buffer, the diagnostic list, and the tool runner are the seams 2.0 and 3.0 reuse.

Each milestone is a branch `feature/mN-short-name` from `master`. M1 through M4 each bring a headless offline test. Lint covers `src/` only.

| Milestone | Done when |
|---|---|
| **M0 — Window** | Three panes, menus, toolbar, status bar, About. The editor pane is empty. First launch is 960×700. |
| **M1 — File** | New, Open, Save, tabs, undo. UTF-8 and Latin-1. CR, LF, and CRLF kept as read. Scintilla is the editor. |
| **M2 — Edit** | Line numbers, go to line, find and replace, find in files, column select, brace match, bookmarks, a column guide at 80. |
| **M3 — Language** | Syntax for the languages a 2025 editor highlights, including C89, C++, Python, JavaScript, TypeScript, Java, C#, Go, and Rust. Clips. A symbol list and jump to a definition the scan knows. |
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

The status bar names the language from the path. The match is case-sensitive. There is no language menu in 1.0. An untitled buffer is Plain. A path that matches none of these names is Plain.

`.c` and `.h` are C89. `.cpp`, `.cc`, `.cxx`, `.hh`, `.hpp`, `.hxx`, and `.C` are C++. `Makefile`, `makefile`, `GNUmakefile`, and `.mk` are Make. `.md` and `.markdown` are Markdown. `.py`, `.pyw`, and `.pyi` are Python. `.js`, `.mjs`, `.cjs`, and `.jsx` are JavaScript. `.ts`, `.mts`, `.cts`, and `.tsx` are TypeScript. `.rb`, `.rake`, `.gemspec`, `Rakefile`, and `Gemfile` are Ruby. `.cs` is C#. `.java` is Java. `.go` is Go. `.rs` is Rust. `.php` and `.phtml` are PHP. `.kt` and `.kts` are Kotlin. `.swift` is Swift. `.dart` is Dart. `.lua` is Lua. `.pl` and `.pm` are Perl. `.sh`, `.bash`, and `.zsh` are Shell. `.sql` is SQL. `.html` and `.htm` are HTML. `.css`, `.scss`, and `.sass` are CSS. `.json` is JSON. `.xml` and `.svg` are XML. `.yml` and `.yaml` are YAML. `.toml` is TOML.

Highlighting is an in-process pass. Comments, strings, keywords, numbers, preprocessor lines, headings, and code spans each have a colour. C89 and C++ share a scan. `//` is a comment in both. A `#` with only whitespace before it paints that line, and a `\` continues the line. Make paints a tabbed recipe as code, `#` as a comment, a directive as a keyword, text before a rule `:` as a heading, and `$(...)` as a preprocessor span. `:=` is not a rule. Markdown paints an ATX heading, a fence, and inline backticks.

The other languages use those same colours. Python, Ruby, Perl, Shell, YAML, and TOML use `#` comments. JavaScript, TypeScript, Java, C#, Go, Rust, Kotlin, Swift, Dart, PHP, and CSS use `//`. SQL and Lua use `--`. Block comments are `/* */`, and Rust nests them. Lua long comments are `--[[ ]]`. Ruby block comments run from `=begin` to `=end` at column 0. PHP colours the code between `<?php`, `<?=`, or `<?` and `?>`, and colours the markup around it as HTML. HTML and XML colour a tag name as a keyword and `<!-- -->` as a comment. JSON leaves `//` as ordinary text. SQL keywords match in either case. CSS colours `@media` as a preprocessor line and a `#rgb` colour as a number.

Clips are UTF-8 files in `~/.config/code-it/clips`. The list shows the file name. A name that starts with `.` is hidden. Choosing a clip inserts it at the caret. A missing clip says "That clip is missing." The list refreshes when the Clips page is shown.

The Symbols page lists a name, a kind, and a line. Choosing a row jumps to that line. The built-in scan reads the highlight styles, so a name inside a comment or a string is not listed. C and C++ contribute a function, a `#define` macro, and the name after `struct`, `enum`, `union`, `class`, or `namespace`. A declaration that ends in `;` is not a function. Make contributes the first word of a target. Markdown contributes the heading text. The built-in scan covers those four. Python, JavaScript, and the rest take their list from Universal Ctags when it is on `PATH`, the buffer has a path, and the buffer is unmodified. A missing `ctags`, or output that is not tags, falls back to the scan. The three size models wait for 4.0.

Headless test `m3-language`. The window test `m3-window` runs under `xvfb-run`.

**Done when** the M3 line in the table is true.

### M4 — Project

Open Folder… asks for a folder. The file list shows the children of that folder. A name that starts with `.` is hidden, a directory named `build` is hidden, and a symlink is hidden. Directories come before files, and names sort byte by byte. A directory appears when it contains a shown file. Double-click a file to open it. Double-click a directory to expand or collapse it. The recent-file list records opened files. Close Project clears the list, the extra tools, and the Output page. The editor buffers stay open. A path that is not a folder says "That folder is missing." The folder is `project` in the user ini and `code-it.ini.project` beside it. `None` means the project was closed. A path reopens that folder.

An optional `code-it.ini` in the folder has a `code-it` group. `build` is the Build command. `build-directory` is the working directory, and an empty value means the project folder. `build-pattern` is the error pattern, and an empty value reads a `file:line` note. `includes` and `extensions` are `;` lists. An empty extension list shows every regular file. A set list shows those extensions, without a leading dot, and the match is case-sensitive. A file with no extension stays hidden while a list is set. `includes` is loaded with the project. Any other group with a `command` key is a tool on the Tools menu, between Build and Options. The group name is the label. `directory` and `pattern` are optional. A broken or missing file leaves the build line empty.

`%FILE%` is the current buffer's path, and it is empty when the buffer has no path. `%DIR%` is that file's directory, or the project folder when the buffer has no path. `%PROJECT%` is the project folder. The command and the working directory expand once, and text that arrives by substitution stays as text.

Build is available when a project is open and `build` is set. The toolbar Build button follows the menu. The command is parsed into arguments and run in the working directory. A missing working directory says "That folder is missing." A command that does not start says "That tool could not be run." Each output line is a row on the Output page. The pattern's first group is the file and its second group is the line. A line number below 1 stays ordinary text. Choosing a located row opens the file and moves to the line. A relative path is resolved from the project folder. A missing file says "That file is missing." One located line says "1 note." More than one says "N notes." A run with no located line says "Done." A pattern that is not a regular expression still lists the text. Options… stays idle.

Headless test `m4-project`. The window test `m4-window` runs under `xvfb-run`.

**Done when** the M4 line in the table is true.

### M5 — 1.0

Version `1.0.0`. `meson.build` and `debian/changelog` (`1.0.0-1`) share that number. The desktop file is `data/org.gmgauthier.CodeIt.desktop`. The icon is `brand/icon.svg`, installed as `code-it.svg`. `scripts/release.sh` writes `dist/code-it-1.0.0.tar.xz`, `dist/code-it_1.0.0-1_amd64.deb`, and the AppImage. `linuxdeploy` must be on `PATH` for the AppImage. A missing `linuxdeploy` still leaves the tarball and the `.deb`.

The repository carries the GitHub topics `lcos-guest` and `lcos-project` on GitHub and on Gitea. Sideboard 0.5.0 lists a repo from `lcos-guest`, `sideboard.ini` (`display=Code-It`), and a release `.deb` named `code-it_*_amd64.deb`. Tag `v1.0.0` after `meson test` and lint are green.

**Done when** `v1.0.0` is tagged and the three artifacts are on both remotes. Live with that release before 2.0.

## 6. Later majors

### 2.0 — 8-bit, Atari

The Mode menu sits between View and Project. It offers Traditional, 8-bit, and 16-bit. Traditional is selected at launch, and the status reads `Traditional`. 8-bit selects the Atari machine, and the status reads `8-bit · Atari`. 16-bit is described under 3.0. A new file while 8-bit is selected is ATASCII. Its line breaks are `$9B` on disk and LF in the editor. Switching the mode leaves every open buffer's language, encoding, and line ending as they are. The Language menu sits after Mode. Atari BASIC, 6502, Action!, and 68000 are on that menu. A `.aba` file opens as Atari BASIC. A `.s65` file and a `.m65` file open as 6502. A `.act` file and a `.action` file open as Action!. A new file in Traditional or 8-bit stays Plain. Commodore and Apple are absent. A project `code-it.ini` pin for the mode and the machine is still later.

| Milestone | Done when |
|---|---|
| **M0 — Mode** | The status bar reads `8-bit · Atari`. A new file gets ATASCII and `$9B`. Switching back to Traditional leaves the open buffer's language alone. |
| **M1 — Atari BASIC** | Check reports an unknown keyword, a broken statement, a `FOR` without `NEXT`, a `GOTO` with no such line, and a line over the dialect's length. |
| **M2 — 6502** | Check knows the 6502 mnemonic table and its addressing modes. A 65C02-only mode is an error until the file asks for the 65C02. Atari directives are accepted. A macro is marked unchecked. |
| **M3 — Action!** | Action! is highlighted, and Check understands `PROC` and `FUNC`, `BYTE` / `CARD` / `INT`, `IF` / `ELSEIF` / `FI`, and `DO` / `OD`. |

Tools → Check is available when the current buffer is Atari BASIC, 6502, or Action!. Check never runs the program. The buffer is an ASCII listing. Notes use the editor line, starting at 1, and they open on the Output page. The sentences are `Unknown keyword.`, `Broken statement.`, `FOR without NEXT.`, `No such line.`, and `That line is too long.` A logical line is one to three physical lines on a 40-column screen, so the limit is 120 characters. A line of 120 is allowed. Keywords and the Appendix A abbreviations are case-insensitive, and the period is part of an abbreviation. `GOTO`, `GOSUB`, `TRAP`, and a `THEN` followed by a number need a line that exists in the listing. `FOR` names a numeric variable and `TO`, and `NEXT` names that same variable.

6502 Check knows the NMOS mnemonic table and the addressing mode each mnemonic allows. It does not assemble, and it does not measure a branch. A leading line number is accepted. `Unknown mnemonic.` is an opcode outside that table, including Rockwell `BBR`, `BBS`, `RMB`, and `SMB`. `That addressing mode is not legal.` is an operand shape the mnemonic does not have, such as `STA #$01`, `STX` indexed by X, or a bare `LDA`. `BRA`, `PHX`, `PHY`, `PLX`, `PLY`, `STZ`, `TRB`, `TSB`, `STP`, `WAI`, accumulator `INC` and `DEC`, immediate or X-indexed `BIT`, `JMP` with `(address,X)`, and a parenthesized `(zp)` operand are `That needs the 65C02.` until a line says `.OPT 65C02`. From that line on, the file is a 65C02. Atari directives from MAC/65 and the Assembler Editor are accepted, including `*=`, `.=`, `.BYTE`, `.WORD`, `.IF`, `.OPT`, and an equate `NAME = value`. A `.MACRO` body is not checked, and a later use of that macro name is `Unchecked.` `.asm` stays Plain.

Action! Check reads `PROC` and `FUNC` as named routines, and `BYTE`, `CARD`, `INT`, and `CHAR` as named variables. `BYTE FUNC` is a function with that return type. `BYTE ARRAY` and `BYTE POINTER` name the variable after `ARRAY` or `POINTER`. `IF` needs `THEN` and `FI`. `ELSEIF` needs an open `IF` and `THEN`. `ELSE` needs an open `IF`. `DO` needs `OD`. A missing closer is reported on the line that opened the block: `IF without FI.` and `DO without OD.` A closer with nothing open is `FI without IF.`, `OD without DO.`, `ELSEIF without IF.`, or `ELSE without IF.` A missing `THEN` is `IF needs THEN.` or `ELSEIF needs THEN.` A missing name is `PROC needs a name.`, `FUNC needs a name.`, `BYTE needs a name.`, `CARD needs a name.`, `INT needs a name.`, or `CHAR needs a name.` Words are case-insensitive. A semicolon starts a comment. Highlighting paints those words, library routines, comments, strings, and `$` hex. Tag `v2.0.0` at M3.

### 3.0 — 16-bit, 68000

The mode control gains 16-bit. The default machine is the Atari ST. The Amiga is the second machine and uses the same instruction table. A new 16-bit file is 68000, Motorola / Devpac syntax, UTF-8, with LF in the editor. The status reads `16-bit · Atari ST` or `16-bit · Amiga`.

| Milestone | Done when |
|---|---|
| **M0 — Mode** | The status bar can read `16-bit · Atari ST`. The Amiga pin is selectable. |
| **M1 — Table** | Check rejects a bad size suffix, an illegal effective address, and a 68010 or 68020 form on a plain 68000 file. `ADDQ #9` fails. Branch distance is left to the assembler. |
| **M2 — Assemble** | The ST preset calls `vasmm68k_mot` for a TOS executable when that program is on `PATH`. The Amiga preset asks for an Amiga hunk. A missing tool is a status-bar sentence, and Check still runs. |

16-bit, Atari ST, and Amiga are radios on the Mode menu. Atari ST and Amiga are a separate group, and they are sensitive only while 16-bit is selected. Launch stays Traditional, and the machine pin starts at Atari ST. Choosing Amiga while 16-bit is selected reads `16-bit · Amiga`. A new file in 16-bit is language 68000. Its encoding stays UTF-8 and its line ending stays LF. Switching the mode or the machine leaves every open buffer's language, encoding, and line ending as they are. The machine pin is remembered for the session and is not written to `code-it.ini`. 68000 is on the Language menu. A `.s68` file opens as 68000. `.asm` stays Plain. Check reads the 68000 table.

Check reads Motorola / Devpac syntax. The sentences are `Unknown mnemonic.`, `That size is not legal.`, `That addressing mode is not legal.`, `That immediate is out of range.`, `That needs the 68010.`, `That needs the 68020.`, and `Unchecked.` A size the mnemonic does not have, such as `MOVE.Q` or `BRA.B`, is `That size is not legal.` `MOVE.L D0,label(PC)` is `That addressing mode is not legal.` `ADDQ #9` and `ADDQ #0` are `That immediate is out of range.` `ADDQ #1` through `ADDQ #8` are legal. `MOVEC`, `MOVES`, `RTD`, `BKPT`, and `MOVE` from CCR are `That needs the 68010.` until the file asks `OPT P=68010` or `MACHINE 68010`. `BRA.L`, `MULS.L`, `CHK.L`, `EXT.B`, `LINK.L`, a scaled index, a memory-indirect address, the bit-field mnemonics, and `TST` of an address register, an immediate, or a PC-relative address are `That needs the 68020.` until the file asks `OPT P=68020` or `MACHINE 68020`. The highest ask is the CPU for the whole listing, including the lines above it. A later lower ask does not change that. An ask inside a macro does not count. A `MACRO` body is not checked, and a later use of that name is `Unchecked.` Branch distance is not measured, so `BRA.S` and `BRA.W` are legal whatever the target. The Atari ST and the Amiga use this same table.

Tools → Assemble sits between Check and Build. It is available when 16-bit is selected and the current buffer is a saved 68000 file. The Atari ST preset runs `vasmm68k_mot -Ftos -o name.tos name.s68`. The Amiga preset runs `vasmm68k_mot -Fhunk -o name.o name.s68`. The output is written next to the source. A missing `vasmm68k_mot` says `That tool could not be run.` A status sentence that begins with `That `, and `There is no such line.`, is bold and `#a40000`. `Done.`, `Ready`, and a note count stay in the ordinary face. vasm's `file:line` text is a note on the Output page. Check still runs. Switching back to Traditional leaves the listing's language alone and turns Assemble off.

ST system calls are `TRAP` instructions. Amiga library calls are `JSR`s through A6. An A-line word is not a 68000 mnemonic. vasm is not part of the package. Tag `v3.0.0` at M2.

### 4.0 — ANSI C

C89 highlighting is already in 1.0. This major is the migration lint for source that has to mean the same thing on an 8086, an Atari ST, and an Amiga. Prototypes, `void`, `enum`, `const`, and `volatile` are ordinary C89. `//` comments are rejected.

| Model | `int` | pointer |
|---|---|---|
| 8086 small, Lattice | 16 | 16 |
| ST, Alcyon and Megamax | 16 | 32 |
| Amiga, SAS/C default | 32 | 32 |

`short` is 16 on all three. `long` is 32. Portable Check reports a pointer stored in an `int`, and a `struct` whose size differs once each machine's padding is applied. `far`, `near`, and `huge` are legal only on an 8086 pin. Amiga extensions such as `__chip` and `__saveds` are legal only on an Amiga pin.

| Type | 8086 size / align | ST size / align | Amiga size / align |
|---|---|---|---|
| `char` | 1 / 1 | 1 / 2 | 1 / 1 |
| `short` | 2 / 2 | 2 / 2 | 2 / 2 |
| `int` | 2 / 2 | 2 / 2 | 4 / 4 |
| `long` | 4 / 2 | 4 / 2 | 4 / 4 |
| pointer | 2 / 2 | 4 / 2 | 4 / 4 |

A struct member starts on its alignment. The struct's size rounds up to the strictest member alignment. On the ST, Alcyon and Megamax put every member on a word boundary, so a `char` does not pack against the next `char`. On the 8086, Lattice small model packs `char` and aligns a `long` or a pointer to a word, not a longword. Amiga SAS/C uses the natural alignment of a 32-bit `int`. An array is one member: its size is the count times the element size.

The Mode menu's machine group is Atari ST, Amiga, Macintosh, and 8086. Each radio is sensitive only in 16-bit, and the pin is remembered for the session. In 16-bit the status reads `16-bit · 8086`. That pin is a C target. It does not assemble, and a new 16-bit file is still 68000. Check on a `.c` or `.h` buffer uses the pin for vendor words and compares the 8086, Atari ST, Amiga, and Macintosh layouts. The sentences are `// is not C89.`, `That is not C89.` (`long long`), `A pointer does not fit in an int.`, `That struct's size differs.`, `That needs the 8086.`, `That needs the Amiga.`, and `That uses the high byte of a pointer.` A `long` can hold a pointer on all three models, so that assignment is quiet. `short` and `char` are not this diagnostic. Preprocessor lines are skipped. `float` and `double` leave a struct's size unchecked.

The 8086 is a C target in this major. It has no 68000 checker. An installed C89 compiler can be a Build preset. The lint is the checker Code-It owns. Headless `m40-c89` covers one pointer-in-`int` diagnostic and one struct whose size differs across the three models. Tag `v4.0.0`.

### 5.0 — Macintosh 128/512

The third 16-bit machine. The 68000 table from 3.0 stays the instruction checker.

| Milestone | Done when |
|---|---|
| **M0 — Traps and A5** | On the Mac pin, a word from `$A000` through `$AFFF` is a Toolbox or OS trap, and a name such as `_GetNewWindow` is that word. `DS` storage is the A5 world. The same word remains illegal on the Amiga pin. |
| **M1 — Resources** | An RMaker script is highlighted. |
| **M2 — MacBinary** | Assemble calls an external tool that writes a MacBinary file when that tool is on `PATH`. Mini vMac is the documented machine that runs it. The tool is not in the package. |

M0 puts Macintosh in that menu between Amiga and 8086, labeled `_Macintosh`. In 16-bit the status reads `16-bit · Macintosh`. A new 16-bit file is still 68000. A mnemonic from `$A000` through `$AFFF`, or a name such as `_GetNewWindow` (an underscore, a letter, then letters or digits), is a trap on that pin. The same word is `Unknown mnemonic.` on the Atari ST and the Amiga. A name on `DS`, `DS.B`, `DS.W`, or `DS.L` is A5 storage. An instruction that uses it other than as `Name(A5` is `That needs A5.`, once on that line. Those `DS` names stay ordinary storage on the Atari ST and the Amiga. Headless `m50-mac` covers the trap range and one bare A5 name. `examples/sixteen-bit/mac.s68` is the clean listing. `mac-traps.s68`, `mac-a5.s68`, and `mac-macro.s68` are the other three results.

M1 highlights an RMaker script. A `.r` file is RMaker, and `.R` stays Plain. A line whose first character, after spaces, is `*` is a comment. The first other statement is the resource file name. `Type` and the type name are keywords, and so is `GNRL`. A line that starts with `.B`, `.W`, `.L`, `.H`, `.P`, `.S`, `.I`, or `.C` is a data directive. `.H` paints numbers. `.P` and `.S` paint the rest of the line as a string. A resource id such as `,128` or `,-1` paints its number. Check stays off. `examples/sixteen-bit/demo.r` is the script.

M2 turns Assemble on for a saved 68000 file on the Macintosh pin. The command is `vasmm68k_mot -Fbin -o name.binraw name.s68`, then `macstream -d name.binraw`. Code-It writes macstream's stdout to `name.bin`, including a leading zero byte, and deletes `name.binraw`. `macstream -d` defaults are type TEXT and creator MACA. That is a data-fork image. Mini vMac is the documented machine that imports it. Neither tool is packaged. A missing tool is `That tool could not be run.` A vasm `file:line` failure does not call macstream. `examples/sixteen-bit/mac-app.s68` is the listing.

The Macintosh C model uses a 32-bit `int` and a 32-bit pointer, with the natural alignment of that int. `char` is 1/1, `short` is 2/2, `int` is 4/4, `long` is 4/4, and a pointer is 4/4. That is the same padding as Amiga SAS/C. `struct Rec { char a; char *p; }` is 8 on this model, and `struct Pair { char a; char b; }` is 2. A pointer stored in an `int` is still `A pointer does not fit in an int.`, because the 8086 and the ST cannot hold it.

On the Macintosh pin, `|` or `|=` with a constant that sets bits 24 through 31 is `That uses the high byte of a pointer.` `0x80000000` and `0x01000000` do. `0x00FFFFFF` does not, and `||` does not. The same constant assigned to an `int` is quiet. The Atari ST, the Amiga, and the 8086 do not report it. `examples/sixteen-bit/mac-flags.c` is the listing. Tag `v5.0.0`.

### 6.0 — More 8-bit BASIC

Commodore and Apple II join 8-bit. Atari stays the default. Turbo-BASIC XL is a language on the Atari pin. The 8-bit Atari and the Atari ST stay two machines. The 16-bit group is unchanged.

| Milestone | Done when |
|---|---|
| **M0 — Machines** | The status can read `8-bit · Commodore` and `8-bit · Apple II`. A new Commodore file is PETSCII and ends lines with CR. A new Apple II file is high-bit text and ends lines with `$8D`. A new Atari file stays ATASCII and `$9B`. Switching the machine leaves open buffers alone. |
| **M1 — Commodore BASIC 2.0** | Check reads a VIC-20 and C64 BASIC 2.0 listing. `ELSE` is not in this dialect. |
| **M2 — Applesoft** | Check reads an Applesoft listing. Integer BASIC stays out. |
| **M3 — Turbo-BASIC XL** | Check reads Turbo-BASIC XL on the Atari pin. A `.aba` file stays Atari BASIC. |
| **M4 — BASIC 3.5** | Check accepts the BASIC 3.5 words, including `ELSE`, on the Commodore pin. |
| **M5 — BASIC 7.0** | Check accepts the BASIC 7.0 words. |

M0 adds `Ata_ri`, `_Commodore`, and `Apple _II` to the Mode menu. They are their own radio group, sensitive only in 8-bit. The 16-bit radios stay sensitive only in 16-bit. Launch stays Traditional. The 8-bit pin starts at Atari. A new 8-bit file stays Plain.

PETSCII in the editor is Unicode. On disk, `A`–`Z` are `$C1`–`$DA`, `a`–`z` are `$41`–`$5A`, and a line break is `$0D`. `$20`–`$40` and `$5B`–`$5F` keep their byte values. A file opens as PETSCII when it is not UTF-8 and every byte is in that set. An ASCII file that breaks lines with CR stays UTF-8. The graphics set stays out. A character with no byte does not save.

Apple II high-bit text sets bit 7 on `$20`–`$7E`. A line break is `$8D` on disk and LF in the editor. A file opens as Apple text when every byte is `$8D` or `$A0`–`$FE`.

M1 is Commodore BASIC 2.0. A `.cb2` file opens as that language. `.CB2` stays Plain. The sentences stay `Unknown keyword.`, `Broken statement.`, `FOR without NEXT.`, `No such line.`, and `That line is too long.` A logical line of 80 is allowed. 81 is too long. Keywords are case-insensitive. An abbreviation is the keyword's first letter, not an Atari period form. `?` is `PRINT`. There is no `ELSE`. One statement parser uses a dialect table. The buffer is an ASCII listing.

M2 is Applesoft. A `.aps` file opens as that language. `.APS` stays Plain. Integer BASIC stays out, so `MOD` and `CLR` are `Unknown keyword.`. There is no `ELSE`. A logical line of 239 is allowed. 240 is too long. A one-letter abbreviation is not accepted. `?` is `PRINT`. `COLOR=`, `HIMEM:`, and `&` are statements. M3 is Turbo-BASIC XL, the Atari dialect people write, and it does not replace Atari BASIC. A `.tbx` file opens as that language. `.TBX` stays Plain. A `.aba` file stays Atari BASIC. The statement list is the Atari list plus `ELSE`, `ENDIF`, `WHILE`, `WEND`, `DO`, `LOOP`, `PROC`, `ENDPROC`, `REPEAT`, and `UNTIL`. An unmatched block is `Broken statement.` Period abbreviations and a leading dot remark match Atari BASIC. `DO.` is still `DOS`. A logical line of 120 is allowed. 121 is too long. M4 is BASIC 3.5. A `.cb35` file opens as that language. `.CB35` stays Plain. The 2.0 words stay, and `ELSE` is a statement. `DO` needs `LOOP`. An unmatched pair is `Broken statement.` `WHILE` and `UNTIL` are glue on a `DO` or `LOOP` line, not a second block. A 2.0 listing still rejects `ELSE`. `SPRITE` stays `Unknown keyword.` A logical line of 80 is allowed. M5 is BASIC 7.0. A `.cb7` file opens as that language. `.CB7` stays Plain. It accepts the 3.5 words and the 7.0 words. `SPRITE` and `SLEEP` are clean on 7.0 and `Unknown keyword.` on 3.5. `W` is `WAIT` on 3.5 and unknown on 7.0, because `WINDOW` shares that letter. A logical line of 80 is allowed. Tag `v6.0.0` at M5.

### 7.0 — Tokenized BASIC

Opening a tokenized file shows the listing. The buffer is that listing. Saving writes text. Code-It does not write tokens.

| Milestone | Done when |
|---|---|
| **M0 — Commodore** | A Commodore BASIC 2.0 token file opens as a listing. |
| **M1 — Applesoft** | An Applesoft token file opens as a listing. |
| **M2 — Atari** | An Atari BASIC token file opens as a listing. Turbo-BASIC XL tokens use that listing. |

M0 reads a `.prg` file. The load address and the link words stay out of the buffer. Each token becomes the BASIC word, and the buffer is that ASCII listing. `.PRG` stays Plain. A `.prg` that is already text opens as that text. Saving writes the listing. Code-It does not write tokens.

M1 reads a `.apt` file, the Applesoft memory image, or that image with a two-byte length in front. Link words stay out of the buffer. `.APT` stays Plain. Integer BASIC stays out. Saving writes the listing.

M2 reads a `.abt` file, an Atari BASIC SAVE file. A `.tbt` file is a Turbo-BASIC XL SAVE file and uses that same listing, with the extra words. The line numbered 32768 stays out of the buffer. `.ABT` and `.TBT` stay Plain. A `.aba` file stays Atari BASIC text. Saving writes the listing.

### 8.0 — Action! assemble

Effectus stays on `PATH`. It is close to Action!, and it is not the same language. It is not in the package.

| Milestone | Done when |
|---|---|
| **M0 — Effectus** | On the 8-bit Atari pin, Assemble runs `effectus` on a saved Action! file and writes `name.xex` beside the source. A missing tool says `That tool could not be run.` Check still runs. |

M0 turns Assemble on for a saved Action! file on the 8-bit Atari pin. The command is `effectus name.act -o:xex -target:a8`. Effectus 0.5.6 writes `name.xex` beside the source. `-o:xex` is the binary extension and `-target:a8` is the Atari. Commodore, Apple II, and 16-bit leave that command off. A missing `effectus` says `That tool could not be run.` Check still runs. Effectus is not in the package. `examples/eight-bit/hello.act` is the listing.

### 9.0 — ST Lattice / GST

The default ST C row stays Alcyon and Megamax, a 16-bit `int`. This row is the other ST compiler, and it is not the default.

| Milestone | Done when |
|---|---|
| **M0 — int 32** | A line `#pragma gst` selects a 32-bit `int` and a 32-bit pointer for that file, with the Amiga's natural alignment. The other pins ignore the line. Without it, `struct Pair { char a; char b; }` stays 4 on the ST. |

M0 recognizes a line `#pragma gst`, including leading and trailing whitespace. The word is `gst`. On the Atari ST pin that line selects a 32-bit `int`, a 32-bit `long`, and a 32-bit pointer, with the Amiga's natural alignment, for the whole file. `struct Pair { char a; char b; }` is then 2 on every column, so Check is clean. Without the line the ST size stays 4. The Amiga, the Macintosh, and the 8086 ignore the line: their columns stay put, and `far`, `__chip`, and the high byte of a pointer stay on their own pins. `A pointer does not fit in an int.` still fires, because the 8086 and the default ST cannot hold a pointer in an `int`. `examples/sixteen-bit/gst.c` is the listing.

### 10.0 — CPU file pin

68010 and 68020 stay out of the Mode menu. The file already asks with `OPT` or `MACHINE`. That ask is the CPU for the whole listing.

| Milestone | Done when |
|---|---|
| **M0 — Whole file** | `OPT P=68010`, `OPT P=68020`, `MACHINE 68010`, and `MACHINE 68020` pin the whole listing, including the lines above the ask. |

M0 reads those four asks, and the same `MC68010` and `MC68020` directive names, before it checks a line. The highest ask is the CPU for every line. A 68010 form above `OPT P=68010` is legal. A 68020 form above `OPT P=68020` is legal. A 68020 form above a file that only asks for the 68010 stays `That needs the 68020.` A later `OPT P=68000` does not lower the pin. An ask in a comment, or inside a `MACRO` body, does not count. 68010 and 68020 stay out of the Mode menu. `examples/sixteen-bit/cpu.s68` is the listing.

### 11.0 — ST Line-A

ST system calls stay `TRAP`. Line-A is the graphics overlay. An A-line word stays illegal on the Amiga. The Macintosh pin keeps `$A000` through `$AFFF`.

| Milestone | Done when |
|---|---|
| **M0 — Line-A** | On the Atari ST pin, `$A000` through `$A00F` are legal. `$A010` stays `Unknown mnemonic.` |

M0 accepts `$A000` through `$A00F` on the Atari ST pin only. `$A010`, a sized `$A000.W`, and a `_Name` trap stay `Unknown mnemonic.` on that pin. The Amiga and the 8086 keep every A-line word illegal. The Macintosh pin still accepts `$A000` through `$AFFF` and a `_Name` trap. A5 storage stays on the Macintosh pin. `examples/sixteen-bit/linea.s68` is the listing.

### 12.0 — File list roots

The file list can show the inside of a file. It does not edit the bytes.

| Milestone | Done when |
|---|---|
| **M0 — Resources** | A MacBinary file opens as a list of resources: type, id, and name. |
| **M1 — Disk image** | An Atari `.atr`, a Commodore `.d64`, and an Apple `.dsk` open as a folder of names. |

M0 opens a MacBinary file as rows in the file list. Each row is the resource type, the id, and the name. An unnamed resource has no name. A trailing space in a type such as `STR ` is dropped. A MacRoman name is shown as Unicode. The editor does not take the bytes, and choosing a row does not open them. `examples/sixteen-bit/demo.bin` is the file. A folder that contains it lists the same rows under the file name. A file over 8 MiB stays a text buffer.

M1 opens an Atari `.atr`, a Commodore `.d64`, and an Apple `.dsk` as file names in that same list. `.ATR`, `.D64`, and `.DSK` open the same way. The Atari image uses the DOS 2 directory at sector 361, including a 256-byte sector map whose first three sectors stay 128 bytes. The Commodore image uses the 1541 directory on track 18. A lowercase PETSCII name is shown in lowercase. The Apple image uses the DOS 3.3 catalog named from track 17 sector 0. A deleted name stays off the list. The editor does not take the bytes. `examples/eight-bit/dos.atr`, `examples/eight-bit/disk.d64`, and `examples/eight-bit/catalog.dsk` are the files.

### 13.0 — Debug

Check still does not run the program. The debugger is a tool on `PATH`, not a program in the package, and it does not listen on a socket.

| Milestone | Done when |
|---|---|
| **M0 — Debug** | Tools → Debug runs that tool. A missing tool says `That tool could not be run.` |

M0 runs `gdb -batch -ex quit` on the saved file. Debug is available for any saved buffer. An untitled buffer leaves it off. gdb exits after `quit`. The argv has no remote target and no port. A `file:line` line in the output is a note. A missing `gdb` says `That tool could not be run.` Check still runs, and it does not start gdb. gdb is not in the package. `examples/traditional/debug.c` is the listing.

### 14.0 — Carets and a minimap

| Milestone | Done when |
|---|---|
| **M0 — Carets** | The editor holds more than one caret. |
| **M1 — Minimap** | A minimap sits in the editor margin. |

M0 keeps more than one caret in the editor. Edit → Add Caret puts another caret on the next line. On the last line of a longer file it puts that caret on line 1. Typing, backspace, and paste apply to every caret. `examples/traditional/carets.c` is the listing.

M1 draws a minimap in the margin beside the line numbers. Each line gets one mark for every eight columns, up to eight marks. A blank line has none. The marks are drawn smaller than the editor text, so the gray column is narrower than eight columns of that text. A CR line ending is a line of its own, the same as LF. The margin stays while the text changes. `examples/traditional/minimap.c` is the listing.

## 7. Parked

The parked list is the plan above, from 6.0 through 14.0.

## 8. Traps

- A second notepad, or a hex editor, including a read-only dump of a build product
- A language server. The house rule is no daemon
- A package system. Clips and project tools are already local files
- Shipping vasm, a C compiler, or an emulator inside the package
- Treating the 8-bit Atari and the Atari ST as one machine
- Letting Check mean "run this program"
- Turning A-line words into legal instructions on the Amiga, or into errors on the Macintosh pin once 5.0 has landed
- GFA Basic, Amiga E, AMOS, Blitz, or Pascal as a way around ANSI C

## Process

Do not commit to `master`. A feature goes on `feature/…`. A fix goes on `fix/…`. Do not push or open a pull request unless asked.
