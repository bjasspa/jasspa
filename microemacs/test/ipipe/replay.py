"""Replay a raw terminal stream into a MicroEmacs ipipe and compare the screen ME ends up with
against the reference model in vt.py.

usage: replay.py [-v] [--window] [--rows N] [--cols N] MEC STREAM...

MEC may be a command, e.g. "valgrind -q --log-file=vg.log path/mec". The ipipe is hidden unless
--window is given, which shows it in a window (exercising the window line pointers). The child is
'cat' on a pty set to -opost -echo so the bytes arrive as captured. RP_TIMEOUT (default 15) is the
kill timeout in seconds, raise it for valgrind.

Checked: every screen row, the scrollback above the screen while not in the alternate screen, the
cursor, and that no line sits below the screen. Lines narrowed out by the alternate screen are
skipped, write-buffer writes them too."""
import os, sys, subprocess, re, tempfile, shutil
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import vt

MACROS = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', 'macros'))

def run(mec, stream, rows=24, cols=80, verbose=False, window=False):
    stream = os.path.abspath(stream)
    d = tempfile.mkdtemp(prefix='ipipe-replay-')
    try:
        return _run(d, mec, stream, rows, cols, verbose, window)
    finally:
        shutil.rmtree(d, ignore_errors=True)

def _run(d, mec, stream, rows, cols, verbose, window):
    out = os.path.join(d, 'out.txt')
    # a hidden ipipe gets $frame-depth - 2 rows, a shown one half of that less its mode line
    depth = 2 * rows + 2 if window else rows + 2
    flags = '0x1008' if window else '0x100a'
    show = 'popup-window' if window else 'find-buffer'
    timeout = os.environ.get('RP_TIMEOUT', '15')
    open(os.path.join(d, 'rp.emf'), 'w').write(f'''define-macro rp-stop
  set-variable .start-up.wait 0
!emacro
define-macro start-up
  !force set-variable $frame-depth {depth}
  !force set-variable $frame-width {cols + 1}
  delete-other-windows
  {flags} ipipe-shell-command "stty -opost -echo; cat '{stream}'; sleep 30" "*rp*"
  set-variable .wait 1
  2000 create-callback rp-stop
  0 command-wait
  {show} "*rp*"
  set-variable #l0 $window-line
  set-variable #l1 $window-col
  end-of-buffer
  set-variable #l2 $window-line
  0 write-buffer "{out}"
  -2 ml-write &cat "DOT:" &cat #l0 &cat " " &cat #l1 &cat " " #l2
  !force ipipe-kill
  4 exit-emacs 0
!emacro
''')
    env = dict(os.environ, MEPATH=MACROS + ':' + d)
    # stdin is held open as the event loop takes its end as the terminal gone, its holder must not
    # keep this script's pipes open
    r = subprocess.run(['bash', '-c', f'exec 3< <(exec sleep {timeout} 2>/dev/null); '
                        f'timeout -s KILL {timeout} {mec} -p "@./rp" <&3'],
                       env=env, capture_output=True, cwd=d)
    msg = (r.stdout + r.stderr).decode('utf-8', 'replace').replace('\r', '\n')
    m = re.search(r'DOT:(\d+) (\d+) (\d+)', msg)
    if not m or not os.path.exists(out):
        print(f'{os.path.basename(stream)}: FAIL  ME run failed: {msg[-300:]!r}')
        return False
    dotLine, dotCol = int(m.group(1)), int(m.group(2))
    raw = open(out, 'rb').read().decode('utf-8', 'replace')
    raw = re.sub('\x03.', '', raw, flags=re.S)
    me = raw.split('\n')
    if me and me[-1] == '':
        me.pop()
    hidden = len(me) - (int(m.group(3)) - 1)
    me = me[hidden:]
    ref = vt.Screen(rows, cols)
    ref.feed(open(stream, 'rb').read())
    want = ref.lines()
    top = dotLine - 1 - ref.r
    got = [me[k][:cols].rstrip() if 0 <= k < len(me) else '' for k in range(top, top + rows)]
    bad = [i for i in range(rows) if got[i] != want[i]]
    below = len(me) - (top + rows)
    hist = [] if ref.alt is not None else [''.join(r).rstrip() for r in ref.history]
    hbad = [i for i in range(len(hist))
            if top - len(hist) + i < 0 or me[top - len(hist) + i][:cols].rstrip() != hist[i]]
    # $window-col counts characters, the reference columns; after the last column ME's cursor is
    # at the width (wrap pending) where the reference keeps it on the last column
    meLine = me[dotLine - 1] if 0 < dotLine <= len(me) else ''
    meCol = sum(vt.cwidth(ch) for ch in meLine[:dotCol])
    colOk = (meCol == ref.c) or (ref.wrapPend and meCol == cols and ref.c == cols - 1)
    ok = not bad and not hbad and colOk and below <= 0
    print(f'{os.path.basename(stream)}: {"PASS" if ok else "FAIL"}  lines={len(me)} hidden={hidden} '
          f'alt={ref.alt is not None} screenTop={top} cursor ref={ref.r},{ref.c} me-col={meCol} '
          f'rowsBad={len(bad)} linesBelowScreen={max(below, 0)}')
    if hbad:
        print(f'  scrollback mismatch at {hbad[:5]} of {len(hist)}')
    if verbose or not ok:
        for i in bad[:12]:
            print(f'  row {i:2d} want: {want[i][:100]!r}\n         got : {got[i][:100]!r}')
    return ok

if __name__ == '__main__':
    args, rows, cols, verbose, window = [], 24, 80, False, False
    a = sys.argv[1:]
    while a:
        x = a.pop(0)
        if x == '-v': verbose = True
        elif x == '--window': window = True
        elif x == '--rows': rows = int(a.pop(0))
        elif x == '--cols': cols = int(a.pop(0))
        else: args.append(x)
    if len(args) < 2:
        sys.exit(__doc__)
    fails = sum(not run(args[0], s, rows, cols, verbose, window) for s in args[1:])
    sys.exit(1 if fails else 0)
