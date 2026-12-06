#!/usr/bin/env python3
#
# nedit.py <mec> - The NEdit emulation (menedit.emf, built on mecua.emf), keys in a pseudo terminal

from emul import *

ESC = b'\x1b'
txt = "foo bar foo baz\nline two foo\nthird line here\n"
mm, home = start('nedit', [('a.txt', txt)])
cur = lambda: mm.cursor

mm.keys(b'\x08')
check('nedit: C-h finds the word at the cursor', cur() == (1, 11), mm)
mm.keys(b'\x07')
check('nedit: C-g finds again', cur() == (2, 12), mm)
mm.keys(b'\x0c')
mm.keys(b'3\r')
check('nedit: C-l goto line', cur()[0] == 3, mm)
mm.keys(b'\x1bOC' * 5)
mm.keys(b'\x15')
check('nedit: C-u deletes to the line start', lines(mm)[3] == ' line here', mm)
mm.keys(ESC + b'k', 1.0)
mm.keys(b'ab')
mm.keys(ESC + b'k', 1.0)
mm.keys(b'\x0b')
check('nedit: A-k learn, C-k replay', lines(mm)[3].startswith('abab'), mm)
mm.keys(b'\x022', 1.0)
check('nedit: C-b 2 splits', modeLines(mm) == 2, mm)
mm.keys(b'\x021', 1.0)
check('nedit: C-b 1 one window', modeLines(mm) == 1, mm)
mm.keys(b'\x1b[1;5H')
mm.keys(b'\x1bOC' * 3)
mm.keys(b'\x1b[1;2D' * 3, 1.0)
mm.keys(b'\x08')
check('nedit: C-h on a backwards selection finds the next', cur() == (1, 11), mm)
mm.keys(b'\x0f', 1.0)
check('nedit: C-o opens the dialog', any('Find File' in ll for ll in lines(mm)), mm)
mm.keys(ESC, 1.0)
mm.keys(ESC, 1.0)
mm.keys(ESC + b's', 1.0)
check('nedit: Search menu labels', any('Next' in ll and 'C-g' in ll for ll in lines(mm)) and any('Selection' in ll and 'C-h' in ll for ll in lines(mm)), mm)
mm.keys(ESC, 1.0)
mm.keys(ESC, 1.0)
finish(mm, home)
done()
