# File type hook tests

Tests how well `macros/hk*.emf` supports each file type, using small test files kept in `test/<major-mode>/`.

    test/hooks/run.sh [-v] [mode ...]          Linux, macOS
    test\hooks\run.bat [-v] [mode ...]         Windows, set MEC to the mec.exe

With no modes everything is tested. `-v` also lists the checks which pass. `MEC` selects the binary. The exit
status is 0 when everything passes, 1 when something fails and 2 when the tests could not be run.

To test the commands which check and run a file, see [Testing with the real tools](#testing-with-the-real-tools):

    test/hooks/run.sh tools [-v] [mode ...]    Linux, macOS, needs python3

## Adding a test file

Name it `test/<major-mode>/hktest.<ext>`, or `hktest_<what>.<ext>` when more than one is needed. A type
recognised by file name goes in a sub-directory, e.g. `test/apache/hktest/httpd.conf`. Nothing needs registering:
any `hktest` file found is tested, and it is an error if there is no `hk<major-mode>.emf` for it.

`hktest_embed.<ext>` is for code of other languages within the file type, such as the `<script>` of html. Only
its hilighting and indent are tested. Test the file types which embed a hook as well when changing it, they are
listed in `filetype-features.md`. End a line comment with the closing tag, which must not be taken as part of the
comment, and have a comment in each block.

The file must be valid for the language and be correctly indented. What gets tested depends on the names used in
it, all lower case. Anything may follow the names shown, so they can be kept unique:

| Name | Meaning |
|------|---------|
| `hktest_comment`      | in a comment |
| `hktest_comment_cont` | in the same comment, on a later line |
| `hktest_todo`         | in a comment starting with TODO, must be hilighted as an error |
| `hktest_string`       | in a string |
| `hktest_code`         | in neither, and not in the item list |
| `hktest_func_x`       | a function, must be in the item list |
| `hktest_func_hil_x`   | as `hktest_func_x`, must also be hilighted as a function name |
| `hktest_code_call_x`  | as `hktest_code`, must not be hilighted as a function name |
| `hktest_code_key_x`   | as `hktest_code`, must be hilighted, e.g. the name of a setting |
| `hktest_code_num_x`   | as `hktest_code`, the first number after it must be hilighted |
| `hktest_item_x`       | anything else which must be in the item list, may be hilighted as a string |
| `hktest_body_x`       | in the body of something which folds, a different name in each, may be hilighted as a string. The same one can be used again later in the body to check that all of it folds |
| `hktest_indent`       | in a comment, the file type has auto indent |

There must be a `hktest_code` between two comments, otherwise a comment which is not ended would go unnoticed.
Strings holding the start of a comment, followed by more code, are also worth having.

## What is checked

- The file loads in the major-mode of its directory.
- Each name is hilighted as a comment, a string or neither. This prints the buffer with a printer driver which
  writes out the scheme numbers, so it tests the hilighting rules but not the drawing of them to the screen.
- The start, middle and end of `.comment` are each used by a comment in the file. The file is known to be valid, so
  this finds a wrong comment style even when the hilighting has the same mistake.
- `comment-line` on a line of code makes it a comment, `uncomment-line` restores it.
- The item list has the functions and items, on the right lines.
- Folding each body hides it and no other, unfolding restores the file. The same for `collapse-all`.
- `restyle-buffer` does not change the file.
- `.file-cid`, when the hook has one, selects the major-mode with an unknown file extension.
- `test/hooks/run.sh new` also does the next check for every file type without a test file, as does running them all.
- A new file gets a template, with every variable replaced. Once saved it loads in the same major-mode, and any
  `-!- mode -!-` line in it selects that major-mode with an unknown extension. The header must be hilighted as a comment
  and have no trailing spaces.
- `test/hooks/run.sh find-mode` tests ME's use of the `find-mode` key, which a hook uses to embed another file type, as
  does running them all. It must be used again only while the hilighting gets further through the buffer. When two
  macros undo each other's tokens it must be unbound, not used for ever. This is tested by printing, not on the screen.

A feature the file uses but the hook lacks is a failure, as is the reverse. File types with no test file are
listed but are not failures, only creating a new file is tested for them.

Each file is tested in its own process. "test did not finish" means that process stopped early: a macro error, or
ME prompting for something.

## Testing with the real tools

`run.sh tools` opens a file with a mistake in it in a terminal, presses `C-c l` (check) or `C-c x` (run) and then uses
next-error to test that the output of the real tool leads to the right line. This finds changes to the messages of a tool
as well as faults in the hooks. It is not part of a normal run as it depends on what is installed, a case is skipped
when its tool is not found. `-v` also shows the output of the tool for a failure. `HKT_LIMIT` is the most seconds to wait for a
command, 120 by default.

The files are in `tools/<major-mode>/` and are copied before use. Each case is a line in `tools/cases.txt`: the mode, the key,
the file, the programs needed, and then the positions next-error must go to in order and any text which must (or with a `!`
must not) be in the output, using `_` for a space.

The tools do not have to be in the `PATH`. If `~/hooktools/env.sh`, or that of the directory `HOOKTOOLS` is set to, exists it is
sourced first, so the user's own `PATH`, settings and caches are not used or changed. To create it on Linux (x64) or macOS:

    test/hooks/get-tools.sh [tool ...]

This downloads about 1G and uses 2.6G, nothing is installed on the system. With no tools named all are fetched, one already there at the
right version is left alone. To update one change its version and checksums in the script. These are what it fetches:

| Tool | Version | From |
|------|---------|------|
| .NET SDK | 10.0.405 | dotnet.microsoft.com |
| Go | 1.27.5 | go.dev/dl |
| Rust | 1.101.0 | static.rust-lang.org |
| Kotlin | 2.5.0 | github.com/JetBrains/kotlin, needs Java |
| PowerShell | 7.7.1 | github.com/PowerShell/PowerShell |
| Ruby | 3.3 | Debian packages, only on Debian |
| Node, Less | 24.24.0, 4.9.1 | nodejs.org, npmjs.com |
| Sass | 2.3.0 | github.com/sass/dart-sass |
| Typst | 0.15.1 | github.com/typst/typst |
| hadolint | 2.18.0 | github.com/hadolint/hadolint |
| yamllint | 1.38.0 | pypi.org |

Awk, C, C++, Java, PHP, Python and sh use what is installed on the system, as do Swift and, other than on Debian, Ruby. The Swift
cases have not been run.
