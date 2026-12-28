# Runtime libraries of the Linux release (32-bit)

In the ll-deps/ folder of linuxloader-linux.tar.gz (scripts/linux/make-batocera.sh), with the
loader's own (libsegaapi.so, libGLEW.so, ...). Searched before the game's folder and its lib/,
unless the caller's LD_LIBRARY_PATH has those; fallback/ is searched last
(src/loader/mainShared.c, setEnvironmentVariables). For hosts whose 32-bit library set lacks
them (Batocera v43):

- libSDL-1.2.so.0: sdl12-compat (zlib licence), SDL 1.2 on SDL2, for the games that link
  SDL 1.2 without their own copy (Temple Run, Speed Driver, Rockin' Bowl-O-Rama).
- libvorbisfile.so.3: libvorbisfile (BSD licence), for the IGS games that load it without
  their own copy (Panda Family).
- libsndfile.so.1: libsndfile (LGPL-2.1), needed by the 32-bit libpulse: without it no
  32-bit game has sound.
- libbz2.so.1: bzip2 1.0.8 (BSD-style licence, copyright 1996-2019 Julian R Seward), linked by
  Ice Age: Icebreaker. From the unmodified source:
  gcc -m32 -O2 -fPIC -D_FILE_OFFSET_BITS=64 -fno-stack-protector -shared
  -Wl,-soname,libbz2.so.1 -s -o libbz2.so.1 blocksort.c huffman.c crctable.c randtable.c
  compress.c decompress.c bzlib.c
- libpcsclite.so.1: pcsc-lite 1.9.5 (BSD licence, libpcsclite.copyright), linked by Virtua
  Fighter 5's later versions (vf5e, vf5r, vf5fsa2): desktops often lack the 32-bit one, Batocera has its own. Ubuntu
  22.04's libpcsclite1 1.9.5-3ubuntu1 (i386), unmodified.
- libssl.so.0.9.7, libcrypto.so.0.9.7 (in libs/linux_x86): OpenSSL 0.9.7b (OpenSSL licence),
  linked by the same Virtua Fighter 5 versions.
- libavformat.so.50, libavcodec.so.51, libavutil.so.49: The Act's movies, FFmpeg 2006's API
  on a minimal FFmpeg 7.1.1 (LGPL-2.1 or later); libsqlite3.so.0: sqlite 3.47 (public
  domain); libc.so.0, libm.so.0: uClibc's names over glibc. Built by
  scripts/linux/build-theact-libs.sh from src/loader/cecropia/libs (docs/the-act.md).
