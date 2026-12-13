#!/usr/bin/env python3
#
# emacs.py <mec> - The GNU Emacs emulation (meemacs.emf): its macros headlessly (emacs.emf), then
# keys in a pseudo terminal

from emul import *

ESC, CX, CH = b'\x1b', b'\x18', b'\x08'

def goto(mm, nn):
    mm.keys(ESC + b'g')
    mm.keys(b'%d\r' % nn)

def findFile(mm, home, name):
    mm.keys(CX + b'\x06')
    mm.keys(b'%s/%s\r' % (home.encode(), name.encode()))

headless('emacs')

pages = "page one a\npage one b\n\fpage two a\npage two b\n\fpage three\n\f\npage four a\npage four b\nend four\f\nfive\n"
cfile = "int a(void)\n{\n    return 1;\n}\n\nint b(void)\n{\n    return 2;\n}\n"
mm, home = start('emacs', [('p.txt', pages), ('t.c', cfile), ('s.txt', "abc,def\n")])

goto(mm, 4)
mm.keys(CX + b'np')
check('emacs: C-x n p, form-feed with text after it', 'page two a' in text(mm) and 'page one a' not in text(mm) and 'page three' not in text(mm), mm)
mm.keys(CX + b'nw')
check('emacs: C-x n w', 'page one a' in text(mm) and 'page three' in text(mm), mm)
goto(mm, 9)
mm.keys(CX + b'np')
check('emacs: C-x n p, form-feeds on their own and at line end', 'page four a' in text(mm) and 'end four' in text(mm) and 'page three' not in text(mm) and 'five' not in text(mm), mm)
mm.keys(CX + b'nw')
mm.keys(CX + b'nx')
check('emacs: C-x n x is not supported', 'C-x n x is not supported' in ml(mm), mm)

findFile(mm, home, 't.c')
goto(mm, 8)
mm.keys(CX + b'nd')
check('emacs: C-x n d', 'int b(void)' in text(mm) and 'return 2' in text(mm) and 'int a' not in text(mm), mm)
mm.keys(CX + b'nw')

findFile(mm, home, 's.txt')
mm.keys(ESC + b'z')
mm.keys(b',')
check('emacs: esc z', lines(mm)[1] == 'def', mm)
mm.keys(b'\x05')
mm.keys(CX + b'8\r')
mm.keys(b'20ac\r')
check('emacs: C-x 8 return', lines(mm)[1] == 'def€', mm)
mm.keys(b'\x0e\x01')
mm.keys(b'\x1bOR')
mm.keys(b'xy')
mm.keys(b'\x1bOS')
mm.keys(b'\x1bOS')
check('emacs: f3, f4 to end, f4 to play', lines(mm)[2].startswith('xyxy'), mm)
mm.keys(CH + b'w')
mm.keys(b'save-buffer\r')
check('emacs: C-h w', 'save-buffer is on C-x C-s' in ml(mm), mm)
mm.keys(CH + b'c')
mm.keys(ESC + b'z')
check('emacs: C-h c', 'zap-to-char' in ml(mm), mm)
finish(mm, home)
done()
