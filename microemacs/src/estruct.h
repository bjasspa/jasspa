/* -*- c -*-
 *
 * JASSPA MicroEmacs - www.jasspa.com
 * estruct.h - Structures and their defines.
 *
 * Originally written by Dave G. Conroy for MicroEmacs
 * Copyright (C) 1988-2024 JASSPA (www.jasspa.com)
 *
 * This program is free software; you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the Free
 * Software Foundation; either version 2 of the License, or (at your option)
 * any later version.
 *
 * This program is distributed in the hope that it will be useful, but WITHOUT
 * ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or
 * FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License for
 * more details.
 *
 * You should have received a copy of the GNU General Public License along
 * with this program; if not, write to the Free Software Foundation, Inc.,
 * 675 Mass Ave, Cambridge, MA 02139, USA.
 */
/*
 * Created:     For MicroEMACS 3.7
 * Synopsis:    Structures and their defines.
 * Authors:     Dave G. Conroy, Steve Wilhite, George Jones, Daniel Lawrence,
 *          Jon Green, Steven Phillips.
 */

/* internal constants */
#ifdef _NANOEMACS
#define meBIND_MAX            192               /* max # of globally bound keys */
#else
#define meBIND_MAX            384               /* max # of globally bound keys */
#endif
#define meLINE_BLOCK_SIZE     12                /* line block chunk size        */
#define meWINDOW_MAX          64                /* # of windows MAXIMUM         */
#define meSBUF_SIZE_MAX       128               /* # of bytes, string buffers   */
#if MEOPT_LARGEBUF
#define meBUF_SIZE_MAX        2048              /* size of various inputs & vars*/
#define meFIOBUFSIZ           65536             /* size of buffer for file I/O  */ 
#else
#define meBUF_SIZE_MAX        1024              /* smaller size                 */
#define meFIOBUFSIZ           4096
#endif
#define meTOKENBUF_SIZE_MAX   meBUF_SIZE_MAX+4  /* meBUF_SIZE_MAX + an overrun safe area*/
#define meMLDISP_SIZE_MAX     meBUF_SIZE_MAX+20 /* meBUF_SIZE_MAX + completion label*/
#define meTIME_STAMP_SIZE_MAX 40                /* Max len of a time stamp str. */
#define meMACRO_DEPTH_MAX     20                /* maximum depth of recursion   */

#define meCHAR_UNDEF          0x07              /* convert from unicode to ME code page can lead to char loss which are changed to this */
#define meCHAR_BELL           0x07              /* the bell character           */
#define meCHAR_TAB            0x09              /* the tab character            */
#define meCHAR_NL             0x0a              /* the \n char ^J, not ^M       */
#define meCHAR_LEADER         0x1c              /* the special char leader flag */
#define meCHAR_TRAIL_NULL     0x01              /* the trail byte of a '\0'     */
#define meCHAR_TRAIL_SPECIAL  0x02              /* the trail byte of a \s??     */
#define meCHAR_TRAIL_HOTKEY   0x03              /* trail of an osd hotkey (\H)  */
#define meCHAR_TRAIL_HILSTART 0x04              /* trail of osd start hilight (\{) */
#define meCHAR_TRAIL_HILSTOP  0x05              /* trail of osd stop hilight (\}) */
#define meCHAR_TRAIL_LEADER   meCHAR_LEADER     /* trail of a leader char (must be same char) */

/* A key is a char (or special key code) with modifier & prefix bits above it. In a Unicode
 * build the char is a code point; the modifiers and prefix shifted down by ME_KEY_HIGH_SHIFT
 * give the same byte in both builds, as used in key strings */
#if MEOPT_UNICODE
typedef meUInt meKey;
#define ME_KEY_CHAR    0x001fffff               /* the char or special key code */
#define ME_KEY_HIGH_SHIFT 21
#else
typedef meUShort meKey;
#define ME_KEY_CHAR    0x00ff
#define ME_KEY_HIGH_SHIFT 8
#endif
#define ME_SHIFT       (0x01 << ME_KEY_HIGH_SHIFT) /* special key shift          */
#define ME_CONTROL     (0x02 << ME_KEY_HIGH_SHIFT) /* special key conrtol        */
#define ME_ALT         (0x04 << ME_KEY_HIGH_SHIFT) /* special key alt            */
#define ME_SPECIAL     (0x08 << ME_KEY_HIGH_SHIFT) /* special key (function keys) */
#define ME_PREFIX_NUM  16                          /* the number of prefixes     */
#define ME_PREFIX_BIT  (ME_KEY_HIGH_SHIFT+4)       /* the number of prefixes     */
#define ME_PREFIX_MASK (0xf0 << ME_KEY_HIGH_SHIFT) /* the prefix bit mask        */
#define ME_PREFIX1     (0x10 << ME_KEY_HIGH_SHIFT) /* prefix 1 flag, or'ed in    */
#define ME_PREFIX2     (0x20 << ME_KEY_HIGH_SHIFT) /* prefix 2 flag, or'ed in    */
#define ME_PREFIX3     (0x30 << ME_KEY_HIGH_SHIFT) /* prefix 3 flag, or'ed in    */
#define ME_PREFIX4     (0x40 << ME_KEY_HIGH_SHIFT) /* prefix 4 flag, or'ed in    */
#define ME_INVALID_KEY 0x0000                      /* an invalid key number      */
#define meKeyIsChar(kk) (((kk) & ~ME_KEY_CHAR) == 0)
/* a key char below this can be looked up in a byte string */
#if MEOPT_UNICODE
#define meKEY_BYTE_MAX  0x80
#else
#define meKEY_BYTE_MAX  0x100
#endif
#define meKEYSTR_LEN_MAX 8                      /* longest key in a key string  */

/* Status defines */
#define meABORT  -1                             /* Death, ^G, abort, etc.       */
#define meFALSE   0                             /* False, no, bad, etc.         */
#define meTRUE    1                             /* True, yes, good, etc.        */

/* Keyboard states */
#define meSTOP    0                             /* keyboard macro not in use    */
#define mePLAY    1                             /*                playing       */
#define meRECORD  2                             /*                recording     */
#define meIDLE    3                             /* keyboard not in use/idle     */

/* Search etc. directions */
#define meFORWARD 0                             /* forward direction            */
#define meREVERSE 1                             /* backwards direction          */

/* Number of different history types & Maximum history size */
#define meHISTORY_COUNT 6
#define meHISTORY_SIZE 20

/* Last command states */
#define meCFCPCN  0x0001                        /* Last command was C-P, C-N    */
#define meCFKILL  0x0002                        /* Last command was a kill      */
#define meCFYANK  0x0004                        /* Last command was yank        */
#define meCFRYANK 0x0008                        /* Last command was reyank      */
#define meCFUNDO  0x0010                        /* Last command was undo        */

/* Path separator character used in pathname lists i.e. env variables */
#ifdef _UNIX
#define mePATH_CHAR ':'
#else
#define mePATH_CHAR ';'
#endif

/* Standard function prototypes used in various static tables */
typedef int (*meIFuncII)(int,int);
typedef int (*meIFuncSS)(const meUByte *, const meUByte *);
typedef int (*meIFuncSSI)(const meUByte *, const meUByte *, size_t);

/* Handling of special pointer types */
#define mePtrOffset(p,x)  ((meUByte *)(p) + x)
#ifdef _64BIT
#define meIntFromPtr(n)   ((meInt)(intptr_t)(n))
#define mePtrFromInt(n)   ((meUByte *)(intptr_t)(n))
#define mePtrFromStr(n)   ((void *) atoll((char *) n))
#else
#define meIntFromPtr(n)   ((meInt)(n))
#define mePtrFromInt(n)   ((meUByte *)(n))
#define mePtrFromStr(n)   ((void *) atoi((char *) n))
#endif

/* meStyle contains color and font information coded into an meInt the
 * following #defines and macros are used to manipulate them.
 */
typedef meUByte meColor;
#define meCOLOR_FDEFAULT 0
#define meCOLOR_BDEFAULT 1
#define meCOLOR_INVALID  0xff
#define meFColorCheck(x)   (((x)>=noColors)       ? meCOLOR_FDEFAULT : (x))
#define meBColorCheck(x)   (((x)>=noColors)       ? meCOLOR_BDEFAULT : (x))


typedef meUInt  meStyle;
#define meSTYLE_NDEFAULT  0x00000100
#define meSTYLE_RDEFAULT  0x00080001

#define meSTYLE_FCOLOR    0x000000ff
#define meSTYLE_BCOLOR    0x0000ff00
#define meSTYLE_FONT      0x001f0000
#define meSTYLE_BOLD      0x00010000
#define meSTYLE_ITALIC    0x00020000
#define meSTYLE_LIGHT     0x00040000
#define meSTYLE_REVERSE   0x00080000
#define meSTYLE_UNDERLINE 0x00100000
#define meSTYLE_CMPBCOLOR (meSTYLE_BCOLOR|meSTYLE_REVERSE)
#define meSTYLE_INVALID   0xffffffff

#define meFONT_COUNT      5
#define meFONT_BOLD       0x01
#define meFONT_ITALIC     0x02
#define meFONT_LIGHT      0x04
#define meFONT_REVERSE    0x08
#define meFONT_UNDERLINE  0x10
#define meFONT_MAX        0x20
#define meFONT_MASK       0x1f

#define meStyleSet(ss,fc,bc,ff) ((ss)=((fc)|((bc)<<8)|((ff)<<16)))
#define meStyleGetFColor(ss)    ((ss)&meSTYLE_FCOLOR)
#define meStyleGetBColor(ss)    (((ss)&meSTYLE_BCOLOR) >> 8)
#define meStyleGetFont(ss)      (((ss)&meSTYLE_FONT) >> 16)
#define meStyleCmp(s1,s2)       ((s1) != (s2))
#define meStyleCmpBColor(s1,s2) ((s1 & meSTYLE_CMPBCOLOR) != ((s2) & meSTYLE_CMPBCOLOR))

/* An meScheme is simply an index into the meStyle table.
 * Each scheme created by add-color-scheme consists of 8 meSTYLEs, as there
 * are upto 256 schemes there can be 8*256 styles hence its a meUShort.
 * note that users enter the base scheme number, i.e. 0, 1, 2, ...
 * which is then multiplied by 8 and stored, i.e. 0, 8, 16, ...
 */
typedef meUShort meScheme;
#define meSCHEME_NORMAL   0                     /* Normal style */
#define meSCHEME_RNORMAL  1                     /* Reverse normal style */
#define meSCHEME_CURRENT  2                     /* Current foreground colour */        
#define meSCHEME_RCURRENT 3                     /* Reverse current foreground colour */        
#define meSCHEME_SELECT   4                     /* Selected foreground colour */        
#define meSCHEME_RSELECT  5                     /* Reverse celected foreground colour */        
#define meSCHEME_CURSEL   6                     /* Current selected foreground color */
#define meSCHEME_RCURSEL  7                     /* Reverse current selected foreground color */
#define meSCHEME_STYLES   8                     /* Number of styles in a scheme */
#define meSCHEME_NDEFAULT 0
#define meSCHEME_RDEFAULT meSCHEME_STYLES
#define meSCHEME_INVALID   0xffff

#define meSCHEME_STYLE         0x0fff
#define meSCHEME_NOFONT        0x1000

#define meSchemeCheck(x)                 (((x)>=styleTableSize) ? meSCHEME_NDEFAULT:(x))
#define meSchemeGetStyle(x)              (styleTable[(x) & meSCHEME_STYLE])
#define meSchemeTestStyleHasFont(x)      (styleTable[(x) & meSCHEME_STYLE] & (meSTYLE_UNDERLINE|meSTYLE_ITALIC|meSTYLE_BOLD))
#define meSchemeTestNoFont(x)            ((x) & meSCHEME_NOFONT)
#define meSchemeSetNoFont(x)             ((x) | meSCHEME_NOFONT)
/*
 * All text is kept in circularly linked lists of "meLine" structures. These
 * begin at the header line (which is the blank line beyond the end of the
 * buffer). This line is pointed to by the "meBuffer". Each line contains a the
 * number of bytes in the line (the "used" size), the size of the text array,
 * and the text. The end of line is not stored as a byte; its implied. Future
 * additions will include update hints, and a list of marks into the line.
 */
/* due to packing sizeof(meLine) can waste precious bytes, avoid this by
 * calculating the real size ourselves, see asserts in meInit which check
 * these values are correct */
#if MEOPT_EXTENDED
typedef meUShort meLineFlag;                    /* In extended vers use 16 bits */
#else
typedef meUByte meLineFlag;
#endif

/* mode lines are 10 bytes longer than needed so small values can be splat in without overrun,
 * a UTF-8 char can take 4 bytes per cell */
#if MEOPT_UNICODE
#define meModeLineAllocSize(ww) (((ww)*4)+10)
#else
#define meModeLineAllocSize(ww) ((ww)+10)
#endif

typedef struct meLine
{
    struct meLine     *next;                    /* Link to the next line        */
    struct meLine     *prev;                    /* Link to the previous line    */
    meUShort           length;                  /* Used size                    */
    meLineFlag         flag;                    /* Line is marked if true       */
    meUByte            unused;                  /* length + unused = max size   */
    meUByte            text[1];                 /* A bunch of characters.       */
} meLine;

#define meMEMORY_BOUND          8               /* the size memory is rounded up to */
#define meLINE_ELEN_MAX         0x0fff0         /* maximum length a line can be when editing */
#define meLINE_LLEN_MAX         0x0ff00         /* maximum length a line can be when loaded */
#define meLINE_SIZE             ((size_t) (&(((meLine *) 0)->text[1])))
#define meLineMallocSize(ll)    ((meLINE_SIZE + (meMEMORY_BOUND-1) + (ll)) & ~(meMEMORY_BOUND-1))

#define meLINE_CHANGED          0x0001
#define meLINE_ANCHOR_AMARK     0x0002
#define meLINE_ANCHOR_NARROW    0x0004
#define meLINE_ANCHOR_OTHER     0x0008
#define meLINE_ANCHOR           (meLINE_ANCHOR_AMARK|meLINE_ANCHOR_NARROW|meLINE_ANCHOR_OTHER)
#define meLINE_NOEOL            0x0010          /* Save line with no \n or \0   */
/* The line's terminator has (or lacks) a \r or \n when the buffer's cr or lf mode says
 * otherwise, a line loaded from a file with inconsistent line endings saves unchanged */
#if MEOPT_EXTENDED
#define meLINE_EOLCR            0x0080
#define meLINE_EOLLF            0x0100
#else
#define meLINE_EOLCR            0x0020
#define meLINE_EOLLF            0x0040
#endif
#define meLINE_EOL_MASK         (meLINE_EOLCR|meLINE_EOLLF)
#if MEOPT_EXTENDED
#define meLINE_MARKUP           0x0020
#define meLINE_PROTECT          0x0040
#define meLINE_SET_MASK         0x0ff0
#define meLINE_SCHEME_MASK      0xf000
#define meLINE_SCHEME_MAX       0x10
#define meLINE_SCHEME_SHIFT     12
#define meLineIsSchemeSet(lp)   ((lp->flag & meLINE_SCHEME_MASK) != 0)
#define meLineGetSchemeIndex(lp) ((lp->flag & meLINE_SCHEME_MASK) >> meLINE_SCHEME_SHIFT)
#endif

#define meLineGetNext(lp)       ((lp)->next)
#define meLineGetPrev(lp)       ((lp)->prev)
#define meLineGetFlag(lp)       ((lp)->flag)
#define meLineGetChar(lp, n)    ((lp)->text[(n)])
#define meLineSetChar(lp, n, c) ((lp)->text[(n)]=(c))
#define meLineGetText(lp)       ((lp)->text)
#define meLineGetLength(lp)     ((lp)->length)
#define meLineGetMaxLength(lp)  (((int) (lp)->length) + ((int) (lp)->unused))

/*
 * There is a window structure allocated for every active display window. The
 * windows are kept in a big list, one per frame, in top to bottom screen order, with the
 * listhead at "frame->windowList". Each window contains its own values of dot and mark.
 * The flag field contains some bits that are set by commands to guide
 * redisplay; although this is a bit of a compromise in terms of decoupling,
 * the full blown redisplay is just too expensive to run for every input
 * character.
 * 
 * The physical screen extents of the window are contained in frameColumn, frameRow,
 * width depth. These define the physical extremities of the window, within
 * those boundaries lie the message line, scroll bar and text area. 
 * The separate window extents appear to duplicate some of the existing values,
 * (which they do), however they do serve a purpose in that they decouple the 
 * window tesselation and layout (i.e. where a window is positioned on the
 * screen) from having to have any knowledge about the exact format of the 
 * contents of the window, thereby reducing maintenance of the tesselation 
 * code which is a bit of a mind bender at times.
 * 
 * Note that the "updateFlags" are at the top. We access these alot on the display
 * side. Positioned here ensures that they are available immediatly without
 * any indirect offset - just give that compiler a hand. 
 */

/*
 * meWindow size limits, note that the minimum width must allow for the
 * narrow -> wide scroll-bar change as we don't want to resize all the windows
 * if the user makes this change */
#define meWINDOW_WIDTH_MIN  5           /* Minimum width of a window    */
#define meWINDOW_DEPTH_MIN  2           /* Minimum width of a window    */
/*
 * meWindow structure updateFlag values.
 * Define states to the display drivers to update the screen. 
 */
#define WFFORCE       0x0001            /* Window needs forced reframe  */
#define WFRESIZE      0x0002            /* Reset the width of lines.    */
#define WFMOVEL       0x0004            /* Movement from line to line   */
#define WFMOVEC       0x0008            /* Movement from col to col     */
#define WFMAIN        0x0010            /* Update window main area      */
#define WFMODE        0x0020            /* Update window mode line      */
#define WFDOT         0x0040            /* Redraw windows dot line      */
#define WFREDRAW      0x0080            /* Redraw main window area      */
#define WFSBSPLIT     0x0100            /* Scroll split has changed     */
#define WFSBUP        0x0200            /* Scroll up arrow change       */
#define WFSBUSHAFT    0x0400            /* Scroll bar up shaft change   */
#define WFSBBOX       0x0800            /* Scroll bar box change        */
#define WFSBDSHAFT    0x1000            /* Scroll bar down shaft change */
#define WFSBDOWN      0x2000            /* Scroll bar down arrow change */
#define WFSBML        0x4000            /* Scroll bar mode line changed */
#define WFSELHIL      0x8000            /* Selection highlight changed  */
#define WFSELDRAWN    0x10000           /* Editing within a line        */
#define WFLOOKBK      0x20000           /* Check the hilight look-back  */
/* Composite mode to force an update of the scroll box */
#define WFSBOX        (WFSBUSHAFT|WFSBBOX|WFSBDSHAFT)    
/* Composite mode to force update of the scroll bar */
#define WFSBAR        (WFSBSPLIT|WFSBUP|WFSBDOWN|WFSBML|WFSBOX)

/* A garbage update of the screen adds following modes */
#define WFUPGAR       (WFMODE|WFRESIZE|WFSBAR)

/*
 * meWindow structure flags values.
 */
#define meWINDOW_LOCK_WIDTH   0x0001    /* Lock the width of the window */
#define meWINDOW_LOCK_DEPTH   0x0002    /* Lock the depth of the window */
#define meWINDOW_LOCK_BUFFER  0x0004    /* Lock the buffer shown        */
#define meWINDOW_NO_CMP       0x0008    /* Exclude from compare-windows */
#define meWINDOW_NO_NEXT      0x0010    /* Exclude from next/prev-window*/
#define meWINDOW_NO_OTHER_DEL 0x0020    /* Exclude from del-other-window*/
#define meWINDOW_NO_DELETE    0x0040    /* Cannot delete window         */
#define meWINDOW_NO_SPLIT     0x0080    /* Cannot split window          */
#define meWINDOW_NOT_ALONE    0x0100    /* Cannot exist alone           */

/*
 * meWindow structure vertScrollBarMode values.
 * Modes define the sroll bar state.
 */
#define WMVWIDE 0x01                    /* PUBLIC:  Wide vert divider 2 chars    */
#define WMUP    0x02                    /* PUBLIC:  Has upper end cap            */
#define WMDOWN  0x04                    /* PUBLIC:  Has lower end cap            */
#define WMBOTTM 0x08                    /* PUBLIC:  Has a mode line character    */
#define WMSCROL 0x10                    /* PUBLIC:  Has a box on scrolling shaft */
#define WMRVBOX 0x20                    /* PUBLIC:  Reverse video on box         */
#define WMHWIDE 0x40                    /* PUBLIC:  Wide horz divider 2 chars    */
#define WMSPLIT 0x80                    /* PUBLIC:  Has a splitter               */
#define WMVBAR  0x100                   /* PUBLIC:  Window has a vertical bar    */
#define WMHORIZ 0x200                   /* PRIVATE: This is a horizontal bar     */
#define WMWIDE  0x400                   /* PRIVATE: Wide scroll-bar (internal)   */

/* The user interface mask for the scroll mode */
#define WMUSER  (WMVWIDE|WMUP|WMDOWN|WMBOTTM|WMSCROL|WMRVBOX|WMHWIDE|WMSPLIT|WMVBAR)
/*
 * Define the window character array. This is a fixed array of 
 * characters which define the window components
 */
/* Mode line */
#define WCMLCWSEP     0                  /* Mode line current window sep  (=)*/
#define WCMLIWSEP     1                  /* Mode line inactive window sep (-)*/
#define WCMLROOT      2                  /* Mode line root indicatior     (#)*/
#define WCMLBCHNG     3                  /* Mode line buffer changed char (*)*/
#define WCMLBVIEW     4                  /* Mode line buffer view char    (%)*/
/* Scroll Bar */
#define WCVSBSPLIT    5                  /* Buffer split character #1        */
#define WCVSBUP       6                  /* Scroll bar up character          */
#define WCVSBUSHAFT   7                  /* Scroll bar up shaft character    */
#define WCVSBBOX      8                  /* Scroll bar box character         */
#define WCVSBDSHAFT   9                  /* Scroll bar down shaft character  */
#define WCVSBDOWN    10                  /* Scroll bar down character        */
#define WCVSBML      11                  /* Scroll bar/mode line point       */
#define WCVSBSPLIT1  12                  /* Buffer split character #1        */
#define WCVSBSPLIT2  13                  /* Buffer split character #2        */
#define WCVSBUP1     14                  /* Wide scroll bar up char #1       */
#define WCVSBUP2     15                  /* Wide scroll bar up char #2       */
#define WCVSBUSHAFT1 16                  /* Wide scroll bar up shaft char #1 */
#define WCVSBUSHAFT2 17                  /* Wide scroll bar up shaft char #2 */
#define WCVSBBOX1    18                  /* Wide scroll bar box char #1      */
#define WCVSBBOX2    19                  /* Wide scroll bar box char #2      */
#define WCVSBDSHAFT1 20                  /* Wide scroll bar dn shaft char #1 */
#define WCVSBDSHAFT2 21                  /* Wide scroll bar dn shaft char #2 */
#define WCVSBDOWN1   22                  /* Wide scroll bar down char #1     */
#define WCVSBDOWN2   23                  /* Wide scroll bar down char #2     */
#define WCVSBML1     24                  /* Wide scroll bar/mode point #1    */
#define WCVSBML2     25                  /* Wide scroll bar/mode point #2    */
#define WCHSBSPLIT   26                  /* Buffer split character #1        */
#define WCHSBUP      27                  /* Scroll bar up character          */
#define WCHSBUSHAFT  28                  /* Scroll bar up shaft character    */
#define WCHSBBOX     29                  /* Scroll bar box character         */
#define WCHSBDSHAFT  30                  /* Scroll bar down shaft character  */
#define WCHSBDOWN    31                  /* Scroll bar down character        */
#define WCHSBML      32                  /* Scroll bar/mode line point       */
#define WCHSBSPLIT1  33                  /* Buffer split character #1        */
#define WCHSBSPLIT2  34                  /* Buffer split character #2        */
#define WCHSBUP1     35                  /* Wide scroll bar up char #1       */
#define WCHSBUP2     36                  /* Wide scroll bar up char #2       */
#define WCHSBUSHAFT1 37                  /* Wide scroll bar up shaft char #1 */
#define WCHSBUSHAFT2 38                  /* Wide scroll bar up shaft char #2 */
#define WCHSBBOX1    39                  /* Wide scroll bar box char #1      */
#define WCHSBBOX2    40                  /* Wide scroll bar box char #2      */
#define WCHSBDSHAFT1 41                  /* Wide scroll bar dn shaft char #1 */
#define WCHSBDSHAFT2 42                  /* Wide scroll bar dn shaft char #2 */
#define WCHSBDOWN1   43                  /* Wide scroll bar down char #1     */
#define WCHSBDOWN2   44                  /* Wide scroll bar down char #2     */
#define WCHSBML1     45                  /* Wide scroll bar/mode point #1    */
#define WCHSBML2     46                  /* Wide scroll bar/mode point #2    */
#define WCOSDTTLBR   47                  /* Osd title bar char               */
#define WCOSDTTLKLL  48                  /* Osd title bar kill char          */
#define WCOSDRESIZE  49                  /* Osd resize char                  */
#define WCOSDBTTOPN  50                  /* Osd button start char e.g. '['   */
#define WCOSDDBTTOPN 51                  /* Osd default button start e.g. '>'*/
#define WCOSDBTTCLS  52                  /* Osd button close char e.g. ']'   */
#define WCOSDDBTTCLS 53                  /* Osd default button close e.g. '<'*/
#define WCDISPTAB    54                  /* Display tab char                 */
#define WCDISPCR     55                  /* Display new-line char            */
#define WCDISPSPACE  56                  /* Display space char               */
#define WCDISPTXTLFT 57                  /* Display text off to left         */
#define WCDISPTXTRIG 58                  /* Display text off to right        */
#define WCDISPSPLTLN 59                  /* Display split line char (ipipe)  */
#define WCLEN        60                  /* Number of characters             */

/* The box chars BC=Box Chars, N=North, E=East, S=South, W=West,
 * So BCNS = Box Char which has lines from North & South to centre, i.e. 
 *           the vertical line |
 *    BCNESW = the + etc.
 */
#define BCNS         0
#define BCES         1
#define BCSW         2
#define BCNE         3
#define BCNW         4
#define BCESW        5
#define BCNES        6
#define BCNESW       7
#define BCNSW        8
#define BCNEW        9
#define BCEW        10
#define BCLEN       11                          /* Number of characters         */

typedef struct  meWindow {
    meUInt             updateFlags;             /* Window update flags.         */
    struct  meWindow  *next;                    /* Next window                  */
    struct  meWindow  *prev;                    /* Previous window              */
    struct  meWindow  *videoNext;               /* meVideo thread of windows    */
    struct  meVideo   *video;                   /* Virtual video block          */
    struct  meBuffer  *buffer;                  /* Buffer displayed in window   */
    struct  meBuffer  *bufferLast;              /* Last Buffer displayed        */
    meLine            *dotLine;                 /* Line containing "."          */
    meLine            *markLine;                /* Line containing "mark"       */
    meLine            *modeLine;                /* window's mode-line buffer    */
    meLine            *dotCharOffset;           /* Current lines char offsets   */
    meInt              vertScroll;              /* windows top line number      */
    meInt              horzScroll;              /* cur horizontal scroll column */
    meInt              horzScrollRest;          /* the horizontal scroll column */
    meInt              dotLineNo;               /* current line number          */
    meInt              markLineNo;              /* current mark line number     */
#if MEOPT_EXTENDED
    meInt              id;                      /* $window-id                   */
#endif
    meShort            windowRecenter;          /* If NZ, forcing row.          */
    meUShort           dotOffset;               /* Byte offset for "."          */
    meUShort           markOffset;              /* Byte offset for "mark"       */
    meUShort           frameRow;                /* Window starting row          */
    meUShort           frameColumn;             /* Window starting column       */
    meUShort           width;                   /* Window number text columns   */
    meUShort           depth;                   /* Window number text rows      */
    meUShort           textDepth;               /* # of rows of text in window  */
    meUShort           textWidth;               /* Video number of columns      */
    meUShort           marginWidth;             /* The margin for the window    */
#if MEOPT_EXTENDED
    meUShort           flags;                   /* $window-flags                */
#endif
#if MEOPT_SCROLL
    meUShort           vertScrollBarPos[WCVSBML-WCVSBSPLIT+1];
                                                /* Vert Scroll bar positions    */
    meUShort           vertScrollBarMode;       /* Operating mode of window     */
#endif
} meWindow;

/* SWP 2002-01-09 - Windows file timestamps use 2 longs, a dwHigh and a dwLow
 *                  to count the 100 nanosecs since 1601-01-01 (why???)
 *                  So create an meFiletime type to handle this which is
 *                  then used everywhere else.
 */
#ifdef _WIN32

typedef FILETIME meFiletime;

/* initialize to a recognizable duff value */
#define meFiletimeInit(t1)            ((t1).dwHighDateTime = (t1).dwLowDateTime = -1)
#define meFiletimeIsSet(t1)           (((t1).dwHighDateTime != -1) || ((t1).dwLowDateTime != -1))

/* return meTRUE if t1 == t2 */
#define meFiletimeIsSame(t1,t2)                 \
(((t1).dwHighDateTime == (t2).dwHighDateTime) && ((t1).dwLowDateTime == (t2).dwLowDateTime))
#define meFiletimeIsNotSame(t1,t2)              \
(((t1).dwHighDateTime != (t2).dwHighDateTime) || ((t1).dwLowDateTime != (t2).dwLowDateTime))

/* return meTRUE if t1 is newer than t2 */
#define meFiletimeIsModified(t1,t2)             \
(((t1).dwHighDateTime == (t2).dwHighDateTime) ? \
 ((t1).dwLowDateTime > (t2).dwLowDateTime):((t1).dwHighDateTime > (t2).dwHighDateTime))

#else
#ifdef _UNIX
typedef meTime meFiletime;
#else
typedef meUInt meFiletime;
#endif

/* initialize to a recognizable duff value */
#define meFiletimeInit(t1)            ((t1) = 0)
#define meFiletimeIsSet(t1)           ((t1) != 0)

/* return meTRUE if t1 == t2 */
#define meFiletimeIsSame(t1,t2)       ((t1) == (t2))
#define meFiletimeIsNotSame(t1,t2)    ((t1) != (t2))

/* return meTRUE if t1 is newer than t2 */
#define meFiletimeIsModified(t1,t2)   ((t1) > (t2))

#endif

/* meStat Contains the file node information */
typedef struct {
    meFiletime         stmtime;                 /* modification time of file    */
    meUInt             stsizeHigh;              /* File's Size (higher 4bytes)  */
    meUInt             stsizeLow;               /* File's Size (lower 4bytes)   */
#ifdef _UNIX
    uid_t              stuid;                   /* File's User id               */
    gid_t              stgid;                   /* File's Group id              */
    dev_t              stdev;                   /* Files device ID no.          */
    ino_t              stino;                   /* Files Inode number           */
#endif
    meUShort           stmode;                  /* file mode flags              */
} meStat;
#define meStatCopy(dd,ss) memcpy(dd,ss,sizeof(meStat))

/*
 * meAbbrev
 * 
 * structure to store info on an abbreviation file
 */
typedef struct meAbbrev {
    struct meAbbrev   *next;                    /* Pointer to the next abrev    */
    meLine             hlp;                     /* head line                    */
    meUByte            loaded;                  /* modification time of file    */
    meUByte            fname[1];                /* Users abrev file name        */
} meAbbrev;

/* structure to hold user variables and their definitions */
typedef struct meVariable
{
    struct meVariable *next;                    /* Next pointer, MUST BE FIRST  */
    meUByte           *value;                   /* value (string)               */
#if MEOPT_CMDHASH
    meUInt             hash;                    /* name hash for rapid search   */
#endif
    meUByte            name[1];                 /* name of user variable        */
} meVariable;


/* structure for the name binding table */

typedef struct meCommand {
    struct meCommand  *anext;                   /* alphabetically next command  */
#if MEOPT_CMDHASH
    struct meCommand  *hnext;                   /* next command in hash table   */
#endif
    meUByte           *name;                    /* name of command              */
    meIFuncII          func;                    /* function name is bound to    */
#if MEOPT_EXTENDED
    meVariable        *varList;                 /* command variables list       */
#endif
#if MEOPT_CMDHASH
    meUInt             hash;                    /* next command in hash table   */
#endif
    int                id;                      /* command id number            */
} meCommand;

typedef struct meMacro {
    meCommand         *anext;                   /* alphabetically next command  */
#if MEOPT_CMDHASH
    meCommand         *hnext;                   /* next command in hash table   */
#endif
    meUByte           *name;                    /* name of macro                */
    meLine            *hlp;                     /* Head line of macro           */
#if MEOPT_EXTENDED
    meVariable        *varList;                 /* command variables list       */
#endif
#if MEOPT_CMDHASH
    meUInt             hash;                    /* next command in hash table   */
#endif
    int                id;                      /* command id number            */
#if MEOPT_EXTENDED
    meUByte           *fname;                   /* file name for file-macros    */
#endif
#if MEOPT_CALLBACK
    meTime             callback;                /* callback time for macro      */
#endif
} meMacro;

#define meMACRO_HIDE  meLINE_ANCHOR_AMARK       /* Hide the function            */
#define meMACRO_EXEC  meLINE_ANCHOR_NARROW      /* Buffer is being executed     */
#define meMACRO_FILE  meLINE_ANCHOR_OTHER       /* macro file define            */
#define meMACRO_SOURCE meLINE_NOEOL             /* keeps its source, the head line's text is its file */


/* An alphabetic mark is as follows. Alphabetic marks are implemented as a
 * linked list of amark structures, with the head of the list being pointed to
 * by anchorList in the buffer structure.
 */
typedef struct meAnchor {
    struct meAnchor   *next;                    /* pointer to next anchor       */
    meLine            *line;                    /* pointer to anchor line       */
    meInt              name;                    /* anchor name                  */
    meUShort           offs;                    /* anchor line offset           */
    meUByte            frwd;                    /* anchor likely near top half  */
} meAnchor;

#define meANCHOR_TYPE_MASK     0xff000000
#define meANCHOR_EXEC_BUFFER   0x01000001
#define meANCHOR_ABS_LINE      0x01000002
#define meANCHOR_FILL_DOT      0x01000003
#define meANCHOR_IPIPE_DOT     0x01000004
#define meANCHOR_NARROW        0x02000000
#define meANCHOR_POSITION_DOT  0x03000000
#define meANCHOR_POSITION_MARK 0x04000000
#define meANCHOR_REGION        0x05000000
#define meANCHOR_EXSTRPOS      0x000000fe

#define meAnchorGetNext(aa)     ((aa)->next)
#define meAnchorGetName(aa)     ((aa)->name)
#define meAnchorGetType(aa)     (meAnchorGetName(aa) & meANCHOR_TYPE_MASK)
#define meAnchorGetLine(aa)     ((aa)->line)
#define meAnchorGetOffset(aa)   ((aa)->offset)
#define meAnchorGetLineFlag(aa) \
((meAnchorGetType(aa) == 0) ? meLINE_ANCHOR_AMARK : \
 (meAnchorGetType(aa) == meANCHOR_NARROW) ? meLINE_ANCHOR_NARROW : meLINE_ANCHOR_OTHER)

/* A position, stores the current window, buffer, line etc which can
 * be restore later, used by push-position and pop-position */
typedef struct mePosition {
    struct mePosition *next;                    /* pointer to previous position (stack)      */
    meWindow          *window;                  /* Current window                            */
    struct meBuffer   *buffer;                  /* windows buffer                            */
    meInt              anchor;                  /* Anchor name                               */
    meInt              vertScroll;              /* windows top line number                   */
    meInt              horzScroll;              /* cur horizontal scroll column              */
    meInt              horzScrollRest;          /* the horizontal scroll column              */
    meInt              dotLineNo;               /* current line number                       */
    meInt              markLineNo;              /* current mark line number                  */
    meUShort           winMinRow;               /* Which window - store the co-ordinate      */
    meUShort           winMinCol;               /* so we can restore to the best matching    */
    meUShort           winMaxRow;               /* window on a goto - this greatly improves  */
    meUShort           winMaxCol;               /* its use.                                  */
    meUShort           dotOffset;               /* Byte offset for "."                       */
    meUShort           markOffset;              /* Byte offset for "mark"       */
    meUShort           flags;                   /* Whats stored bit mask                     */
    meUShort           name;                    /* position name, (letter associated with it)*/
} mePosition;
#define mePOS_WINDOW    0x001
#define mePOS_WINXSCRL  0x002
#define mePOS_WINXCSCRL 0x004
#define mePOS_WINYSCRL  0x008
#define mePOS_BUFFER    0x010
#define mePOS_LINEMRK   0x020
#define mePOS_LINENO    0x040
#define mePOS_LINEOFF   0x080
#define mePOS_MLINEMRK  0x100
#define mePOS_MLINENO   0x200
#define mePOS_MLINEOFF  0x400
#define mePOS_DEFAULT   \
(mePOS_WINDOW|mePOS_WINXSCRL|mePOS_WINXCSCRL|mePOS_WINYSCRL|mePOS_BUFFER|mePOS_LINEMRK)

#if MEOPT_MAJORMODE
typedef struct meMajorMode
{
    struct meMajorMode *next;
    meUByte *cidLabel;
    meUByte *extList;
    meUByte *name;
    meInt    ftest;
    meInt    fhook;
    meInt    bhook;
    meInt    ehook;
    meInt    dhook;
    meUByte  cidLabelLen;
    meUByte  id[1];
} meMajorMode;
#define meMAJORMODE_ID_SIZE 16
#define meMAJORMODE_CIDL_SIZE 32
#define meMAJORMODE_EXTL_SIZE 512
#endif

#if MEOPT_NARROW

typedef struct meNarrow {
    struct meNarrow   *next;                    /* pointer to next narrow in list            */
    struct meNarrow   *prev;                    /* pointer to previous narrow in list        */
    meLine            *slp;                     /* pointer to narrow start line              */
    meLine            *elp;                     /* pointer to narrow end line                */
    meLine            *markupLine;              /* pointer to the markup line                */
    meInt              noLines;                 /* Number of lines narrowed out              */
    meInt              sln;                     /* Narrows start line number                 */
    meInt              name;                    /* anchor name                               */
    meInt              markupCmd;               /* Command called to create markup line text */
    meInt              expanded;                /* Set to order when temporarily expanded    */
    meUByte            scheme;                  /* Line scheme used                          */
} meNarrow;

/* the following is encoded in the narrow name */
#define meNARROW_TYPE_OUT       0x00100000
#define meNARROW_TYPE_TO_BOTTOM 0x00200000
#define meNARROW_TYPE_TO_TOP    0x00300000
#define meNARROW_TYPE_ALT       0x00400000          /* ipipe alternate screen */
#define meNARROW_TYPE_MASK      0x00f00000
#define meNARROW_NUMBER_MASK    0x000fffff
/* number then type */
#define meNarrowNameGetOrder(name)     ((((name) & meNARROW_NUMBER_MASK) << 4) | (((name) & meNARROW_TYPE_MASK) >> 20))
#define meNarrowNameGetMarkupArg(name) (((name) & meNARROW_TYPE_MASK) >> 20)

#endif

/*
 * Text is kept in buffers. A buffer header, described below, exists for every
 * buffer in the system. The buffers are kept in a big list, so that commands
 * that search for a buffer by name can find the buffer header. There is a
 * safe store for the dot and mark in the header, but this is only valid if
 * the buffer is not being displayed (that is, if "windowCount" is 0). The text for
 * the buffer is kept in a circularly linked list of lines, with a pointer to
 * the header line in "baseLine".
 * Buffers may be "Inactive" which means the files accosiated with them
 * have not been read in yet. These get read in at "use buffer" time.
 */
/* A named single byte code page, the Unicode char of each byte from 0x80 (0 if none). Pages
 * are shared and never freed until exit, spelling keeps an ignore dictionary for each page */
typedef struct meCodePage {
    struct meCodePage *next;
    struct meDictionary *spellIgnore;
    meUShort           chrToUni[128];
    meUByte            name[2];
} meCodePage;

typedef struct  meBuffer {
    struct  meBuffer  *next;                    /* Link to next struct meBuffer */
    meCodePage        *codePage;                /* code page of a single byte file, else NULL */
#if MEOPT_ABBREV
    meAbbrev          *abbrevFile;              /* Abreviation file             */
#endif
    meAnchor          *anchorList;              /* pointer to the mark list     */
#if MEOPT_LOCALBIND
    struct meBind     *bindList;                /* pointer to local bindings    */
#endif
#if MEOPT_MAJORMODE
    meMajorMode       *majorMode;               /* pointer to major-mode        */
#endif
#if MEOPT_NARROW
    meNarrow          *narrow;                  /* pointer to narrow structures */
#endif
#if MEOPT_EXTENDED
    meVariable        *varList;                 /* User local buffer variables  */
#endif
    meStat             stats;                   /* file stats - inc. mod time   */
    meLine            *dotLine;                 /* Link to "." meLine structure */
    meLine            *markLine;                /* Link to mark meLine          */
    meLine            *baseLine;                /* Link to the header meLine    */
    meUByte           *fileName;                /* File name                    */
    meUByte           *name;                    /* Buffer name                  */
#if MEOPT_EXTENDED
    meUByte           *modeLineStr;             /* buffer mode-line format      */
#endif
#if MEOPT_CRYPT
    meUInt            *cryptKey;                /* current encrypted key        */
#endif
#if MEOPT_UNDO
    struct meUndoNode *undoHead;                /* First undo node              */
    struct meUndoNode *undoTail;                /* Last undo node               */
    meUInt             undoContFlag;            /* Was the last undo this com'd?*/ 
#endif
    meTime             autoTime;                /* auto-save time for file      */
    meInt              vertScroll;              /* Windows top line number      */
    meInt              dotLineNo;               /* current line number          */
    meInt              markLineNo;              /* current mark line number     */
    meInt              lineCount;               /* end line number              */
#if MEOPT_MAJORMODE
    meInt              fhook;                   /* file hook function           */
    meInt              bhook;                   /* b buffer hook function       */
    meInt              dhook;                   /* d buffer hook function       */
    meInt              ehook;                   /* e buffer hook function       */
#endif
#if MEOPT_EXTENDED
    meInt              inputFunc;               /* input handle function        */
#endif
#if MEOPT_IPIPES
    meInt              ipipeFunc;               /* ipipe input handle function  */
#endif
    meInt              histNo;                  /* Buff switch hist no.         */
    meMode             mode;                    /* editor mode of this buffer   */
    meUShort           dotOffset;               /* Offset of "." in dot meLine  */
    meUShort           markOffset;              /* Offset of mark in mark Line  */
#if MEOPT_LOCALBIND
    meUShort           bindCount;
#endif
#if MEOPT_WORDPRO
    meUShort           fillcol;                 /* Current fill column          */
#endif
#if MEOPT_COLOR
    meScheme           scheme;                  /* Current scheme index         */
#endif
#if MEOPT_HILIGHT
    meScheme           lscheme[meLINE_SCHEME_MAX]; /* line scheme index         */
    meUByte            lschemeNext;             /* Next line scheme index       */
#endif
    meUByte            fileFlag;                /* file type & attrib flags     */
    meUByte            fileKeep;                /* file checks to preserve, meFILEKEEP_* */
    meUByte            intFlag;                 /* internal buffer flags        */
    meUByte            windowCount;             /* Count of windows on buffer   */
#if MEOPT_EXTENDED
    meUByte            isWordMask;              /* isWord lookup table bit mask */
#endif
#if MEOPT_UNICODE
    meUByte            encoding;                /* file encoding, meENCODING_*  */
#endif
#if MEOPT_IPIPES
    meUShort           ipipeFlags;              /* ipipe creation flags and state */
#endif
    meUByte            modeLineFlags;           /* buffer mode-line flags       */
#if MEOPT_HILIGHT
    meUByte            hilight;                 /* hilight number               */
    meUByte            indent;                  /* indent number                */
#endif
#if MEOPT_WORDPRO
    meUByte            fillmode;                /* Justification mode           */
#endif
    meUByte            tabWidth;                /* Virtual tab size             */
    meUByte            indentWidth;             /* Real tab size                */
} meBuffer;


#define meBFFLAG_DIR     0x01
#define meBFFLAG_BINARY  0x02
#define meBFFLAG_LTDIFF  0x04

/* bp->fileKeep - file check conditions the user chose to preserve, cleared on re-read */
#define meFILEKEEP_NUL   0x01
#define meFILEKEEP_EOL   0x02
#define meFILEKEEP_NOEOL 0x04
#define meFILEKEEP_RAW   0x08
#define meFILEKEEP_HTTPHDR 0x10                 /* the load sets the :http-* variables, cleared as it starts */
#define meFILEKEEP_COOKIESEND 0x20              /* the load sends the jar's cookies, likewise */
#define meFILEKEEP_COOKIEUPDT 0x40              /* the load stores Set-Cookie in the jar, likewise */


#define BIFBLOW    0x01                         /* Buffer is to be blown away (bclear)  */
#define BIFLOAD    0x02                         /* Used on a reload to check tim        */
#define BIFLOCK    0x04                         /* Used in ipipe to flag a lock         */
#define BIFNACT    0x08                         /* The buffer is inactive               */
#define BIFFILE    0x10                         /* The buffer is a file - used at creation only */
#define BIFNODEL   0x20                         /* The buffer cannot be deleted         */
#define BIFNOHOOK  0x40                         /* Don't apply any context file hook    */
#define BIFREADMSG 0x80                         /* Show the read message, even in a macro */


/*
 * The starting position of a region, and the size of the region in
 * characters, is kept in a region structure.  Used by the region commands.
 */
typedef struct  {
    meInt              size;                    /* Length in characters.        */
    meInt              lineNo;                  /* Origin meLine number.        */
    meLine            *line;                    /* Origin meLine address.       */
    meUShort           offset;                  /* Origin meLine offset.        */
} meRegion;


/* structure for the table of initial key bindings */

typedef struct meBind {
    meKey              code;                    /* Key code                     */
    meUShort           index;
    meUInt             arg;
} meBind;


/* The editor holds deleted text chunks in the meKillNode buffer. The
   kill buffer is logically a stream of ascii characters, however
   due to its unpredicatable size, it gets implemented as a linked
   list of chunks. (The d_ prefix is for "deleted" text, as k_
   was taken up by the keycode structure */

typedef struct meKillNode {
    struct meKillNode *next;                    /* link to next chunk, NULL if last */
    meUByte            data[1];                 /* First byte of the data (nil trm) */
} meKillNode;

/*
 * meKillNode chunks are pointed at by a linked list, which could be very long indeed,
 * saving all the text deleted per session. In practice the number of deleted
 * chunks is kept to a predefined number. A new (ie most recent) delete is
 * inserted into the head of the chain.
 *
 * The structure after a couple of deletes is therefore:
 *
 *      --------------                  ------------------
 *      | klhead     |  ----------->    | meKillNode     |  ---------> ....
 *      |            |  kill            |                |  next
 *      --------------                  ------------------
 *              |                       most recent delete
 *              | next
 *              V
 *      ----------------                ------------------
 *      | klhead->next |  ----------->  | meKillNode     |  ---------> ....
 *      |              |                |                |  next
 *      ----------------                ------------------
 *              |                       second most recent delete
 *              |
 *              V
 *      ------------------              ------------------
 *      | klhead->next   | -----------> | meKillNode     |  ---------> ....
 *      |       ->next   |              |                |  next
 *      ------------------              ------------------
 *              |                       first delete in session
 *              |
 *              V
 *            N U L L
 *
 * The final thing to know about klist structures is that the kl_type field
 * can take on one of two possible values, if set to meCFKILL, then it contains
 * killed text, if not (ie it is zero) it contains deleted text. The important
 * difference between killed and deleted text is that killed text goes in
 * large chunks, whereas deleted text happens in single character throws. It
 * is therefore possible in single character deletions, to look to see what
 * type of text is stored in a given kill buffer and so know whether to
 * create a new buffer for the soon-to-be-deleted text.
 */

#define meKILL_MAX      15                      /* number of kills held in kill list       */

typedef struct meKill {
    meKillNode        *kill;                    /* pointer to kill chunk                   */
    struct meKill     *next;                    /* link to next list element, NULL if last */
} meKill;


/** list of recognized user functions */

#define FUN_ARG1        0x01
#define FUN_ARG2        0x02
#define FUN_ARG3        0x04
#if MEOPT_EXTENDED
#define FUN_SETVAR      0x08
#define FUN_GETVAR      0x10
#endif
#define FUN_MONAMIC     FUN_ARG1
#define FUN_DYNAMIC     (FUN_ARG1|FUN_ARG2)
#define FUN_TRINAMIC    (FUN_ARG1|FUN_ARG2|FUN_ARG3)

#if MEOPT_HILIGHT

/* hilight init flags */
#define HFCASE     0x01
#define HFLOOKBLN  0x02
#define HFTOKEWS   0x04   /* treat a token end as a white space */
#define HFLOOKBSCH 0x08
/* second byte of flags, 0x100 and up, used by both hilights and indents - see meHilightGetFlags2 */
#define HF2PARENT  0x01   /* a branch to 0 from a scheme this branches to comes back to this */
/* hilight init internal flags */
#define HFRPLCDIFF 0x80

#define meHilightGetFlags(root)           ((root)->ignore)
#define meHilightGetFlags2(root)          ((root)->token[0])
#define meHilightGetTruncScheme(root)     ((root)->type)
#define meHilightGetLookBackLines(root)   ((int) ((size_t) ((root)->close)))
#define meHilightSetLookBackLines(root,v) ((root)->close = (meUByte *) (v))
#define meHilightGetLookBackScheme(root)  ((root)->tknSttOff)
#define meHilightGetColumnHilight(root)   ((meHilight *) ((root)->rclose))
#define meHilightSetColumnHilight(root,v) ((root)->rclose = (meUByte *) (v))
#define meHilightGetFromColumn(root)      meIntFromPtr((node)->close)
#define meHilightSetFromColumn(root,v)    ((node)->close = mePtrFromInt(v))
#define meHilightGetToColumn(root)        meIntFromPtr((node)->rtoken)
#define meHilightSetToColumn(root,v)      ((node)->rtoken = mePtrFromInt(v))

/* hilight token flags */
#define HLTOKEN    0x0001
#define HLENDLINE  0x0002
#define HLBRACKET  0x0004
#define HLCONTIN   0x0008
#define HLBRINEOL  0x0010
#define HLSTTLINE  0x0020
#define HLREPLACE  0x0040
#define HLBRANCH   0x0080
#define HLSOL      0x0100
#define HLVALID    0x0200
#define HLCOLUMN   0x0400
#define HLREPTOEOL 0x0800
#define HLONELNBT  0x0800
#define HLSNGLLNBT 0x1000

/* hilight token internal flags */
#define HLASOL     0x2000
#define HLASTTLINE 0x4000
#define HLRPLCDIFF 0x8000

/* indent init flags */
#define HICASE     0x01
#define HILOOKBSCH 0x02   /* this indent has a lookback indent scheme */
#define HICMODE    0x04   /* this indent uses the built in cmode      */
#define HIGFBELL   0x08   /* Ring bell if gotoFence fails             */
#define HICINDTPLV 0x10   /* C-mode indent top level (outside braces) */
#define HICJSCRIPT 0x20   /* C-mode uses the JavaScript line indent   */
#define HICJSXTAG  0x40   /* JavaScript line indent supports JSX tags */
#define HICPYTHON  0x80   /* C-mode uses the Python line indent       */
#define HIGOTCONT  0x80   /* INTERNAL ONLY: not used by C-Mode        */

#define meHICMODE_SIZE 10     /* no. of values, kept in token[1] onwards */

/* C-mode multi-line string types, set by indent "q" */
#define HICSTRTRIPLE 0x01  /* Java & C# """ ... """                    */
#define HICSTRVERB   0x02  /* C# @"..."                                */
#define HICSTRRAW    0x04  /* C++ R"x( ... )x"                         */

/* reasons for indenting a line */
#define INDENT_TAB    0         /* tab pressed or restyle                     */
#define INDENT_TYPED  1         /* newline about to be inserted or an indent
                                 * char such as a } was typed                 */
#define INDENT_NEW    2         /* newline inserted                           */
/* indentLine return value, the line can not be indented so insert a tab */
#define INDENT_NONE   2

#define meIndentGetFlags(ind)                meHilightGetFlags(ind)
#define meIndentGetLookBackLines(ind)        meHilightGetLookBackLines(ind)
#define meIndentSetLookBackLines(ind,v)      meHilightSetLookBackLines(ind,v)
#define meIndentGetLookBackScheme(ind)       meHilightGetLookBackScheme(ind)
#define meIndentGetStatementIndent(ind,bp)   meIndentGetIndent(ind->token[1],(bp)->indentWidth)
#define meIndentGetBraceIndent(ind,bp)       meIndentGetIndent(ind->token[2],(bp)->indentWidth)
#define meIndentGetBraceStatementIndent(ind,bp) meIndentGetIndent(ind->token[3],(bp)->indentWidth)
#define meIndentGetContinueIndent(ind,bp)    meIndentGetIndent(ind->token[4],(bp)->indentWidth)
#define meIndentGetContinueMax(ind,bp)       meIndentGetIndent(ind->token[5],(bp)->indentWidth)
#define meIndentGetSwitchIndent(ind,bp)      meIndentGetIndent(ind->token[6],(bp)->indentWidth)
#define meIndentGetCaseIndent(ind,bp)        meIndentGetIndent(ind->token[7],(bp)->indentWidth)
#define meIndentGetLabelIndent(ind,bp)       meIndentGetIndent(ind->token[8],(bp)->indentWidth)
#define meIndentGetCommentMargin(ind,bp)     meIndentGetIndent(ind->token[9],(bp)->indentWidth)
#define meIndentGetStringTypes(ind)          (ind->token[10])
#define meIndentGetCommentContinue(ind)      ((ind)->rtoken)
#define meIndentGetChangeFunc(ind)           ((ind)->type)
#define meIndentSetChangeFunc(ind,v)         ((ind)->type = (meUShort) (v))

typedef struct meHilight {
    struct meHilight **list;
    meUByte           *table; 
    meUByte           *close;
    meUByte           *tknEnd;          /* the token up to a \}, only set when what follows can vary in length */
    meUByte           *rtoken;
    meUByte           *rclose;
    meUShort           type; 
    meScheme           scheme;
    meUByte            tknSttOff; 
    meUByte            tknEndOff; 
    meUByte            clsSttOff; 
    meUByte            clsEndOff; 
    meUByte            tknSttTst; 
    meUByte            tknEndTst; 
    meUByte            ordSize; 
    meUByte            listSize; 
    meUByte            ignore;
    meUByte            token[1];
} meHilight;

#define TableLower (meUByte)(' ')
#define TableUpper (meUByte)('z')
#define TableSize  ((TableUpper - TableLower) + 3)
#define InTable(cc) (((meUByte)(cc) >= TableLower) &&  \
                     ((meUByte)(cc) <= TableUpper))
#define GetTableSlot(cc)                             \
(((meUByte)(cc) < TableLower) ? 0:                     \
 (((meUByte)(cc) > TableUpper) ? TableSize-2:          \
  ((meUByte)(cc)-TableLower+1)))
#define hilListSize(r) (r->ordSize + r->listSize)

#endif

/*
 * meSchemeSet
 * Hilighting screen structure. The structure contains blocks of style
 * information used to render the screen. Each block describes the style
 * (front and back color + font) and the column on which the style ends.
 */
typedef struct {
    meInt              column;                  /* change column */
    meScheme           scheme;                  /* style index */
} meSchemeSet;    

/*
 * Selection Highlighting 
 * The selection highlighting buffer retains information about the 
 * selection highlighting for the current buffer. The current restriction
 * is that only one buffer may have selection hilighting enabled
 */

typedef struct meSelection {
    meUShort           uFlags;                  /* Hilighting user flags     */
    meUShort           flags;                   /* Hilighting flags          */
    struct meBuffer   *bp;                      /* Selected hilight buffer   */
    meInt              dotLineNo;               /* Dot line number           */
    meInt              markLineNo;              /* Mark line number          */
    meInt              dotOffset;               /* Current line offset       */
    meInt              markOffset;              /* Current mark offset       */
    int                sline;                   /* Start line                */
    int                soff;                    /* Start offset              */
    int                eline;                   /* End line number           */
    int                eoff;                    /* End offset                */
} meSelection;

#define SELHIL_ACTIVE    0x0001                 /* Buffer has been edited    */
#define SELHIL_FIXED     0x0002                 /* Buffer has been edited    */
#define SELHIL_KEEP      0x0004                 /* Buffer has been edited    */
#define SELHIL_CHANGED   0x0008                 /* Hilighting been changed   */
#define SELHIL_SAME      0x0010                 /* Highlighting is same point*/

#define SELHILU_ACTIVE   0x0001                 /* Buffer has been edited    */
#define SELHILU_KEEP     0x0002                 /* Buffer has been edited    */

#define VFMESSL 0x0001                          /* Message line */
#define VFMENUL 0x0002                          /* Menu line changed flag */
#define VFMODEL 0x0004                          /* Mode line */
#define VFMAINL 0x0008                          /* Main line */
#define VFCURRL 0x0010                          /* Current line */
#define VFCHNGD 0x0020                          /* Changed flag */
#define VFSHBEG 0x0100                          /* Start of the selection hilight */
#define VFSHEND 0x0200                          /* End of the selection hilight */
#define VFSHALL 0x0400                          /* Whole line is selection hilighted */

#define VFSHMSK 0x0700                          /* Mask of the flags  */
#define VFTPMSK 0x003f                          /* Mask of the line type */

#define meHILSTK_SIZE 8                         /* Max depth of parent hilight schemes */

typedef struct  meVideoLine
{
    meWindow          *wind;
    meLine            *line;
    meUShort           endp;
    meUShort           flag;                    /* Flags */
    meScheme           eolScheme;               /* the EOL scheme */
#if MEOPT_HILIGHT
    meUByte            hilno;                   /* hilight-no */
    meUByte            hilstk[meHILSTK_SIZE];   /* parent hilight-nos, top first, 0 if none */
    meHilight         *bracket;
#endif
} meVideoLine;


/* Virtual Video Structure.
 * Provides the meVideoLine structure management for horizontal split
 * Windows. A single meVideo exists for each meVideoLine structure.
 */
typedef struct meVideo
{
    meVideoLine       *lineArray;               /* Pointer to the video block */
    meWindow          *window;                  /* Windows attached to video block */
    struct meVideo    *next;                    /* Next video item */
} meVideo;

/* Frame Store
 * The frame store holds the physical screen structure. This comprises the
 * text information and the colour information of each character on the
 * screen.
 *
 * The frame store is required primarily on windowing platforms such as
 * MS-Windows and X-Windows and allows the canvas to be regenerated 
 * without recomputing the contents of the window when the windowing
 * sub-system requires the window (or parts of the window) to be refreshed.
 * 
 * Hence rather than EMACS generating new lines every time we render from
 * the Frame buffer which contains a representation of the screen. (Color +
 * ASCII text information).
 * 
 * Under MS-Windows we receive a WM_PAINT message. This message may be received
 * when we are in focus or not (e.g. a window placed over ours and moved
 * will cause a WM_PAINT messaage for the area of the screen which has
 * become invalid).
 */

/* A screen cell - in a Unicode build a code point, the second cell of a wide character holds
 * meFRAMECHAR_CONT. Values below 0x20 are special display chars (box & window chars). With show
 * white space a combining mark is flagged meFRAMECHAR_CIRCLE, to be drawn on a dotted circle, in
 * the builds which can draw that, the others are given the circle alone */
#if MEOPT_UNICODE
typedef meUInt meFrameChar;
#define meFRAMECHAR_CONT 0x7fffffff
#define meFRAMECHAR_CIRCLE 0x40000000
#define meFrameCharIsCircle(cc) (((cc) & meFRAMECHAR_CIRCLE) && ((cc) != meFRAMECHAR_CONT))
#if (defined _WIN32) && !(defined _ME_WINDOW)
#define meFRAMECHAR_CIRCLE_MARK 0
#else
#define meFRAMECHAR_CIRCLE_MARK 1
#endif
/* A window build which can draw a combining mark with no spacing form on its own, its ink centred
 * in a cell, is given the mark, others its lookalike or \uXXXX */
#if MEOPT_FONTFALLBACK
#ifdef _WIN32
#define meFrameDrawsMarkWindow() 1
#else
/* X11 core fonts are drawn in the code page */
#define meFrameDrawsMarkWindow() meXftUsed()
#endif
#ifdef _ME_CONSOLE
#define meFrameDrawsMark() (!(meSystemCfg & meSYSTEM_CONSOLE) && meFrameDrawsMarkWindow())
#else
#define meFrameDrawsMark() meFrameDrawsMarkWindow()
#endif
#elif (defined _ME_MACOSNW)
/* the macOS native build has CoreText's font fallback */
#define meFrameDrawsMark() 1
#else
#define meFrameDrawsMark() 0
#endif
#else
typedef meUByte meFrameChar;
#endif

typedef struct
{
    meFrameChar       *text;                    /* Text held on the line. */
    meScheme          *scheme;                  /* index to the Style (fore + back + font) of each cell */
} meFrameLine;                                  /* Line of screen text */

/* the line's text follows its schemes in one allocation, aligned for meFrameChar */
#define meFrameLineSchemeSize(ww) (((ww)*sizeof(meScheme) + sizeof(meFrameChar) - 1) & ~(sizeof(meFrameChar) - 1))
#define meFrameLineAllocSize(ww)  (meFrameLineSchemeSize(ww) + ((ww)*sizeof(meFrameChar)))
#define meFrameLineText(scheme,ww) ((meFrameChar *) (((meUByte *) (scheme)) + meFrameLineSchemeSize(ww)))


#define meFRAME_HIDDEN     0x01
#define meFRAME_NOT_FOCUS  0x02
#define meFRAME_WIDTH_MAX  512
#define meFRAME_DEPTH_MAX  400

typedef struct meFrame
{
    struct meFrame    *next;
    meVideo            video;                   /* Virtual video - see display.c   */
    meFrameLine       *store;
    meWindow          *windowList;              /* Head of list of windows         */
    meWindow          *windowCur;               /* Current window                  */
    meLine            *mlLine;                  /* message line.                   */
    meUByte           *mlLineStore;             /* stored message line.            */
#ifdef _WINDOW
    meUByte           *titleBufferName;         /* Name of buffer used when last updated the title bar */
#endif
    void              *termData;                /* generic term data pointer       */
    int                cursorRow;               /* Location of the cursor in frame */
    int                cursorColumn;            /* Location of the cursor in frame */
    int                mainRow;                 /* Main Windows current row.       */
    int                mainColumn;              /* Main Windows current column     */
    int                mlColumn;                /* ml current column */
    int                mlColumnStore;           /* ml Store column */
    int                pokeColumnMin;           /* Minimum column extent of poke   */
    int                pokeColumnMax;           /* Maximum column extent of poke   */
    int                pokeRowMin;              /* Minimum row extent of poke      */
    int                pokeRowMax;              /* Maximum row extent of poke      */
#if MEOPT_EXTENDED
    meInt              id;                      /* $frame-id                       */
#endif
#if MEOPT_OSD
    meLine            *menuLine;                /* Menu-poke line                  */
    meUShort           menuDepth;               /* Terminal starting row           */
#endif
    meShort            windowCount;             /* Current number of windows       */
    meUShort           width;                   /* Number of columns               */
    meUShort           depth;                   /* Number of rows                  */
    meUShort           widthMax;                /* Maximum number of columns       */
    meUShort           depthMax;                /* Maximum number of rows          */
    meUByte            mainId;
    meUByte            flags;
    meUByte            pokeFlag;                /* Boolean meTRUE/meFALSE flag. meTRUE
                                                 * when a poke operation has been
                                                 * performed. */
    meUShort           mlStatus;                /* ml status, see MLSTATUS_* */
} meFrame;

#if MEOPT_OSD
#define meFrameGetMenuDepth(ff) ((ff)->menuDepth)
#else
#define meFrameGetMenuDepth(ff) (0)
#endif

#if MEOPT_IPIPES
/* The following adefine the bits of buffer ipipeFlags */
#define meBUFFER_IPIPE_USED   0x01
#define meBUFFER_IPIPE_PTY    0x02
#define meBUFFER_IPIPE_RAW    0x04
#define meBUFFER_IPIPE_WRAP   0x08
#define meBUFFER_IPIPE_UTF8   0x10
#define meBUFFER_IPIPE_COLOR  0x20
#define meBUFFER_IPIPE_KEYPAD 0x40              /* the child selected application cursor keys (\E[?1h) */
#define meBUFFER_IPIPE_URL    0x100             /* created by ipipe-find-file, the stages follow */
#define meBUFFER_IPIPE_CONN   0x200             /* connected, TCP and TLS */
#define meBUFFER_IPIPE_SENT   0x400             /* request sent */
#define meBUFFER_IPIPE_HEAD   0x800             /* response header read, HTTP status known */
#define meBUFFER_IPIPE_BODY   0x1000            /* first body byte read */
#define meBUFFER_IPIPE_DONE   0x2000            /* complete */
#define meBUFFER_IPIPE_FAIL   0x4000            /* failed */
#define meBUFFER_IPIPE_STAGES 0x7e00

/* The following is structure required for unix ipipes */

/* Some of these must stay in sync with the LIUNCH_* flags, see init of ipipe flag */
#define meIPIPE_OVERWRITE   0x001
#define meIPIPE_NEXT_CHAR   0x002
#define meIPIPE_CHILD_EXIT  0x004
#define meIPIPE_USEPTY      0x008       /* Use PTY/ConPTY, otherwise plain pipes */
#define meIPIPE_NOAUTOWRAP  0x010       /* Auto-wrap disabled (\E[?7l)  */
#define meIPIPE_HAVE_READ   0x020       /* Flags if not first read      */
#define meIPIPE_RAW         0x040       /* No messing with pipe data !  */
#define meIPIPE_LFISNL      0x080       /* LF/VT/FF imply a carriage return, see ONLCR */
#define meIPIPE_NOUTF8      0x800       /* Suppress UTF-8 pipe decode   */
#define meIPIPE_ANSICOLOR   0x1000      /* Translate ANSI SGR to semantic scheme tags */

/* How long an unterminated OSC may be resumed across reads. Must be well above the 20ms
 * readFromPipe timeout that caused the split; a stray ESC ] swallows at most this long. */
#define meIPIPE_OSC_TIMEOUT 500

/* Define to dump the ipipe traffic to ./ipipe.log. Defined here rather than in spawn.c as the
 * launch and child activity code lives in the platform terminal file.
 *   1 - the child's output, plus the state checks which only report a fault
 *   2 - list unmapped Unicode characters with :ZZUZ: tag
 *   3 - include read, write, launch, resize and buffer size markers, which are noisy */
/*#define IPIPE_DEBUG 2*/

/* ipipe ANSI colour encoding - the 24 bit rgb & 256 palette colours are reduced to one of the
 * 8 base colours plus a shade, this is all that is required to determine the meaning the colour
 * is conveying, which is what MicroEmacs needs to select the semantic scheme */
#define meIPIPE_COL_MASK    0x07        /* Base colour: 0=black 1=red 2=green 3=yellow 4=blue 5=magenta 6=cyan 7=white */
#define meIPIPE_COL_SET     0x08        /* Colour is set, i.e. not the terminal default */
#define meIPIPE_COL_BRIGHT  0x10        /* Light shade of the base colour */
#define meIPIPE_COL_DARK    0x20        /* Dark shade of the base colour */
#define meIPIPE_COL_GREY    0x40        /* Neutral, i.e. no significant hue, base colour gives the level */
#define meIPIPE_COL_RGB     0x80        /* Colour was given as an rgb or 256 palette value */

/* ipipe ANSI style bits, note that bits 0 to 2 must not change as they are used to index the
 * bold, italic & underline scheme combinations */
#define meIPIPE_STY_BOLD    0x01
#define meIPIPE_STY_ITALIC  0x02
#define meIPIPE_STY_UNDER   0x04
#define meIPIPE_STY_DIM     0x08        /* Faint text (\E[2m), used to de-emphasize */

typedef struct meIPipe {
    meBuffer          *bp;
    struct meIPipe    *next;
    int                pid;
    meInt              exitCode;
#ifdef _WIN32
    HANDLE             rfd;
    HANDLE             outWfd;
    HANDLE             process;
    DWORD              processId;
    HWND               childWnd;
    /* wait thread variables */
    HANDLE             childActive;
    HANDLE             threadContinue;
    HANDLE             thread;
    DWORD              threadId;
    meUByte            nextChar;
    HANDLE             hPCon;             /* ConPTY handle, NULL if plain pipes */
#else
    int                rfd;
    int                outWfd;
#endif
    meShort            noRows;
    meShort            noCols;
    meShort            strRow;
    meShort            strCol;
    meShort            curRow;
    meShort            scrTop;    /* scrolling region (DECSTBM) rows, both 0 when it is the whole screen */
    meShort            scrBot;
    meShort            altRow;    /* main screen cursor row, column & lines below it, saved on entering the alternate screen */
    meShort            altCol;
    meShort            altBelow;
    meUByte           *tabs;      /* tab stop bitmap, NULL for a stop every 8 columns */
    meUInt             lastCh;    /* last graphic char written, repeated by REP (\E[%db) */
    meUByte            charset;   /* DEC graphics in G0 (0x01), in G1 (0x02), G1 shifted in by SO (0x04) */
    meShort            flag;
    meUByte            ansiCc;    /* last emitted \CCX byte; 0 = none emitted */
    meUByte            ansiFg;    /* current fg colour, see meIPIPE_COL_* */
    meUByte            ansiBg;    /* current bg colour, see meIPIPE_COL_* */
    meUByte            ansiSt;    /* current style, see meIPIPE_STY_* */
    meTime             oscSplit;  /* when an OSC ran out of data, 0 if not mid-OSC */
#if MEOPT_UNICODE
    meTime             utfSplit;  /* when a UTF-8 char ran out of data, 0 if none */
    meShort            curCol;    /* cursor column at the end of the last read */
    meUByte            utfPendLen;
    meUByte            utfPend[3];/* the start of a UTF-8 char for the next read */
#endif
#if MEOPT_SOCKET
    struct meUrlLoad  *url;       /* an ipipe-find-file load, pid is 0 and there is no process */
#endif
} meIPipe;

#if MEOPT_SOCKET
#define meIPipeIsUrl(ip) ((ip)->url != NULL)
#else
#define meIPipeIsUrl(ip) 0
#endif

#endif

#if MEOPT_UNDO

typedef int meUndoCoord[2];

typedef struct meUndoNode {
    struct meUndoNode *next;
    union {
        meInt          dotp;
        meInt         *lineSort;
        meUndoCoord   *pos;
    } udata;
    meInt              count;
    meUShort           doto;
    meUByte            type;
    meUByte            str[1];
} meUndoNode;

#if MEOPT_NARROW
/* The following structure is used for narrow undos, the next and type members
 * must be in the same position as in the main meUndoNode, see asserts in
 * main.c */
typedef struct meUndoNarrow {
    struct meUndoNode *next;
    union {
        meInt          dotp;
        void          *dummy;           /* Maintain structure alignment with ptr union */
    } udata;
    meInt              count;
    meScheme           scheme;
    meUByte            type;
    meUByte            markupFlag;
    meInt              name;
    meInt              markupCmd;
    meUByte            str[1];
} meUndoNarrow;
#endif

#define meUNDO_DELETE        0x01
#define meUNDO_INSERT        0x02
#define meUNDO_FORWARD       0x04
#define meUNDO_SINGLE        0x08
#define meUNDO_REPLACE       0x10
#define meUNDO_SPECIAL       0x40
#define meUNDO_CONTINUE      0x80

/* on a delete node (special bit clear) the deleted text's '\0' is followed by a state char for
 * each line end it deleted (meUndoEolState) and a '\0', so undo restores each line's ending */
#define meUNDO_EOLS          0x20
#define meUNDO_EOL_FLAGS     (meLINE_EOL_MASK|meLINE_NOEOL)

/* when special bit is set the following flags are used for 0x3f bits */
#define meUNDO_SET_EDIT      0x20
#define meUNDO_UNSET_EDIT    0x01
#define meUNDO_NARROW        0x10
#define meUNDO_NARROW_ADD    0x01
#define meUNDO_LINE_SORT     0x08
#define meUNDO_SPECIAL_MASK  0x7C


#define meUndoIsReplace(uu)  (((uu)->type & (meUNDO_SPECIAL|meUNDO_REPLACE)) == meUNDO_REPLACE)
#define meUndoIsSetEdit(uu)  (((uu)->type & meUNDO_SPECIAL_MASK) == (meUNDO_SPECIAL|meUNDO_SET_EDIT))
#define meUndoIsNarrow(uu)   (((uu)->type & meUNDO_SPECIAL_MASK) == (meUNDO_SPECIAL|meUNDO_NARROW))
#define meUndoIsLineSort(uu) (((uu)->type & meUNDO_SPECIAL_MASK) == (meUNDO_SPECIAL|meUNDO_LINE_SORT))
#endif

#define meCRYPT_KEY_SIZE 8
#define meCRYPT_BLK_SIZE 16
#if MEOPT_CRYPT
typedef struct
{
    meUInt blk[8];      /* last blk ecryption round keys */
    meUInt erk[64];     /* encryption round keys */
    meUInt drk[64];     /* decryption round keys */
    int nr;             /* number of rounds */
} meCryptContext;
#endif

/* The variable register (#0 - #9) uses a linked structure
 * This is so they can easily be pushed and poped
 */
#define meREGISTER_MAX 10
typedef struct meRegister {
    struct meRegister *prev;
    struct meRegister *next;
#if MEOPT_EXTENDED
    meVariable       **varList;
#endif
    meUByte           *commandName;
    meUByte           *execstr;
    meUByte           *nextArgStr;
#if MEOPT_DEBUGM
    meLine            *execHlp;         /* lines being run and a pointer to dobuf's current line, */
    meLine           **execLp;          /* so the debugger can show a parent's line */
    meUByte            execCompiled;
#endif
    int                f;
    int                n;
    meUByte            force;
    meUByte            depth;
    meUByte            nextArg;
    meUByte            val[meREGISTER_MAX][meBUF_SIZE_MAX];
} meRegister;


/* Note that the first part of meDirList structure must remain
 * the same as meNamesList as it is used for $file-names variable
 */
typedef struct {
    int                size;
    meUByte          **list;
    meUByte           *mask;
    int                curr;
    meUByte           *path;
    meFiletime         stmtime;              /* modification time of dir */
}  meDirList;

typedef struct {
    int                size;
    meUByte          **list;
    meUByte           *mask;
    int                curr;
} meNamesList;

#if MEOPT_REGISTRY
/*
 * REGISTRY
 * ========
 * Definitions for the registry API. The structures remain private
 * within the registry source file, providing a API interface for
 * maintainability.
 */

/*
 * REG_HANDLE
 * Generates a registry ASCII handle which is overlayed into a
 * 32-bit integer. The handle is the lookup from the macro 
 * interface.
 */
#define REG_HANDLE(a,b,c,d) ((((meUInt)(a))<<24)|(((meUInt)(b))<<16)| \
                             (((meUInt)(c))<<8)|((meUInt)(d)))

/* Registry Open types - NOTE any changes to these must be reflected in
 * the variable meRegModeList defined in registry.c */
#define meREGMODE_INTERNAL   0x0001             /* ! Internal registry - hidden */
#define meREGMODE_HIDDEN     0x0002             /* h Node is hidden */
#define meREGMODE_INVISIBLE  0x0004             /* i Node is hidden */
#define meREGMODE_FROOT      0x0008             /* f File root */
#define meREGMODE_CHANGE     0x0010             /* u Tree has changed */
#define meREGMODE_BACKUP     0x0020             /* b Perform a backup of the file */
#define meREGMODE_AUTO       0x0040             /* a Automatic save */
#define meREGMODE_DISCARD    0x0080             /* d Discardable entry (memory only) */
#define meREGMODE_ACRYPT     0x0100             /* y auto-crypt the registry file */
#define meREGMODE_PCRYPT     0x0200             /* p crypt reg, prompt for key */
#define meREGMODE_MERGE      0x0400             /* m Merge a loaded registry */
#define meREGMODE_RELOAD     0x0800             /* r Reload existing registry */
#define meREGMODE_CREATE     0x1000             /* c Create if does not exist */
#define meREGMODE_QUERY      0x2000             /* ? Query the current node */
#define meREGMODE_GETMODE    0x4000             /* g Return modes set in $result */
#define meREGMODE_STORE_MASK 0x03ff             /* Bits actually worth storing */
/*
 * meRegNode
 * Data structure to hold a hierarchy node
 */
typedef struct meRegNode
{
    meUByte           *value;                   /* The value of the node */
    struct meRegNode  *parent;                  /* Pointer to the parent */
    struct meRegNode  *child;                   /* Pointer to the child node */
    struct meRegNode  *next;                    /* Pointer to the sibling node */
    meUShort           mode;                    /* Mode flag */
    meUByte            name[1];                 /* The name of the node */
} meRegNode;

#endif

#ifdef _DRAGNDROP
/* Retain a list of drag and drop files with thier raw screen position and
 * filename for subsequent processing. This is a single linked list of
 * filenames and screen positions. */
struct s_DragAndDrop
{
    struct s_DragAndDrop *next;         /* Next drag and drop event */
#ifdef _WIN32
    /* In MS-Windows then the recieving window is raised and has focus so we
     * do not need to send the frame as this is always the current frame
     * (where we have multiple frames) */
    POINT mousePos;                     /* Position of the mouse */
#else
    /* In UNIX then the receiving frame does not gain focus automatically
     * hence we need to keep the frame information where we are running
     * multiple frames. */
    meUShort mouse_x;
    meUShort mouse_y;
    meFrame *frame;                     /* Eventing Frame */
#endif
    meUByte fname[1];                   /* Filename */
};
#endif

#if MEOPT_SOCKET

#ifdef _WIN32
#define meSOCKET   SOCKET
#define meBadSocket INVALID_SOCKET
#else
#define meSOCKET   int
#define meBadSocket -1
#endif

#define meSOCK_BUFF_SIZE 2048
#define meSOCK_USER_SIZE 126
#define meSOCK_HOST_SIZE 256

#define meSOCKOPT_LOG_STATUS    0x0001
#define meSOCKOPT_LOG_ERROR     0x0002
#define meSOCKOPT_LOG_WARNING   0x0004
#define meSOCKOPT_LOG_DETAILS   0x0008
#define meSOCKOPT_LOG_VERBOSE   0x0010
#define meSOCKOPT_SHOW_STATUS   0x0020
#define meSOCKOPT_SHOW_CONSOLE  0x0040
#define meSOCKOPT_SHOW_PROGRESS 0x0080
#define meSOCKOPT_IGN_CRT_ERR   0x0100
#define meSOCKOPT_REDIR_HALT    0x0200
#define meSOCKOPT_ASYNC         0x0400          /* an ipipe-find-file load, messages only go to the console */
#define meSOCKOPT_HDRVARS       0x0800          /* keep the response header in hdrBuf for the :http-* variables */
#define meSOCKOPT_CLOSE         0x1000
#define meSOCKOPT_COOKIE_SEND   0x2000          /* send the matching cookies in the /cookies registry jar */
#define meSOCKOPT_COOKIE_UPDT   0x4000          /* store each Set-Cookie in the jar */

#define meSOCKFLG_USE_SSL       0x0001
#define meSOCKFLG_EXPLICIT_SSL  0x0002
#define meSOCKFLG_OPEN_MASK     0x000f

#define meSOCKFLG_INUSE         0x0010
#define meSOCKFLG_SHUTDOWN      0x0020
#define meSOCKFLG_CTRL_INUSE    0x0040
#define meSOCKFLG_CTRL_NO_QUIT  0x0080
#define meSOCKFLG_CTRL_SHUTDOWN 0x0100
#define meSOCKFLG_DICT          0x0200
#define meSOCKFLG_CHUNKED       0x0400
#define meSOCKFLG_NONBLOCK      0x0800
#define meSOCKFLG_CLOSE         meSOCKOPT_CLOSE

#define meSOCKET_TIMEOUT        115000

/* The $result of a failed http request, documented with find-file */
#define meSOCKRES_REQUEST       -1
#define meSOCKRES_HOST          -2
#define meSOCKRES_CONNECT       -3
#define meSOCKRES_TLS           -4
#define meSOCKRES_CERT          -5
#define meSOCKRES_SEND          -6
#define meSOCKRES_POSTFILE      -7
#define meSOCKRES_HEADER        -8
#define meSOCKRES_REDIRECT      -9
#define meSOCKRES_BODY          -10

/* Returns of the IO primitives and request steps when they would block, the direction to wait */
#define meSOCKRET_WANT_READ     -2
#define meSOCKRET_WANT_WRITE    -3

/* The states of an http request */
#define meSOCKST_CONNECT        1               /* waiting for the TCP connect */
#define meSOCKST_TLS            2               /* TLS handshake */
#define meSOCKST_SEND           3               /* sending the request */
#define meSOCKST_HEADER         4               /* reading the response header */
#define meSOCKST_BODY           5               /* header parsed, the body is read by meSockRead or meSockBodyRead */

typedef struct meSockHttpReq meSockHttpReq;

#define ftpERROR        -1
#define ftpPOS_PRELIMIN  1
#define ftpPOS_COMPLETE  2
#define ftpPOS_INTERMED  3

typedef void (*meSockLogger)(meUByte type,meUByte *txt,void *data);

#endif

#if !MEOPT_UNICODE
#define meIOFLAG_BINARY  meBFFLAG_BINARY
#endif
#define meIOFLAG_CR      0x0020
#define meIOFLAG_LF      0x0040
#define meIOFLAG_CTRLZ   0x0080
#define meIOFLAG_BINMOD  0x0100
#define meIOFLAG_RBNMOD  0x0200
#define meIOFLAG_CRYPT   0x0400
#define meIOFLAG_NEWFILE 0x0800
#define meIOFLAG_ERROR   0x1000
#define meIOFLAG_CHUNK   0x2000                 /* an async load, decoded a chunk at a time, see ffReadChunk */
#define meIOFLAG_OPEN    0x4000                 /* a read or write is open, ffbuf and the read globals are in use */

#ifdef _WIN32
#define meBadFile          INVALID_HANDLE_VALUE
#else
#define meBadFile          NULL
#endif
#define meFileIsBad(ss)    ((ss) == meBadFile)

#if MEOPT_SOCKET
typedef struct meConnect {
    struct meConnect *next;
    meTime     expire;                  /* when idle in the pool, the time to close it */
    meUShort   urlFlags;                /* Flags store connection type & state */
    meUShort   logOpts;                 /* urlOpts of the last user, for logging the close */
    meInt      urlPrt;
    meUByte    urlHst[meSOCK_HOST_SIZE];
    meUByte    urlUsr[meSOCK_USER_SIZE];
    meUByte   *urlHome;
    meUByte   *rbuf;                    /* http read buffer, a partial header line and the body read with the header */
    meInt      rbufSize;
    meInt      rbufPos;
    meInt      rbufLen;
    void      *ssl;
    void      *ctrlSsl;
    meSOCKET   sck;
    meSOCKET   ctrlSck;
    meInt      urlLen;                  /* http body bytes left to read, -1 if unknown */
    meInt      chkLen;                  /* chunk bytes left, or the size or trailer line being read */
    meUByte    chkState;                /* chunked body decoder state, 0 if not chunked */
    int        timeout;
} meConnect;
#endif

/* Define a file pointer type. */
typedef struct meIo {
    meUByte    type;                    /* Flags detailing type of file */
#if MEOPT_SOCKET
    meUByte    redirect;                /* Number of redirections - avoids spin */
#endif
    meUShort   flags;                   /* Flags detailing content of file */
#if MEOPT_UNICODE
    meUByte    encoding;                /* meENCODING_* of the file being read or written */
    meCodePage *codePage;               /* the code page of a single byte file */
    meUByte    carryLen;                /* UTF-16/32 bytes carried to the next block */
    meUByte    carry[4];
    meInt      unrep;                   /* characters which could not be encoded */
    meInt      nulCount;                /* NUL characters read */
    meInt      rawCount;                /* bytes read which are invalid for the encoding */
#endif
    meInt      eolCount[3];             /* \r, \n & \r\n terminators read */
    meInt      longCount;               /* lines split as longer than meLINE_LLEN_MAX */
    meUInt     offset;
#ifdef _WIN32
    HANDLE     fp;                      /* File or pipe read/write pointer, all func. */
#else
    FILE      *fp;                      /* File or pipe read/write pointer, all func. */
#endif
    int        read;
    int        remain;
#if MEOPT_SOCKET
    meRegNode *passwdReg;
    meBuffer  *urlBp;
    time_t     startTime;
    int        length;

    meUShort   urlOpts;                 /* Option flags such as logging etc */
    meConnect *conn;
    meUByte   *hdrBuf;                  /* with meSOCKOPT_HDRVARS the last response header, lowercase name\0value\0 pairs */
    meInt      hdrLen;
    meInt      hdrSize;
    meInt      hdrStatus;
    meUByte    hdrDone;                 /* the header in hdrBuf is complete */
    meUByte   *memBuf;                  /* a write to memory, memLen bytes of memSize, see ffWriteBufferMemory */
    meInt      memLen;
    meInt      memSize;
    meUByte   *holdBuf;                 /* an async load's bytes held for the next chunk, holdLen of them */
    meInt      holdLen;
    meInt      chunkLen;                /* the chunk's bytes in ffbuf still to give to ffgetBuf */
    meInt      chunkLine;               /* the length of the line the chunk continues */
    meUByte    chunkFlags;              /* meCHUNK_* */
#endif
#ifdef MEOPT_TFS
    tfsFile   *tfsp;                    /* The tack-on file system handle */
#endif
} meIo;
