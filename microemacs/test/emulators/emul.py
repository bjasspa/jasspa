#!/usr/bin/env python3
#
# emul.py - Shared code for the emulation tests: starts mec in a pseudo terminal with a scratch HOME
# and the given emulation set in its new user registry, and checks the screen (test/unicode/screen.py)

import glob, os, re, shutil, subprocess, sys, tempfile

TDIR = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(TDIR))
sys.path.insert(0, os.path.join(ROOT, 'test', 'unicode'))
from screen import Mec, mecEnv

MACROS = os.path.join(ROOT, 'macros')
fails = 0

def mecPath():
    if len(sys.argv) > 1:
        return os.path.abspath(sys.argv[1])
    if os.environ.get('MEC'):
        return os.environ['MEC']
    found = sorted(glob.glob(os.path.join(ROOT, 'bin', '*', 'mec')), key=os.path.getmtime)
    if not found:
        sys.exit('usage: %s <mec>' % sys.argv[0])
    return found[-1]

MEC = mecPath()

def start(emulate, files, rows=24, user=False, nargs=1):
    """files are created in a scratch HOME, the first nargs are given on the command line, with
    user set the registry is an existing user's so mec can start with no file"""
    home = tempfile.mkdtemp()
    text = open(os.path.join(MACROS, 'newuser.erf')).read()
    text = re.sub(r'(?m)^[ \t]*"scroll-bar" = .*\n', '', text)
    text = re.sub(r'(?m)^"emulate".*\n', '', text)
    text = text.replace('"autosv"', '"emulate" = "%s"\n"autosv"' % emulate, 1)
    open(os.path.join(home, 'metest.erf' if user else 'newuser.erf'), 'w').write(text)
    paths = []
    for name, content in files:
        pp = os.path.join(home, name)
        open(pp, 'w').write(content)
        paths.append(pp)
    env = mecEnv(home, MACROS)
    if user:
        env['MENAME'] = 'metest'
    # otherwise a file on the command line so the new user setup dialog is not opened
    mm = Mec(MEC, paths[:nargs], rows=rows, env=env)
    return mm, home

def lines(mm):
    return [''.join(rr).rstrip() for rr in mm.screen.cells]

def text(mm):
    return '\n'.join(lines(mm))

def ml(mm):
    return lines(mm)[-1]

def modeLines(mm):
    return sum(1 for ll in lines(mm) if ll[:2] in ('==', '=*', '--', '-*'))

def check(label, cond, mm=None):
    global fails
    if cond:
        print('PASS', label)
    else:
        fails += 1
        print('FAIL', label)
        if mm:
            for ll in lines(mm):
                print('   |' + ll)

def finish(mm, home):
    mm.close()
    shutil.rmtree(home, ignore_errors=True)

def headless(script, setup=''):
    """Runs an emf test script with mec -p, its lines starting PASS or FAIL are counted"""
    global fails
    tdir = tempfile.mkdtemp()
    # the autoload declarations me.emf and buffinit.emf make, a -p run does not execute them
    autoload = []
    for ff in ('me.emf', 'buffinit.emf'):
        autoload += [ll for ll in open(os.path.join(MACROS, ff)) if re.match(r'^(0 *)?define-macro-file ', ll)]
    open(os.path.join(tdir, 'autoload.emf'), 'w').write(''.join(autoload) + setup)
    shutil.copy(os.path.join(TDIR, script + '.emf'), tdir)
    env = dict(os.environ, MEPATH=MACROS + ':' + tdir, HOME=tdir)
    try:
        out = subprocess.run([MEC, '-p', '@./' + script], cwd=tdir, env=env, stdin=subprocess.DEVNULL,
                             stdout=subprocess.PIPE, stderr=subprocess.STDOUT, timeout=30).stdout
    except subprocess.TimeoutExpired:
        out = b'FAIL ' + script.encode() + b' timed out (a prompt?)\n'
    shutil.rmtree(tdir, ignore_errors=True)
    for ll in out.decode('utf-8', 'replace').replace('\r', '\n').split('\n'):
        if ll.startswith('PASS') or ll.startswith('FAIL') or ll.startswith('['):
            print(ll)
            if ll.startswith('FAIL'):
                fails += 1

def done():
    print('%d failure%s' % (fails, '' if fails == 1 else 's'))
    sys.exit(1 if fails else 0)
