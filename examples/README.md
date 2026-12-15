# Examples

Listings for a demo of the three modes, and for the front-end test that opens each file.

These files are UTF-8 with LF line endings. Opening one leaves the Mode menu where it is, and the encoding stays UTF-8. A new untitled file in 8-bit mode is still ATASCII.

| File | Mode it shows | Language |
|---|---|---|
| [traditional/hello.c](traditional/hello.c) | Traditional | C89 |
| [traditional/Makefile](traditional/Makefile) | Traditional | Make |
| [eight-bit/greet.aba](eight-bit/greet.aba) | 8-bit | Atari BASIC |
| [eight-bit/vblank.s65](eight-bit/vblank.s65) | 8-bit | 6502 |
| [eight-bit/directives.m65](eight-bit/directives.m65) | 8-bit | 6502 |
| [eight-bit/dow.act](eight-bit/dow.act) | 8-bit | Action! |
| [sixteen-bit/hello.s68](sixteen-bit/hello.s68) | 16-bit | 68000 |

Tools → Check is clean on the Atari BASIC, 6502, Action!, and 68000 listings. Check is off for the C89 file and the Makefile.

`greet.aba` asks for a name. `vblank.s65` waits for a scanline. `directives.m65` is MAC/65, with line numbers and `.BYTE`. `dow.act` names the day of the week. `hello.s68` prints through GEMDOS. `MOVEQ` holds the function number 9. `ADDQ` adds 6. In 16-bit, Tools → Assemble runs `vasmm68k_mot` on that file when the program is on `PATH`.
