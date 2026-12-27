# Real Steel (Play Mechanix / Raw Thrills, 2012)

`game` v02.06.00.US, May 18 2012, md5 a0b3a24e525b40fb4af3391e8d028336: the g3 engine of Big
Buck World and Terminator Salvation, on their JAMMA board. Run:
`scripts/linux/runrs.sh` (GAMES_DIR or GAME_DIR); `scripts/windows/run-rs.bat`
on Windows.

## Game folder (`RealSteel`)

The cabinet's `/g3` as it is: `game`, `rsdata/`, `shaders/`, `utils/`, and
`rsuser/` (`/rsuser`: settings, audits, log). Nothing in it is encrypted.
32-bit libraries needed: libGLU.so.1 (the system's), and in `lib/`
libstdc++.so.5, libtheora.so.0, libogg.so.0, libglut.so.3 and the libXmu.so.6
this glut links, a stand-in (the window is the loader's) made of
`int XmuLookupStandardColormap() { return 0; }` with `gcc -m32 -shared -fPIC
-Wl,-soname,libXmu.so.6`. Its log reports some shaders and data
files as bad (`DiagCheckAllFiles`): the game goes on without a message.

## Loader (`rtRs.c`, `rs*` in `rtGames.c`)

- Dongle: `DongleCheck` (0x8117aa0), which starts the key's thread, stubbed.
- Punch button: event 0x26 (0x27 on release), which also starts a game. The
  power meter stops where it was at the time given with the event, so it is
  posted with the game's clock (0x8287049); the board's start switch has none.
- Tickets: the RIO board is not there; what its dispensers have left
  (0x8580480) is reported down to 0x80b1570, one ticket each 150 ms. Without
  it the winnings stay owed.
- Free play: `[Emulation] FREEPLAY` (1 on, 0 off) over the operator menu's own adjustment
  (0x86b2568, off by default); not set, the menu's.
- Picture: 1024x768 drawn on its side, turned upright in the window. The game
  gets `glBindFramebufferEXT` through glXGetProcAddressARB, which has to be
  the loader's (`exeGlxGetProcAddress`), or the picture stays on the first one.

## Keys

| | Keyboard, mouse | Gamepad |
|---|---|---|
| Punch, start, select in the menu | 1, Space, Enter, Z, X, left click | A, Start |
| Coin (4 for a game) | 5, 6 | Back |
| Test (operator menu) | F2 | |
| Service | F1 | |
| Volume, move in the menu | Up, Down | |

From evdev: player 1's START or BUTTON_1 punches.
