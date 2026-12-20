#!/usr/bin/env python3
#
# spell.py - Spelling tests (X3): checks words, guesses, a buffer scan and derivatives with the
# 8-bit dictionaries in spelling/ (German, Polish, French, Russian), each with a display code page
# that differs from the dictionary's (the spelling code page set by set-char-mask "S", the rules
# read in it by add-spell-rule "@"), headlessly. A rules file whose bytes happen to be valid UTF-8
# must still be read as single byte. The ignore dictionary of each spelling code page (ASCII
# words, so this part runs in any build, the rest only in a Unicode build). Word forms: other
# apostrophes and hyphens, a soft hyphen and decomposed accents are checked as the dictionaries'
# forms and guesses and auto-replacements are given back in the checked word's forms.
#
# Usage: python3 -I spell.py <mec> [spelling-dir]

import os
import subprocess
import sys
import tempfile

TDIR = os.path.dirname(os.path.abspath(__file__))


def table(enc):
    out = ''
    for bb in range(0x80, 0x100):
        ch = bytes([bb]).decode(enc, 'replace')
        out += '%04x' % (bb if ch == '�' else ord(ch))
    return out


# language, display code page, dictionary code page, [(word, ok)], (guess for, expected in it)
LANGS = [
    ('dede', 'latin_1', 'cp1252',
     [('schön', 1), ('Grüße', 1), ('Straße', 1), ('Äpfel', 1), ('ÜBER', 1), ('Übermäßig', 1),
      ('Mädchn', 0), ('Strasse', 0)],
     ('Mädchn', 'Mädchen')),
    ('plpl', 'iso8859_2', 'cp1250',
     [('świat', 1), ('źle', 1), ('zaś', 1), ('gęś', 1), ('Łódź', 1), ('ŚWIAT', 1), ('swiat', 0)],
     ('swiat', 'świat')),
    # French rules use flag bytes from 0x80, so flags are converted through the code page too
    ('frfr', 'latin_1', 'cp1252',
     [('reçoivent', 1), ('aperçu', 1), ('sait', 1), ('Reçu', 1), ('reçoivant', 0)],
     ('recevior', 'recevoir')),
    # Swedish compounds use the same options as German, a forbidden word and one needing an affix are
    # wrong, the guess has two mistakes in one compound part
    ('svse', 'latin_1', 'cp1252',
     [('järnväg', 1), ('Järnvägsstation', 1), ('Även', 1), ('ÖVER', 1), ('Göteborgs', 1), ('fotbollsförbundet', 1),
      ('glasskål', 1), ('miljö-', 1), ('EU-rätten', 1), ('afghanstan', 0), ('antigen', 0), ('antigenet', 1),
      ('jarnvag', 0)],
     ('råaaruexporterande', 'råvaruexporterande')),
    # Brazilian spellings, the pt_PT one is wrong
    ('ptbr', 'latin_1', 'cp1252',
     [('econômico', 1), ('ônibus', 1), ('tênis', 1), ('Ação', 1), ('guarda-chuva', 1), ('económico', 0)],
     ('econômco', 'econômico')),
    # Latin script words (and digits) are not checked but a mixed script one is (a Latin o), the
    # stress mark is ignored, an apostrophe in any of its forms
    ('ukua', 'koi8_u', 'cp1251',
     [('слово', 1), ("м'ясо", 1), ('м’ясо', 1), ('інший', 1), ('Київ', 1), ('GitHub', 1), ('MP3', 1),
      ('за́мок', 1), ('слoво', 0), ('мясо', 0)],
     ('інщий', 'інший')),
    ('ruru', 'koi8_r', 'cp1251',
     [('мир', 1), ('слово', 1), ('Москва', 1), ('МОСКВА', 1), ('слова', 1), ('славo', 0)],
     ('слвоо', 'слово')),
]

passed = failed = 0


def check(name, cond, detail=''):
    global passed, failed
    if cond:
        passed += 1
    else:
        failed += 1
        print('FAIL %s %s' % (name, detail))


def run(mec, wdir, sdir, mac):
    open(os.path.join(wdir, 'sp.emf'), 'w', encoding='utf-8').write('\n'.join(mac) + '\n')
    res = subprocess.run([mec, '-p', '@' + os.path.join(wdir, 'sp')], stdin=subprocess.DEVNULL,
                         capture_output=True, env=dict(os.environ, MEPATH=wdir + ':' + sdir), timeout=120)
    log = (res.stdout + res.stderr).decode('utf-8', 'backslashreplace').replace('\r', '\n')
    return dict(ll[2:].split('=', 1) for ll in log.split('\n') if ll.startswith('R:') and '=' in ll)


IGNORE = [('pa', 'Fehlr', 'E'), ('pa', '+Fehlr', 'O'), ('pb', 'Fehlr', 'E'), ('pb', '+Wrng', 'O'),
          ('pa', 'Fehlr', 'O'), ('pa', 'Wrng', 'E'), ('pb', 'Wrng', 'O'), ('pa', '-', ''),
          ('pa', 'Fehlr', 'E'), ('pb', 'Wrng', 'E')]


def ignore(mec, wdir, sdir):
    # pa and pb are empty code pages, a word starting + is added to the ignore dictionary first
    # and - is 4 delete-dictionary
    mac = ['define-macro start-up', '  -2 ml-write &cat "R:uni=" &opt "uni"',
           '  set-char-mask "C" "pa"', '  set-char-mask "C" "pb"', '  set-char-mask "C" "C"',
           '  set-char-mask "S" "pa"', '  0 set-char-mask "S"', '  -2 ml-write &cat "R:S=" $result',
           '  !force add-spell-rule "@" "lsrnosuch"', '  -2 ml-write &cat "R:nofile=" $status',
           '  add-spell-rule "@" "lsrenus"', '  add-dictionary "lsmenus"']
    for ii, (cp, ww, _) in enumerate(IGNORE):
        mac.append('  set-char-mask "S" "%s"' % cp)
        if ww == '-':
            mac.append('  4 delete-dictionary')
            continue
        if ww[0] == '+':
            ww = ww[1:]
            mac.append('  0x0d spell "%s" ""' % ww)
        mac += ['  !force 1 spell "%s"' % ww, '  -2 ml-write &cat "R:i%d=" $result' % ii]
    mac += ['  set-char-mask "S" ""', '  !force 1 spell "Fehlr"', '  -2 ml-write &cat "R:nopage=" $status',
            '  !force add-spell-rule "@" "lsrenus"', '  -2 ml-write &cat "R:noprules=" $status',
            '  4 exit-emacs 0', '!emacro']
    got = run(mec, wdir, sdir, mac)
    uni = got.get('uni') == '1'
    check('S current', got.get('S') == 'pa', repr(got.get('S')))
    check('@ missing file', got.get('nofile') == '0', repr(got.get('nofile')))
    for ii, (cp, ww, want) in enumerate(IGNORE):
        if ww != '-':
            ww = ww.lstrip('+')
            check('ignore %d %s %s' % (ii, cp, ww), got.get('i%d' % ii) == want + ww, repr(got.get('i%d' % ii)))
    # only the Unicode build needs a spelling code page to spell, every build to run a rules file
    check('no spelling code page', got.get('nopage') == ('0' if uni else '1'), repr(got.get('nopage')))
    check('no spelling code page @', got.get('noprules') == '0', repr(got.get('noprules')))
    return uni


RSQ, LSQ, MLA, PRM, FWA = chr(0x2019), chr(0x2018), chr(0x2bc), chr(0x2032), chr(0xff07)
HYP, NBH, SHY, DIA, ACU = chr(0x2010), chr(0x2011), chr(0xad), chr(0x308), chr(0x301)
LFF, LFI, LFL, LFFI, LFFL, LONGS = chr(0xfb00), chr(0xfb01), chr(0xfb02), chr(0xfb03), chr(0xfb04), chr(0x17f)


def setup(lang, dcp):
    return ['define-macro start-up',
            '  set-char-mask "C" "dict"',
            '  set-char-mask "c" "%s"' % table(dcp),
            '  set-char-mask "S" "dict"',
            '  set-char-mask "C" "C"',
            '  add-spell-rule "@" "lsr%s"' % lang,
            '  add-dictionary "lsm%s"' % lang]


def spell(mac, tag, ww, n=1):
    mac += ['  !force %d spell "%s"' % (n, ww), '  -2 ml-write &cat "R:%s=" $result' % tag]


def cursor(mac, tag, find):
    # spell the word at the cursor, placed after the first match of find
    mac += ['  beginning-of-buffer', '  search-forward "%s"' % find, '  !force 0 spell',
            '  -2 ml-write &cat "R:%s=" $result' % tag]


def forms(mec, wdir, sdir, lang, dcp, words, extra, checks):
    mac = setup(lang, dcp)
    for ii, (ww, _) in enumerate(words):
        spell(mac, 'f%d' % ii, ww)
    mac += extra + ['  4 exit-emacs 0', '!emacro']
    got = run(mec, wdir, sdir, mac)
    for ii, (ww, ok) in enumerate(words):
        check('%s form %s' % (lang, ascii(ww)), got.get('f%d' % ii) == ('O' if ok else 'E') + ww,
              ascii(got.get('f%d' % ii)))
    for name, tag, test in checks:
        val = got.get(tag)
        check('%s %s' % (lang, name), val is not None and test(val), ascii(val))


def word_forms(mec, wdir, sdir):
    if not os.path.exists(os.path.join(sdir, 'lsmenus.edf')):
        print('SKIP word forms - no dictionary in %s' % sdir)
        return
    text = ('I don%st know; can%st say, re%senter in%sformation for the students%s Fehlr now.'
            % (RSQ, LSQ, HYP, SHY, RSQ))
    extra = []
    spell(extra, 'g1', 'dosn%st' % RSQ, 33)
    spell(extra, 'g2', "dosn't", 33)
    spell(extra, 'g3', 'o%sse' % LFFI, 33)
    extra.append('  5 spell "zorbit%ss" ""' % RSQ)
    spell(extra, 'add1', "zorbit's")
    spell(extra, 'add2', 'zorbit%ss' % MLA)
    extra.append('  0x1d spell "wnot%s" "won%st"' % (RSQ, RSQ))
    spell(extra, 'auto1', 'wnot%s' % RSQ)
    spell(extra, 'auto2', "wnot'")
    extra.append('  0x1d spell "teh" "th\xe9"')
    spell(extra, 'auto3', 'teh')
    extra += ['  find-buffer "*t*"', '  insert-string "%s"' % text, '  beginning-of-buffer', '  !force 2 spell',
              '  -2 ml-write &cat &cat "R:scan=" $result &cat "|" $window-col']
    cursor(extra, 'cur1', 'don%s' % RSQ)
    cursor(extra, 'cur2', 'in%sfor' % SHY)
    cursor(extra, 'cur3', 're%sen' % HYP)
    forms(mec, wdir, sdir, 'enus', 'cp1252',
          [('don%st' % RSQ, 1), ('can%st' % LSQ, 1), ('can%st' % MLA, 1), ('can%st' % PRM, 1),
           ('can%st' % FWA, 1), ('students%s' % RSQ, 1), ('re%senter' % HYP, 1), ('re%senter' % NBH, 1),
           ('in%sformation' % SHY, 1), ("don't", 1), ('dosn%st' % RSQ, 0),
           ('o%sce' % LFFI, 1), ('%snal' % LFI, 1), ('e%sect' % LFF, 1), ('%sow' % LFL, 1), ('ba%se' % LFFL, 1),
           ('%snl' % LFI, 0)],
          extra,
          [('guess keeps %s' % ascii(RSQ), 'g1', lambda v: ('|doesn%st|' % RSQ) in v and "'" not in v),
           ("guess keeps '", 'g2', lambda v: "|doesn't|" in v and RSQ not in v),
           ('guess for a ligature word', 'g3', lambda v: '|office|' in v),
           ('add stored mapped', 'add1', lambda v: v == "Ozorbit's"),
           ('add stored mapped 2', 'add2', lambda v: v == 'Ozorbit%ss' % MLA),
           ('auto-replace forms', 'auto1', lambda v: v == 'Awon%st' % RSQ),
           ("auto-replace forms '", 'auto2', lambda v: v == "Awon't"),
           ('auto-replace UTF-8', 'auto3', lambda v: v == 'Ath\xe9'),
           ('buffer scan', 'scan', lambda v: v == 'EFehlr|%d' % (text.index('Fehlr') + 5)),
           ('word at cursor apostrophe', 'cur1', lambda v: v == 'Odon%st' % RSQ),
           ('word at cursor soft hyphen', 'cur2', lambda v: v == 'Oin%sformation' % SHY),
           ('word at cursor hyphen', 'cur3', lambda v: v == 'Ore%senter' % HYP)])
    forms(mec, wdir, sdir, 'itit', 'cp1252', [('dell%sanno' % RSQ, 1)], [], [])
    ecole = 'l%se%scole' % (RSQ, ACU)
    extra = []
    spell(extra, 'g1', 'l%se%scolle' % (RSQ, ACU), 33)
    forms(mec, wdir, sdir, 'frfr', 'cp1252',
          [('l%shomme' % RSQ, 1), ('cafe%s' % ACU, 1), (ecole, 1), ('Cafe%s' % ACU, 1)],
          extra,
          [('guess keeps both forms', 'g1', lambda v: ('|%s|' % ecole) in v)])
    mad, madn = 'Ma%sdchen' % DIA, 'Ma%sdchn' % DIA
    text = 'Das %s ist sch\xf6n.' % madn
    extra = []
    spell(extra, 'g1', madn, 33)
    spell(extra, 'g2', 'M\xe4dchn', 33)
    extra.append('  5 spell "Bla%srgh" ""' % DIA)
    spell(extra, 'add1', 'Bl\xe4rgh')
    # a scan, then the replacement as spell-check-replace does it
    extra += ['  find-buffer "*t*"', '  insert-string "%s"' % text, '  beginning-of-buffer', '  !force 2 spell',
              '  -2 ml-write &cat &cat "R:scan=" $result &cat "|" $window-col',
              '  set-variable #l0 $window-col', '  -2 show-region', '  &sub #l0 $window-col forward-delete-char',
              '  insert-string "%s"' % mad, '  -2 ml-write &cat "R:line=" @wl']
    forms(mec, wdir, sdir, 'dede', 'cp1252',
          [(mad, 1), ('MA%sDCHEN' % DIA, 1), ('M\xe4dchen', 1), (madn, 0), ('Wa%s%ser' % (LONGS, LONGS), 1)],
          extra,
          [('guess decomposed', 'g1', lambda v: ('|%s|' % mad) in v and '\xe4' not in v),
           ('guess precomposed', 'g2', lambda v: '|M\xe4dchen|' in v and DIA not in v),
           ('add stored composed', 'add1', lambda v: v == 'OBl\xe4rgh'),
           ('buffer scan decomposed', 'scan', lambda v: v == 'E%s|%d' % (madn, text.index(madn) + len(madn))),
           ('replace keeps decomposed', 'line', lambda v: v == text.replace(madn, mad))])


def compounds(mec, wdir, sdir):
    # German compounds, words only valid in a compound or with an affix, hyphens (hunspell's rules
    # from the de_DE frami .aff, see speller-compounds-apostrophes.md)
    if not os.path.exists(os.path.join(sdir, 'lsmdede.edf')):
        print('SKIP compounds - no German dictionary in %s' % sdir)
        return
    words = [('Haust\xfcr', 1), ('Haust\xfcren', 1), ('Krankenhaus', 1), ('Hausaufgabe', 1), ('Arbeitszimmer', 1),
             ('K\xfcchentischlampe', 1), ('Donaudampfschifffahrt', 1), ('HAUST\xdcR', 1), ('Flugzeug', 1),
             ('t\xfcr', 0), ('eis', 0), ('umwelt', 0), ('Arbeits', 0), ('Umbuchungs', 0), ('Hausxyz', 0),
             ('T\xfcr', 1), ('Eis', 1), ('arm', 1), ('fest', 1), ('leid', 1), ('fahrt', 1), ('Waren', 1),
             ('Kapit\xe4ns', 1), ('hoch', 1), ('dank', 1),
             ('Arbeits-Zimmer', 1), ('Arbeits-', 1), ('-laken', 1), ('UV-Strahlen', 1), ('NATO-Staaten', 1),
             ('Online-Kurs', 1), ('Arbeits-t\xfcr', 0), ('arbeits-Zimmer', 0)]
    text = 'Die Bettbez\xfcge und -laken lagen im Arbeits- und Wohnzimmer, Fehlr hier.'
    mac = setup('dede', 'cp1252')
    for ii, (ww, _) in enumerate(words):
        spell(mac, 'c%d' % ii, ww)
    spell(mac, 'forbid', 'Nordhand')
    spell(mac, 'g1', 'T\xfc\xfcr', 33)
    spell(mac, 'g2', 'Bnak', 33)
    spell(mac, 'g3', 'Kriinalstatistik', 33)
    spell(mac, 'g4', 'ohlenstoffdioxid', 33)
    mac += ['  set-variable $find-words "[tT]\xfcr"', '  set-variable #l0 ""',
            '  !while &not &seq "" &set #l1 $find-words', '    set-variable #l0 &cat #l0 &cat "|" #l1', '  !done',
            '  -2 ml-write &cat "R:fw=" #l0',
            '  find-buffer "*t*"', '  insert-string "%s"' % text, '  beginning-of-buffer', '  !force 2 spell',
            '  -2 ml-write &cat &cat "R:scan=" $result &cat "|" $window-col',
            '  beginning-of-buffer', '  search-forward "-lak"', '  !force 0 spell', '  -2 ml-write &cat "R:cur=" $result',
            '  4 exit-emacs 0', '!emacro']
    got = run(mec, wdir, sdir, mac)
    for ii, (ww, ok) in enumerate(words):
        check('dede compound %s' % ascii(ww), got.get('c%d' % ii) == ('O' if ok else 'E') + ww, ascii(got.get('c%d' % ii)))
    check('dede forbidden word wrong, not auto-replaced', got.get('forbid') == 'ENordhand', ascii(got.get('forbid')))
    check('dede guess has no compound-only forms', '|T\xfcr|' in got.get('g1', '') and '|t\xfcr|' not in got.get('g1', ''),
          ascii(got.get('g1')))
    gl = got.get('g2', '').split('|')[1:-1]
    check('dede guess list has no word twice (Bank and bank both show as Bank)', 'Bank' in gl and len(gl) == len(set(gl)),
          ascii(got.get('g2')))
    # a compound with a mistake in one part: the start (not a word on its own) guessed with the rest
    # known, and a lost capital first letter
    check('dede guess compound start part', got.get('g3', '').startswith('|Kriminalstatistik|'), ascii(got.get('g3')))
    check('dede guess compound lost capital', got.get('g4', '').startswith('|Kohlenstoffdioxid|'), ascii(got.get('g4')))
    check('dede find-words has no compound-only forms', got.get('fw') == '|T\xfcr', ascii(got.get('fw')))
    check('dede buffer scan past suspension hyphens', got.get('scan') == 'EFehlr|%d' % (text.index('Fehlr') + 5),
          ascii(got.get('scan')))
    check('dede word at cursor after a suspension hyphen', got.get('cur') == 'Olaken', ascii(got.get('cur')))


def main():
    if len(sys.argv) < 2:
        sys.exit('Usage: spell.py <mec> [spelling-dir]')
    mec = os.path.abspath(sys.argv[1])
    sdir = os.path.abspath(sys.argv[2] if len(sys.argv) > 2 else os.path.join(TDIR, '..', '..', 'spelling'))
    wdir = tempfile.mkdtemp()
    if not ignore(mec, wdir, sdir):
        print('%d passed, %d failed (8-bit build, the code page conversions are not tested)' % (passed, failed))
        sys.exit(1 if failed else 0)
    # q, A diaeresis, S caron in cp1252 is also UTF-8 for U+010A
    fluke = b'add-spell-rule "*" "q\xc4\x8a+"\n'
    fluke.decode('utf-8')
    open(os.path.join(wdir, 'lsrfluke.emf'), 'wb').write(fluke)
    for lang, disp, dcp, words, (gw, gwant) in LANGS:
        if not os.path.exists(os.path.join(sdir, 'lsm%s.edf' % lang)):
            print('SKIP %s - no dictionary in %s' % (lang, sdir))
            continue
        mac = ['define-macro start-up',
               '  set-char-mask "C" "dict"',
               '  set-char-mask "c" "%s"' % table(dcp),
               '  set-char-mask "S" "dict"',
               '  set-char-mask "C" "C"',
               '  set-char-mask "c" "%s"' % table(disp),
               '  add-spell-rule "@" "lsr%s"' % lang,
               '  add-dictionary "lsm%s"' % lang]
        for ii, (ww, _) in enumerate(words):
            mac += ['  !force 1 spell "%s"' % ww, '  -2 ml-write &cat "R:c%d=" $result' % ii]
        mac += ['  !force 33 spell "%s"' % gw, '  -2 ml-write &cat "R:guess=" $result']
        if lang == 'dede':
            mac += ['  add-spell-rule "@" "lsrfluke"', '  !force 1 spell "qÄŠŠ"', '  -2 ml-write &cat "R:fluke=" $result']
            # the first misspelt word in a buffer and its position, then derivatives as UTF-8
            mac += ['  find-buffer "*t*"',
                    '  insert-string "Das Mädchen ist schön und grün. Fehlr Grüße."',
                    '  beginning-of-buffer',
                    '  !force 2 spell',
                    '  -2 ml-write &cat &cat "R:scan=" $result &cat "|" $window-col',
                    '  end-of-buffer',
                    '  insert-newline',
                    '  !force 0x141 spell "Mädchen"',
                    '  beginning-of-buffer',
                    '  !force search-forward "^Mädchens$"',
                    '  -2 ml-write &cat "R:deriv=" $status']
        mac += ['  4 exit-emacs 0', '!emacro']
        got = run(mec, wdir, sdir, mac)
        for ii, (ww, ok) in enumerate(words):
            check('%s %s' % (lang, ww), got.get('c%d' % ii) == ('O' if ok else 'E') + ww, repr(got.get('c%d' % ii)))
        check('%s guess %s' % (lang, gw), ('|%s|' % gwant) in got.get('guess', ''), repr(got.get('guess', '')[:80]))
        if lang == 'dede':
            check('dede rules file valid as UTF-8 read as single byte', got.get('fluke') == 'OqÄŠŠ', repr(got.get('fluke')))
            check('dede buffer scan', got.get('scan') == 'EFehlr|37', repr(got.get('scan')))
            check('dede derivatives', got.get('deriv') == '1', repr(got.get('deriv')))
    word_forms(mec, wdir, sdir)
    compounds(mec, wdir, sdir)
    print('%d passed, %d failed' % (passed, failed))
    sys.exit(1 if failed else 0)


if __name__ == '__main__':
    main()
