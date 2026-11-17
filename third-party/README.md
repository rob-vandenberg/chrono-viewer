# Not ours

Everything under this folder is somebody else's source, kept here so that a **Windows release can be built again
years later from what is in the project** and so that **a Windows build never downloads anything**
(`REQUIREMENTS.md` 3.2.2.1). Each folder keeps its own notices exactly as its licence requires, and nothing in
them is ours to change (16.3).

Nothing here is used on Linux: there, zlib is the one thing taken from the machine, because it is on every machine
of every age (17.1.2.0).

| What | Version | Taken from | Taken on | SHA-256 of the archive |
|---|---|---|---|---|
| zlib | **1.4**, released 4 November 2026 | zlib's own home, `https://zlib.net/zlib-1.4.tar.gz` | 16 November 2026 | `02dd159783677a749c04adbdd02b55b8a2bcc7e054f51b76b549199a916ad584`, checked against the figure published on that page |
| libjpeg-turbo | **3.2.1** | its own release page, `https://github.com/libjpeg-turbo/libjpeg-turbo/releases/download/3.2.1/libjpeg-turbo-3.2.1.tar.gz` | 17 November 2026 | `c27ad72a68da151177929aa969ae773a2da5ac2af9ce946079314fdac8cece7f`, checked against the figure GitHub publishes for that file |

## zlib, and why it is here at all

The data a thumbnail sheet carries behind its picture is packed, and the carried-over reader unpacks it (3.2.1).
On Linux the packages say they need the machine's zlib. **On Windows there is no such thing**, so these files are
built into the program by the build (3.2.2).

`third-party/zlib-1.4/` holds the files that build what this program uses, and nothing else: **eleven `.c`
files** — `adler32`, `compress`, `crc32`, `deflate`, `infback`, `inffast`, `inflate`, `inftrees`, `trees`,
`uncompr`, `zutil` — the headers they need, `zlib.h` and `zconf.h` as the release ships them, and zlib's own
`LICENSE` and `README`. Its tests, its examples and its own build files are not here.

**Its gzip-file layer is deliberately absent** (`gzclose.c`, `gzlib.c`, `gzread.c`, `gzwrite.c`). That part opens
and reads files itself and wants to be told what the system around it offers, which is no business of ours — and
the reader unpacks bytes this program already holds, so it never touches it. `gzguts.h` is here because `zutil.c`
includes it whichever way zlib is built.

**zlib's own allocator is used, so `Z_SOLO` is not** — with that the caller must supply the allocator, and the
carried-over reader asks zlib for one (12.5: that file is not changed).

**To take a newer zlib**: fetch it from that same home by hand, check the archive against the SHA-256 published
beside it, copy the same list of files, and write the new version, the day and the checksum into the table above.
Then say to the owner which version went in (3.2.2.1).

## libjpeg-turbo, and why it is here at all

**The JPEG library is there for one thing: turning a JPEG without loss** (`REQUIREMENTS.md` 3.2.1.1, 7.12.6). On
Linux the program uses the machine's own, from the builder image. **On Windows there is no such thing**, so it is
built from this source. Its authors refuse to be built inside another project's build and ask for CMake's
ExternalProject instead, which builds it apart, from this folder, and hands back the finished library; nothing is
downloaded. Only the library itself is built: no SIMD (the turn moves blocks and needs none), no TurboJPEG, no tools,
no tests. Its licence and notices are in `libjpeg-turbo-3.2.1/LICENSE.md` and `README.ijg`, as they came.

**Two of its folders are left out**, both pictures only: `testimages/`, which its own tests read and nothing else,
and `doc/turbojpeg/`, the web pages of the TurboJPEG documentation, which is not built here. The rest of `doc/` is
kept, because its install step copies those text files.
