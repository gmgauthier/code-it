# Defect report

Found on `v14.0.0` (`c3d8f3e`), 2026-12-18. Each item is fixed on `fix/14.0.1` and covered by a window test.

Checked and left as specified: View stays checked and insensitive, Tools → Options stays idle, and Check does not run the program. Opening a sample does not change the Mode menu. The file-list pane is the left column. The wide gray band is the editor margin.

## D1. The minimap gutter is wider than the line numbers — fixed

The minimap margin is the width of eight `#` characters in the editor font. At 10pt that is 64 pixels. The bookmark margin is 16 and the line-number margin is 16, so the gray band beside the caret is four times the line numbers. The margin is painted with the line-number chrome for its full height, including below the last line. An empty line draws no mark, so a new file is a solid gray column.

The marks are one `#` for every eight columns, up to eight marks. They do not need a full editor character each.

## D2. A project tool is inserted before Build — fixed

`rebuild_tools` inserts at menu index 3. The Tools menu is Check, Assemble, Debug, Build, Options. Index 3 is Build, so a project tool lands between Debug and Build. The project ini says a tool sits between Build and Options.

## D3. The minimap ignores a CR line ending — fixed

`paint_minimap` splits the buffer on `\n`. A file whose ending is CR is one editor line per `\r`. Every mark is taken from the first split, and the later lines stay blank.

## D4. Edit and Search mnemonics collide — fixed

In Edit, Copy, Column Select, and Add Caret all use C. Paste and Previous Bookmark both use P. In Search, Find and Find in Files both use F. The underlined letter does not select one item.

## D5. Opening a catalog drops an open project's file list — fixed

`show_catalog` clears the file list. File → Open of a MacBinary, `.atr`, `.d64`, or `.dsk` while a project is open replaces the project tree. Close Project stays available, and the list no longer shows the project. With no project open, the catalog replaces the list, which is the 12.0 behavior.
