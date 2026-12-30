# binary-analyser

A small command-line tool written in C. Point it at any file and it works out what the
file actually is from its first few bytes, then prints the first 256 bytes as hex with
the ASCII next to it.

If the file is a Windows executable it goes further. It reads the header, lists the
sections, measures how random each one is, and prints every DLL and function the program
imports. It never runs the file.

```text
Filename: .\samples\leaf.png
Size of the file: 1883127 bytes
Type of the file: PNG (A PNG image file)
00000000: 89 50 4E 47 0D 0A 1A 0A 00 00 00 0D 49 48 44 52  |.PNG........IHDR|
00000010: 00 00 06 D5 00 00 07 80 08 06 00 00 00 B1 11 D8  |................|
00000020: 0A 00 00 00 01 73 52 47 42 00 AE CE 1C E9 00 1C  |.....sRGB.......|
00000030: BB B1 49 44 41 54 78 DA EC DD FB 4F 15 74 18 C7  |..IDATx....O.t..|
...
```

It loads the whole file into memory first and works from there. That uses a bit more
memory than reading a byte at a time, but the header parsing has to jump around the file
and this makes that easy.

## It goes by the bytes, not the extension

Most formats start with a fixed signature. A PNG starts `89 50 4E 47`, as you can see
above. Windows believes whatever the extension says, so a jpg renamed to `.png` still
shows up as a PNG in Explorer. This reads what's in the file instead.

So far it knows Windows executables (MZ), Linux executables (ELF), PNG, PDF and zip
archives. Zip also covers .docx, .jar and .apk, since those are all zips underneath.

## Reading a Windows executable

```text
Filename: C:\Windows\Sysnative\notepad.exe
Size of the file: 360448 bytes
Type of the file: MZ (A Windows executable file)
...
000000F0: 00 00 00 00 00 00 00 00 50 45 00 00 64 86 08 00  |........PE..d...|
PE header found at offset: 0xF8
Machine: x64
Sections: 8
Compiled: 2018-09-16 05:58:28 UTC
Name at entry: .text Size: 159744 Entropy: 6.24
Name at entry: fothk Size: 4096 Entropy: 0.02
Name at entry: .rdata Size: 45056 Entropy: 5.58
Name at entry: .data Size: 4096 Entropy: 1.62
Name at entry: .pdata Size: 8192 Entropy: 3.32
Name at entry: .didat Size: 4096 Entropy: 0.25
Name at entry: .rsrc Size: 126976 Entropy: 6.97
Name at entry: .reloc Size: 4096 Entropy: 1.62
```

Every Windows .exe still begins with a tiny MS-DOS program from 1983, the one that prints
"This program cannot be run in DOS mode". The real header sits somewhere after it, and
byte 60 of the file holds a number saying where. You read that number, go to that
position, and check for the signature `PE\0\0` to make sure you landed in the right place.

That number comes out of the file, so it can't be trusted. A broken or malicious file can
claim its header is anywhere, so the offset is checked against the file size before
anything reads from it. The section table, the section sizes and the import lists get the
same treatment.

## Imports

An exe doesn't contain the code for things like `ReadFile`. It has a list of the DLLs it
needs and the functions it wants from each one, and Windows fills in the addresses when
the program loads. For notepad.exe that list is 50 DLLs and 315 functions:

```text
Import table RVA: 0x000309C0 size: 1020 bytes
Import table file offset: 0x309C0
GDI32.dll
    SetMapMode
    SetViewportExtEx
    ...
api-ms-win-core-file-l1-1-0.dll
    DeleteFileW
    ...
    CreateFileW
    ReadFile
    ...
api-ms-win-shcore-path-l1-1-0.dll
    Ordinal: 170
```

You can tell a lot from it. Notepad imports `ReadFile` and `WriteFile`, `OpenClipboard`,
and `StartDocW` for printing. It also imports `IsDebuggerPresent`, which malware uses to
hide from people studying it, so one function on its own doesn't prove anything.

Some functions are imported by number instead of by name, and those show up as `Ordinal`.

The awkward part was the addresses. Everything in the import table is an RVA, which is a
position in memory once the program has loaded, and the same bytes are often somewhere
else in the file on disk. `rva_to_offset` finds which section an address belongs to and
works out where that is in the file.

## Entropy

The number at the end of each section line is Shannon entropy, on a scale of 0 to 8. It
measures how unpredictable the bytes are.

Text scores around 4 or 5, because it only uses some of the 256 possible byte values and
uses a few of them far more than the rest. Compiled code sits around 6. Compressed or
encrypted data lands at about 7.9, because there are hardly any patterns left in it.

For notepad.exe:

- `.text` at 6.24 is the machine code
- `.rsrc` at 6.97 is the highest, because it holds icons and images that are already
  compressed
- `.data` and `.reloc` at 1.62 are mostly structured data with a lot of zeros
- `fothk` at 0.02 is almost completely empty

Packers compress a program's real code and unpack it when it runs, so a packed exe tends
to have a section near 7.9 where you'd expect code at 6. Nothing in notepad.exe is close
to that.

## Build

Needs gcc. On Windows:

```powershell
.\build.ps1
```

Or directly:

```powershell
gcc -std=c11 -Wall -Wextra -Wpedantic -g src\main.c src\dump.c src\filetype.c src\bytes.c src\pe.c src\entropy.c -o analyse.exe
```

It builds with no warnings.

## Usage

```powershell
.\analyse.exe samples\leaf.png
```

Any path works, not just files in `samples`. The import list can be long, so you can save
the output to a file instead:

```powershell
.\analyse.exe C:\Windows\Sysnative\notepad.exe > output.txt
```

With no filename it prints usage and exits.

## Two notepads

Running it on `C:\Windows\System32\notepad.exe` gave me a 32-bit file, and
`C:\Windows\Sysnative\notepad.exe` gave me a 64-bit one. I expected them to be the same
file.

Windows redirects 32-bit programs from `System32` to `SysWOW64` without telling them. My
compiler is 32-bit, so my tool was being handed a different notepad from the one I asked
for. `Sysnative` is the way round it.

The 32-bit one also prints `Compiled: Invalid`. Its timestamp works out as a date in 2089,
which is too far ahead for a 32-bit program to handle. It isn't a real date anyway.
Microsoft puts a hash of the build in that field now, so the 2018 date on the other one
probably isn't real either.

## Files

- `main.c` reads the arguments, loads the file into memory and calls the rest
- `filetype.c` compares the first bytes against known signatures
- `bytes.c` reads 2-byte and 4-byte little-endian numbers
- `pe.c` handles the PE header, the section table and the imports
- `entropy.c` works out Shannon entropy for a block of bytes
- `dump.c` prints the hex and ASCII columns

## Roadmap

- [x] v0: hex and ASCII dump
- [x] v1: file type from magic bytes
- [x] v2: Windows executable header (CPU, section count, compile date)
- [x] v3: section table and entropy per section
- [x] v4: imported DLLs and functions
- [ ] v5: JSON output

## Why I built it

This is the first thing I've made in C. I started it in September and tried to learn the
language while writing it, which went badly. I knew the syntax but had no idea how to put
it together, so I kept getting stuck. I stopped, went back and learned C properly from the
start (Bro Code's series on YouTube, plus AI for hints when I got stuck), writing about
twenty small programs along the way. Then I came back and rebuilt this from scratch.

## Why C

I like it, and so far I find it easier to get on with than C++ or Rust. Longer term I
want to write my own compiler, so starting close to the metal seemed sensible.

## Credits

The test image in `samples/` is from [Pixabay](https://pixabay.com), used under the
Pixabay Content License.
