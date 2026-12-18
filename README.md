# Mohaki open source materials

This repository holds the third-party source code and the example sketches that ship inside the Mohaki circuit and Arduino simulator (developed so far under the working name ProtoGuard). It exists so that the licences of that code are honoured: anyone can get the source of what the app's precompiled example firmware contains, and rebuild it.

The simulator's own code is not here.

## What is here

| Path | What it is | Licence |
|---|---|---|
| `source/avr-1.8.8.tar.bz2` | The Arduino AVR core 1.8.8 as published by Arduino, unmodified. Its code is linked into every precompiled example HEX | LGPL-2.1-or-later (each file carries its own header) |
| `source/avr-gcc-7.3.0-atmel3.6.1-arduino7-x86_64-pc-linux-gnu.tar.bz2` | The exact avr-gcc toolchain archive used to build the examples (compiler, binutils, avr-libc headers and libraries). Binary archive, unmodified. See "About the toolchain" | GCC `GPL-3.0-or-later WITH GCC-exception-3.1`, binutils `GPL-3.0-or-later`, avr-libc `BSD-3-Clause` |
| `source/SHA256SUMS` | SHA-256 of both archives, the same values the app pins | |
| `examples/<name>/<name>.ino` | The source of every built-in example sketch | MIT, see `examples/LICENSE` |
| `licenses/LGPL-2.1.txt` | The full text of the GNU Lesser General Public License, version 2.1 | |

## Rebuild an example byte for byte

1. Install arduino-cli 1.6.0.
2. Install the core from `source/avr-1.8.8.tar.bz2` (or the same version, `arduino:avr` 1.8.8, from Arduino's index) and the avr-gcc toolchain `7.3.0-atmel3.6.1-arduino7`.
3. Compile an example:

```
arduino-cli compile --fqbn arduino:avr:uno --output-dir out examples/blink
```

Use `arduino:avr:uno`, `arduino:avr:nano:cpu=atmega328` or `arduino:avr:mega:cpu=atmega2560`. With the unchanged core the result is the HEX the app ships, byte for byte.

To relink an example with a changed core (LGPL-2.1 section 6), change the core, install it in place of `arduino:avr` 1.8.8, and compile as above. The full source of each example is here, so the program is rebuilt rather than relinked from object files.

## About the toolchain

The app does not distribute the compiler. It distributes only the HEX files the compiler produced. The toolchain archive is here as an exact copy of what was used, so a build can be reproduced. It is a binary archive: it contains no compiler source. The compiler's source is available from the GNU project and from Arduino's toolchain build repository, and avr-libc's source from the avr-libc project (nongnu.org/avr-libc). avr-libc is BSD-3-Clause, which asks for the copyright notice and licence text in binary redistributions; those are shown in the app (About, Licenses).

## Written offer

For at least three years after a version of the app is distributed, we will give anyone who asks a complete machine-readable copy of the corresponding source described above, for no more than the cost of copying and sending it. This repository is that offer, and it will stay available. To ask for anything else, open an issue here.

This wording has not been reviewed by a lawyer.
