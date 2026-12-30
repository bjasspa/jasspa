# Emulation tests

Tests of the emulations set with `user-setup`'s Emulation option: GNU Emacs (`meemacs.emf`), GNU nano
(`menano.emf`), CUA Minimal (`memcua.emf`), CUA Full (`mecua.emf`) and NEdit (`menedit.emf`, built on
`mecua.emf`).

Each script takes the `mec` to test, the default is the newest `bin/*/mec`, and prints PASS or FAIL
for each test, with the screen for a failure. From the source root:

    test/emulators/run.sh [mec]

| Script | Purpose |
|---|---|
| `run.sh [mec]` | Runs all the scripts below, exits non-zero if any test fails |
| `emacs.py [mec]` | GNU Emacs: the new macros headlessly (`emacs.emf`): zap-to-char, transpose-words, the sentence commands, kill-sexp, back-to-indentation, just-one-space and the bindings; then keys: `C-x n p`/`d`/`w` and an unsupported `C-x n` key, `esc z`, `C-x 8 return`, `f3`/`f4` keyboard macros, `C-h w` and `C-h c` |
| `nano.py [mec]` | GNU nano: `^K` cuts (consecutive cuts collected), `M-6` copies, `^U` pastes, the mark (`M-A`) with a cut, undo/redo, search, `^C` cancelling a prompt, `f11`, goto line, replace, `^O` offering and writing the file, `^T` inserting a command's output, `M-:`/`M-;` macros, `^G` help, `^X` closing another window, `^R`, `M-3` toggling comments, `^X` asking to save and exiting |
| `cua.py [mec]` | CUA Full: typing over a shift selection and undoing it, `C-a`/`C-c`/`C-v`, the `C-k` prefix, the `A-0` numeric argument, Alt+letter and `f10` opening the menus. CUA Minimal: `C-x` cutting a selection, `C-v`, `C-x C-s` with no selection and after the selection has gone, typing over a selection and undoing it |
| `nedit.py [mec]` | NEdit: find selection (`C-h`, including a backwards selection) and find again (`C-g`), `C-l`, `C-u`, `A-k`/`C-k` keyboard macros, the `C-b` prefix, the Open dialog and the Search menu labels |
| `reset.py [mec]` | Changing emulation as user-setup does (`/history/emulate` then `3 execute-file "me"`, headlessly) gives the same global, message line and C buffer bindings, key translations, emulation variables and menu key label as a fresh start, from each emulation to none and between emulations |
| `mkreset.py` | Not a test: writes `src/ebind.def`'s built-in bindings into `macros/mereset.emf`, run it after changing `ebind.def` (`reset.py` shows if it is needed) |
| `comment.py [mec]` | The comment key in a C buffer with no emulation and in each emulation (`C-c C-c`, `C-k C-c`, `C-b C-c`, `esc ;`, `M-3`), these rely on the buffer binding remap |

The keys are sent to `mec` running in a pseudo terminal as an xterm, `test/unicode/screen.py`
emulates the screen. Each run has a scratch `HOME` with the emulation set in its `newuser.erf`, a
file is given on the command line so the new user dialog is not opened. `emacs.emf` runs with
`mec -p`, which does not execute `me.emf`, so `emul.py` gives it the autoload declarations from
`me.emf` and `buffinit.emf`.

Not covered: the GUI version (`mew`) and its GUI only keys and menu labels, the mouse, real terminal
emulators (which may take keys such as `f10` and `A-f4` for themselves), the Minimal CUA buffer exit
hook (it needs a client-server request to change buffer), `C-x v` in the Emacs emulation (it needs
a version control working copy) and the nano help page (it needs the help file built from `doc`).
