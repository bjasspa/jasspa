"""ipipe tests which need more than a screen comparison. usage: special.py MEC

  altexit  a process exiting in the alternate screen leaves it narrowed out, removing the narrow
           gives the old text then the alternate screen
  undo     an alternate screen switch while another buffer with undo history is current leaves
           that buffer's undo alone (it used to crash undo), and undo mode cannot be enabled in a
           buffer with an active ipipe
  keypad   \\E[?1h/l set and clear bit 0x40 of $buffer-ipipe-flags and the ipipe-input key table
           follows it, DA and secondary DA are answered, using a python child on the pty
  modes    in a debug build only a genuinely unknown private mode gives "Don't cope"
"""
import os, sys, subprocess, re, tempfile, shutil

HERE = os.path.dirname(os.path.abspath(__file__))
MACROS = os.path.normpath(os.path.join(HERE, '..', '..', 'macros'))
E = '\x1b'

def mec_run(mec, d, emf, timeout=20):
    open(os.path.join(d, 'sp.emf'), 'w').write(emf)
    env = dict(os.environ, MEPATH=MACROS + ':' + d)
    timeout = os.environ.get('RP_TIMEOUT', str(timeout))
    r = subprocess.run(['bash', '-c', f'exec 3< <(exec sleep {timeout} 2>/dev/null); '
                        f'timeout -s KILL {timeout} {mec} -p "@./sp" <&3'],
                       env=env, capture_output=True, cwd=d)
    return (r.stdout + r.stderr).decode('utf-8', 'replace').replace('\r', '\n')

WAIT = '''define-macro sp-stop
  set-variable .start-up.wait 0
!emacro
'''

def check(name, ok, detail=''):
    print(f'{name}: {"PASS" if ok else "FAIL"}' + (f'  {detail}' if detail and not ok else ''))
    return ok

def altexit(mec, d):
    base = ''.join(f'L{i:02d} main {i}\r\n' for i in range(1, 31))
    open(os.path.join(d, 'in.raw'), 'wb').write(
        (base + f'{E}[?1049h{E}[H{E}[2J{E}[1;1Halt one{E}[2;1Halt two{E}[3;1H').encode())
    msg = mec_run(mec, d, WAIT + f'''define-macro start-up
  0x100a ipipe-shell-command "stty -opost -echo; cat {d}/in.raw" "*t1*"
  set-variable .wait 1
  2000 create-callback sp-stop
  0 command-wait
  find-buffer "*t1*"
  -2 ml-write &cat "NARROW-BEFORE=" &bmod "narrow"
  1 narrow-buffer
  -2 ml-write &cat "NARROW-AFTER=" &bmod "narrow"
  0 write-buffer "{d}/t1.txt"
  4 exit-emacs 0
!emacro
''')
    if not os.path.exists(f'{d}/t1.txt'):
        return check('altexit', False, msg[-300:])
    lines = [l.rstrip() for l in re.sub('\x03.', '', open(f'{d}/t1.txt', encoding='utf-8').read()).split('\n')]
    main = [l for l in lines if l.startswith('L')]
    order = lines.index('L30 main 30') < lines.index('alt one') < lines.index('alt two') < lines.index('[EXIT 0]') \
        if all(x in lines for x in ('L30 main 30', 'alt one', 'alt two', '[EXIT 0]')) else False
    return check('altexit', 'NARROW-BEFORE=1' in msg and 'NARROW-AFTER=0' in msg and len(main) == 30 and order,
                 f'narrow messages {re.findall("NARROW-[A-Z]*=.", msg)} main lines {len(main)} order {order}')

def undo(mec, d):
    base = ''.join(f'L{i:02d} main {i}\r\n' for i in range(1, 31))
    open(os.path.join(d, 'in.raw'), 'wb').write((base + f'{E}[?1049h{E}[H{E}[2Jalt{E}[?1049lafter').encode())
    msg = mec_run(mec, d, WAIT + f'''define-macro start-up
  find-buffer "*ut*"
  1 buffer-mode "undo"
  insert-string "hello"
  -2 undo
  0x100a ipipe-shell-command "stty -opost -echo; cat {d}/in.raw; sleep 30" "*t2*"
  set-variable .wait 1
  2000 create-callback sp-stop
  0 command-wait
  !force undo
  beginning-of-line
  set-mark
  end-of-line
  copy-region
  -2 ml-write &cat "AFTER-UNDO=[" &cat @y "]"
  find-buffer "*t2*"
  !force 1 buffer-mode "undo"
  -2 ml-write &cat "UNDO-ON=" &cat $status &cat " " &bmod "undo"
  !force ipipe-kill
  4 exit-emacs 0
!emacro
''')
    a = check('undo isolation', 'AFTER-UNDO=[]' in msg, msg[-300:])
    b = check('undo refused in ipipe', 'UNDO-ON=0 0' in msg, msg[-300:])
    return a and b

CHILD = r'''import os, tty, select
fd = 0
tty.setraw(fd)
def rd(t=2):
    b = b''
    while select.select([fd], [], [], t)[0]:
        b += os.read(fd, 100)
        t = 0.3
    return b
def out(s): os.write(1, s)
out(b'\x1b[?1h\x1b[c'); out(b'DA=' + repr(rd()).encode() + b'\r\n')
out(b'\x1b[>c'); out(b'DA2=' + repr(rd()).encode() + b'\r\n')
out(b'READY1\r\n'); out(b'KEY1=' + repr(rd(10)).encode() + b'\r\n')
out(b'\x1b[?1lREADY2\r\n'); out(b'KEY2=' + repr(rd(10)).encode() + b'\r\n')
'''

def keypad(mec, d):
    open(os.path.join(d, 'child.py'), 'w').write(CHILD)
    # kp-up is the full-immersion key table from ipipe-input in hkipipe.emf, 6 is up
    msg = mec_run(mec, d, WAIT + f'''define-macro kp-up
  ipipe-write &lget &cond &band 0x40 $buffer-ipipe-flags "|\\d|\\e[3~|\\t|\\r|\\e|\\eOA|\\eOB|\\eOC|\\eOD|\\e[5~|\\e[6~|\\eOH|\\eOF|\\e[2~|" "|\\d|\\e[3~|\\t|\\r|\\e|\\e[A|\\e[B|\\e[C|\\e[D|\\e[5~|\\e[6~|\\e[H|\\e[F|\\e[2~|" 6
!emacro
define-macro start-up
  0x100a ipipe-shell-command "python3 -I {d}/child.py; sleep 30" "*kp*"
  set-variable .wait 1
  3000 create-callback sp-stop
  0 command-wait
  find-buffer "*kp*"
  set-variable #l0 $buffer-ipipe-flags
  kp-up
  set-variable .wait 1
  1500 create-callback sp-stop
  0 command-wait
  set-variable #l1 $buffer-ipipe-flags
  kp-up
  set-variable .wait 1
  1500 create-callback sp-stop
  0 command-wait
  -2 ml-write &spr "FLAGS=%d %d" #l0 #l1
  0 write-buffer "{d}/kp.txt"
  !force ipipe-kill
  4 exit-emacs 0
!emacro
''')
    if not os.path.exists(f'{d}/kp.txt'):
        return check('keypad', False, msg[-300:])
    txt = re.sub('\x03.', '', open(f'{d}/kp.txt', encoding='utf-8').read())
    m = re.search(r'FLAGS=(\d+) (\d+)', msg)
    ok = []
    ok.append(check('keypad flag set/cleared', bool(m) and (int(m.group(1)) & 0x40) != 0 and (int(m.group(2)) & 0x40) == 0,
                    m.group(0) if m else msg[-200:]))
    ok.append(check('keypad keys', r"KEY1=b'\x1bOA'" in txt and r"KEY2=b'\x1b[A'" in txt, txt[-200:]))
    ok.append(check('DA replies', r"DA=b'\x1b[?1;2c'" in txt and r"DA2=b'\x1b[>1;10;0c'" in txt, txt[-200:]))
    return all(ok)

def modes(mec, d):
    open(os.path.join(d, 'in.raw'), 'wb').write(
        (f'{E}[H{E}[2Jhello{E}[?12l{E}[?12h{E}[?5h{E}[?5l{E}[?1034h{E}[?1034l{E}[?1015l{E}[?1016l{E}[?1077l').encode())
    msg = mec_run(mec, d, WAIT + f'''define-macro start-up
  0x100a ipipe-shell-command "stty -opost -echo; cat {d}/in.raw; sleep 30" "*t3*"
  set-variable .wait 1
  2000 create-callback sp-stop
  0 command-wait
  find-buffer "*t3*"
  !force ipipe-kill
  4 exit-emacs 0
!emacro
''')
    cope = [l for l in msg.split('\n') if 'cope' in l]
    if not cope:
        print('modes: SKIP  no "Don\'t cope" messages, not a debug build')
        return True
    return check('modes', cope == ["Don't cope with term code \\E[?1077l"], str(cope))

def main(mec):
    fails = 0
    for test in (altexit, undo, keypad, modes):
        d = tempfile.mkdtemp(prefix='ipipe-special-')
        try:
            fails += not test(mec, d)
        finally:
            shutil.rmtree(d, ignore_errors=True)
    return fails

if __name__ == '__main__':
    if len(sys.argv) != 2:
        sys.exit(__doc__)
    sys.exit(1 if main(sys.argv[1]) else 0)
