#!/usr/bin/env python3
#
# hunspellcmp.py - Compares ME's spell checking with hunspell's on the words of a corpus and on
# one-edit typos of them, using hunspell's own .aff/.dic (spelling/data/<ll><cc>/, see
# spelling/spelling_data.md) through libhunspell. Prints how often the two agree and writes the
# words each accepts that the other rejects to <outdir>.
#
# Usage: python3 -I hunspellcmp.py <mec> <lang> <aff/dic base> <code page> <outdir> <text>...
#   e.g. ... mec dede spelling/data/dede/de_DE_frami cp1252 out spelling/data/dede/corpus/*.txt

import ctypes
import os
import random
import re
import subprocess
import sys

TDIR = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, TDIR)
import spell  # noqa: E402

# letters, internal hyphens and apostrophes, and a suspension hyphen at either end
WORD = re.compile(r"(?:(?<=\s)-)?[^\W\d_]+(?:['’-][^\W\d_]+)*(?:-(?=[\s,]))?")


def tokens(paths):
    words = set()
    for pp in paths:
        words.update(WORD.findall(open(pp, encoding='utf-8').read()))
    return sorted(words)


def typos(words, count, enc):
    rnd = random.Random(1)
    out = set()
    pool = [ww for ww in words if len(ww) > 3 and '-' not in ww]
    for ww in rnd.sample(pool, min(count, len(pool))):
        ii = rnd.randrange(len(ww))
        kk = rnd.randrange(4)
        if kk == 0:
            tt = ww[:ii] + ww[ii + 1:]
        elif kk == 1 and ii < len(ww) - 1:
            tt = ww[:ii] + ww[ii + 1] + ww[ii] + ww[ii + 2:]
        elif kk == 2:
            tt = ww[:ii] + rnd.choice(ww) + ww[ii + 1:]
        else:
            tt = ww[:ii] + rnd.choice(ww) + ww[ii:]
        if tt != ww:
            out.add(tt)
    return sorted(out - set(words))


def hunspell(base, words, enc):
    lib = ctypes.CDLL('libhunspell-1.7.so.0')
    lib.Hunspell_create.restype = ctypes.c_void_p
    lib.Hunspell_create.argtypes = [ctypes.c_char_p, ctypes.c_char_p]
    lib.Hunspell_spell.argtypes = [ctypes.c_void_p, ctypes.c_char_p]
    hh = lib.Hunspell_create((base + '.aff').encode(), (base + '.dic').encode())
    return {ww: bool(lib.Hunspell_spell(hh, ww.encode(enc))) for ww in words}


def me(mec, lang, cp, words):
    wdir = os.path.join(os.environ.get('TMPDIR', '/tmp'), 'hunspellcmp.%d' % os.getpid())
    os.makedirs(wdir, exist_ok=True)
    mac = spell.setup(lang, cp)
    for ii, ww in enumerate(words):
        mac += ['  !force 1 spell "%s"' % ww, '  -2 ml-write &cat "R:%d=" &lef $result 1' % ii]
    mac += ['  4 exit-emacs 0', '!emacro']
    got = spell.run(mec, wdir, os.path.join(TDIR, '..', '..', 'spelling'), mac)
    return {ww: got.get(str(ii)) == 'O' for ii, ww in enumerate(words)}


def main():
    if len(sys.argv) < 7:
        sys.exit('Usage: hunspellcmp.py <mec> <lang> <aff/dic base> <code page> <outdir> <text>...')
    mec, lang, base, cp, odir = os.path.abspath(sys.argv[1]), sys.argv[2], sys.argv[3], sys.argv[4], sys.argv[5]
    enc = {'cp1252': 'cp1252', 'cp1250': 'cp1250', 'cp1251': 'cp1251', 'cp1253': 'cp1253'}[cp]
    words = []
    for ww in tokens(sys.argv[6:]):
        try:
            ww.encode(enc)
        except UnicodeEncodeError:
            continue
        words.append(ww)
    sets = [('words', words), ('typos', typos(words, 5000, enc))]
    os.makedirs(odir, exist_ok=True)
    for name, ws in sets:
        hs = hunspell(base, ws, enc)
        ms = me(mec, lang, cp, ws)
        both = sum(1 for ww in ws if hs[ww] and ms[ww])
        neither = sum(1 for ww in ws if not hs[ww] and not ms[ww])
        me_only = [ww for ww in ws if ms[ww] and not hs[ww]]
        hs_only = [ww for ww in ws if hs[ww] and not ms[ww]]
        print('%-6s %6d  agree %6.2f%%  both ok %6d  both wrong %6d  ME only ok %6d  hunspell only ok %6d'
              % (name, len(ws), 100.0 * (both + neither) / max(1, len(ws)), both, neither, len(me_only), len(hs_only)))
        open(os.path.join(odir, '%s_me_only.txt' % name), 'w', encoding='utf-8').write('\n'.join(me_only) + '\n')
        open(os.path.join(odir, '%s_hunspell_only.txt' % name), 'w', encoding='utf-8').write('\n'.join(hs_only) + '\n')


if __name__ == '__main__':
    main()
