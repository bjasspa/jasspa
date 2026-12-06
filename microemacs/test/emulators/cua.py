#!/usr/bin/env python3
#
# cua.py <mec> - The full (mecua.emf) and minimal (memcua.emf) CUA emulations, keys in a pseudo terminal

from emul import *

ESC = b'\x1b'
SRIGHT = b'\x1b[1;2C'
CEND, CHOME = b'\x1b[1;5F', b'\x1b[1;5H'
txt = "hello world\nsecond line\n"

def select5(mm):
    for ii in range(5):
        mm.keys(SRIGHT, 0.5)

# full CUA
mm, home = start('cua', [('a.txt', txt)])
select5(mm)
mm.keys(b'X')
check('cua: shift-select then type replaces', lines(mm)[1] == 'X world', mm)
mm.keys(b'\x1a')
check('cua: one C-z undoes the replace', lines(mm)[1] == 'hello world', mm)
mm.keys(b'\x01')
mm.keys(b'\x03')
mm.keys(CEND)
mm.keys(b'\x16')
check('cua: C-a C-c C-v', lines(mm)[3] == 'hello world', mm)
mm.keys(b'\x1a')
mm.keys(b'\x0b2')
check('cua: C-k 2 splits', modeLines(mm) == 2, mm)
mm.keys(b'\x0b1')
check('cua: C-k 1 one window', modeLines(mm) == 1, mm)
mm.keys(ESC + b'0')
mm.keys(b'3')
mm.keys(b'z')
check('cua: A-0 3 z', 'zzz' in text(mm), mm)
mm.keys(b'\x1a')
mm.keys(ESC + b'f', 1.0)
check('cua: Alt+f opens the File menu', any('Open' in ll and 'C-o' in ll for ll in lines(mm)), mm)
mm.keys(ESC, 1.0)
mm.keys(b'\x1b[21~', 1.0)
check('cua: f10 opens the menus', any('New' in ll and 'C-n' in ll for ll in lines(mm)), mm)
mm.keys(ESC, 1.0)
mm.keys(ESC, 1.0)
finish(mm, home)

# minimal CUA
mm, home = start('mcua', [('a.txt', txt)])
select5(mm)
mm.keys(b'\x18')
check('mcua: shift-select then C-x cuts', lines(mm)[1] == ' world', mm)
mm.keys(CEND)
mm.keys(b'\x16')
check('mcua: C-v pastes', lines(mm)[3] == 'hello', mm)
mm.keys(b'\x18\x13')
saved = open(os.path.join(home, 'a.txt')).read()
check('mcua: C-x C-s saves with no selection', saved.startswith(" world\nsecond line\nhello"), mm)
mm.keys(CHOME)
select5(mm)
mm.keys(b'Y')
check('mcua: select then type replaces', lines(mm)[1] == 'Yd', mm)
mm.keys(b'\x1a')
check('mcua: one C-z undoes the replace', lines(mm)[1] == ' world', mm)
mm.keys(b'\x1bOC')
select5(mm)
mm.keys(b'\x1bOC')
mm.keys(b'\x18\x13')
# the undo left the buffer as saved
check('mcua: C-x is a prefix again after moving', 'No changes made' in ml(mm), mm)
finish(mm, home)
done()
