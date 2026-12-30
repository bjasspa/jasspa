# Tests the check and run commands of the hooks with the real tools, see README.md. Run by run.sh tools [-v] [mode ...]
# Opens each file listed in tools/cases.txt in a terminal, presses the keys and then uses next-error on the output.
import concurrent.futures, fcntl, os, pty, re, select, shutil, signal, struct, sys, tempfile, termios, time

here = os.path.dirname(os.path.abspath(__file__))
root = os.path.dirname(os.path.dirname(here))
LIMIT = int(os.environ.get("HKT_LIMIT", 120))


class Editor:
    def __init__(self, path, buffer, work):
        self.out = os.path.join(work, 'user', '')
        os.mkdir(self.out)
        with open(self.out + 'hktest.erf', 'w') as f:
            f.write('"user-name" = "HK Test"\n"setup-file" = "hktest"\n')
        shutil.copy(os.path.join(here, 'tools.emf'), self.out + 'hktest.emf')
        env = dict(os.environ, MENAME='hktest', TERM='xterm', MEUSERPATH=self.out, TMPDIR=work,
                   MEPATH=self.out + ':' + root + '/macros', HKT_OUT=self.out, HKT_BUFFER=buffer)
        self.pid, self.fd = pty.fork()
        if self.pid == 0:
            try:
                fcntl.ioctl(0, termios.TIOCSWINSZ, struct.pack('HHHH', 40, 250, 0, 0))
                os.chdir(os.path.dirname(path))
                os.execve(os.environ['MEC'], [os.environ['MEC'], os.path.basename(path)], env)
            finally:
                os._exit(127)
        self.wait(1)

    def wait(self, seconds):
        end = time.time() + seconds
        while time.time() < end:
            if select.select([self.fd], [], [], .05)[0]:
                try:
                    os.read(self.fd, 65536)
                except OSError:
                    return

    def keys(self, text, seconds=.3):
        try:
            os.write(self.fd, text.encode())
        except OSError:
            return
        self.wait(seconds)

    def report(self):
        """The output of the tool and the current file:line"""
        got = []
        for name in 'pos', 'out':
            if os.path.exists(self.out + name):
                os.remove(self.out + name)
        self.keys('\x1b[15~')
        for name in 'out', 'pos':
            end = time.time() + 5
            while not os.path.exists(self.out + name) and name == 'pos' and time.time() < end:
                self.wait(.1)
            try:
                with open(self.out + name, encoding='utf-8', errors='replace') as f:
                    got.append(f.read())
            except OSError:
                got.append('')
        return got[0], got[1].split('\n')[0]

    def close(self):
        # mec ignores SIGTERM
        os.kill(self.pid, signal.SIGKILL)
        os.waitpid(self.pid, 0)
        os.close(self.fd)


def run(case):
    mode, key, name, programs, *want = case
    missing = [p for p in programs.split(',') if not shutil.which(p)]
    if missing:
        return 'SKIP', '%s not found' % missing[0], ''
    with tempfile.TemporaryDirectory() as work:
        work = os.path.realpath(work)
        base = os.path.join(work, mode, '')
        shutil.copytree(os.path.join(here, 'tools', mode), base)
        # file-format changes the buffer of the file, the others have one for their output
        buffer = os.path.basename(name) if key == 'f' else '*%s-%s*' % (mode, {'l': 'lint', 'x': 'exec'}[key])
        ed = Editor(base + name, buffer, work)
        try:
            ed.keys('\x03' + key, .7)
            if key == 'x':
                # the arguments of these come before the file name
                ed.keys('\r' if mode in ('less', 'scss', 'typst') else 'a\r')
            end = time.time() + LIMIT
            while True:
                out, pos = ed.report()
                if pos if key == 'f' else '[EXIT ' in out:
                    break
                if time.time() > end:
                    return 'FAIL', 'the command did not finish', out
                ed.wait(.5)
            if key == 'f':
                # the buffer must be as the .want file, or not have changed when there is none
                file = os.path.join(here, 'tools', mode, name)
                changed = os.path.exists(file + '.want')
                with open(file + '.want' if changed else file, encoding='utf-8') as f:
                    if out != f.read():
                        return 'FAIL', 'the buffer ' + ('is not as expected' if changed else 'has changed'), out
            for w in want:
                if w == '-':
                    continue
                text = w.lstrip('!').replace('_', ' ')
                if ':' not in w:
                    if (text in out.split('\n', 2)[-1]) == w.startswith('!'):
                        return 'FAIL', '"%s" is %sin the output' % (text, '' if w[0] == '!' else 'not '), out
                    continue
                ed.keys('\x18`', .7)
                pos = ed.report()[1]
                if pos != base + w:
                    return 'FAIL', 'next-error went to %s, not %s' % (pos.replace(base, ''), w), out
        finally:
            ed.close()
    return 'PASS', ' '.join(w for w in want if ':' in w), out


def main():
    args = sys.argv[1:]
    verbose = '-v' in args
    modes = [a for a in args if a != '-v']
    with open(os.path.join(here, 'tools', 'cases.txt')) as f:
        cases = [l.split() for l in f if l.strip() and l[0] != '#']
    unknown = set(modes) - {c[0] for c in cases}
    if unknown:
        sys.exit('no tools test for: ' + ' '.join(sorted(unknown)))
    cases = [c for c in cases if not modes or c[0] in modes]
    count = dict(PASS=0, FAIL=0, SKIP=0)
    print('== tools', flush=True)
    with concurrent.futures.ThreadPoolExecutor(4) as pool:
        for c, (state, text, out) in zip(cases, pool.map(run, cases)):
            count[state] += 1
            if state != 'PASS' or verbose:
                print('   %s %s C-c %s %s: %s' % (state, c[0], c[1], c[2], text), flush=True)
            if state == 'FAIL' and verbose:
                print(re.sub('(?m)^', '        | ', out.rstrip()), flush=True)
    print('== %(PASS)d passed, %(FAIL)d failed, %(SKIP)d skipped' % count, flush=True)
    return 1 if count['FAIL'] else 0 if count['PASS'] else 2


sys.exit(main())
