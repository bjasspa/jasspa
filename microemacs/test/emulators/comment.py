#!/usr/bin/env python3
#
# comment.py <mec> - The comment key in a C buffer in each emulation, these depend on the buffer
# binding remap (.buffer-bind-key.map-from/map-to)

from emul import *

cfile = "int a(void)\n{\n    return 1;\n}\n"
for emu, key, name in (('', b'\x03\x03', 'C-c C-c'), ('cua', b'\x0b\x03', 'C-k C-c'), ('nedit', b'\x02\x03', 'C-b C-c'),
                       ('mcua', b'\x03\x03', 'C-c C-c'), ('emacs', b'\x1b;', 'esc ;'), ('nano', b'\x1b3', 'M-3')):
    mm, home = start(emu, [('t.c', cfile)])
    mm.keys(b'\x1bOB\x1bOB', 1.0)
    mm.keys(key, 1.5)
    check('%s: %s comments the line' % (emu or 'none', name), lines(mm)[3] == '/*    return 1;*/', mm)
    finish(mm, home)
done()
