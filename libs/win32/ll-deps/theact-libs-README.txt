The Act's libraries, 32-bit Linux builds the loader loads itself:

- libavformat.so.50, libavcodec.so.51, libavutil.so.49: FFmpeg 2006's API on a
  minimal, unmodified FFmpeg 7.1.1 (LGPL-2.1 or later, https://ffmpeg.org).
- libsqlite3.so.0: sqlite 3.47 (public domain, https://sqlite.org).

Sources and build: src/loader/cecropia/libs and
scripts/linux/build-theact-libs.sh in the loader's repository.
