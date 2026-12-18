# Examples

Listings for a demo of the three modes, and for the front-end test that opens each file.

These files are UTF-8 with LF line endings, except `hello.prg`, `hello.apt`, `hello.abt`, and `hello.tbt`, which are token files, `demo.bin`, which is MacBinary, and `dos.atr`, `disk.d64`, and `catalog.dsk`, which are disk images. Opening one leaves the Mode menu where it is. A text file stays UTF-8. Opening a token file shows the listing and that buffer is UTF-8. Opening `demo.bin` lists its resources and does not add a buffer. A new untitled file in 8-bit mode is still ATASCII.

| File | Mode it shows | Language |
|---|---|---|
| [traditional/hello.c](traditional/hello.c) | Traditional | C89 |
| [traditional/debug.c](traditional/debug.c) | Traditional | C89 |
| [traditional/carets.c](traditional/carets.c) | Traditional | C89 |
| [traditional/minimap.c](traditional/minimap.c) | Traditional | C89 |
| [traditional/Makefile](traditional/Makefile) | Traditional | Make |
| [eight-bit/greet.aba](eight-bit/greet.aba) | 8-bit | Atari BASIC |
| [eight-bit/vblank.s65](eight-bit/vblank.s65) | 8-bit | 6502 |
| [eight-bit/directives.m65](eight-bit/directives.m65) | 8-bit | 6502 |
| [eight-bit/dow.act](eight-bit/dow.act) | 8-bit | Action! |
| [eight-bit/hello.act](eight-bit/hello.act) | 8-bit, Atari | Action! |
| [eight-bit/hello.cb2](eight-bit/hello.cb2) | 8-bit | Commodore BASIC |
| [eight-bit/hello.prg](eight-bit/hello.prg) | 8-bit | Commodore BASIC |
| [eight-bit/hello.aps](eight-bit/hello.aps) | 8-bit | Applesoft |
| [eight-bit/hello.apt](eight-bit/hello.apt) | 8-bit | Applesoft |
| [eight-bit/hello.abt](eight-bit/hello.abt) | 8-bit | Atari BASIC |
| [eight-bit/hello.tbx](eight-bit/hello.tbx) | 8-bit | Turbo-BASIC XL |
| [eight-bit/hello.tbt](eight-bit/hello.tbt) | 8-bit | Turbo-BASIC XL |
| [eight-bit/hello.cb35](eight-bit/hello.cb35) | 8-bit | BASIC 3.5 |
| [eight-bit/hello.cb7](eight-bit/hello.cb7) | 8-bit | BASIC 7.0 |
| [eight-bit/dos.atr](eight-bit/dos.atr) | 8-bit | Atari disk |
| [eight-bit/disk.d64](eight-bit/disk.d64) | 8-bit | Commodore disk |
| [eight-bit/catalog.dsk](eight-bit/catalog.dsk) | 8-bit | Apple disk |
| [sixteen-bit/hello.s68](sixteen-bit/hello.s68) | 16-bit | 68000 |
| [sixteen-bit/cpu.s68](sixteen-bit/cpu.s68) | 16-bit | 68000 |
| [sixteen-bit/linea.s68](sixteen-bit/linea.s68) | 16-bit, Atari ST | 68000 |
| [sixteen-bit/mac.s68](sixteen-bit/mac.s68) | 16-bit, Macintosh | 68000 |
| [sixteen-bit/mac-traps.s68](sixteen-bit/mac-traps.s68) | 16-bit | 68000 |
| [sixteen-bit/mac-a5.s68](sixteen-bit/mac-a5.s68) | 16-bit, Macintosh | 68000 |
| [sixteen-bit/mac-macro.s68](sixteen-bit/mac-macro.s68) | 16-bit | 68000 |
| [sixteen-bit/mac-app.s68](sixteen-bit/mac-app.s68) | 16-bit, Macintosh | 68000 |
| [sixteen-bit/mac-flags.c](sixteen-bit/mac-flags.c) | 16-bit, Macintosh | C89 |
| [sixteen-bit/gst.c](sixteen-bit/gst.c) | 16-bit, Atari ST | C89 |
| [sixteen-bit/demo.r](sixteen-bit/demo.r) | 16-bit | RMaker |
| [sixteen-bit/demo.bin](sixteen-bit/demo.bin) | 16-bit | MacBinary |

Tools → Check is clean on `hello.c`, `debug.c`, `carets.c`, `minimap.c`, the Atari BASIC, 6502, and Action! listings, and on `hello.s68`. Check is clean on `mac.s68` and `mac-app.s68` when the pin is Macintosh. `mac-flags.c` is clean on the Atari ST, the Amiga, and the 8086. Check is off for the Makefile and for `demo.r`.

`hello.aps` is Applesoft. `COLOR=` and `HIMEM:` are statements. Integer BASIC stays out.

`hello.tbx` is Turbo-BASIC XL. `PR.` is `PRINT`. A line that starts with `.` is a remark. `WHILE` needs `WEND`. A `.aba` file stays Atari BASIC.

`hello.cb35` is BASIC 3.5. `ELSE` is a statement. `DO` needs `LOOP`. A `.cb2` file still rejects `ELSE`.

`hello.cb7` is BASIC 7.0. `SPRITE` and `SLEEP` are statements. A `.cb35` file rejects both.

`hello.prg` is a Commodore BASIC 2.0 token file. Opening it shows the listing `10 REM HELLO` and `20 PRINT "HI"`. Saving writes that text. `.PRG` stays Plain.

`hello.apt` is an Applesoft token file. Opening it shows `10 REM APPLE`, `20 PRINT "HI"`, and `30 COLOR=1`. Saving writes that text. `.APT` stays Plain. Integer BASIC stays out.

`hello.abt` is an Atari BASIC SAVE file. Opening it shows `10 PRINT "HI"`. `hello.tbt` is a Turbo-BASIC XL SAVE file and shows `WHILE`, `I = I + 1`, and `WEND`. Saving writes that text. `.ABT` and `.TBT` stay Plain. A `.aba` file stays the text listing.

`greet.aba` asks for a name. `vblank.s65` waits for a scanline. `directives.m65` is MAC/65, with line numbers and `.BYTE`. `dow.act` names the day of the week. `hello.act` is a short Action! procedure. On the 8-bit Atari pin, Tools → Assemble runs `effectus name.act -o:xex -target:a8` and Effectus writes `name.xex` beside the source. Commodore and Apple II leave Assemble off. Effectus is not in the package. `linea.s68` is the Atari ST Line-A range, `$A000` and `$A00F`. Check is clean on that pin and on the Macintosh, because those words are also Macintosh traps. The Amiga reports `Unknown mnemonic.` `$A010` stays unknown on the Atari ST. `cpu.s68` is a 68010 listing. `MOVEC` is above `OPT P=68010`, and that ask covers the whole file. A file that never asks still reports `That needs the 68010.` 68010 and 68020 stay out of the Mode menu. `hello.s68` prints through GEMDOS. `MOVEQ` holds the function number 9. `ADDQ` adds 6. In 16-bit, Tools → Assemble runs `vasmm68k_mot` on that file when the program is on `PATH`.

`mac.s68` is a Macintosh listing: trap words `$A000`, `$AFFF`, and `$A9BD`, names such as `_GetNewWindow`, and `DS` storage used as `Name(A5)`. On the Amiga those trap lines are `Unknown mnemonic.` On the Atari ST, `$A000` is a Line-A opcode and the other trap lines stay `Unknown mnemonic.` `mac-traps.s68` is `Unknown mnemonic.` on every pin: `$9FFF`, `$B000`, a short or long hex word, a sized `$A000.W`, and a name with no leading underscore. `mac-a5.s68` is `That needs A5.` on the Macintosh pin, once per instruction, and clean on the Atari ST and the Amiga. `mac-macro.s68` keeps a `DS` name inside a macro, so the use is ordinary storage. The `MACRO` line is `Unchecked.`

`mac-flags.c` is a C89 function that stores `0x80000000` into a pointer with `|`. On the Macintosh pin that line is `That uses the high byte of a pointer.` A 68000 Macintosh address is 24 bits, so that byte can hold a flag. The other pins leave the line alone.

`gst.c` is a C89 struct for Lattice C / GST. The line `#pragma gst` selects a 32-bit `int` and a 32-bit pointer for that file, with the Amiga's natural alignment, including a struct above the line. On the Atari ST pin, `struct Pair` is 2 bytes and Check is clean. Without the line the ST size stays 4. The Amiga, the Macintosh, and the 8086 ignore the line, and Check reports `That struct's size differs.`

`mac-app.s68` is a short Macintosh program. On that pin, Assemble runs `vasmm68k_mot -Fbin -o name.binraw name.s68`, then `macstream -d name.binraw`, and writes stdout to `name.bin`. `name.binraw` is deleted. `macstream -d` uses type TEXT and creator MACA. Mini vMac imports the MacBinary file. Neither tool is in the package. Line 5, `_GetNewWindow`, is `Unknown mnemonic.` on the Atari ST and the Amiga.

`demo.bin` is a MacBinary file. Opening it lists `CODE 0 Start`, `CODE 1 More`, `MENU -1`, and `STR 128 Hello` in the file list. The editor does not take the bytes. A folder that contains the file lists those same rows under the file name. A file over 8 MiB stays a text buffer.

`dos.atr` is an Atari DOS 2 image. Opening it lists `HELLO.BAS` and `NOTES.TXT`. A deleted name stays off the list. `disk.d64` is a Commodore 1541 image. Opening it lists `HELLO` and `notes`. `catalog.dsk` is an Apple II DOS 3.3 image. Opening it lists `HELLO` and `STARTUP`. `.ATR`, `.D64`, and `.DSK` open the same way. The editor does not take those bytes either.

`debug.c` is a C89 listing. Tools → Debug runs `gdb -batch -ex quit` on that saved file. gdb is not in the package. The command does not listen on a socket. Check still runs, and it does not start gdb.

`carets.c` is a C89 listing with two functions. Edit → Add Caret puts a second caret on the next line. On the last line it puts that caret on line 1.

`minimap.c` is a C89 listing. The margin beside the line numbers draws one mark for every eight columns, up to eight marks. A blank line has none.

`demo.r` is an RMaker script. A star comment, the resource file name, `Type`, a type name such as `MENU` or `STR#`, `GNRL`, and the data directives `.B`, `.W`, `.L`, `.H`, `.P`, `.S`, `.I`, and `.C` are highlighted. `.P` and `.S` paint the rest of their line as a string. Resource text such as `About Demo` stays plain. `.R` is not RMaker.
