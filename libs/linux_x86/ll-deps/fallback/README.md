# Libraries of the cabinets' systems (32-bit)

In the release's ll-deps/fallback/ folder. Installed on the Raw Thrills cabinets' system, so missing
from their dumps. Searched after the game's own copies, which can differ (Big Buck HD Wild's
libPhysXLoader.so.1):

- libPhysXLoader.so.1, libPhysXCore.so, libNxCooking.so: PhysX 2.8.1 (NVIDIA, proprietary):
  Cruis'n Blast, Barrel of Monkeys, Jurassic Park, Monopoly, Terminator Salvation,
  Tippin' Bloks.
- libtheora.so.0: libtheora (BSD licence), Cruis'n Blast's movies.
- libcsv.so: libcsv 3 (LGPL-2.1), the Raw Thrills g5 and g6 games (Big Buck HD Wild, Aliens
  Armageddon, Barrel of Monkeys, Monopoly, MotoGP...); libesd.so.0: an empty library
  (../../ghostbusters_esd_stub.c), linked by the same games, none of its functions called.
- libcaca.so.0 (WTFPL), libslang.so.2 (GPL-2), libncursesw.so.5, libtinfo.so.5 (MIT): Angry
  Birds, MotoGP, The Walking Dead.
- libssl.so.1.0.0, libcrypto.so.1.0.0: OpenSSL 1.0.1 (OpenSSL licence), Skycurser, MotoGP, The
  Walking Dead, Angry Birds, Pink Panther, Big Buck Hunter Reloaded.
- libssl.so.0.9.8, libcrypto.so.0.9.8: Debian squeeze's OpenSSL 0.9.8o, Wangan Midnight Maximum
  Tune 4 and 5DX+, Gundam. libprotobuf.so.7: Debian's protobuf 2.4.1 (BSD licence), Tune 4.
- libcrypt.so.1: glibc 2.7's (LGPL-2.1), Gundam. libusb-1.0.so.0 (LGPL-2.1): Dead Heat Riders.
- libtcl8.3.so.1 (Tcl licence), libSDL_mixer-1.2.so.0 (zlib licence), libsmpeg-0.4.so.0,
  libmikmod.so.2 (LGPL-2), libpng12.so.0: Tux Racer. libpng15.so.15 (libpng licence): Temple Run.
- liballeg.so.4.0 (Allegro 4.0.3, giftware), libNL.so.1.6 (the loader's own):
  Go Go Strike (scripts/linux/build-gogostrike-libs.sh). libpq.so.3 (the loader's own):
  Orange County Choppers (scripts/linux/build-occ-libs.sh).

Added by scripts/linux/make-batocera.sh: NVIDIA's Cg 3.1 (libCg.so, libCgGL.so, from
../../Cg-3.1.zip: Let's Go Jungle!, Wangan Midnight Maximum Tune 4 and 5DX+); libGLcore.so.1 and
libnvidia-tls.so.1, the cabinet's NVIDIA driver, links to libkswapapi.so (Hummer Extreme names
them, none of their functions called); libncurses.so.5, a link to libncursesw.so.5 (Ghost Squad
Evolution names it, none of its functions called); the 64-bit ones (libs/linux_x64/ll-deps/fallback).

The Windows build has PhysX, Theora, libcsv, OpenSSL 1.0.1, libcaca, libslang, libncursesw,
libtinfo and libpng15 in libs/win32/ll-deps.
