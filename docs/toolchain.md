# Toolchain exploration

Saved 2026-12-18. This is a note for later. It does not change the locked rule: Check is inside Code-It and does not run the program, and Assemble, Build, and Debug start a tool on `PATH`. vasm, a C compiler, and an emulator stay out of the package.

## What the editor already does

Check parses a listing and reports notes. It does not write an object file.

- 6502 Check knows the mnemonic table and the legal addressing modes. It does not measure a branch, and a macro is `Unchecked.`
- 68000 Check knows sizes, effective addresses, and the 68010/68020 pin for the whole listing. Branch distance is left to the assembler.
- The BASIC passes know each dialect's statements.
- The C89 pass knows the 8086 Lattice, Atari ST Alcyon/Megamax, Atari ST Lattice/GST, and Amiga/Macintosh layouts. It reports a pointer that does not fit in an `int`, and a struct whose size differs. Preprocessor lines are skipped. `float` and `double` leave a struct's size unchecked.

Assemble is three argv presets. `vasmm68k_mot` builds the Atari ST, Amiga, and Macintosh raw image. `macstream` wraps that image as MacBinary. `effectus` builds an Action! file on the 8-bit Atari pin. Build is the `build` line in the project ini. Debug is `gdb -batch -ex quit` on a saved file. A missing tool is `That tool could not be run.` Check still runs.

The published deb is about 750 KB. The AppImage is about 26 MB because it bundles gtkmm.

## Three depths

**Ship the tool beside the editor and keep spawning it.** A small LCOS package, or a documented set of binaries on `PATH`, installs `vasmm68k_mot`, `macstream`, `effectus`, and `gdb`. Code-It stays as it is. This is days of packaging and a sentence in the docs. Assemble and Debug start working on a machine that has those tools. The editor, the tests, and the Unlicense stay put. This is the only depth that fits the current lock.

**Put an existing tool in the package and still spawn it.** `plan_assemble` already builds the argv. The cost is the license, the package, and the tests. vasm is small and speaks the Motorola syntax Check already assumes. Its license is the authors' own, so it cannot be dropped into an Unlicense deb until that copyright decision is made. `macstream` is a small second step on the Mac preset. cc65 is a 6502 assembler and C compiler under a zlib license, and it speaks ca65 syntax, which is a different dialect from the MAC/65 and Assembler Editor directives Check accepts. Effectus pulls its own runtime, and it is a cousin of Action!. A C89 cross compiler is tens to hundreds of megabytes. GCC is GPL, so the deb and the AppImage would stop being an Unlicense package. A bundled binary can be spawned from the offline tests. The process boundary stays, which keeps a compiler crash out of the editor.

**Write it as Code-It code, the way Check is written.** Linking a compiler into the gtkmm process is the same effort as spawning it, with a worse failure mode. The meaningful version is a new emitter or interpreter in `src/`.

## Effort by language

A 6502 assembler is the smallest honest emitter. The mnemonic table exists. What it does not do is expressions, origins, forward references, a second pass, branch distance, and an output container. One output format, with no macros and no includes, is about one major of the size of 3.0. Three machines' object formats make it two. The payoff is Assemble on `.s65` without a dialect fight against ca65. It does not help C, BASIC, or 68000.

A 68000 assembler repeats vasm. Check already leaves branch distance, macros, and includes to the assembler. A Devpac-compatible emitter with TOS and Amiga hunk output is several majors. The marginal gain over bundling `vasmm68k_mot` is small.

A C89 compiler is a different program. Code generation needs a preprocessor, a parser, an intermediate form, and a calling convention per ABI. The four models already in Check are four ABIs. One ABI, a subset of C89, and no floating point, is a project the size of Code-It again. The lint is the part that is specific to this editor: the same source is checked against machines whose `int` and pointer disagree.

A BASIC compiler per dialect is a code generator plus a runtime. The statement tables exist. The runtime for one dialect, aimed at one 6502 machine, is its own major. The dialects were split so that `ELSE`, `SPRITE`, and `DO`/`LOOP` stay on the right machine.

An interpreter is the step that makes Check run the program. A host-side interpreter that executes the statements already parsed, and refuses `PEEK`, `POKE`, and disk words, is one major per dialect, and it does not match the machine. A faithful one has a screen, a keyboard, and memory-mapped hardware, which is an emulator. That is the other half of the same locked line. The 13.0 debugger was kept as a batch gdb that exits, with no socket, for the same reason.

## What it would do to the project

The deb stays a small guest while the tools stay on `PATH`. Bundling vasm changes `debian/copyright` and adds a binary the release script has to produce for amd64. Bundling a C compiler changes the size of the package Sideboard installs, and for GCC it changes the license of that archive. An in-process emitter adds golden-byte tests beside the note tests, and those tests have to be deterministic and offline. An interpreter adds a machine model the window tests do not have.

The seam that is already there is the useful one. Check owns the diagnostics that do not need a code generator. Assemble owns the argv. The gap a user actually hits is that `vasmm68k_mot` is absent, and the status line says the tool could not be run.
