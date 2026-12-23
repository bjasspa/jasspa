# Spelling dictionary sources

The `lsr<ll><cc>.emf` rules and `lsm<ll><cc>.edf` dictionaries are converted from the Hunspell
dictionaries listed here with `ispell-convert` (`macros/spellutl.emf`). The source files are not
kept in git: download them into `spelling/data/<ll><cc>/`, which git ignores, to regenerate a
language or to check it against Hunspell.

To check for an update, compare the version in the source's README or `.aff` header (the
LibreOffice copy is normally the most recent packaging) with the Version column.

| Lang | Source dictionary | Version | Source date | ME copy | Download (and upstream) |
|---|---|---|---|---|---|
| dede | de_DE frami (igerman98 + frami) | 20161207+frami20170109 | 2017-01-09 | 2024-04-25 | [LibreOffice de](https://github.com/LibreOffice/dictionaries/tree/master/de), files `de_DE_frami.*` ([igerman98](https://www.j3e.de/ispell/igerman98/)) |
| elgr | el_GR | 0.9 | 2015-03-14 | 2024-04-25 | [LibreOffice el_GR](https://github.com/LibreOffice/dictionaries/tree/master/el_GR) ([elspell](http://elspell.math.upatras.gr)) |
| engb | en_GB (Marco A.G. Pinto) | 4.0.1 | 2025-04-01 | 2026-11-24 | [LibreOffice en](https://github.com/LibreOffice/dictionaries/tree/master/en), files `en_GB.*` ([proofingtoolgui.org](https://proofingtoolgui.org)) |
| enus | en_US (SCOWL) | 2020.12.07 | 2024-01-29 | 2024-04-22 | [LibreOffice en](https://github.com/LibreOffice/dictionaries/tree/master/en), files `en_US.*` ([SCOWL](http://wordlist.aspell.net)) |
| eses | es_ES (RLA-ES) | Ortografía 2.9 | 2025-01-02 | 2026-11-24 | [LibreOffice es](https://github.com/LibreOffice/dictionaries/tree/master/es), files `es_ES.*` ([rla-es](https://github.com/sbosio/rla-es)) |
| fifi | myspell-fi (Debian) | 0.7-18 | - | 2024-04-23 | [Debian snapshot myspell-fi](https://snapshot.debian.org/package/myspell-fi/) (LibreOffice uses Voikko for Finnish, so has no copy) |
| frfr | fr_FR (Grammalecte) | 7.7 | 2026-07-27 | 2026-11-24 | [LibreOffice fr_FR](https://github.com/LibreOffice/dictionaries/tree/master/fr_FR) ([grammalecte.net](https://grammalecte.net/)) |
| itit | it_IT | 5.1.1 | 2022-11-07 | 2024-04-23 | [LibreOffice it_IT](https://github.com/LibreOffice/dictionaries/tree/master/it_IT) ([LibreItalia](https://libreitalia.org)) |
| plpl | pl_PL (sjp.pl) | 20260511 | 2026-05-11 | 2026-11-24 | [LibreOffice pl_PL](https://github.com/LibreOffice/dictionaries/tree/master/pl_PL) ([sjp.pl](https://sjp.pl/)) |
| ptbr | pt_BR (VERO, Raimundo Moura) | VERO 3.2 (LibreOffice 3.3.0) | 2021-11-12 | 2026-11-24 | [LibreOffice pt_BR](https://github.com/LibreOffice/dictionaries/tree/master/pt_BR) ([VERO](https://pt-br.libreoffice.org/projetos/projeto-vero-verificador-ortografico/)) |
| ptpt | pt_PT (Natura) | - | 2025-10-23 | 2026-11-24 | [LibreOffice pt_PT](https://github.com/LibreOffice/dictionaries/tree/master/pt_PT) ([natura.di.uminho.pt](http://natura.di.uminho.pt/)) |
| ruru | ru_RU (A. Lebedev) | 2012-08-24 | 2012-08-24 | 2024-04-25 | [LibreOffice ru_RU](https://github.com/LibreOffice/dictionaries/tree/master/ru_RU) |
| svse | sv_SE (Den stora svenska ordlistan) | 2.42 | 2026-10-27 | 2026-11-24 | [LibreOffice sv_SE](https://github.com/LibreOffice/dictionaries/tree/master/sv_SE), files `dictionaries/sv_SE.*` ([dsso.se](http://www.dsso.se/), synced from [hunspell-sv](https://github.com/yeager/hunspell-sv) 2026-10-14) |
| ukua | uk_UA (dict_uk, Andriy Rysin) | 6.7.5 | 2026-02-25 | 2026-11-24 | [LibreOffice uk_UA](https://github.com/LibreOffice/dictionaries/tree/master/uk_UA) ([dict_uk](https://github.com/brown-uk/dict_uk)) |

A `-` is a version or date the README does not give. "ME copy" is when the `.edf` was last
updated in git.
