#!/usr/bin/env python3
#
# nano.py <mec> - The GNU nano emulation (menano.emf), keys in a pseudo terminal

from emul import *

ESC = b'\x1b'
def alt(kk): return ESC + kk
txt = "one\ntwo\nthree\nfour\nfive\n"
cfile = "int a(void)\n{\n    return 1;\n}\n"

mm, home = start('nano', [('a.txt', txt), ('t.c', cfile)])
row = lambda nn: lines(mm)[nn]
fname = os.path.join(home, 'a.txt')

mm.keys(b'\x0b')
mm.keys(b'\x0b')
check('nano: ^K ^K cuts two lines', row(1) == 'three', mm)
mm.keys(b'\x0e\x0e')
mm.keys(b'\x15')
check('nano: ^U pastes both lines', row(3) == 'one' and row(4) == 'two' and row(5) == 'five', mm)
mm.keys(alt(b'u'))
check('nano: M-U undoes', row(3) == 'five' or row(3) == '', mm)
mm.keys(alt(b'e'))
check('nano: M-E redoes', row(3) == 'one', mm)
mm.keys(b'\x1b[1;5H')
mm.keys(alt(b'6'))
mm.keys(alt(b'6'))
check('nano: M-6 copies and moves down', mm.cursor == (3, 0) and row(1) == 'three', mm)
mm.keys(b'\x1b[1;5F')
mm.keys(b'\x15')
check('nano: M-6 M-6 then ^U pastes both', 'three\nfour' in text(mm) and text(mm).count('three') == 2, mm)

mm.keys(b'\x1b[1;5H')
mm.keys(alt(b'a'))
check('nano: M-A sets the mark', 'Mark Set' in ml(mm), mm)
mm.keys(b'\x1bOC\x1bOC')
mm.keys(b'\x0b')
check('nano: ^K cuts the marked region', row(1) == 'ree', mm)
mm.keys(alt(b'u'))

mm.keys(b'\x17')
mm.keys(b'four\r')
check('nano: ^W searches', 'four' in row(mm.cursor[0]), mm)
mm.keys(b'\x1b[1;5H')
mm.keys(b'\x17')
mm.keys(b'\x03')
check('nano: ^C cancels a prompt', mm.cursor == (1, 0) and 'Search' not in ml(mm), mm)
mm.keys(b'\x1b[23~')
check('nano: F11 reports the position', 'Line' in ml(mm), mm)
mm.keys(b'\x1f')
mm.keys(b'4\r')
check('nano: ^_ goes to a line', mm.cursor[0] == 4, mm)
mm.keys(b'\x1c')
mm.keys(b'o\r')
mm.keys(b'0\r')
mm.keys(b'a')
check('nano: ^\\ replaces all', 'f0ur' in text(mm) and 'tw0' in text(mm), mm)

mm.keys(b'\x0f')
check('nano: ^O offers the current file name', fname in ml(mm), mm)
mm.keys(b'\r')
check('nano: ^O writes', 'f0ur' in open(fname).read(), mm)

mm.keys(b'\x1b[1;5H')
mm.keys(b'\x14')
mm.keys(b'echo hello\r', 3.0)
check('nano: ^T inserts command output', 'hello' in row(1), mm)
mm.keys(alt(b'u'))
mm.keys(alt(b':'), 1.0)
mm.keys(b'xy')
mm.keys(alt(b':'), 1.0)
mm.keys(alt(b';'), 1.0)
check('nano: M-: records and M-; replays', row(1).startswith('xyxy'), mm)

mm.keys(b'\x07', 2.0)
# the help page is only there once the docs are built
check('nano: ^G shows help', 'nanoEmulation' in text(mm) or 'Help file' in ml(mm), mm)
mm.keys(b'\x1b[23~')
mm.keys(alt(b'x'))
mm.keys(b'list-buf\t')
check('nano: tab completes a command name', 'list-buffers' in ml(mm), mm)
mm.keys(b'\x0b')
check('nano: ^K cuts in a prompt', 'list-buf' not in ml(mm), mm)
mm.keys(b'list-buffers\r', 1.5)
check('nano: buffer list opened', '*buffers*' in text(mm), mm)
mm.keys(b'\x18', 1.5)
check('nano: ^X closes the other window', '*buffers*' not in text(mm) and modeLines(mm) == 1, mm)
mm.keys(b'\x12')
mm.keys(b't.\t')
check('nano: tab completes in a prompt', ml(mm).endswith('t.c'), mm)
mm.keys(b'\r')
check('nano: ^R inserts a file', 'return 1' in text(mm), mm)
finish(mm, home)

mm, home = start('nano', [('b.txt', "aa\nbb\ncc\ndd\n")])
mm.keys(b'\x0e')
mm.keys(alt(b't'))
check('nano: M-T cuts to the end', text(mm).split('\n')[1:3] == ['aa', ''], mm)
mm.keys(b'\x15')
mm.keys(b'\x1b[1;5H')
mm.keys(b'\x1b[3;3~')
check('nano: M-Delete deletes the line', lines(mm)[1] == 'bb', mm)
mm.keys(b'\x1bOC')
mm.keys(alt(b'k'))
check('nano: M-K toggles cut from cursor', 'enabled' in ml(mm), mm)
mm.keys(b'\x0b')
check('nano: ^K then cuts from the cursor', lines(mm)[1] == 'b', mm)
mm.keys(alt(b'k'))
mm.keys(b'\x1b[1;3F')
check('nano: M-End goes to the last row', mm.cursor[0] > 3, mm)
mm.keys(b'\x1b[1;3H')
check('nano: M-Home goes to the first row', mm.cursor[0] == 1, mm)
mm.keys(alt(b'a'))
mm.keys(b'\x0e\x1bOC')
mm.keys(b'\t')
check('nano: tab indents the marked region', lines(mm)[1].startswith((' ', '\t')) and lines(mm)[2].startswith((' ', '\t')), mm)
mm.keys(alt(b'`'), 1.0)
check('nano: M-` opens the menu with nano labels', any('Save' in ll and 'C-s' in ll for ll in lines(mm)) and any('Exit' in ll and 'C-x' in ll for ll in lines(mm)), mm)
mm.keys(b'\x1b[C', 1.0)
mm.keys(ESC, 1.0)
mm.keys(ESC, 1.0)
finish(mm, home)

mm, home = start('nano', [], user=True)
check('nano: started in *scratch*', '*scratch*' in text(mm), mm)
mm.keys(b'\x18', 1.5)
try:
    gone = os.waitpid(mm.pid, os.WNOHANG)[0] != 0
except OSError:
    gone = True
check('nano: ^X exits from *scratch*', gone, mm)
finish(mm, home)

mm, home = start('nano', [('t.c', cfile)])
mm.keys(b'\x1bOB\x1bOB', 1.0)
mm.keys(alt(b'3'), 1.5)
check('nano: M-3 comments', lines(mm)[3] == '/*    return 1;*/', mm)
mm.keys(alt(b'3'), 1.5)
check('nano: M-3 uncomments', lines(mm)[3] == '    return 1;', mm)
mm.keys(b'\x1bOB', 1.0)
mm.keys(alt(b'3'), 1.5)
check('nano: M-3 comments a line with no indent', lines(mm)[4] == '/*}*/', mm)
mm.keys(b'\x18', 1.5)
check('nano: ^X asks to save changes', 'Save modified buffer' in ml(mm), mm)
mm.keys(b'n', 1.5)
gone = False
try:
    gone = os.waitpid(mm.pid, os.WNOHANG)[0] != 0
except OSError:
    gone = True
check('nano: ^X exits', gone, mm)
finish(mm, home)
done()
