"""Minimal reference VT/xterm screen model for checking ME's ipipe emulation, see replay.py.
Text only: SGR is ignored, ME reduces colour to semantic schemes which are not compared."""
import re, unicodedata
DEC = {95: ' ', 96: '◆', 97: '▒', 98: '␉', 99: '␌', 100: '␍', 101: '␊', 102: '°', 103: '±', 104: '␤', 105: '␋', 106: '┘', 107: '┐', 108: '┌', 109: '└', 110: '┼', 111: '⎺', 112: '⎻', 113: '─', 114: '⎼', 115: '⎽', 116: '├', 117: '┤', 118: '┴', 119: '┬', 120: '│', 121: '≤', 122: '≥', 123: 'π', 124: '≠', 125: '£', 126: '·'}

def cwidth(ch):
    o = ord(ch)
    if o < 0x20:
        return 0
    if unicodedata.combining(ch) or unicodedata.category(ch) in ('Mn', 'Me', 'Cf'):
        return 0
    if unicodedata.east_asian_width(ch) in ('W', 'F'):
        return 2
    return 1

class Screen:
    def __init__(self, rows, cols):
        self.rows, self.cols = rows, cols
        self.g = [[' '] * cols for _ in range(rows)]
        self.r = self.c = 0
        self.top, self.bot = 0, rows - 1
        self.wrapPend = False
        self.autowrap = True
        self.saved = (0, 0)
        self.history = []
        self.alt = None             # (main grid, saved cursor) while the alternate screen is shown
        self.tabs = set(range(0, cols, 8))
        self.g0 = self.g1 = False   # DEC graphics designated
        self.so = False
        self.last = None
        self.insert = False

    def blank(self):
        return [' '] * self.cols

    def scroll_up(self, top, bot, n, hist=False):
        for _ in range(min(n, bot - top + 1)):
            line = self.g.pop(top)
            if hist and top == 0 and bot == self.rows - 1 and self.alt is None:
                self.history.append(line)
            self.g.insert(bot, self.blank())

    def scroll_down(self, top, bot, n):
        for _ in range(min(n, bot - top + 1)):
            self.g.pop(bot)
            self.g.insert(top, self.blank())

    def index(self):
        if self.r == self.bot:
            self.scroll_up(self.top, self.bot, 1, True)
        elif self.r < self.rows - 1:
            self.r += 1

    def rindex(self):
        if self.r == self.top:
            self.scroll_down(self.top, self.bot, 1)
        elif self.r > 0:
            self.r -= 1

    def put(self, ch):
        if ' ' <= ch <= '~' and 0x5f <= ord(ch) and (self.g1 if self.so else self.g0):
            ch = DEC[ord(ch)]
        w = cwidth(ch)
        if w:
            self.last = ch
        if w == 0:
            if ord(ch) >= 0x20 and self.c > 0:
                self.g[self.r][self.c - 1] += ch
            return
        if self.wrapPend and self.autowrap:
            self.c = 0
            self.index()
        self.wrapPend = False
        if self.c + w > self.cols:
            if not self.autowrap:
                self.c = self.cols - w
            else:
                self.c = 0
                self.index()
        if self.insert:
            row = self.g[self.r]
            for _ in range(w): row.insert(self.c, ' ')
            del row[self.cols:]
        self.g[self.r][self.c] = ch
        if w == 2:
            self.g[self.r][self.c + 1] = ''
        if self.c + w >= self.cols:
            self.c = self.cols - 1
            self.wrapPend = True
        else:
            self.c += w

    def soft_reset(self):
        self.top, self.bot = 0, self.rows - 1
        self.saved = (0, 0)
        self.g0 = self.g1 = self.so = False
        self.insert = False

    def csi(self, priv, params, final, inter=''):
        ps = [int(p) if p.isdigit() else 0 for p in re.split('[;:]', params)] if params else []
        p0 = ps[0] if ps else 0
        n = max(p0, 1)
        self.wrapPend = False
        if inter or (priv and priv in '<=>'):
            if inter == '!' and final == 'p':
                self.soft_reset()
            return
        if priv:
            if priv == '?' and final in 'hl':
                for p in ps:
                    if p == 7:
                        self.autowrap = (final == 'h')
                    elif p in (47, 1047, 1049):
                        if final == 'h' and self.alt is None:
                            self.alt = (self.g, (self.r, self.c))
                            self.g = [self.blank() for _ in range(self.rows)]
                        elif final == 'l' and self.alt is not None:
                            self.g, rc = self.alt
                            self.alt = None
                            if p == 1049:
                                self.r, self.c = rc
                    elif p == 1048:
                        if final == 'h': self.saved = (self.r, self.c)
                        else: self.r, self.c = self.saved
            return
        if final == 'A':
            self.r = max(self.r - n, 0)
        elif final in 'Be':
            self.r = min(self.r + n, self.rows - 1)
        elif final in 'Ca':
            self.c = min(self.c + n, self.cols - 1)
        elif final == 'D':
            self.c = max(self.c - n, 0)
        elif final == 'E':
            self.r = min(self.r + n, self.rows - 1); self.c = 0
        elif final == 'F':
            self.r = max(self.r - n, 0); self.c = 0
        elif final in 'G`':
            self.c = min(n - 1, self.cols - 1)
        elif final == 'd':
            self.r = min(n - 1, self.rows - 1)
        elif final in 'Hf':
            r = ps[0] if len(ps) > 0 and ps[0] else 1
            c = ps[1] if len(ps) > 1 and ps[1] else 1
            self.r, self.c = min(r, self.rows) - 1, min(c, self.cols) - 1
        elif final == 'J':
            if p0 == 0:
                self.g[self.r][self.c:] = [' '] * (self.cols - self.c)
                for i in range(self.r + 1, self.rows): self.g[i] = self.blank()
            elif p0 == 1:
                self.g[self.r][:self.c + 1] = [' '] * (self.c + 1)
                for i in range(0, self.r): self.g[i] = self.blank()
            elif p0 == 2:
                for i in range(self.rows): self.g[i] = self.blank()
        elif final == 'K':
            if p0 == 0:
                self.g[self.r][self.c:] = [' '] * (self.cols - self.c)
            elif p0 == 1:
                self.g[self.r][:self.c + 1] = [' '] * (self.c + 1)
            elif p0 == 2:
                self.g[self.r] = self.blank()
        elif final == 'X':
            for i in range(self.c, min(self.c + n, self.cols)): self.g[self.r][i] = ' '
        elif final == 'P':
            row = self.g[self.r]
            del row[self.c:self.c + n]
            row.extend([' '] * (self.cols - len(row)))
        elif final == '@':
            row = self.g[self.r]
            for _ in range(min(n, self.cols - self.c)): row.insert(self.c, ' ')
            del row[self.cols:]
        elif final == 'L':
            if self.top <= self.r <= self.bot:
                self.scroll_down(self.r, self.bot, n); self.c = 0
        elif final == 'M':
            if self.top <= self.r <= self.bot:
                self.scroll_up(self.r, self.bot, n); self.c = 0
        elif final == 'S':
            self.scroll_up(self.top, self.bot, n, True)
        elif final == 'T':
            if len(ps) <= 1:
                self.scroll_down(self.top, self.bot, n)
        elif final == 'b':
            if self.last:
                for _ in range(n): self.put(self.last)
        elif final in 'IZ':
            for _ in range(n):
                if final == 'I':
                    nxt = [x for x in sorted(self.tabs) if x > self.c]
                    self.c = nxt[0] if nxt and nxt[0] < self.cols else self.cols - 1
                else:
                    prv = [x for x in sorted(self.tabs) if x < self.c]
                    self.c = prv[-1] if prv else 0
        elif final == 'g':
            if p0 == 3: self.tabs = set()
            elif p0 == 0: self.tabs.discard(self.c)
        elif final in 'hl' and p0 == 4:
            self.insert = (final == 'h')
        elif final == 'r':
            t = ps[0] if len(ps) > 0 and ps[0] else 1
            b = ps[1] if len(ps) > 1 and ps[1] else self.rows
            b = min(b, self.rows)
            if t < b:
                self.top, self.bot = t - 1, b - 1
                self.r = self.c = 0

    def feed(self, data):
        s = data.decode('utf-8', 'replace')
        i, L = 0, len(s)
        while i < L:
            ch = s[i]
            if ch == '\x1b':
                if i + 1 >= L:
                    break
                nx = s[i + 1]
                if nx == '[':
                    m = re.compile(r'([?<>=]?)([\d;:]*)([ -/]*)([@-~])').match(s, i + 2)
                    if m:
                        self.csi(m.group(1), m.group(2), m.group(4), m.group(3)[-1:] if m.group(3) else '')
                        i = m.end(); continue
                    i += 2; continue
                if nx in ']P_^X':
                    j = i + 2
                    while j < L and s[j] != '\x07' and not (s[j] == '\x1b' and j + 1 < L and s[j + 1] == '\\'):
                        j += 1
                    i = j + (1 if j < L and s[j] == '\x07' else 2); continue
                if nx in '()':
                    if i + 2 < L:
                        if nx == '(': self.g0 = (s[i + 2] == '0')
                        else: self.g1 = (s[i + 2] == '0')
                    i += 3; continue
                if ' ' <= nx <= '/':
                    i += 3; continue
                self.wrapPend = False
                if nx == '7': self.saved = (self.r, self.c)
                elif nx == '8': self.r, self.c = self.saved
                elif nx == 'D': self.index()
                elif nx == 'E': self.c = 0; self.index()
                elif nx == 'M': self.rindex()
                elif nx == 'H': self.tabs.add(self.c)
                elif nx == 'c':
                    self.__init__(self.rows, self.cols)
                i += 2; continue
            o = ord(ch)
            if o < 0x20 or o == 0x7f:
                if ch == '\r': self.c = 0; self.wrapPend = False
                elif ch in '\n\x0b\x0c': self.wrapPend = False; self.index()
                elif ch == '\b':
                    self.wrapPend = False
                    if self.c > 0: self.c -= 1
                elif ch == '\t':
                    nxt = [x for x in sorted(self.tabs) if x > self.c]
                    self.c = nxt[0] if nxt and nxt[0] < self.cols - 1 else self.cols - 1
                elif ch == '\x0e': self.so = True
                elif ch == '\x0f': self.so = False
                i += 1; continue
            self.put(ch)
            i += 1

    def lines(self):
        return [''.join(r).rstrip() for r in self.g]
