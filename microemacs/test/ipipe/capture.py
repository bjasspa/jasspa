"""Capture claude rendering a made-up session, for the claude replay streams.

usage: capture.py fullscreen|classic OUT [--rows N] [--cols N] [--pgups N]

claude is run in a throwaway HOME and CLAUDE_CONFIG_DIR holding only a trusted project folder and a
session transcript of neutral text written here, so nothing of the user's own sessions, settings or
login is involved. It resumes that session in a pty with TERM=ansi, waits for it to draw, presses page
up --pgups times (writing '\\n@@PGUP@@\\n' into OUT before each, see mkstreams.py) and records every
byte claude writes. claude is not logged in, it can still display a session. The finished stream is
checked for the user's name, home and host, which must not appear."""
import os, sys, pty, select, struct, fcntl, termios, signal, json, uuid, re, time, tempfile, shutil, socket

def para(*lines):
    return '\n'.join(lines)

# the conversation: plain prose plus the markdown forms claude renders differently
TURNS = [
    ('How should I lay out a small vegetable garden on a sunny 4 by 6 metre plot?',
     para('A 4 by 6 metre plot is a good size for a beginner. Here is a layout that keeps everything in reach.',
          '',
          '## Beds',
          '',
          '- Make three beds, each 1.2 metres wide and 4 metres long, running north to south.',
          '- Leave 40 centimetre paths between them so you can kneel without stepping on the soil.',
          '- Put the tallest crops, such as beans and tomatoes, at the north end so they do not shade the rest.',
          '',
          '## What to plant first',
          '',
          '1. **Salad leaves**: quick to grow and forgiving, you can sow a row every two weeks.',
          '2. **Radishes**: ready in about four weeks, useful for marking slower rows.',
          '3. **Courgettes**: one or two plants are plenty, they spread to a metre or more.',
          '',
          'Keep a notebook of what went where, it makes next year\'s rotation much easier.')),
    ('What is a simple rotation plan for three beds?',
     para('A three year rotation moves each group of crops one bed along every year:',
          '',
          '| Year | Bed A | Bed B | Bed C |',
          '|------|-------|-------|-------|',
          '| 1 | Legumes | Brassicas | Roots |',
          '| 2 | Brassicas | Roots | Legumes |',
          '| 3 | Roots | Legumes | Brassicas |',
          '',
          'Legumes such as peas and beans leave nitrogen in the soil, which the leafy brassicas that follow',
          'them can use. Roots like carrots and parsnips prefer soil that was not freshly manured, so they',
          'come last. Potatoes can join the roots group, or have a fourth bed if you grow a lot of them.')),
    ('Can you write me a tiny script that tells me which bed each group is in for a given year?',
     para('Here is a short Python function:',
          '',
          '```python',
          'GROUPS = ["Legumes", "Brassicas", "Roots"]',
          'BEDS = ["A", "B", "C"]',
          '',
          'def layout(year):',
          '    """Return the bed for each group in the given year, year 1 being the first."""',
          '    shift = (year - 1) % len(BEDS)',
          '    return {group: BEDS[(i - shift) % len(BEDS)] for i, group in enumerate(GROUPS)}',
          '',
          'for year in range(1, 4):',
          '    print(year, layout(year))',
          '```',
          '',
          'Running it prints the same plan as the table above, one line per year.')),
    ('Run it so I can see the output.',
     None),
    ('How often should I water in summer?',
     para('Water deeply and less often rather than a little every day. As a rough guide:',
          '',
          '- **Seedlings**: keep the surface moist, a light watering each morning in dry spells.',
          '- **Established plants**: about 2 to 3 centimetres of water a week, given in one or two sessions.',
          '- **Containers**: check daily, they dry out far faster than beds.',
          '',
          'Water at the base of the plants early in the morning, wet leaves overnight encourage mildew. A',
          'layer of mulch, such as straw or compost, keeps the moisture in and the weeds down.',
          '',
          '> Push a finger into the soil up to the second knuckle. If it is dry at the tip, water.',
          '',
          'If you are away for a week, group pots together in the shade and give everything a thorough soak',
          'the evening before you leave.')),
    ('Thanks, that is plenty to get started.',
     para('Good luck with the garden. Start small, note what works, and expand the beds next year if you',
          'find you have the time. Enjoy the first harvest!')),
]
TOOL_OUTPUT = ("1 {'Legumes': 'A', 'Brassicas': 'B', 'Roots': 'C'}\n"
               "2 {'Legumes': 'C', 'Brassicas': 'A', 'Roots': 'B'}\n"
               "3 {'Legumes': 'B', 'Brassicas': 'C', 'Roots': 'A'}")

def transcript(sid, cwd, version):
    """The session as claude's jsonl transcript lines."""
    lines, parent, t = [], None, time.time() - 3600
    def stamp():
        nonlocal t
        t += 30
        return time.strftime('%Y-%m-%dT%H:%M:%S.000Z', time.gmtime(t))
    def add(kind, message, **extra):
        nonlocal parent
        u = str(uuid.uuid4())
        rec = {'parentUuid': parent, 'isSidechain': False, 'type': kind, 'message': message, 'uuid': u,
               'timestamp': stamp(), 'userType': 'external', 'cwd': cwd, 'sessionId': sid, 'version': version}
        rec.update(extra)
        lines.append(rec)
        parent = u
    def assistant(content):
        add('assistant', {'model': 'claude-sonnet-5-5', 'id': 'msg_' + uuid.uuid4().hex[:24], 'type': 'message',
                          'role': 'assistant', 'content': content, 'stop_reason': 'end_turn', 'stop_sequence': None,
                          'usage': {'input_tokens': 10, 'output_tokens': 100}})
    for question, answer in TURNS:
        add('user', {'role': 'user', 'content': question})
        if answer is not None:
            assistant([{'type': 'text', 'text': answer}])
            continue
        tid = 'toolu_' + uuid.uuid4().hex[:24]
        assistant([{'type': 'tool_use', 'id': tid, 'name': 'Bash',
                    'input': {'command': 'python3 rotation.py', 'description': 'Run the rotation script'}}])
        add('user', {'role': 'user', 'content': [{'type': 'tool_result', 'tool_use_id': tid, 'content': TOOL_OUTPUT}]},
            toolUseResult={'stdout': TOOL_OUTPUT, 'stderr': '', 'interrupted': False, 'isImage': False})
        assistant([{'type': 'text', 'text': 'The script prints each year with the bed for every group, matching the table.'}])
    lines.append({'type': 'ai-title', 'aiTitle': 'Planning a vegetable garden', 'sessionId': sid})
    return '\n'.join(json.dumps(l) for l in lines) + '\n'

def claude_path():
    for d in os.environ.get('PATH', '').split(':'):
        p = os.path.join(d, 'claude')
        if os.access(p, os.X_OK):
            return os.path.realpath(p)
    sys.exit('claude not found on PATH')

def capture(mode, out, rows=24, cols=80, pgups=3):
    exe = claude_path()
    version = os.path.basename(exe) if re.match(r'\d+\.\d+', os.path.basename(exe)) else '2.0.0'
    top = tempfile.mkdtemp(prefix='ipipe-capture-')
    try:
        home, config, cwd = (os.path.join(top, n) for n in ('home', 'config', 'garden'))
        for p in (home, config, cwd):
            os.makedirs(p)
        sid = str(uuid.uuid4())
        json.dump({'hasCompletedOnboarding': True, 'lastOnboardingVersion': version, 'numStartups': 5,
                   'projects': {cwd: {'hasTrustDialogAccepted': True}}},
                  open(os.path.join(config, '.claude.json'), 'w'))
        json.dump({'theme': 'dark'}, open(os.path.join(config, 'settings.json'), 'w'))
        proj = os.path.join(config, 'projects', re.sub(r'[^A-Za-z0-9]', '-', cwd))
        os.makedirs(proj)
        open(os.path.join(proj, sid + '.jsonl'), 'w').write(transcript(sid, cwd, version))
        env = {k: v for k, v in os.environ.items()
               if not k.startswith(('CLAUDE', 'ANTHROPIC')) and k not in ('HOME', 'USER', 'LOGNAME', 'MAIL')}
        env.update(HOME=home, USER='user', LOGNAME='user', CLAUDE_CONFIG_DIR=config, TERM='ansi',
                   PWD=cwd, DISABLE_AUTOUPDATER='1')
        env['CLAUDE_CODE_NO_FLICKER' if mode == 'fullscreen' else 'CLAUDE_CODE_DISABLE_ALTERNATE_SCREEN'] = '1'
        pid, fd = pty.fork()
        if pid == 0:
            os.chdir(cwd)
            os.execve(exe, [exe, '--resume', sid], env)
        fcntl.ioctl(fd, termios.TIOCSWINSZ, struct.pack('HHHH', rows, cols, 0, 0))
        data = bytearray()
        def pump(secs):
            end = time.time() + secs
            while time.time() < end:
                if select.select([fd], [], [], 0.1)[0]:
                    try:
                        d = os.read(fd, 65536)
                    except OSError:
                        return
                    data.extend(d)
                    # answer the queries a terminal would, claude waits for them
                    if b'\x1b[6n' in d:
                        os.write(fd, b'\x1b[1;1R')
                    if b'\x1b[c' in d:
                        os.write(fd, b'\x1b[?1;2c')
        pump(12)
        for _ in range(pgups):
            data.extend(b'\n@@PGUP@@\n')
            os.write(fd, b'\x1b[5~')
            pump(3)
        os.write(fd, b'\x03'); pump(1)
        os.write(fd, b'\x03'); pump(2)
        try:
            os.kill(pid, signal.SIGKILL)
        except OSError:
            pass
        open(out, 'wb').write(data)
    finally:
        shutil.rmtree(top, ignore_errors=True)
    # the stream must not identify the user, their machine or their files
    text = bytes(data).decode('utf-8', 'replace')
    who = os.environ.get('USER') or os.path.basename(os.path.expanduser('~'))
    leaks = [w for w in {who, os.path.expanduser('~'), socket.gethostname()} if w and w in text]
    print(f'{out}: {len(data)} bytes' + (f', CONTAINS {leaks}' if leaks else ', no user, home or host found'))
    return not leaks

if __name__ == '__main__':
    a, opts = [], {'--rows': 24, '--cols': 80, '--pgups': 3}
    argv = sys.argv[1:]
    while argv:
        x = argv.pop(0)
        if x in opts:
            opts[x] = int(argv.pop(0))
        else:
            a.append(x)
    if len(a) != 2 or a[0] not in ('fullscreen', 'classic'):
        sys.exit(__doc__)
    sys.exit(0 if capture(a[0], a[1], opts['--rows'], opts['--cols'], opts['--pgups']) else 1)
