
## <img src="microemacs/icons/logo/me_logo_32.png" /> &nbsp;Jasspa MicroEmacs Text Editor

[![License](https://img.shields.io/badge/license-GPL2-lightgray.svg)](https://www.gnu.org/licenses/gpl.htm)
[![Release](https://img.shields.io/github/v/release/bjasspa/jasspa.svg?label=current+release)](https://github.com/bjasspa/jasspa/releases)
![Downloads Latest](https://img.shields.io/github/downloads/bjasspa/jasspa/latest/total)
![Downloads All](https://img.shields.io/github/downloads/bjasspa/jasspa/total)
![Commits](https://img.shields.io/github/commits-since/bjasspa/jasspa/latest)

[![Docu HTML](https://img.shields.io/badge/Docu-HTML-blue)](https://bjasspa.github.io/jasspa/)
[![Docu Wiki](https://img.shields.io/badge/Docu-Wiki-blue)](https://github.com/bjasspa/jasspa/wiki)
[![Docu Wiki](https://img.shields.io/badge/Docu-Cheatsheet-blue)](https://github.com/bjasspa/jasspa/blob/main/microemacs/contribs/cheatsheet.md)
[![GitHub Stars](https://img.shields.io/github/stars/bjasspa/jasspa)](https://www.star-history.com/#bjasspa/jasspa&Date)

![Ubuntu intel](https://github.com/bjasspa/jasspa/workflows/Build%20linux%20intel%2064/badge.svg)
![Ubuntu aarch](https://github.com/bjasspa/jasspa/workflows/Build%20linux%20aarch%2064/badge.svg)

![Windows intel](https://github.com/bjasspa/jasspa/workflows/Build%20windows%20intel%2032/badge.svg)
![Windows arm](https://github.com/bjasspa/jasspa/workflows/Build%20windows%20arm%2064/badge.svg)

![MacOS (intel)](https://github.com/bjasspa/jasspa/workflows/Build%20macos%20intel%2064/badge.svg)
![MacOS (apple)](https://github.com/bjasspa/jasspa/workflows/Build%20macos%20apple%2064/badge.svg)

![Cygwin intel](https://github.com/bjasspa/jasspa/workflows/Build%20cygwin%20intel%2064/badge.svg)
![MSYS2 intel](https://github.com/bjasspa/jasspa/workflows/Build%20msyswin%20intel%2064/badge.svg)

MicroEmacs  text editor is an Emacs like text editor  suitable for 
experienced programmers and as well beginners.

In contrast to other editors it offers a set of unique features:

- small size 1-2MB on your disk
- single file binaries available - no install 
- low memory footprint - 1-2 MB (yes MB)
- terminal and GUI version working the same way with full menu support
- hypertext help system within your editor for MicroEmacs help but as well man
  pages or R help pages
- alternative key bindings available (Emacs, CUA, Nano, Vim, nedit)
- Unicode support - UTF-8, UTF-16 and UTF-32 files, and files in the ISO and
  Windows code pages, are read and written back unchanged

As other editors it has obviously:

- session management (pro: parallel sessions for every project - 
  due to low memory footprint are no problem)
- extensible by a macro language (as well a macro recorder)
- syntax highlighting for many languages - even nested highlighting (R, Python etc in Markdown documents)
- spell checking for many languages
- and much more ...

Cons (because it is a __Micro__-Emacs):

- no right to left text or shaping of complex scripts (e.g. Arabic, Devanagari),
  each character is drawn on its own in one or two cells
- no  soft  (visual)  wrap - what  you  see is what  you  get (you can let ME
  autowrap for you the text during writing)

<img src="microemacs/graphics/ME24.png" width="390px"/>&nbsp;&nbsp;<img src="microemacs/graphics/ME24-terminal-greek.png" width="390px"/>

_Left:_ GUI  version  - theme "Basic  Black on Cream",  _Right:_  Greek Text in the
Terminal  version  within a Tmux  session with an open menu entry - theme:  "Default  White on Black".
The menu entry can be opened on a terminal version usually with "Esc =".
There  are  more  than  25  themes  (schemes)  to  choose  from  ... The  main
appplication  frame is split here into two  windows, one is for editing a file, the
other here has the hyperhelp documentation open. You can as well edit the same
file within several separate  windows, for  instance writing  something on top,
and then in the  other  windows  more down in the same file ... but  obviously
editing one file in a single window is as well possible.

<img src="microemacs/graphics/ME24-pydoc-solarized-light.png" width="390px"/>&nbsp;&nbsp;<img src="microemacs/graphics/ME24-r-doc-ayu-dark.png" width="390px"/>

_Left:_ GUI version - theme "Solarized Light", displaying on top a help page defined using Markdown (bottom window) for the [pydoc](contribs/hkpydoc.emf) macro,  
_Right:_ GUI version - theme "Ayu Dark", displaying the hypertext enabled R documentation browser defined with the r-doc command.

## Installation

### Linux/MacOS/Cygwin/MSYS2

Install by running the `miscroemacs-install` script, available in the latest release. This can be done by running the following command in a terminal:

```
/bin/sh -c "$(curl -fsSL https://github.com/bjasspa/jasspa/releases/latest/download/microemacs-install)"
```

This install method will provide you with the terminal version of MicroEmacs (mec) and the GUI version (mew). Please
note that the mew GUI version requires X11, we recommend [MobaXterm](https://mobaxterm.mobatek.net/) for Cygwin and
[XQuartz](https://www.xquartz.org/) for MacOS.

As of June 2026 there is a new native MacOS app version which does not require X11, this can be installed using the same install script.

### Windows 

There is an MSI installer available for Windows [here](https://github.com/bjasspa/jasspa/releases/download/me_20261201/Jasspa_MicroEmacs_20261201_installer_windows_intel.msi)
or you can run the `microemacs-install.ps1` PowerShell installer script, run the following in a PowerShell:

```
Invoke-RestMethod -Uri https://github.com/bjasspa/jasspa/releases/latest/download/microemacs-install.ps1 | Invoke-Expression
```

Alternatively download the script first and run the following in a Command prompt or PowerShell:

```
powershell -ExecutionPolicy Bypass -File microemacs-install.ps1
```

Note that this will always install the latest release and to install for all users the PowerShell needs to be run as
Administrator. If the script encounters issues during the installation processes, typically insufficient permissions,
please follow the instructions given.

This will install a Console version of MicroEmacs, `mec`, and GUI version, `mew`. For the latter you should have an
entry in your start menu after installation.

> [!NOTE]
> If you get an error about a missing VC-runtime (vcruntime140.dll) you have to download and install the Microsoft [VC runtime](https://learn.microsoft.com/en-us/cpp/windows/latest-supported-vc-redist?view=msvc-170).
>
> For Intel processors the **x86** architecture should be installed, *not* x64.


### Single File Executables

MicroEmacs single file executables with macro files embedded come in two flavors:

- mesc - terminal version ('s' for single file, 'c' stands for console)
- mesw - GUI version ('w' stands for window, which requires X11 on Linux, MacOS and Cygwin)

Download one of the following zip archives with the binaries  inside and place
the executables into a folder belonging to your PATH variable.

| Platform      | Console/Terminal | GUI (X11 on Linux/Mac) |
|:-------------:|:----------------:|:----------------------:|
| Linux intel   | [mesc](https://github.com/bjasspa/jasspa/releases/download/me_20261201/Jasspa_MicroEmacs_20261201_AppImage_linux_intel_mesc.zip)   | [mesw](https://github.com/bjasspa/jasspa/releases/download/me_20261201/Jasspa_MicroEmacs_20261201_AppImage_linux_intel_mesw.zip)   |
| Linux aarch   | [mesc](https://github.com/bjasspa/jasspa/releases/download/me_20261201/Jasspa_MicroEmacs_20261201_AppImage_linux_aarch_mesc.zip)   | [mesw](https://github.com/bjasspa/jasspa/releases/download/me_20261201/Jasspa_MicroEmacs_20261201_AppImage_linux_aarch_mesw.zip)   |
| MacOS apple   | [mesc](https://github.com/bjasspa/jasspa/releases/download/me_20261201/Jasspa_MicroEmacs_20261201_AppImage_macos_apple_mesc.zip)   | [mesw](https://github.com/bjasspa/jasspa/releases/download/me_20261201/Jasspa_MicroEmacs_20261201_AppImage_macos_apple_mesw.zip)   |
| MacOS intel   | [mesc](https://github.com/bjasspa/jasspa/releases/download/me_20261201/Jasspa_MicroEmacs_20261201_AppImage_macos_intel_mesc.zip)   | [mesw](https://github.com/bjasspa/jasspa/releases/download/me_20261201/Jasspa_MicroEmacs_20261201_AppImage_macos_intel_mesw.zip)   |
| Windows intel | [mesc](https://github.com/bjasspa/jasspa/releases/download/me_20261201/Jasspa_MicroEmacs_20261201_AppImage_windows_intel_mesc.zip) | [mesw](https://github.com/bjasspa/jasspa/releases/download/me_20261201/Jasspa_MicroEmacs_20261201_AppImage_windows_intel_mesw.zip) |
| Windows arm   | [mesc](https://github.com/bjasspa/jasspa/releases/download/me_20261201/Jasspa_MicroEmacs_20261201_AppImage_windows_arm_mesc.zip)   | [mesw](https://github.com/bjasspa/jasspa/releases/download/me_20261201/Jasspa_MicroEmacs_20261201_AppImage_windows_arm_mesw.zip)   |
| Cygwin intel  | [mesc](https://github.com/bjasspa/jasspa/releases/download/me_20261201/Jasspa_MicroEmacs_20261201_AppImage_cygwin_intel_mesc.zip)  | [mesw](https://github.com/bjasspa/jasspa/releases/download/me_20261201/Jasspa_MicroEmacs_20261201_AppImage_cygwin_intel_mesw.zip)   |
| MSYS2 intel   | [mesc](https://github.com/bjasspa/jasspa/releases/download/me_20261201/Jasspa_MicroEmacs_20261201_AppImage_msyswin_intel_mesc.zip) | N/A  |

To test the integrity of the downloads you can use the [sha256 hash keys](https://github.com/bjasspa/jasspa/releases/download/me_20261201/Jasspa_MicroEmacs_20261201-sha256.txt)

Then test the executable in your terminal:

```
mesc -V
```

This should printout the version and exit MicroEmacs.

## Compilation on Linux

On a Linux system you can compile the code yourself using the build scripts in
_microemacs/src_.  You need the _ncurses_  library for the terminal version and
the  _x11_ and _libxft_ libraries for  the  X-Windows  version.   Optionally  for
https support you will need _libssl_  library.  Here the
procedure for a Debian based system like Ubuntu or MX Linux:

```bash
### install required packages
sudo apt install libncurses-dev libx11-dev libxft-dev libssl-dev git
### download the current source code
git clone https://github.com/bjasspa/jasspa.git
cd jasspa/microemacs/src
### compile the barebone executables
bash build.sh -t c
bash build.sh -t w
### these are Unicode builds, add -ec for an 8-bit code page build (not installed)
### the executables are now in a folder .linux-PLATFORM-GCCVERSION-release-utf8-meX
### and in a folder bin in the parent directory
### create a standalone executable with embedded macro files
cd ../dev/mesingle
PATH=`pwd`/../../bin/linux6-intel64-gcc14:$PATH bash mesgen.sh \
    -t ../../3rdparty/tfs/.linux6-intel64-gcc14-release/tfs \
    -p ../../bin/linux6-intel64-gcc14/mec -o mesc
PATH=`pwd`/../../bin/linux6-intel64-gcc14:$PATH bash mesgen.sh \
    -t ../../3rdparty/tfs/.linux6-intel64-gcc14-release/tfs \
    -p ../../bin/linux6-intel64-gcc14/mew -o mesw
```

You should replace the LINUX-PLATFORM-GCC part with your kernel, platform and GCC versions you are using.

## Compilation on macOS

One  way to  compile  the  code  yourself  on a  macOS  system  is to use  the
[MacPorts](https://ports.macports.org/)  package  manager  and to install  the
[XQuartz](https://www.xquartz.org/)  system for macOS to run X11  applications
on macOS. If you can compile as well the native macOS version using the -nw options for the build script, you even do not need XQuartz.

Here are the required install commands after installing MacPorts and XQuartz:

```bash
sudo port install git curl fontconfig pkgconfig gcc15 ncurses Xft2 openssl xorg-libX11
git clone https://github.com/bjasspa/jasspa.git
### compile the barebone executables
cd jasspa/microemacs/src
### the following commands should create executable files 
### within the jasspa/microemacs/bin folder
bash build.sh -t c   ## Console version
bash build.sh -t w   ## X11 version
bash build.sh -t nw  ## Native macOS version
### for older macOS systems like Catalina 
### which do not support the -flto=auto option you might try:
bash build.sh -t c  -v LDFLAGSR="-O3" ## Console version
bash build.sh -t w  -v LDFLAGSR="-O3" ## X11 version
bash build.sh -t nw -v LDFLAGSR="-O3" ## Native macOS version
### the executables are as well in a folder .macosVERSION-intel64-GCCVERSION-release-meX
### and in a folder bin in the parent directory
### create a standalone executable with embedded macro files Console and X11 version
cd ../dev/mesingle
## change macos12 and cc14 against your OS and gcc/cc version:
PATH=`pwd`/../../bin/macos12-intel64-cc14:$PATH bash mesgen.sh \
    -t ../../3rdparty/tfs/.macos12-intel64-cc14-release/tfs \
    -p ../../src/.macos12-intel64-cc14/mec -o mesc
PATH=`pwd`/../../bin/macos12-intel64-cc14:$PATH bash mesgen.sh \
    -t ../../3rdparty/tfs/.macos12-intel64-cc14-release/tfs \
    -p ../../src/.macos12-intel64-cc14/mew -o mesw
```

## Documentation & Help

Jasspa's  MicroEmacs  ships with a comprehensive  set of  documentation  which
covers most  aspects of the use of the editor. It can also be browsed  on-line
[here](https://bjasspa.github.io/jasspa/).

Further  there is a  [Wiki](https://github.com/bjasspa/jasspa/wiki)  with some
tips and tricks. New documentation and scripts will be often described therein
first and later go into the official editor release.

## User Setup

After  starting  your  first  real  session  you are  proposed  to do call the
init-session function if you like to save your settings on the current system.
You can do this by calling the  `init-session`  function. Press `Esc` and then
the `x` key, you see that you are in the command  line at the bottom can write
some text, write `init-session` press ENTER.

Then you should select your keyboard layout. Either you use the menubar on top
to find that  functionality "Esc =" should work in the terminal and in the GUI
application,  the  latter  can use as well  mouse or "Alt-t"  key and then `u`
combination, or you enter the command `Esc x user-setup`. In the Menu you have
to access the "(T)ools - (U)ser Setup" entry.

In User setup select in the "Start-Up" tab your keyboard layout and in GUI mode in
the  "Platform"  tab your font. X11 users  here will  greatly  benefit if they
installed  the  xfontsel  tool as it allows to  visually  select the font on a
MacOS or Linux system.

If you are  ready  use  "File-Save  All" to save  your  settings.  The next ME
session should start with these saved settings.


## Tools to improve your editing on Linux and MacOS

- Legacy multi-byte encodings (Shift-JIS, EUC, GBK, Big5), which ME does not decode
    - _iconv_ - encoding converter, e.g. to UTF-8
- X11 (macOS, Linux):
    - _xclip_ - importing text from the primary selection to the clipboard
- X11 (macOS, Linux) if you like to use the old legacy X11 fonts, optional since version  20251001 as ME now can use directly  TrueType ond
    OpenType fonts: 
    - _xfontsel_ - to  interactively  select old legacy X11 fonts from within your ME session
    - _mkfontscale_ - if you like to index and use your own TTF fonts as available fonts

MicroEmacs versions  before  20241001  might as require the tools luit and abduco for better
support of international character encodings on UTF-8 enabled terminals.

## Compilation

In order to compile the program  yourself  here are a few hints for  different
platforms on how to do this.

### Linux systems

Debian based systems like Ubuntu or MX-Linux:

```
sudo apt install ncurses-dev libssl-dev libxt-dev libxft-dev
```

Red Hat based systems like Fedora, Alma Linux:

```
sudo dnf install ncurses-devel libXt-devel libXft-devel
```

Arch based systems like Manjaro Linux:

```
sudo pacman -S make gcc ncurses xorg-xfontsel ttf-fira-mono
```

Fira Mono is a font  which  provides  Windows  CP1252 encoding and it is  automatically
indexed on Manjaro so that it can be  directly  used in  MicroEmacs  using the
user-setup command and then the font selection tool _xfontsel_.

## License

GPL - see the file [LICENSE](microemacs/LICENSE)

## Authors

- Dave Conroy         1985-1986
- Daniel M. Lawrence  1986-1988  
- John Green          1990-2026
- Steven Phillips     1993-2026
- Detlef Groth        2021-2026
