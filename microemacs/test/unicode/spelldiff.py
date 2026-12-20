#!/usr/bin/env python3
#
# spelldiff.py - Differential spelling test of two mec builds: for every language in spelling/,
# the check result of dictionary words (from find-words) and of seeded one-edit typos of them,
# and the guess lists of the typos, must be the same. Prints the differences per language.
#
# Usage: python3 -I spelldiff.py <mecA> <mecB> [words per language] [guesses per language] [lang...]

import os
import random
import subprocess
import sys
import tempfile
import time

TDIR = os.path.dirname(os.path.abspath(__file__))
SDIR = os.path.join(TDIR, '..', '..', 'spelling')
sys.path.insert(0, TDIR)
import spell  # noqa: E402

LANGS = [('dede', 'cp1252'), ('enus', 'cp1252'), ('engb', 'cp1252'), ('eses', 'cp1252'), ('fifi', 'cp1252'),
         ('frfr', 'cp1252'), ('itit', 'cp1252'), ('ptbr', 'cp1252'), ('ptpt', 'cp1252'), ('plpl', 'cp1250'), ('ruru', 'cp1251'),
         ('elgr', 'cp1253'), ('svse', 'cp1252'), ('ukua', 'cp1251')]


def run(mec, wdir, mac):
    path = os.path.join(wdir, 'sd.emf')
    open(path, 'w', encoding='utf-8').write('\n'.join(mac + ['  4 exit-emacs 0', '!emacro']) + '\n')
    tt = time.time()
    res = subprocess.run([mec, '-p', '@' + path[:-4]], stdin=subprocess.DEVNULL, capture_output=True,
                         env=dict(os.environ, MEPATH=wdir + ':' + SDIR), timeout=7200)
    log = (res.stdout + res.stderr).decode('utf-8', 'backslashreplace').replace('\r', '\n')
    return time.time() - tt, [ll[2:] for ll in log.split('\n') if ll.startswith('R:')]


def words(mec, wdir, lang, cp, count):
    mac = spell.setup(lang, cp) + ['  set-variable $find-words ".\\\\{3,16\\\\}"', '  set-variable #l0 %d' % (count * 20),
                                   '  !while &and &gre #l0 0 &not &seq "" &set #l1 $find-words',
                                   '    -2 ml-write &cat "R:" #l1', '    set-variable #l0 &sub #l0 1', '  !done']
    ws = [ww for ww in run(mec, wdir, mac)[1] if ww and '"' not in ww and '\\' not in ww]
    rnd = random.Random(lang)
    return rnd.sample(ws, min(count, len(ws)))


def typo(ww, rnd):
    ii = rnd.randrange(len(ww))
    kk = rnd.randrange(5)
    if kk == 0 and len(ww) > 3:
        ww = ww[:ii] + ww[ii + 1:]
    elif kk == 1 and ii < len(ww) - 1:
        ww = ww[:ii] + ww[ii + 1] + ww[ii] + ww[ii + 2:]
    elif kk == 2:
        ww = ww[:ii] + rnd.choice(ww) + ww[ii + 1:]
    elif kk == 3:
        ww = ww[:ii] + ww[ii] + ww[ii:]
    else:
        ww = ww[:ii] + rnd.choice(ww) + ww[ii:]
    if rnd.random() < 0.15:
        ww = ww[0].upper() + ww[1:]
    return ww


def results(mec, wdir, lang, cp, checks, guesses):
    mac = spell.setup(lang, cp)
    for ww in checks:
        mac += ['  !force 1 spell "%s"' % ww, '  -2 ml-write &cat "R:" &lef $result 1']
    for ww in guesses:
        mac += ['  !force 33 spell "%s"' % ww, '  -2 ml-write &cat "R:" $result']
    return run(mec, wdir, mac)


def main():
    if len(sys.argv) < 3:
        sys.exit('Usage: spelldiff.py <mecA> <mecB> [words per language] [guesses per language] [lang...]')
    mecA, mecB = os.path.abspath(sys.argv[1]), os.path.abspath(sys.argv[2])
    nw = int(sys.argv[3]) if len(sys.argv) > 3 else 2000
    ng = int(sys.argv[4]) if len(sys.argv) > 4 else 30
    only = sys.argv[5:]
    wdir = tempfile.mkdtemp()
    bad = 0
    for lang, cp in LANGS:
        if only and lang not in only:
            continue
        rnd = random.Random(lang)
        ws = words(mecA, wdir, lang, cp, nw)
        ts = [typo(ww, rnd) for ww in ws]
        checks = ws + ts
        guesses = ts[:ng]
        ta, ra = results(mecA, wdir, lang, cp, checks, guesses)
        tb, rb = results(mecB, wdir, lang, cp, checks, guesses)
        diff = [ii for ii in range(max(len(ra), len(rb))) if ii >= len(ra) or ii >= len(rb) or ra[ii] != rb[ii]]
        bad += len(diff)
        print('%s %5d checks %3d guesses  %3d differ  A %6.2fs  B %6.2fs' % (lang, len(checks), len(guesses), len(diff), ta, tb), flush=True)
        for ii in diff[:8]:
            what = checks[ii] if ii < len(checks) else 'guess ' + guesses[ii - len(checks)]
            print('   %s\n     A %s\n     B %s' % (what, ra[ii][:150] if ii < len(ra) else None, rb[ii][:150] if ii < len(rb) else None))
    print('TOTAL differ %d' % bad)
    sys.exit(1 if bad else 0)


if __name__ == '__main__':
    main()
