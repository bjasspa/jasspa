#!/usr/bin/env python3
#
# reset.py <mec> - Changing emulation as user-setup does (set /history/emulate then 3 execute-file
# "me") must leave mec as a fresh start in the new emulation: the global, message line and C buffer
# bindings, the key translations, the variables the emulations set, a file buffer's input hook and mode
# line, and the main menu's key label.
# Each case starts in one emulation, changes to another and compares with a fresh start in that.
# Run headlessly (mec -p) as a full user start-up (me.emf), a mismatch prints a diff.

import difflib, os, re, shutil, subprocess, sys, tempfile
from emul import MEC, MACROS, check, done

CFILE = "int a(void)\n{\n    return 1;\n}\n"
# variables an emulation sets, they must not outlive it
VARS = ['%emulate', '.msshift.state', '.msshift.input', '.buffer-bind-key.map-from', '.buffer-bind-key.map-to',
        '.nano-cut.cut-from-cursor', '.emacs-prefix.C-x-n', '.translate-key.em-flags', '.translate-key.em-trans']

SCRIPT = '''define-macro dump-buffer
  find-buffer @1
  beginning-of-buffer
  set-mark
  end-of-buffer
  copy-region
  find-buffer "*dump*"
  end-of-buffer
  insert-string &cat "== " @1
  newline
  yank
  -1 yank
!emacro
define-macro start-up
  execute-file "me"
  find-file "t.c"
  %(switch)s
  find-buffer "t.c"
  set-variable #l9 &cat $buffer-input $buffer-mode-line
  describe-bindings
  0 translate-key
  dump-buffer "*bindings*"
  dump-buffer "*translate-key*"
  find-buffer "*dump*"
  insert-string &spr "== t.c input [%%s]" #l9
  newline
  insert-string "== variables"
  newline
%(vars)s
  !force osd-main
  insert-string &cat "== menu key " .osd-main.mmhelp-key
  newline
  0 write-buffer "dump.out"
  4 exit-emacs 0
!emacro
'''

def run(emulate, switch=None):
    home = tempfile.mkdtemp()
    text = open(os.path.join(MACROS, 'newuser.erf')).read()
    text = re.sub(r'(?m)^[ \t]*"scroll-bar" = .*\n', '', text)
    text = re.sub(r'(?m)^"emulate".*\n', '', text)
    text = text.replace('"autosv"', '"emulate" = "%s"\n"autosv"' % emulate, 1)
    open(os.path.join(home, 'metest.erf'), 'w').write(text)
    open(os.path.join(home, 't.c'), 'w').write(CFILE)
    sw = ''
    if switch is not None:
        sw = 'set-registry "/history/emulate" "%s"\n  3 execute-file "me"' % switch
    vv = '\n'.join('  insert-string &cat "%s " &cond &exi %s "set" "unset"\n  newline' % (vn, vn) for vn in VARS)
    open(os.path.join(home, 'rt.emf'), 'w').write(SCRIPT % {'switch': sw, 'vars': vv})
    env = dict(os.environ, HOME=home, MENAME='metest', TERM='xterm', MEPATH=home + ':' + MACROS)
    try:
        subprocess.run([MEC, '-p', '@./rt'], cwd=home, env=env, stdin=subprocess.DEVNULL,
                       stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL, timeout=60)
        out = open(os.path.join(home, 'dump.out')).read()
    except (subprocess.TimeoutExpired, OSError) as ee:
        out = 'no dump: %s\n' % ee
    shutil.rmtree(home, ignore_errors=True)
    return out

fresh = {}
def compare(start, to):
    if to not in fresh:
        fresh[to] = run(to)
    got = run(start, to)
    label = 'reset: %s -> %s matches a fresh start' % (start or 'none', to or 'none')
    check(label, got == fresh[to] and 'no dump' not in got)
    if got != fresh[to]:
        for ll in list(difflib.unified_diff(fresh[to].split('\n'), got.split('\n'), 'fresh', 'changed', lineterm=''))[:40]:
            print('   |' + ll)

EMULATIONS = ['', 'emacs', 'nano', 'mcua', 'cua', 'nedit', 'vi']
for emu in EMULATIONS[1:]:
    compare(emu, '')
for start, to in (('cua', 'emacs'), ('nano', 'cua'), ('nedit', 'nano'), ('mcua', 'nedit'), ('emacs', 'mcua'), ('', 'cua'),
                  ('vi', 'cua'), ('nano', 'vi'), ('', 'vi')):
    compare(start, to)
done()
