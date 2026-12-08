"""Write the replay test streams into DIR: synthetic streams for each feature and the captured claude
streams split at their page up markers. usage: mkstreams.py DIR"""
import os, sys

E = '\x1b'
H = f'{E}[H{E}[2J'     # ME's ipipe screen starts with its 3 header lines, short streams clear them

def fill(n, tag='L'):
    return ''.join(f'{tag}{i:02d} line {i} text\r\n' for i in range(1, n + 1))

base = fill(40)
draw = f'{E}[H{E}[2J{E}[1;1Halt top{E}[12;30Halt middle{E}[24;1Halt bottom{E}[5;7H'

STREAMS = {
    # scroll regions, scrolling, insert/delete line, index & reverse index
    'scroll': {
        'su_full': base + f'{E}[3S' + 'after',
        'sd_full': base + f'{E}[2T' + 'after',
        'il_region': base + f'{E}[5;15r{E}[10;7H{E}[3LINS',
        'dl_region': base + f'{E}[5;15r{E}[10;7H{E}[2MDEL',
        'lf_region_bot': base + f'{E}[5;15r{E}[15;1HA\nB\r\nC\r\nD',
        'ri_region_top': base + f'{E}[5;15r{E}[5;3H{E}MX{E}MY',
        'ri_top_noregion': base + f'{E}[1;4H{E}MRI',
        'ind_nel': base + f'{E}[5;15r{E}[15;6H{E}DI{E}EN',
        'su_sd_big': base + f'{E}[5;15r{E}[50S{E}[r{E}[20;1Hz',
        'sd_big': base + f'{E}[5;15r{E}[50T',
        'short_region': H + fill(3) + f'{E}[10;20r{E}[2;1H{E}[2T{E}[r{E}[12;3Hmid',
        'short_su_full': H + fill(3) + f'{E}[2Sx',
        'lf_outside_bottom': base + f'{E}[2;10r{E}[24;1HA\nB\nC',
        'dl_row0_full': base + f'{E}[H{E}[2M',
        'il_outside': base + f'{E}[5;15r{E}[20;1H{E}[3Lq',
        'color_wide': ''.join(f'{E}[3{i % 8}mC{i:02d} 漢字 café ●{E}[0m end\r\n' for i in range(30))
                      + f'{E}[3;20r{E}[2T{E}[3S{E}[10;1H{E}[2L{E}[1M{E}[r',
        'cup_after_region': base + f'{E}[2;19r{E}[9T{E}[r{E}[H{E}[2J{E}[1;1Hhome' + f'{E}[24;1H\r\nnext',
        'claude_like': base + ''.join(f'{E}[2;19r{E}[3T{E}[r{E}[2;1Hnew{k}a{E}[3;1Hnew{k}b{E}[4;1Hnew{k}c' for k in range(5))
                       + ''.join(f'{E}[2;19r{E}[2S{E}[r{E}[18;1Hup{k}a{E}[19;1Hup{k}b' for k in range(4)),
    },
    # the alternate screen, 47, 1047, 1049 and the 1048 cursor save
    'alt': {
        'basic': base + f'{E}[?1049h' + draw + f'{E}[?1049l' + 'after\r\nmore',
        'inside': base + f'{E}[?1049h' + draw,
        'inside_nodraw': base + f'{E}[?1049hx',
        'twice': base + f'{E}[?1049h' + draw + f'{E}[?1049h{E}[3;3HB' + f'{E}[?1049l' + 'after',
        'exit_without': base + f'{E}[?1049l' + 'after',
        'scroll': base + f'{E}[?1049h' + fill(30, 'A') + f'{E}[2;19r{E}[5T{E}[r{E}[3S{E}[?1049l' + 'back',
        'scroll_inside': base + f'{E}[?1049h' + fill(30, 'A') + f'{E}[2;19r{E}[5T{E}[r{E}[3S',
        'm1047': base + f'{E}[10;5H{E}[?1047h{E}[20;8Hin{E}[?1047lx',
        'm47': base + f'{E}[10;5H{E}[?47h{E}[20;8Hin{E}[?47lx',
        'm1048': base + f'{E}[10;5H{E}[?1048h{E}[20;8Hin{E}[?1048lx',
        'cursor_mid': base + f'{E}[10;5H{E}[?1049h' + draw + f'{E}[?1049lX',
        'short': H + fill(3) + f'{E}[?1049h' + draw + f'{E}[?1049l' + 'after',
        'short_inside': H + fill(3) + f'{E}[?1049h' + draw,
        'claude_like': base + f'{E}[?1049h{E}[H{E}[2J' + ''.join(f'{E}[{r};1Hframe row {r}' for r in range(1, 25))
                       + ''.join(f'{E}[2;19r{E}[3T{E}[r{E}[2;1Hnew{k}' for k in range(3))
                       + f'{E}[?1049l' + 'Resume this session with:\r\nclaude --resume x\r\n',
        'again': base + f'{E}[?1049h' + draw + f'{E}[?1049l' + 'one\r\n' + f'{E}[?1049h' + draw + f'{E}[?1049l' + 'two\r\n',
    },
    # xterm sequences beyond the ansi terminfo entry
    'xterm': {
        'keypad': H + f'a{E}={E}>b',
        'decscusr': H + f'a{E}[2 qb{E}[0 qc',
        'decstr_text': H + f'a{E}[!pb',
        'decstr_region': fill(40) + f'{E}[5;10r{E}[!p{E}[24;1H\nafter',
        'decstr_insert': H + f'abcdef{E}[4h{E}[1GX{E}[!p{E}[3GY',
        'linedraw': H + f'{E}(0lqqk\r\nx  x\r\nmqqj{E}(B q',
        'linedraw_so': H + f'{E})0a\x0eqqq\x0fq\r\n{E})B\x0eq',
        'rep': H + f'-{E}[5b|\r\n=={E}[b.',
        'rep_wrap': H + f'{E}[75G={E}[10bX',
        'rep_wide': H + '漢' + f'{E}[2b|',
        'rep_linedraw': H + f'{E}(0q{E}[10b{E}(B|',
        'rep_none': H + f'{E}[5bab',
        'ris': fill(40) + f'{E}[5;10r{E}[4h{E}(0{E}c' + 'x\r\ny',
        'tabs_clear': H + f'{E}[3ga\tb',
        'tabs_set': H + f'{E}[3g{E}[5G{E}H{E}[12G{E}H\ra\tb\tc\td{E}[Ze',
        'tabs_default': H + 'a\tb\tc' + f'{E}[2Zx{E}[3Iy',
        'tabs_clear_one': H + f'{E}[9G{E}[g\ra\tb',
        'dcs': H + f'a{E}P+q544e{E}\\b',
        'apc_pm_sos': H + f'a{E}_Gf=1;abc{E}\\b{E}^pm{E}\\c{E}Xsos{E}\\d',
        'private': H + f'a{E}[>4;2mb{E}[>0qc{E}[=5ud{E}[>1ue{E}[<uf',
        'nf': H + f'a{E}#8b{E}%Gc{E} Fd{E}*0e{E}+Bf',
        'ss': H + f'a{E}Nb{E}Oc{E}nd{E}|e{E}\\f',
        'decrqm': H + f'a{E}[?2026$pb{E}[2"qc',
        'modes': H + f'hello{E}[?12l{E}[?12h{E}[?5h{E}[?5l{E}[?1034h{E}[?1034l',
        'vim_like': fill(30) + f'{E}[?1049h{E}[22;0;0t{E}[>4;2m{E}[?1h{E}={E}[?2004h{E}[1;24r{E}[?12h{E}[?12l'
                    f'{E}[27m{E}[23m{E}[29m{E}[m{E}[H{E}[2J{E}[2 q{E}[?25l{E}[24;1H"x" 0L, 0B{E}[1;1H{E}[?25h'
                    f'{E}P+q436f{E}\\{E}[2;1H~\r\n~{E}[1;1H{E}[?25l{E}[24;1H{E}[K{E}[24;1H{E}[?2004l{E}[>4;m'
                    f'{E}[?1l{E}>{E}[?1049l{E}[23;0;0tdone',
        'ncurses_like': H + f'{E}(0lq{E}[18bk{E}(B\r\n{E}(0x{E}(B hello{E}[20G{E}(0x{E}(B\r\n{E}(0mq{E}[18bj{E}(B\r\n',
    },
}

# captured claude output, 24x80 TERM=ansi, '\n@@PGUP@@\n' marks where page up was pressed
CAPTURES = ['claude-fullscreen', 'claude-classic']
MARK = b'\n@@PGUP@@\n'

def main(out):
    here = os.path.dirname(os.path.abspath(__file__))
    for group, streams in STREAMS.items():
        os.makedirs(os.path.join(out, group), exist_ok=True)
        for name, data in streams.items():
            open(os.path.join(out, group, name + '.raw'), 'wb').write(data.encode())
    os.makedirs(os.path.join(out, 'claude'), exist_ok=True)
    for cap in CAPTURES:
        parts = open(os.path.join(here, 'streams', cap + '.raw'), 'rb').read().split(MARK)
        for k in range(len(parts)):
            # each prefix ends after k page ups, the last is the whole capture
            open(os.path.join(out, 'claude', f'{cap}-{k}.raw'), 'wb').write(b''.join(parts[:k + 1]))

if __name__ == '__main__':
    if len(sys.argv) != 2:
        sys.exit(__doc__)
    main(sys.argv[1])
