#!/usr/bin/env python3
#
# vi.py <mec> - The vi emulation (mevi.emf): the interpreter headlessly (vi.emf), then keys in a
# pseudo terminal

from emul import *
import time

headless('vi')

ESC = b'\x1b'
mm, home = start('vi', [('a.txt', "one two three\nfour five\nsix\n")])
row = lambda nn: lines(mm)[nn]
fname = os.path.join(home, 'a.txt')

mm.keys(b'x')
check('vi: x deletes a character', row(1) == 'ne two three', mm)
mm.keys(b'u')
check('vi: u undoes', row(1) == 'one two three', mm)

# undo and redo, mixed, with counts and a change made after a partial redo
seq = [(b'x', 'ne two three'), (b'dw', 'two three'), (b'ihello ' + ESC, 'hello two three'),
       (b'u', 'two three'), (b'u', 'ne two three'), (b'\x12', 'two three'), (b'\x12', 'hello two three'),
       (b'\x12', 'hello two three'), (b'u', 'two three'), (b'u', 'ne two three'), (b'u', 'one two three'),
       (b'\x12', 'ne two three'), (b'u', 'one two three'), (b'\x12', 'ne two three'), (b'\x12', 'two three'),
       (b'A!' + ESC, 'two three!'), (b'u', 'two three'), (b'u', 'ne two three'), (b'\x12', 'two three'),
       (b'\x12', 'two three!'), (b'2u', 'ne two three'), (b'2\x12', 'two three!'), (b'3u', 'one two three'),
       (b'3\x12', 'two three!')]
for kk, want in seq:
    mm.keys(kk)
    check('vi: undo/redo %r gives %r' % (kk, want), row(1) == want, mm)
mm.keys(b'3u')

mm.keys(b'A')
check('vi: the mode line shows insert mode', ' INSERT ' in row(22), mm)
mm.keys(b'ab\x1bODcd' + ESC)
check('vi: esc removes it from the mode line', 'INSERT' not in row(22), mm)
check('vi: a cursor key in insert mode splits the undo', row(1) == 'one two threeacdb', mm)
mm.keys(b'u')
check('vi: u undoes the text typed after the cursor key', row(1) == 'one two threeab', mm)
mm.keys(b'u')
check('vi: u undoes the text before it', row(1) == 'one two three', mm)

mm.keys(b'ix' + ESC + b'x')
check('vi: esc then x at once leaves insert mode then deletes', row(1) == 'one two three', mm)

mm.keys(b':')
check('vi: : prompts', ml(mm).startswith(':'), mm)
mm.keys(ESC)
check('vi: esc aborts the : prompt', not ml(mm).startswith(':') and row(1) == 'one two three', mm)
mm.keys(b':2\r')
check('vi: :2 goes to line 2', mm.cursor[0] == 2, mm)
mm.keys(b':s/five/5/\r')
check('vi: :s substitutes', row(2) == 'four 5', mm)
mm.keys(b':forward-line\r')
check('vi: a : command which is not vi runs the ME command', mm.cursor[0] == 3, mm)
mm.keys(b':nosuchcmd\r')
check('vi: an unknown : command is reported', 'E492' in ml(mm), mm)

mm.keys(b'gg/thr\r')
check('vi: / searches', mm.cursor == (1, 8), mm)
mm.keys(b'n')
check('vi: n wraps round', mm.cursor == (1, 8) and 'BOTTOM' in ml(mm), mm)

mm.keys(b'vjd')
check('vi: v j d deletes the visual selection', row(1) == 'one two' and row(2) == 'six', mm)
mm.keys(b'u')
mm.keys(b'ggVj:')
check('vi: : in visual mode gives the range', ml(mm).endswith("'<,'>"), mm)
mm.keys(b's/^/#/\r')
check('vi: :\'<,\'>s acts on the visual lines', row(1) == '#one two three' and row(2) == '#four 5' and row(3) == 'six', mm)
mm.keys(b'u')
mm.keys(b'Vy')
check('vi: V y leaves visual mode', 'VISUAL' not in ml(mm), mm)

mm.keys(b'\x18\x06')
check('vi: C-x C-f in normal mode is ME\'s find-file', 'find-file' in ml(mm), mm)
mm.keys(ESC)

mm.keys(b':w\r')
check('vi: :w saves', open(fname).read() == 'one two three\nfour 5\nsix\n', mm)
mm.keys(b':e new.txt\r')
mm.keys(b'ihello' + ESC + b'0x')
check('vi: a file opened with :e has vi', row(1) == 'ello' and 'new.txt' in row(22), mm)
mm.keys(b':bp\r')
check('vi: :bp goes back', row(1) == 'one two three', mm)
finish(mm, home)

# buffer numbers, three files on the command line
mm, home = start('vi', [('a.txt', "aaa\n"), ('b.txt', "bbb\n"), ('c.txt', "1\n2\n3\n4\n5\n6\n")], nargs=3)
def val(expr):
    mm.keys(b':ml-write &spr "[%s]" ' + expr.encode() + b'\r')
    return ml(mm).split('[')[1].split(']')[0] if '[' in ml(mm) else ml(mm)
def onDisk(name, content, ahead):
    pp = os.path.join(home, name)
    open(pp, 'w').write(content)
    tt = time.time() + ahead
    os.utime(pp, (tt, tt))
bname = lambda: val('$buffer-bname')
lsRow = lambda name: ([ll for ll in lines(mm) if ll[18:].split(' ')[0] == name] + [''])[0]

mm.keys(b':ls\r')
check('vi: :ls numbers the files in order', lsRow('a.txt')[:9] == '@    1 % ' and lsRow('b.txt')[:7] == '@    2 '
      and lsRow('c.txt')[:7] == '     3 ', mm)
check('vi: :ls does not number *...* buffers', lsRow('*scratch*')[:9] == '         ', mm)
mm.keys(b':b 3\r')
check('vi: :b 3', bname() == 'c.txt', mm)
mm.keys(b':b 2\r\x1e')
check('vi: C-^ goes to the alternate buffer', bname() == 'c.txt', mm)
mm.keys(b'1\x1e')
check('vi: 1 C-^ goes to buffer 1', bname() == 'a.txt', mm)
mm.keys(b':b\r')
check('vi: :b alone does nothing', bname() == 'a.txt' and val('&exi ":*new*:"') == '0', mm)
mm.keys(b':b c.t\r')
check('vi: :b with part of a name', bname() == 'c.txt', mm)
mm.keys(b':b .txt\r')
check('vi: :b with an ambiguous part is E93', 'E93' in ml(mm), mm)
mm.keys(b':b 9\r')
check('vi: :b with no such number is E86', 'E86' in ml(mm), mm)
mm.keys(b':e #\r')
check('vi: :e # goes to the alternate buffer', bname() == 'a.txt', mm)
mm.keys(b':bn\r')
check('vi: :bn goes to the next number', bname() == 'b.txt', mm)
mm.keys(b':bn\r:bn\r')
check('vi: :bn wraps round', bname() == 'a.txt', mm)
mm.keys(b':bp\r')
check('vi: :bp wraps round', bname() == 'c.txt', mm)

mm.keys(b'4G:bd\r')
check('vi: :bd hides the buffer', bname() != 'c.txt' and val('&nbmod "c.txt" "hide"') == '1', mm)
mm.keys(b':ls\r')
check('vi: :ls leaves out a deleted buffer', lsRow('c.txt') == '', mm)
mm.keys(b':ls!\r')
check('vi: :ls! shows it with u', lsRow('c.txt')[4:8] == ' 3u#', mm)
mm.keys(b'\x18oG\r')
check('vi: return in the numbered list selects the buffer', bname() == 'c.txt' and val('&bmod "hide"') == '0', mm)
check('vi: the deleted buffer keeps its line', val('$window-line') == '4', mm)
mm.keys(b':bd\r')
onDisk('c.txt', "one\ntwo\nthree\nfour\nfive\n", 5)
mm.keys(b':b 3\r')
check('vi: a deleted buffer is read again if its file changed', val('&cat &cat $window-line " " @wl') == '4 four'
      and val(':vi-no') == '3', mm)
mm.keys(b':b 1\r')
onDisk('c.txt', "x\ny\n", 10)
mm.keys(b':b 3\r')
check('vi: going to a changed buffer asks to reload it', 'reload' in ml(mm), mm)
mm.keys(b'y')
check('vi: the reload keeps the number, the cursor moves into the file', val('&cat &cat &cat $window-line " " @wl :vi-no') == '2 y3', mm)

mm.keys(b':b 1\rx:bd\r')
check('vi: :bd of a modified buffer is E89', 'E89' in ml(mm) and bname() == 'a.txt', mm)
mm.keys(b':bd!\r')
check('vi: :bd! hides it unchanged', val('&cat &nbmod "a.txt" "hide" &nbmod "a.txt" "edit"') == '10', mm)
mm.keys(b'\x18\x06a.txt\r')
check('vi: C-x C-f of a deleted buffer\'s file shows it again', bname() == 'a.txt' and val('&cat &bmod "hide" :vi-no') == '01'
      and lines(mm)[1] == 'aaa', mm)
mm.keys(b':e d.txt\r')
check('vi: a new buffer gets the next number', val(':vi-no') == '4', mm)
mm.keys(b':bw\r:e d.txt\r')
check('vi: :bw forgets the buffer, its number is not reused', val(':vi-no') == '5', mm)
mm.keys(b':set-variable .vi-input.zz 5\r')
check('vi: an ME command starting with a vi one runs (set-variable)', val('.vi-input.zz') == '5', mm)
finish(mm, home)

done()
