#!/usr/bin/env python3
#
# mkreset.py - Writes the built-in bindings of src/ebind.def into macros/mereset.emf, between its
# generated markers. Run it after changing ebind.def; reset.py checks the result.
#
# ebind.def is read as a full MicroEmacs build compiles it: every MEOPT_ option is on (so #else
# branches are left out), MEOPT_IPIPES depends on the platform so its bindings test &opt "ipi",
# and _USE_NCURSES's bracketed paste keys use !force as only an ncurses build has their names.

import os, re, sys

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
SRC = os.path.join(ROOT, 'src')
RESET = os.path.join(ROOT, 'macros', 'mereset.emf')
BEGIN = '; -- generated from src/ebind.def by test/emulators/mkreset.py, do not edit --\n'
END = '; -- end of generated bindings --\n'

# the prefix keys me.emf binds, bound first so the prefixed key strings below can be read
PREFIX = {1: 'esc', 2: 'C-x', 3: 'C-h', 4: 'C-c'}

def commandNames():
    names = {}
    for ll in open(os.path.join(SRC, 'efunc.def'), encoding='latin-1'):
        mm = re.match(r'\s*DEFFUNC\s*\(\s*"([^"]+)",.*?,\s*(CK_\w+)\s*,', ll)
        if mm:
            names[mm.group(2)] = mm.group(1)
    return names

def specialKeys():
    keys = {}
    for ll in open(os.path.join(SRC, 'eskeys.def'), encoding='latin-1'):
        mm = re.match(r'\s*DEFSKEY\s*\(\s*"([^"]+)",.*,\s*(SKEY_\w+)\s*\)', ll)
        if mm:
            keys[mm.group(2)] = mm.group(1)
    return keys

def charName(cc):
    # as bind.c's meGetStringFromChar, in the escaped form a macro string needs
    if cc == 0x20:
        return 'space'
    if cc < 0x20:
        if cc < 27:
            return 'C-' + chr(cc | 0x60)
        if cc == 28:
            return 'C-\\\\'
        return 'C-' + chr(cc | 0x40)
    if chr(cc) in '\\"':
        return '\\' + chr(cc)
    return chr(cc)

def keyName(expr, skeys):
    prefix = None
    mods = ''
    chrcode = None
    for part in [pp.strip() for pp in expr.split('|')]:
        part = part.strip('()').strip()
        mm = re.match(r'ME_PREFIX(\d)$', part)
        if mm:
            prefix = int(mm.group(1))
        elif part == 'ME_SPECIAL':
            pass
        elif part in ('ME_CONTROL', 'ME_SHIFT', 'ME_ALT'):
            mods += part
        elif part.startswith('SKEY_'):
            chrcode = skeys[part]
        elif re.match(r"'(.)'\s*-\s*'@'$", part):
            chrcode = charName(ord(part[1]) - 0x40)
        elif re.match(r"'(\\.|.)'$", part):
            ch = part[1:-1]
            chrcode = charName(ord(ch[-1]) if ch.startswith('\\') else ord(ch))
        else:
            raise ValueError('cannot read key %r' % expr)
    name = ('A-' if 'ME_ALT' in mods else '') + ('C-' if 'ME_CONTROL' in mods else '') + \
           ('S-' if 'ME_SHIFT' in mods else '') + chrcode
    if prefix:
        name = PREFIX[prefix] + ' ' + name
    return name

def modeNumbers():
    modes = {}
    for ll in open(os.path.join(SRC, 'emode.def'), encoding='latin-1'):
        mm = re.match(r'\s*DEFMODE\s*\(\s*(\w+)', ll)
        if mm:
            modes[mm.group(1)] = len(modes)
    return modes

MODES = modeNumbers()

def argument(text):
    # a numeric argument n is stored as n+0x80000000, 0 is no argument
    text = text.replace(' ', '')
    if text == '0':
        return ''
    if not re.match(r'^[0-9A-Za-z_+-]+$', text):
        raise ValueError('cannot read argument %r' % text)
    val = eval(re.sub(r'\b[A-Z_][A-Z0-9_]*\b', lambda mm: str(MODES[mm.group(0)]), text), {'__builtins__': {}})
    return '%d ' % (val - 0x80000000)

def bindings():
    cmds = commandNames()
    skeys = specialKeys()
    stack = []          # (include this branch, ipipes guard)
    out = []
    for ll in open(os.path.join(SRC, 'ebind.def'), encoding='latin-1'):
        ss = ll.strip()
        if ss.startswith('#if') or ss.startswith('#ifdef'):
            cond = ss.split(None, 1)[1].split('/*')[0].strip()
            stack.append([True, cond])
            continue
        if ss.startswith('#else'):
            stack[-1][0] = False
            continue
        if ss.startswith('#endif'):
            stack.pop()
            continue
        mm = re.match(r'DEFBIND\s*\((.*),\s*([^,]+),\s*(CK_\w+)\s*\)', ss)
        if not mm or not all(br[0] for br in stack):
            continue
        cmd = cmds[mm.group(3)]
        if cmd == 'prefix':
            continue
        line = '%sglobal-bind-key %s "%s"' % (argument(mm.group(2)), cmd, keyName(mm.group(1), skeys))
        conds = [br[1] for br in stack]
        if 'MEOPT_IPIPES' in conds:
            line = '!iif &opt "ipi"  ' + line
        elif '_USE_NCURSES' in conds:
            line = '!force ' + line
        out.append(line)
    return out

def main():
    lines = ['%d global-bind-key prefix "%s"' % (nn, kk) for nn, kk in sorted(PREFIX.items())] + bindings()
    text = open(RESET).read()
    if BEGIN not in text or END not in text:
        sys.exit('%s has no generated markers' % RESET)
    head, rest = text.split(BEGIN, 1)
    tail = rest.split(END, 1)[1]
    open(RESET, 'w').write(head + BEGIN + '\n'.join(lines) + '\n' + END + tail)
    print('%d bindings written to %s' % (len(lines), RESET))

main()
