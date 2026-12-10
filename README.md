# binary-analyser

A small tool written in C. Point it at any file and it works out what the file
actually is from its first few bytes, prints the first 256 bytes as hex with the ASCII
next to it, and — if it's a Windows executable — reads its header, lists its sections
and measures how random each one is. All without running it.

```text
Filename: .\samples\leaf.png
Size of the file: 1883127 bytes
Type of the file: PNG (A PNG image file)
00000000: 89 50 4E 47 0D 0A 1A 0A 00 00 00 0D 49 48 44 52  |.PNG........IHDR|
00000010: 00 00 06 D5 00 00 07 80 08 06 00 00 00 B1 11 D8  |................|
00000020: 0A 00 00 00 01 73 52 47 42 00 AE CE 1C E9 00 1C  |.....sRGB.......|
00000030: BB B1 49 44 41 54 78 DA EC DD FB 4F 15 74 18 C7  |..IDATx....O.t..|
00000040: F1 E7 1C 0E 47 D0 D6 CC 92 B4 D6 0F A5 A5 56 33  |....G.........V3|
00000050: B7 80 40 E0 D0 81 BC 40 DC 1B D0 C5 46 14 2D 53  |..@....@....F.-S|
```

It loads the whole file into memory first and works from there, rather than reading a
byte at a time. That costs a little memory but means any part of the file can be
reached instantly, which is what the header parsing needs.

## It goes by the bytes, not the extension

Every format leaves a fixed signature in its first few bytes. A PNG starts
`89 50 4E 47` and says `IHDR`, as you can see above. A jpg starts `FF D8 FF`. Windows
believes whatever the extension says, so a jpg renamed to `.png` still shows up as a
PNG in Explorer. This doesn't — it reads what's actually there.

So far it knows Windows executables (MZ), Linux executables (ELF), PNG, JPEG, PDF, and
zip archives, which covers .docx, .jar and .apk too since those are all zips
underneath.

## Reading a Windows executable

Point it at an .exe and it goes further:

```text
Filename: C:\Windows\Sysnative\notepad.exe
Size of the file: 360448 bytes
Type of the file: MZ (A Windows executable file)
000000F0: 00 00 00 00 00 00 00 00 50 45 00 00 64 86 08 00  |........PE..d...|
PE header found at offset: 0xF8
Machine: x64
Sections: 8
Compiled: 2018-09-16 05:58:28 UTC
Name at entry: .text  Size: 159744  Entropy: 6.24
Name at entry: fothk  Size: 4096    Entropy: 0.02
Name at entry: .rdata Size: 45056   Entropy: 5.58
Name at entry: .data  Size: 4096    Entropy: 1.62
Name at entry: .pdata Size: 8192    Entropy: 3.32
Name at entry: .didat Size: 4096    Entropy: 0.25
Name at entry: .rsrc  Size: 126976  Entropy: 6.97
Name at entry: .reloc Size: 4096    Entropy: 1.62
```

Getting there is a small treasure hunt. Every Windows .exe still begins with a tiny
MS-DOS program from 1983 — the one that prints "This program cannot be run in DOS
mode" — and the real header sits somewhere after it. Byte 60 of the file holds a
number saying where. You read that number, go to that position, and check for the
signature `PE\0\0` to confirm you landed somewhere real.

That number comes out of the file, so it can't be trusted. A corrupt or deliberately
malformed file can claim its header sits anywhere at all, so the offset is checked
against the file size before anything reads from it. Same for the section table and
for every section's size and position — all of them are the file's own claims about
itself, and all of them get checked.

## Entropy

The last column is Shannon entropy, on a scale of 0 to 8. It measures how
unpredictable the bytes are.

Text scores around 4 or 5, because it only uses a handful of the 256 possible byte
values and leans heavily on a few of them. Compiled code sits around 6. Compressed or
encrypted data lands at 7.9 or above, because squeezing a file down means removing
every pattern from it — what's left is statistically indistinguishable from random
noise.

You can read the whole layout of notepad.exe off those eight numbers:

- `.text` at 6.24 is the actual machine code
- `.rsrc` at 6.97 is the highest, because resources are icons and images that have
  already been compressed
- `.data` and `.reloc` at 1.62 are structured and full of zeros
- `fothk` at 0.02 is almost entirely empty — reserved space for Windows hotpatching
- `.didat` at 0.25 is a nearly-empty delay-load import table

That's why entropy matters for inspecting an unknown binary. Packers compress the real
code and leave a small stub to unpack it at runtime, so a packed executable has a
section scoring 7.9 where you'd expect code at 6. Nothing in notepad.exe comes close,
which is the correct answer — it isn't packed.

## Build

Needs gcc. On Windows:

```powershell
.\build.ps1
```

Or directly:

```powershell
gcc -std=c11 -Wall -Wextra -Wpedantic -g src\main.c src\dump.c src\filetype.c src\bytes.c src\pe.c src\entropy.c -o analyse.exe
```

Builds clean with no warnings.

## Usage

```powershell
.\analyse.exe samples\leaf.png
```

Any path works, not just files in `samples`. To save the output instead of filling
your terminal:

```powershell
.\analyse.exe samples\leaf.png > output.txt
```

With no filename it prints usage and exits.

## One thing worth knowing

Building this turned up something I didn't expect. Running it on
`C:\Windows\System32\notepad.exe` reports a 32-bit file compiled in 2089; running it
on `C:\Windows\Sysnative\notepad.exe` reports a 64-bit file compiled in 2018.

Two different files. Windows silently redirects 32-bit programs away from `System32`
to `SysWOW64`, so a 32-bit tool asking for a system binary doesn't get the one it
asked for. `Sysnative` is the way round it. My toolchain is 32-bit, so my own tool was
being handed the wrong file without either of us noticing.

The 2089 date isn't a bug either — recent Microsoft binaries put a build hash in the
timestamp field instead of a real date, so their builds come out identical every time.

## How it's put together

- `main.c` — reads the arguments, loads the file into memory, calls the rest
- `filetype.c` — compares the first bytes against known signatures
- `bytes.c` — reads 2- and 4-byte little-endian numbers out of the buffer
- `pe.c` — finds the PE header, reads its fields, walks the section table
- `entropy.c` — Shannon entropy over a block of bytes
- `dump.c` — prints the hex and ASCII columns

## Roadmap

- [x] v0 — hex + ASCII dump
- [x] v1 — file type from magic bytes
- [x] v2 — Windows executable header: CPU, section count, compile date
- [x] v3 — section table and entropy per section
- [ ] v4 — list the libraries the file depends on
- [ ] v5 — JSON output

## Why I built it

This is the first thing I've made in C. I started it about three months ago and tried
to learn the language while writing it, which went badly — I knew the syntax but had
no idea how to put it together, so I kept getting stuck. I stopped, went back and
learned C properly from the start (Bro Code's series on YouTube, plus AI for hints
when I got stuck), writing about twenty small programs along the way. Then I came back
and rebuilt this from scratch.

## Why C

I like it, and so far I find it easier to get on with than C++ or Rust. Longer term I
want to write my own compiler, so starting close to the metal seemed sensible.

## Credits

The test image in `samples/` is from [Pixabay](https://pixabay.com), used under the
Pixabay Content License.
