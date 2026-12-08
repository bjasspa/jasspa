# ipipe terminal emulation tests

Tests for the terminal emulation in `ipipeRead` (`src/spawn.c`): scroll regions, the alternate
screen, the xterm sequences beyond the `ansi` terminfo entry, and captured `claude` output. No
terminal or X display is needed, `mec -p` runs headless.

```sh
test/ipipe/run.sh                  # all groups
test/ipipe/run.sh xterm special    # some
MEC=path/to/mec test/ipipe/run.sh  # another binary, default the debug utf8 build
VALGRIND=1 test/ipipe/run.sh       # under valgrind, slow (RP_TIMEOUT defaults to 90)
```

Needs `python3`, `bash` and `stty`. A run takes about 3 minutes, about 2 seconds a test.

## How it works

`replay.py` feeds a raw byte stream to `mec -p` through an ipipe running
`stty -opost -echo; cat STREAM` on a pty of the given size (24x80 by default), then writes the
buffer out and compares the screen ME ends up with against `vt.py`, a small Python model of the
terminal. Checked are every screen row, the scrollback above the screen (outside the alternate
screen), the cursor, and that no line is left below the screen. Colour is not compared, `vt.py`
ignores SGR. `-v` shows mismatched rows, `--window` shows the ipipe in a window instead of hidden.

`mkstreams.py` writes the streams for the groups into a temporary directory:

| Group | Covers |
|---|---|
| `scroll` | DECSTBM, SU/SD, IL/DL, IND/NEL/RI, LF on a region bottom, regions below the end of a short buffer, wide and coloured text |
| `alt` | the alternate screen 47/1047/1049, the 1048 cursor save, scrolling inside it, entering twice, leaving without entering |
| `xterm` | ESC finals and CSI forms ME ignores, DCS/APC/PM/SOS, REP, DEC line drawing, tab stops, DECSTR, RIS, a `vim`-like and an ncurses-like session |
| `claude` | two captures of `claude --resume` (TERM=ansi, 24x80), the fullscreen and the classic renderer, each replayed up to before and after each of three page ups; the fullscreen one is garbled from the first page up by an ME without scroll region support |
| `window` | a selection of the above with the ipipe shown in a window |

`special.py` covers what a screen comparison cannot: a process exiting in the alternate screen and
the narrow then removed by hand, undo isolation (an alternate screen switch while a buffer with undo
history is current) and the refusal to enable undo in an active ipipe, the keypad bit of
`$buffer-ipipe-flags` with the `ipipe-input` key table and the device attribute replies (with a
Python child on the pty), and that a debug build only reports genuinely unknown private modes.

## Notes

- The captures in `streams/` are made by `capture.py`: `claude` resuming a made-up session (a
  conversation about a vegetable garden) in a throwaway `HOME` and `CLAUDE_CONFIG_DIR`, not logged
  in, so they hold nothing of the user's own sessions, settings, paths or account. It checks the
  result for the user's name, home and host. `@@PGUP@@` lines mark where page up was pressed,
  `mkstreams.py` splits on them. To recapture after a `claude` update:
  ```sh
  python3 test/ipipe/capture.py fullscreen test/ipipe/streams/claude-fullscreen.raw
  python3 test/ipipe/capture.py classic test/ipipe/streams/claude-classic.raw
  ```
  then run the `claude` group; replaying through an ME build without the fixes should fail.
  Never commit a capture of a real session, it records everything shown on screen.
- The replay child must have `-echo`: ME answers `\E[c` and the echo of the answer would otherwise
  be in the output.
- ME's ipipe screen starts with its 3 header lines (`cd` and the command), a stream that does not
  fill the screen must clear it first (`\E[H\E[2J`) to line up with the model.
- `write-buffer` writes lines narrowed out by the alternate screen too, `replay.py` skips them using
  the visible line count.
- `$window-col` counts characters and ME's cursor is at the width when a wrap is pending, where the
  model keeps it on the last column, `replay.py` allows for both.
- In window mode the snapshot uses `popup-window`, `find-buffer` would show the buffer in the other,
  smaller window, resizing the pty and trimming its bottom row.
- See `ipipe-xterm.md` in the source root for what is still missing for xterm-256color.
