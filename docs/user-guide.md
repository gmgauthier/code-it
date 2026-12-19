# Programmer's guide

Code-It is a programmer's editor. Lunduke-Notepad stays the plain-text editor. This guide is the window as it works today. The milestone plan is [DEVELOPMENT.md](../DEVELOPMENT.md). Programs that Code-It starts, and the project file that names them, are in [external-tools.md](external-tools.md).

## The window

One window holds a toolbar, a file list, the editor tabs, a utility panel, and a status bar. The utility panel has four pages: Output, Find, Symbols, and Clips.

View → Toolbar, File List, Utility Panel, and Status Bar show or hide that part of the window. Each one starts checked. The Name button on the file list collapses and expands the names. Collapsed, the well is only the caret. It starts collapsed when no file is open and no project folder is open. Tools → Options stays idle.

The title is `Code-It -` and the file name. A trailing `*` means the buffer has unsaved edits. The status bar names the language on the left side of the mode. The mode reads `Traditional`, `8-bit · Atari`, `8-bit · Commodore`, `8-bit · Apple II`, `16-bit · Atari ST`, `16-bit · Amiga`, `16-bit · Macintosh`, or `16-bit · 8086`.

## Files

File → New, Open, Save, Save As, and Close are the file commands. Exit quits. A recent list keeps up to eight paths, newest first. The menu shows the file name. The tooltip is the full path. A path that is not there says `That file is missing.`

A new Traditional file is UTF-8 and ends lines with LF. Open keeps UTF-8 or Latin-1, and it keeps CR, LF, or CRLF as the file had them. Closing the last tab opens a new untitled buffer. Closing a dirty buffer asks Save, Don't Save, or Cancel.

A new 8-bit file follows the machine that is selected:

- Atari is ATASCII, and lines end with `$9B`.
- Commodore is PETSCII, and lines end with CR.
- Apple II is high-bit text, and lines end with `$8D`.

A new 16-bit file is 68000, UTF-8, and LF.

Each launch starts in Traditional. Mode and machine are not saved. Changing mode or machine does not change the language, the encoding, or the line ending of a buffer that is already open. The machine list for the mode that is off is dimmed.

A `.prg`, `.apt`, `.abt`, or `.tbt` file is a tokenized program. It opens as the listing. Saving writes that text, UTF-8 with LF. Code-It does not write tokens.

A MacBinary file opens as a list of resources: type, id, and name. An Atari `.atr`, a Commodore `.d64`, and an Apple `.dsk` open as a list of names. The editor does not take those bytes.

## Languages

The language comes from the path. The match is case-sensitive, so an uppercase suffix stays Plain. An untitled buffer is Plain until a 16-bit New, which is 68000, or until Language sets it.

Language sets the current buffer only:

- Atari BASIC, 6502, Action!, 68000, RMaker
- C64 BASIC, Applesoft, Turbo-BASIC XL, BASIC 3.5, BASIC 7.0

The suffixes a path uses for those are `.aba`, `.s65` and `.m65`, `.act` and `.action`, `.s68`, `.r`, `.cb2`, `.aps`, `.tbx`, `.cb35`, and `.cb7`.

Traditional suffixes include `.c` and `.h` for C89, the usual C++ suffixes, `Makefile` and `.mk`, Markdown, and the 2025 set (Python, JavaScript, TypeScript, Ruby, C#, Java, Go, Rust, PHP, Kotlin, Swift, Dart, Lua, Perl, Shell, SQL, HTML, CSS, JSON, XML, YAML, and TOML). The full list is in [DEVELOPMENT.md](../DEVELOPMENT.md).

Highlighting is an in-process pass over the listing. Comments, strings, keywords, numbers, preprocessor lines, headings, and code spans each take a colour from the theme. It is not a separate lexer library.

## Editing

Edit covers undo, redo, cut, copy, paste, delete, and select all. Redo is Ctrl+Y and Ctrl+Shift+Z. Column Select makes Shift plus the arrows a rectangle. The choice is per buffer. Add Caret puts another caret in the buffer. Typing and paste go to each caret.

Bookmarks are per buffer and are not saved. Toggle Bookmark is Ctrl+F2. Next Bookmark is F2. Previous Bookmark is Shift+F2. A click in the bookmark margin toggles that line.

Search → Find and Replace stay open. An empty query says `Type the text to find.` A miss says `Not found.` A hit says `Found.` One replacement says `Replaced 1.` Replace All says `Replaced N.` and is one undo. Find in Files searches a folder, or one file, and lists the hits on the Find page. The walk skips symlinks, files that contain a NUL, files over 1 MiB, and directories named `.git`, `build`, and `.cache`. Five hundred matches stop the walk, and the status says the rest were left out. A missing folder says `That folder is missing.`

Go to Line moves to that line. A line that is not in the file says `There is no such line.` and the caret stays. A brace with a partner is highlighted. A brace with no partner is marked unmatched. A column guide sits at column 80.

## The gutter

The left margin has three columns: a bookmark column, the line numbers, and a minimap. The hashes in the minimap are a length map. One `#` stands for eight columns of that line, and the row stops at eight marks. A blank line has none. The marks are smaller than the editor text. They are not part of the listing, and they are not saved.

## Themes

View → Theme is a set of radios. The choice colours every open editor, and a buffer opened after that. It does not change the text.

| Theme | Page |
|---|---|
| Paper | White. These are the colours the editor already used. |
| Warm | Warm gray paper, with blue keywords. |
| Draft | Cool gray paper. |
| Green bar | Green paper. |
| Ink | Dark brown paper, light text. |
| Night | Near-black paper. |
| Phosphor | Green on black. |
| Amber | Amber on black. |

Paper is the default. The name is stored in `~/.config/code-it/code-it.ini` as `theme`. Paper is left out of that file. The same name is also written to `code-it.ini.theme` beside it. An older Code-It rewrites the ini and drops `theme`, and the copy is what the next launch reads. A missing name, or a name the editor does not know, is Paper. The match is case-sensitive. Mode is still not stored, and a project file does not choose a theme.

The same file remembers the window size, up to eight recent paths, the last directory used by the file dialogs, and the open files. The key is `open`, in tab order. `open-current` is the selected file. `None` means every file was closed. That list is also kept in `code-it.ini.open` beside the ini, so an older Code-It does not drop it. A launch reopens those files, keeps the selected file selected, and expands the file list. `None` starts on an untitled buffer, and the file list stays collapsed. The project folder is `project`. `None` means the project was closed. That line is also kept in `code-it.ini.project`. A path reopens that folder and expands the file list. A size outside 640×480 through 8000×8000 is ignored, and the window opens at 960×700.

## Projects, clips, and symbols

Project → Open Folder fills the file list from that folder. Names that start with `.` are hidden, a directory named `build` is hidden, and a symlink is hidden. Close Project clears the list and the extra tools, and stores `None`. The editor buffers stay open. The next launch opens the folder again when a path was stored.

Clips are UTF-8 files in `~/.config/code-it/clips`. Choosing one inserts it at the caret. A name that starts with `.` is hidden.

The Symbols page lists a name, a kind, and a line. Choosing a row jumps to that line. C, C++, Make, and Markdown are read from the buffer. The other languages use Universal Ctags when it is on `PATH`, the buffer has a path, and the buffer is unmodified. The editor still works when `ctags` is absent.
