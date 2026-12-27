/* -*- c -*-
 *
 * JASSPA MicroEmacs - www.jasspa.com
 * fileio.c - File reading and writing routines.
 *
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
 * Created:     Unknown
 * Synopsis:    File reading and writing routines.
 * Authors:     Unknown, Steven Phillips
 */

#define	__FILEIOC			/* Define program name */

#include "emain.h"

#ifdef _WIN32
#define meFileGetError()   GetLastError()
#else
#include <errno.h>
#define meFileGetError()   (errno)
#endif

#if (defined _UNIX) || (defined _DOS) || (defined _WIN32)
#include <sys/types.h>
#include <sys/stat.h>
#ifdef _UNIX
#include <utime.h>
#endif
#endif


/*
 * char-mask lookup tables
 *
 * Table 1:
 *
 * Bits   Function        Use
 *
 * 0x0f    getType        Used by macro language to determine the arg type
 * 0x10    isDisplayable  Used in display to determine if a character can be directly displayed
 * 0x20    isPokable      Used by screen-poke to determine if a character can be directly poked
 * 0x40    isPrint        Used by print to determine if a character can be directly printed
 * 0x80    isSpace        Is a white char
 *
 *
 * Table 2:
 *
 * Bits   Function        Use
 *
 * 0x01    isLower        Is Lower case test
 * 0x02    isUpper        Is Upper case test
 * 0x03    isAlpha        Is Alpha test (Lower | Upper)
 * 0x04    isXDigit       Is Hex digit char (0-9 | a-f | A-F)
 * 0x07    isAlphaNum     Is alpha numeric char (Upper|Lower|HexDigit)
 * 0x08    isSpllExt      Is Spell Extended character (e.g. '.', '-' etc)
 * 0x0f    isSpllWord     Is Spell word
 * 0xf0    isWord         Is a word letter - selected by $buffer-mask
 *
 */

meUByte charMaskTbl1[256] =
{
#if (defined _DOS) || (defined _WIN32)
    0x80, 0x2A, 0x2A, 0x2A, 0x2A, 0x2A, 0x2A, 0x2A, 0x2A, 0xAA, 0xAA, 0xAA, 0xAA, 0xAA, 0x2A, 0x2A,
    0x2A, 0x2A, 0x2A, 0x2A, 0x2A, 0x2A, 0x2A, 0x2A, 0x2A, 0x2A, 0x2A, 0x2A, 0x2A, 0x2A, 0x2A, 0x2A,
#else
    0x80, 0x0A, 0x0A, 0x0A, 0x0A, 0x0A, 0x0A, 0x0A, 0x0A, 0x8A, 0x8A, 0x8A, 0x8A, 0x8A, 0x0A, 0x0A,
    0x0A, 0x0A, 0x0A, 0x0A, 0x0A, 0x0A, 0x0A, 0x0A, 0x0A, 0x0A, 0x0A, 0x0A, 0x0A, 0x0A, 0x0A, 0x0A,
#endif
    0xFA, 0x76, 0x79, 0x72, 0x74, 0x73, 0x75, 0x7A, 0x7A, 0x7A, 0x77, 0x7A, 0x7A, 0x78, 0x7C, 0x7A,
    0x78, 0x78, 0x78, 0x78, 0x78, 0x78, 0x78, 0x78, 0x78, 0x78, 0x7B, 0x7A, 0x7A, 0x7A, 0x7A, 0x7A,
    0x71, 0x7A, 0x7A, 0x7A, 0x7A, 0x7A, 0x7A, 0x7A, 0x7A, 0x7A, 0x7A, 0x7A, 0x7A, 0x7A, 0x7A, 0x7A,
    0x7A, 0x7A, 0x7A, 0x7A, 0x7A, 0x7A, 0x7A, 0x7A, 0x7A, 0x7A, 0x7A, 0x7A, 0x7A, 0x7A, 0x7A, 0x7A,
    0x7A, 0x7A, 0x7A, 0x7A, 0x7A, 0x7A, 0x7A, 0x7A, 0x7A, 0x7A, 0x7A, 0x7A, 0x7A, 0x7A, 0x7A, 0x7A,
#if (defined _DOS) || (defined _WIN32)
    0x7A, 0x7A, 0x7A, 0x7A, 0x7A, 0x7A, 0x7A, 0x7A, 0x7A, 0x7A, 0x7A, 0x7A, 0x7A, 0x7A, 0x7A, 0x3A,
    0x3A, 0x3A, 0x3A, 0x3A, 0x3A, 0x3A, 0x3A, 0x3A, 0x3A, 0x3A, 0x3A, 0x3A, 0x3A, 0x3A, 0x3A, 0x3A,
    0x3A, 0x3A, 0x3A, 0x3A, 0x3A, 0x3A, 0x3A, 0x3A, 0x3A, 0x3A, 0x3A, 0x3A, 0x3A, 0x3A, 0x3A, 0x3A,
#else
    0x7A, 0x7A, 0x7A, 0x7A, 0x7A, 0x7A, 0x7A, 0x7A, 0x7A, 0x7A, 0x7A, 0x7A, 0x7A, 0x7A, 0x7A, 0x0A,
    0x0A, 0x0A, 0x0A, 0x0A, 0x0A, 0x0A, 0x0A, 0x0A, 0x0A, 0x0A, 0x0A, 0x0A, 0x0A, 0x0A, 0x0A, 0x0A,
    0x0A, 0x0A, 0x0A, 0x0A, 0x0A, 0x0A, 0x0A, 0x0A, 0x0A, 0x0A, 0x0A, 0x0A, 0x0A, 0x0A, 0x0A, 0x0A,
#endif
    0x7A, 0x7A, 0x7A, 0x7A, 0x7A, 0x7A, 0x7A, 0x7A, 0x7A, 0x7A, 0x7A, 0x7A, 0x7A, 0x7A, 0x7A, 0x7A,
    0x7A, 0x7A, 0x7A, 0x7A, 0x7A, 0x7A, 0x7A, 0x7A, 0x7A, 0x7A, 0x7A, 0x7A, 0x7A, 0x7A, 0x7A, 0x7A,
    0x7A, 0x7A, 0x7A, 0x7A, 0x7A, 0x7A, 0x7A, 0x7A, 0x7A, 0x7A, 0x7A, 0x7A, 0x7A, 0x7A, 0x7A, 0x7A,
    0x7A, 0x7A, 0x7A, 0x7A, 0x7A, 0x7A, 0x7A, 0x7A, 0x7A, 0x7A, 0x7A, 0x7A, 0x7A, 0x7A, 0x7A, 0x7A,
    0x7A, 0x7A, 0x7A, 0x7A, 0x7A, 0x7A, 0x7A, 0x7A, 0x7A, 0x7A, 0x7A, 0x7A, 0x7A, 0x7A, 0x7A, 0x7A,
    0x7A, 0x7A, 0x7A, 0x7A, 0x7A, 0x7A, 0x7A, 0x7A, 0x7A, 0x7A, 0x7A, 0x7A, 0x7A, 0x7A, 0x7A, 0x7A
};

#if MEOPT_EXTENDED
meUByte charMaskTbl2[256] =
{
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x08, 0x00, 0x00, 0x00, 0x00, 0x00, 0x08, 0x08, 0x00,
    0x04, 0x04, 0x04, 0x04, 0x04, 0x04, 0x04, 0x04, 0x04, 0x04, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x06, 0x06, 0x06, 0x06, 0x06, 0x06, 0x02, 0x02, 0x02, 0x02, 0x02, 0x02, 0x02, 0x02, 0x02,
    0x02, 0x02, 0x02, 0x02, 0x02, 0x02, 0x02, 0x02, 0x02, 0x02, 0x02, 0x00, 0x00, 0x00, 0x00, 0x10,
    0x00, 0x05, 0x05, 0x05, 0x05, 0x05, 0x05, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01,
    0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00
};

meUByte charCaseTbl[256] = {
    0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08, 0x09, 0x0A, 0x0B, 0x0C, 0x0D, 0x0E, 0x0F,
    0x10, 0x11, 0x12, 0x13, 0x14, 0x15, 0x16, 0x17, 0x18, 0x19, 0x1A, 0x1B, 0x1C, 0x1D, 0x1E, 0x1F,
    0x20, 0x21, 0x22, 0x23, 0x24, 0x25, 0x26, 0x27, 0x28, 0x29, 0x2A, 0x2B, 0x2C, 0x2D, 0x2E, 0x2F,
    0x30, 0x31, 0x32, 0x33, 0x34, 0x35, 0x36, 0x37, 0x38, 0x39, 0x3A, 0x3B, 0x3C, 0x3D, 0x3E, 0x3F,
    0x40, 'a',  'b',  'c',  'd',  'e',  'f',  'g',  'h',  'i',  'j',  'k',  'l',  'm',  'n',  'o',
    'p',  'q',  'r',  's',  't',  'u',  'v',  'w',  'x',  'y',  'z',  0x5B, 0x5C, 0x5D, 0x5E, 0x5F,
    0x60, 'A',  'B',  'C',  'D',  'E',  'F',  'G',  'H',  'I',  'J',  'K',  'L',  'M',  'N',  'O',
    'P',  'Q',  'R',  'S',  'T',  'U',  'V',  'W',  'X',  'Y',  'Z',  0x7B, 0x7C, 0x7D, 0x7E, 0x7F,
    0x80, 0x81, 0x82, 0x83, 0x84, 0x85, 0x86, 0x87, 0x88, 0x89, 0x8A, 0x8B, 0x8C, 0x8D, 0x8E, 0x8F,
    0x90, 0x91, 0x92, 0x93, 0x94, 0x95, 0x96, 0x97, 0x98, 0x99, 0x9A, 0x9B, 0x9C, 0x9D, 0x9E, 0x9F,
    0xA0, 0xA1, 0xA2, 0xA3, 0xA4, 0xA5, 0xA6, 0xA7, 0xA8, 0xA9, 0xAA, 0xAB, 0xAC, 0xAD, 0xAE, 0xAF,
    0xB0, 0xB1, 0xB2, 0xB3, 0xB4, 0xB5, 0xB6, 0xB7, 0xB8, 0xB9, 0xBA, 0xBB, 0xBC, 0xBD, 0xBE, 0xBF,
    0xC0, 0xC1, 0xC2, 0xC3, 0xC4, 0xC5, 0xC6, 0xC7, 0xC8, 0xC9, 0xCA, 0xCB, 0xCC, 0xCD, 0xCE, 0xCF,
    0xD0, 0xD1, 0xD2, 0xD3, 0xD4, 0xD5, 0xD6, 0xD7, 0xD8, 0xD9, 0xDA, 0xDB, 0xDC, 0xDD, 0xDE, 0xDF,
    0xE0, 0xE1, 0xE2, 0xE3, 0xE4, 0xE5, 0xE6, 0xE7, 0xE8, 0xE9, 0xEA, 0xEB, 0xEC, 0xED, 0xEE, 0xEF,
    0xF0, 0xF1, 0xF2, 0xF3, 0xF4, 0xF5, 0xF6, 0xF7, 0xF8, 0xF9, 0xFA, 0xFB, 0xFC, 0xFD, 0xFE, 0xFF
};
meUByte charDsplyIntrnlTbl[256] = {
    0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08, 0x09, 0x0A, 0x0B, 0x0C, 0x0D, 0x0E, 0x0F,
    0x10, 0x11, 0x12, 0x13, 0x14, 0x15, 0x16, 0x17, 0x18, 0x19, 0x1A, 0x1B, 0x1C, 0x1D, 0x1E, 0x1F,
    0x20, 0x21, 0x22, 0x23, 0x24, 0x25, 0x26, 0x27, 0x28, 0x29, 0x2A, 0x2B, 0x2C, 0x2D, 0x2E, 0x2F,
    0x30, 0x31, 0x32, 0x33, 0x34, 0x35, 0x36, 0x37, 0x38, 0x39, 0x3A, 0x3B, 0x3C, 0x3D, 0x3E, 0x3F,
    0x40, 0x41, 0x42, 0x43, 0x44, 0x45, 0x46, 0x47, 0x48, 0x49, 0x4A, 0x4B, 0x4C, 0x4D, 0x4E, 0x4F,
    0x50, 0x51, 0x52, 0x53, 0x54, 0x55, 0x56, 0x57, 0x58, 0x59, 0x5A, 0x5B, 0x5C, 0x5D, 0x5E, 0x5F,
    0x60, 0x61, 0x62, 0x63, 0x64, 0x65, 0x66, 0x67, 0x68, 0x69, 0x6A, 0x6B, 0x6C, 0x6D, 0x6E, 0x6F,
    0x70, 0x71, 0x72, 0x73, 0x74, 0x75, 0x76, 0x77, 0x78, 0x79, 0x7A, 0x7B, 0x7C, 0x7D, 0x7E, 0x7F,
    0x80, 0x81, 0x82, 0x83, 0x84, 0x85, 0x86, 0x87, 0x88, 0x89, 0x8A, 0x8B, 0x8C, 0x8D, 0x8E, 0x8F,
    0x90, 0x91, 0x92, 0x93, 0x94, 0x95, 0x96, 0x97, 0x98, 0x99, 0x9A, 0x9B, 0x9C, 0x9D, 0x9E, 0x9F,
    0xA0, 0xA1, 0xA2, 0xA3, 0xA4, 0xA5, 0xA6, 0xA7, 0xA8, 0xA9, 0xAA, 0xAB, 0xAC, 0xAD, 0xAE, 0xAF,
    0xB0, 0xB1, 0xB2, 0xB3, 0xB4, 0xB5, 0xB6, 0xB7, 0xB8, 0xB9, 0xBA, 0xBB, 0xBC, 0xBD, 0xBE, 0xBF,
    0xC0, 0xC1, 0xC2, 0xC3, 0xC4, 0xC5, 0xC6, 0xC7, 0xC8, 0xC9, 0xCA, 0xCB, 0xCC, 0xCD, 0xCE, 0xCF,
    0xD0, 0xD1, 0xD2, 0xD3, 0xD4, 0xD5, 0xD6, 0xD7, 0xD8, 0xD9, 0xDA, 0xDB, 0xDC, 0xDD, 0xDE, 0xDF,
    0xE0, 0xE1, 0xE2, 0xE3, 0xE4, 0xE5, 0xE6, 0xE7, 0xE8, 0xE9, 0xEA, 0xEB, 0xEC, 0xED, 0xEE, 0xEF,
    0xF0, 0xF1, 0xF2, 0xF3, 0xF4, 0xF5, 0xF6, 0xF7, 0xF8, 0xF9, 0xFA, 0xFB, 0xFC, 0xFD, 0xFE, 0xFF
};
meUByte charIntrnlDsplyTbl[256] = {
    0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08, 0x09, 0x0A, 0x0B, 0x0C, 0x0D, 0x0E, 0x0F,
    0x10, 0x11, 0x12, 0x13, 0x14, 0x15, 0x16, 0x17, 0x18, 0x19, 0x1A, 0x1B, 0x1C, 0x1D, 0x1E, 0x1F,
    0x20, 0x21, 0x22, 0x23, 0x24, 0x25, 0x26, 0x27, 0x28, 0x29, 0x2A, 0x2B, 0x2C, 0x2D, 0x2E, 0x2F,
    0x30, 0x31, 0x32, 0x33, 0x34, 0x35, 0x36, 0x37, 0x38, 0x39, 0x3A, 0x3B, 0x3C, 0x3D, 0x3E, 0x3F,
    0x40, 0x41, 0x42, 0x43, 0x44, 0x45, 0x46, 0x47, 0x48, 0x49, 0x4A, 0x4B, 0x4C, 0x4D, 0x4E, 0x4F,
    0x50, 0x51, 0x52, 0x53, 0x54, 0x55, 0x56, 0x57, 0x58, 0x59, 0x5A, 0x5B, 0x5C, 0x5D, 0x5E, 0x5F,
    0x60, 0x61, 0x62, 0x63, 0x64, 0x65, 0x66, 0x67, 0x68, 0x69, 0x6A, 0x6B, 0x6C, 0x6D, 0x6E, 0x6F,
    0x70, 0x71, 0x72, 0x73, 0x74, 0x75, 0x76, 0x77, 0x78, 0x79, 0x7A, 0x7B, 0x7C, 0x7D, 0x7E, 0x7F,
    0x80, 0x81, 0x82, 0x83, 0x84, 0x85, 0x86, 0x87, 0x88, 0x89, 0x8A, 0x8B, 0x8C, 0x8D, 0x8E, 0x8F,
    0x90, 0x91, 0x92, 0x93, 0x94, 0x95, 0x96, 0x97, 0x98, 0x99, 0x9A, 0x9B, 0x9C, 0x9D, 0x9E, 0x9F,
    0xA0, 0xA1, 0xA2, 0xA3, 0xA4, 0xA5, 0xA6, 0xA7, 0xA8, 0xA9, 0xAA, 0xAB, 0xAC, 0xAD, 0xAE, 0xAF,
    0xB0, 0xB1, 0xB2, 0xB3, 0xB4, 0xB5, 0xB6, 0xB7, 0xB8, 0xB9, 0xBA, 0xBB, 0xBC, 0xBD, 0xBE, 0xBF,
    0xC0, 0xC1, 0xC2, 0xC3, 0xC4, 0xC5, 0xC6, 0xC7, 0xC8, 0xC9, 0xCA, 0xCB, 0xCC, 0xCD, 0xCE, 0xCF,
    0xD0, 0xD1, 0xD2, 0xD3, 0xD4, 0xD5, 0xD6, 0xD7, 0xD8, 0xD9, 0xDA, 0xDB, 0xDC, 0xDD, 0xDE, 0xDF,
    0xE0, 0xE1, 0xE2, 0xE3, 0xE4, 0xE5, 0xE6, 0xE7, 0xE8, 0xE9, 0xEA, 0xEB, 0xEC, 0xED, 0xEE, 0xEF,
    0xF0, 0xF1, 0xF2, 0xF3, 0xF4, 0xF5, 0xF6, 0xF7, 0xF8, 0xF9, 0xFA, 0xFB, 0xFC, 0xFD, 0xFE, 0xFF
};
meCodePage  codePageDefault = { NULL, NULL, { 0 }, { 'C', '\0' } };
meCodePage *codePageCur = &codePageDefault;
meUShort   *charToUnicode = codePageDefault.chrToUni;
meCodePage *codePageSpell = NULL;

/* Returns the code page called name, if create is set an empty one is made when there is none */
meCodePage *
meCodePageFind(meUByte *name, int create)
{
    meCodePage *cp=&codePageDefault, *lp;
    do {
        if(!meStrcmp(cp->name,name))
            return cp;
        lp = cp;
    } while((cp = cp->next) != NULL);
    if(!create || ((cp = meMalloc(sizeof(meCodePage)+meStrlen(name))) == NULL))
        return NULL;
    cp->spellIgnore = NULL;
    memset(cp->chrToUni,0,sizeof(cp->chrToUni));
    meStrcpy(cp->name,name);
    cp->next = NULL;
    lp->next = cp;
    return cp;
}

void
meCodePageFreeAll(void)
{
    meCodePage *cp;
    while((cp = codePageDefault.next) != NULL)
    {
        codePageDefault.next = cp->next;
        free(cp);
    }
}
meUByte isWordMask=CHRMSK_DEFWORDMSK;
meUByte charMaskFlags[]="luhs1234dpPwaAMIDkcCS";

#if MEOPT_UNICODE
meUInt  *charKeyboardMap=NULL;
int      charKeyboardMapLen=0;
#else
meUByte *charKeyboardMap=NULL;
/* Convert a Unicode codepoint to the best single ME codepage byte.
 * Tries codepage reverse lookup first, then box-drawing chars, then
 * ASCII approximations for common typography (matches encodutl.emf). */
meUByte
utf8ToMeChar(meUInt uc)
{
    int ii;
    if(uc == 0)
        return meCHAR_UNDEF;
    if(uc < 0x80)
        return (meByte) uc;
    ii = 127;
    do {
        if(charToUnicode[ii] == (meUShort) uc)
            return (meUByte)(ii + 128);
    } while(--ii >= 0);
    /* Unicode chars with no obvious conversion which are common and significant:
     * U+2026: … 
     * U+2194: <->
     * U+2264, U+2265: <= & >=
     * U+2260: !=
     * U+221A, U+2713: SqrRoot & tick 
     */
    switch(uc)
    {
    case 0x00b4: case 0x2018: case 0x2019: return '\'';
    case 0x00b7: case 0x2022: case 0x25CF: case 0x2736: case 0x273B: case 0x273C: case 0x273D: return '*';
    case 0x2010: case 0x2011: case 0x2012: case 0x2013: case 0x2014: case 0x2015: return '-';
    case 0x201a: case 0x201e: return ',';
    case 0x201b: return '`';
    case 0x201c: case 0x201d: case 0x201f: return '"';
    case 0x2190: return '<';
    case 0x2191: return '^';
    case 0x2192: return '>';
    case 0x2193: return 'v';
    case 0x2212: return '-';
    case 0x2213: return (charToUnicode[0x7f&0xb1] == 0x00b1) ? 0xb1:meCHAR_UNDEF;
    case 0x2215: return '/';
    case 0x2217: return '*';
    case 0x23F4: return windowChars[WCHSBUP];
    case 0x23F6: return windowChars[WCVSBUP];
    case 0x23F5: return windowChars[WCHSBDOWN];
    case 0x23F7: return windowChars[WCVSBDOWN];
    case 0x23BF: case 0x2514: case 0x2515: case 0x2516: case 0x2517: case 0x2570: case 0x259d: case 0x2599: return boxChars[BCNE];
    case 0x23F8: case 0x2502: case 0x2503: case 0x254E: case 0x254F: case 0x258E: case 0x258F: case 0x2595: return boxChars[BCNS];
    case 0x2500: case 0x2501: case 0x254C: case 0x254D: case 0x2581: case 0x2582: case 0x2583: case 0x2594: return boxChars[BCEW];
    case 0x250C: case 0x250D: case 0x250E: case 0x250F: case 0x256d: case 0x2597: case 0x259B: return boxChars[BCES];
    case 0x2510: case 0x2511: case 0x2512: case 0x2513: case 0x256e: case 0x2596: case 0x259C: return boxChars[BCSW];
    case 0x2518: case 0x2519: case 0x251A: case 0x251B: case 0x256f: case 0x2598: case 0x259F: return boxChars[BCNW];
    case 0x251C: case 0x251D: case 0x251E: case 0x251F: case 0x2520: case 0x2521: case 0x2522: case 0x2523: return boxChars[BCNES];
    case 0x2524: case 0x2525: case 0x2526: case 0x2527: case 0x2528: case 0x2529: case 0x252A: case 0x252B: return boxChars[BCNSW];
    case 0x252C: case 0x252D: case 0x252E: case 0x252F: case 0x2530: case 0x2531: case 0x2532: case 0x2533: return boxChars[BCESW];
    case 0x2534: case 0x2535: case 0x2536: case 0x2537: case 0x2538: case 0x2539: case 0x253A: case 0x253B: return boxChars[BCNEW];
    case 0x253C: case 0x253D: case 0x253E: case 0x253F: case 0x2540: case 0x2541: case 0x2542: case 0x2543: 
    case 0x2544: case 0x2545: case 0x2546: case 0x2547: case 0x2548: case 0x2549: case 0x254A: case 0x254B: case 0x259A: case 0x259E:
        return boxChars[BCNESW];
    case 0x2588: return '#';
    case 0x258B: case 0x258C: case 0x258D: return ']';
    case 0x2590: return '[';
    case 0x2591: case 0x2592: case 0x2593: return windowChars[WCHSBUSHAFT1];
    case 0x25B0: return ((meSystemCfg & meSYSTEM_FONTFIX) ? 0x14:'#');
    case 0x25B1: return ((meSystemCfg & meSYSTEM_FONTFIX) ? 0x13:'=');
    case 0x2722: case 0x2723: case 0x2724: return '+';
    case 0x276E: return '<';
    case 0x276F: return '>';
    }
    return meCHAR_UNDEF;
}

/* Decode UTF-8 sequences in every line of bp in-place.
 * Lines only shrink (multi-byte UTF-8 maps to at most one ME byte). */
void
meBufferDecodeUtf8(meBuffer *bp)
{
    meLine *lp = meLineGetNext(bp->baseLine);
    while(lp != bp->baseLine)
    {
        int llen, ld;
        meUByte *ss = lp->text;
        meUByte *dd = ss;
        while(*ss != '\0')
        {
            meUByte c2, c3, cc=*ss++;
            if(cc < 0x80)
                *dd++ = cc;
            else if(cc < 0xc0)
                *dd++ = meCHAR_UNDEF;
            else if(((c2=*ss++) & 0xc0) != 0x80)
            {
                *dd++ = meCHAR_UNDEF;
                ss--;
            }
            else if(cc >= 0xf0)
            {
                *dd++ = meCHAR_UNDEF;
                if(((*ss++ & 0xc0) != 0x80) || ((*ss++ & 0xc0) != 0x80))
                    ss--;
            }
            else
            {
                meUInt uc = 0;
                if(cc < 0xe0)
                    uc = (((meUInt)(cc & 0x1f)) << 6) | (*ss++ & 0x3f);
                else if(((c3=*ss++) & 0xc0) != 0x80)
                {
                    *dd++ = meCHAR_UNDEF;
                    ss--;
                }
                else
                    uc = (((meUInt)(cc & 0x0f)) << 12) | (((meUInt)(c2 & 0x3f)) << 6) | (c3 & 0x3f);
                if(uc != 0)
                {
                    cc = utf8ToMeChar(uc);
                    if(cc != meCHAR_UNDEF)
                        *dd++ = cc;
                }
            }
        }
        *dd = '\0';
        llen = (int)(dd - lp->text);
        if((ld = lp->length - llen) > 0)
        {
            lp->length = (meUShort) llen;
            ld += (int) lp->unused;
            lp->unused = (ld > 255) ? 255 : (meUByte) ld;
        }
        lp = meLineGetNext(lp);
    }
}

#endif /* !MEOPT_UNICODE */
#endif /* MEOPT_EXTENDED */

#define meBINARY_BPL       16   /* bytes per line */
#define meRBIN_BPL       1024   /* bytes per line */

meInt ffread;
meInt ffremain;
meUByte *ffcur;
/* must add at least 4 to meFIOBUFSIZ, but EOF padding for crypt may require upto a block */
meUByte ffbuf[meFIOBUFSIZ+meCRYPT_BLK_SIZE];

#if MEOPT_SOCKET
/* meIo.chunkFlags of an async load */
#define meCHUNK_EOF     0x01                    /* the end of the data, nothing is held back */
#define meCHUNK_CR      0x02                    /* the last line ended with a CR at the end of a chunk */
#define meCHUNK_PARTIAL 0x04                    /* the last line ran to the end of a chunk, it continues */
#define meCHUNK_EOLSET  0x08                    /* the line ending modes have been set from the first terminator */
/* the data held to detect the encoding, or decide UTF-8 or code page, from the first non-ASCII byte */
#define meCHUNK_DETECT  (meFIOBUFSIZ/2)
#endif

meUByte
ffUrlGetType(meUByte *url)
{
    meUByte type, cc;
    
    if(url == NULL)
        return meIOTYPE_PIPE;
    type = meIOTYPE_NONE;
    if((cc = *url++) == 'h')
    {
        if((*url++ == 't') && (*url++ == 't') && (*url++ == 'p'))
        {
            if((cc = *url++) == ':')
                type = meIOTYPE_HTTP;
            else if((cc == 's') && (*url++ == ':'))
                type = meIOTYPE_SSL|meIOTYPE_HTTP;
        }
    }
    else if(cc == 'f')
    {
        if((cc = *url++) == 't')
        {
            if(*url++ == 'p')
            {
                if((cc = *url++) == ':')
                    type = meIOTYPE_FTP;
                else if((cc == 's') && (*url++ == ':'))
                    type = meIOTYPE_SSL|meIOTYPE_FTP;
                else if((cc == 'e') && (*url++ == ':'))
                    type = meIOTYPE_SSL|meIOTYPE_FTPE;
            }
        }
        else if(cc == 'i')
        {
            if((*url++ == 'l') && (*url++ == 'e') && (*url == ':'))
                return meIOTYPE_FILE;
        }
    }
    else if(cc == 't')
    {
        if((*url++ == 'f') && (*url++ == 's') && (*url++ == ':'))
            type = meIOTYPE_TFS;
    }
    else if(cc == 'd')
    {
        if((*url++ == 'i') && (*url++ == 'c') && (*url++ == 't') && (*url++ == ':'))
            type = meIOTYPE_DICT;
    }
    if((type == meIOTYPE_NONE) || (*url++ != '/') || (*url != '/'))
        return meIOTYPE_NONE;
    return type;
}

#if MEOPT_SOCKET

#include <stdarg.h>

#define meBUF_SOCK_SIZE_MAX   (((meSOCK_BUFF_SIZE) > (meBUF_SIZE_MAX)) ? (meSOCK_BUFF_SIZE) : (meBUF_SIZE_MAX))

static meUByte *ffUrlFlagsVName[2]={(meUByte *)"http-flags",(meUByte *)"ftp-flags"};
static meUByte *ffUrlFlagsVDef[2]={(meUByte *)"c",(meUByte *)"ci"};
static meUByte *ffUrlConsoleBName[2]={(meUByte *)"*http-console*",(meUByte *)"*ftp-console*"};


static void
ffUrlConsoleAddText(meIo *io, meUByte *str, int flags)
{
    meInt lc=io->urlBp->lineCount;
    if(flags & 0x01)
    {
        io->urlBp->dotLine = meLineGetPrev(io->urlBp->baseLine);
        io->urlBp->dotOffset = meLineGetLength(io->urlBp->dotLine);
        io->urlBp->dotLineNo = lc - 1;
    }
    else
    {
        io->urlBp->dotLine = io->urlBp->baseLine;
        io->urlBp->dotOffset = 0;
        io->urlBp->dotLineNo = lc;
    }
    meBufferStoreLocation(io->urlBp->dotLine,io->urlBp->dotOffset,io->urlBp->dotLineNo);
    if(flags & 0x01)
    {
        meLine *olp, *nlp;
        meUByte buff[meBUF_SIZE_MAX], cc;
        int ii, ll;
        
        olp = io->urlBp->dotLine;
        ll = ii = io->urlBp->dotOffset;
        meStrncpy(buff,meLineGetText(olp),ii);
        while((cc=*str++) != '\0')
            buff[ii++] = cc;
        meStrcpy(buff+ii,meLineGetText(olp)+ll);
        addLine(olp,buff);
        nlp = meLineGetPrev(olp);
        nlp->next = olp->next;
        olp->next->prev = nlp;
        if(olp->flag & meLINE_ANCHOR)
            meLineResetAnchors(meLINEANCHOR_ALWAYS|meLINEANCHOR_RETAIN,io->urlBp,
                               olp,nlp,0,0);
        meFree(olp);
    }
    else
        addLineToEob(io->urlBp,str);
    if(flags & 0x02)
    {
        io->urlBp->dotLine = meLineGetPrev(io->urlBp->baseLine);
        io->urlBp->dotOffset = meLineGetLength(io->urlBp->dotLine);
        io->urlBp->dotLineNo = io->urlBp->lineCount - 1;
    }
    else
    {
        io->urlBp->dotLine = io->urlBp->baseLine;
        io->urlBp->dotOffset = 0;
        io->urlBp->dotLineNo = io->urlBp->lineCount;
    }
    meBufferUpdateLocation(io->urlBp,io->urlBp->lineCount-lc,io->urlBp->dotOffset);
    
    if(!(flags & 0x04))
    {
        if(io->urlOpts & meSOCKOPT_SHOW_CONSOLE)
            screenUpdate(meTRUE,2-sgarbf);
#ifdef _WIN32
        TTaheadFlush();
#endif
    }
}

void
ffCloseSockets(meIo *io, int force)
{
    if(meSockIsInUse(io))
    {
        /* This could be a callback and as a result only rely on exclusively socket content of io as rest may have been used to read/write local file */
        /* If console was in use find the buffer again, but don't bother creating one for this */
        if((io->urlOpts & (meSOCKOPT_LOG_STATUS|meSOCKOPT_LOG_ERROR|meSOCKOPT_LOG_WARNING|meSOCKOPT_LOG_DETAILS|meSOCKOPT_LOG_VERBOSE)) &&
           ((io->urlBp = bfind(ffUrlConsoleBName[meSockIsFtp(io) ? 1:0],0)) == NULL))
            io->urlOpts &= ~(meSOCKOPT_SHOW_STATUS|meSOCKOPT_LOG_STATUS|meSOCKOPT_LOG_ERROR|meSOCKOPT_LOG_WARNING|meSOCKOPT_LOG_DETAILS|meSOCKOPT_LOG_VERBOSE);
        else
            io->urlOpts &= ~meSOCKOPT_SHOW_STATUS;
        
        if(meSockClose(io,force))
            meSockConnectPark(io);
    }
    ffremain = 0;
}

int
ffUrlGetInfo(meIo *io, meUByte **host, meUByte **port, meUByte **user, meUByte **pass)
{
    meRegNode *root, *rNd;
    meUByte *ss;
    
    if(((root = regFind(NULL,(meUByte *)"/url")) == NULL) && ((root = regSet(NULL,(meUByte *)"/url",NULL)) == NULL))
        return meFALSE;
    ss = (meUByte *) ((ffUrlTypeIsHttp(io->type)) ? "http":"ftp");
    if(((rNd = regFind(root,ss)) == NULL) && ((rNd = regSet(root,ss,NULL)) == NULL))
        return meFALSE;
    if(((root = regFind(rNd,*host)) == NULL) && ((root = regSet(rNd,*host,NULL)) == NULL))
        return meFALSE;
    
    rNd = regFind(root,(meUByte *)"user");
    if(*user != NULL)
    {
        if((*pass == NULL) && (rNd != NULL) && !meStrcmp(regGetValue(rNd),*user) &&
           ((rNd = regFind(root,(meUByte *)"pass")) != NULL))
            *pass = regGetValue(rNd);
    }
    else if(rNd != NULL)
    {
        *user = regGetValue(rNd);
        if((rNd = regFind(root,(meUByte *)"pass")) != NULL)
            *pass = regGetValue(rNd);
    }
    io->passwdReg = NULL;
    if(*user != NULL)
    {
        if(*pass == NULL)
        {
            meUByte buff[meSBUF_SIZE_MAX];
            /* an ipipe-find-file load cannot prompt once running, e.g. on a redirect */
            if(io->urlOpts & meSOCKOPT_ASYNC)
                return meFALSE;
            /* Always get the password from the user even when running a macro.
             * This is important for &stat which may trigger a password request */
            meStrcpy(buff,*user);
            meStrcat(buff,"@");
            meStrcat(buff,*host);
            meStrcat(buff," password");
            if((meGetStringFromUser(buff, MLNOHIST|MLHIDEVAL, 0, buff, meSBUF_SIZE_MAX) <= 0) ||
               ((io->passwdReg = regSet(root,(meUByte *)"pass",buff)) == NULL) ||
               ((regGetValue(io->passwdReg) == NULL) && ((io->passwdReg->value = meStrdup(buff)) == NULL)))
                return meFALSE;
            io->passwdReg->mode |= meREGMODE_INTERNAL;
            *pass = regGetValue(io->passwdReg);
        }
        else if(((rNd = regFind(root,(meUByte *)"pass")) == NULL) || meStrcmp(regGetValue(rNd),*pass))
            regSet(root,(meUByte *)"pass",*pass);
        if(((rNd = regFind(root,(meUByte *)"user")) == NULL) || meStrcmp(regGetValue(rNd),*user))
            regSet(root,(meUByte *)"user",*user);
    }
    if ((rNd = regFind(root,(meUByte *)"host")) != NULL)
        *host = regGetValue(rNd);
    rNd = regFind(root,(meUByte *)"port");
    if (*port != NULL)
    {
        if((rNd == NULL) || meStrcmp(regGetValue(rNd),*port))
            regSet(root,(meUByte *)"port",*port);
    }
    else if(rNd != NULL)
        *port = regGetValue(rNd);
    return meTRUE;
}

void
ffSUrlLogger(meIo *io, meUByte type,meUByte *txt)
{
    if(io->urlBp != NULL)
        ffUrlConsoleAddText(io,txt,0);
    if((type <= meSOCKOPT_LOG_ERROR) && !(io->urlOpts & meSOCKOPT_ASYNC) && ((io->urlOpts & meSOCKOPT_SHOW_STATUS) || (type == meSOCKOPT_LOG_ERROR)))
        mlwrite((type == meSOCKOPT_LOG_ERROR) ? (MWABORT|MWPAUSE):MWCURSOR,(meUByte *) "[%s]",txt);
}

int
ffFtpFileOpen(meIo *io, meUInt rwflag, meUByte *url, meBuffer *bp)
{
    meUByte buff[meBUF_SOCK_SIZE_MAX+32], urlBuff[meBUF_SIZE_MAX], *hst, *prt, *usr, *psw, *ups=NULL, *fl, *dd, cc;
    meUShort flags;
    meInt ii, dirlist;
    
    fl = url + 6;
    flags = 0;
    if(ffUrlTypeIsSecure(io->type))
    {
        flags |= (ffUrlTypeIsFtpe(io->type)) ? meSOCKFLG_EXPLICIT_SSL:meSOCKFLG_USE_SSL;
        fl++;
    }
    usr = psw = prt = NULL;
    hst = dd = urlBuff;
    while(((cc=*fl++) != '\0') && (cc != '/'))
    {
        if(cc == '@')
        {
            *dd++ = '\0';
            if(usr != NULL)
            {
                /* already had an '@' which can't be part of URL so assume part of password or user name if no ':' encountered */
                hst[-1] = '@';
                if((psw == NULL) && ((psw = prt) != NULL))
                    ups = fl-(dd-psw)-1;
            }
            else
            {
                usr = hst;
                if((psw = prt) != NULL)
                    ups = fl-(dd-psw)-1;
            }
            hst = dd;
            prt = NULL;
        }
        else if((cc == ':') && (prt == NULL))
        {
            /* if prt != NULL then this is probably part of the password */
            *dd++ = '\0';
            prt = dd;
        }
        else
            *dd++ = cc;
    }
    fl--;
    if(cc == '\0')
    {
        fl[0] = '/';
        fl[1] = '\0';
    }
    *dd = '\0';
    if((prt == NULL) || (prt[0] == '\0'))
    {
        ii = 0;
        prt = (meUByte *) ((flags & meSOCKFLG_USE_SSL) ? "990":"21");
    }
    else
        ii = atoi((char *) prt);
    
    if(ffUrlGetInfo(io,&hst,&prt,&usr,&psw) <= 0)
        return meFALSE;
    
    if(meSockFtpOpen(io,flags,hst,ii,usr,psw,buff) < 0)
        return meFALSE;
    
    if((fl[1] == '~') && (fl[2] == '/'))
    {
        if(io->conn->urlHome != NULL)
        {
            meStrcpy(urlBuff,io->conn->urlHome);
            meStrcat(urlBuff,fl+2);
            fl = urlBuff;
        }
        else
            fl += 2;
    }
    
    if(rwflag & meRWFLAG_WRITE)
        dd = (meUByte *) "writing";
    else if(rwflag & meRWFLAG_READ)
        dd = (meUByte *) "reading";
    else if(rwflag & meRWFLAG_DELETE)
        dd = (meUByte *) "deleting";
    else if(rwflag & meRWFLAG_MKDIR)
        dd = (meUByte *) "mkdir";
    else
        dd = (meUByte *) "stating";
    if(io->urlOpts & meSOCKOPT_LOG_STATUS)
    {
        sprintf((char *)buff,"Connected - %s %s",dd,fl);
        if(io->urlBp != NULL)
            ffUrlConsoleAddText(io,buff,0);
        if(io->urlOpts & meSOCKOPT_SHOW_STATUS)
            mlwrite(MWCURSOR,(meUByte *) "[%s]",buff);
    }
    if(rwflag & meRWFLAG_BACKUP)
    {
        /* try to back-up the existing file - no error checking! */
        meUByte filename[meBUF_SIZE_MAX];
        
        if(createBackupName(filename,fl,'~',1) ||
           ((meSockFtpCommand(io,buff,"RNFR %s",fl) == ftpPOS_INTERMED) &&
            (meSockFtpCommand(io,buff,"RNTO %s",filename) != ftpPOS_COMPLETE) &&
            ((meSockFtpCommand(io,buff,"DELE %s",filename) != ftpPOS_COMPLETE) ||
             (meSockFtpCommand(io,buff,"RNFR %s",fl) != ftpPOS_INTERMED) ||
             (meSockFtpCommand(io,buff,"RNTO %s",filename) != ftpPOS_COMPLETE))))
            mlwrite(MWABORT|MWPAUSE,(meUByte *)"[Unable to backup file %s]",fl);
    }
    if((rwflag & meRWFLAG_DELETE) && !(rwflag & meRWFLAG_BACKUP))
    {
        /* if backing up as well the file is already effectively deleted */
        ii = (meInt) meStrlen(fl);
        if(fl[ii-1] == '/')
        {
            if((meSockFtpCommand(io,buff,"CWD %s..",fl) != ftpPOS_COMPLETE) ||
               (meSockFtpCommand(io,buff,"RMD %s",fl) != ftpPOS_COMPLETE))
                return -5;
        }
        else if((meSockFtpCommand(io,buff,"DELE %s",fl) != ftpPOS_COMPLETE) &&
                ((meSockFtpCommand(io,buff,"CWD %s/..",fl) != ftpPOS_COMPLETE) ||
                 (meSockFtpCommand(io,buff,"RMD %s",fl) != ftpPOS_COMPLETE)))
            return -5;
    }
    if(rwflag & meRWFLAG_MKDIR)
    {
        if(meSockFtpCommand(io,buff,"MKD %s",fl) != ftpPOS_COMPLETE)
            return -4;
    }
    if(rwflag & meRWFLAG_STAT)
    {
        dd = evalResult;
        if(meSockFtpCommand(io,buff,"CWD %s",fl) == ftpPOS_COMPLETE)
        {
            /* this is a directory */
            *dd++ = 'D';
            *dd++ = '|';
        }
        else if(meSockFtpCommand(io,buff,"SIZE %s",fl) == ftpPOS_COMPLETE)
        {
            /* this is a regular file */
            *dd++ = 'R';
            if((ii=(meInt) meStrlen(buff) - 4) > 0)
            {
                meStrcpy(dd,buff+4);
                dd += ii;
            }
            *dd++ = '|';
            /* get the mod time */
            if((meSockFtpCommand(io,buff,"MDTM %s",fl) == ftpPOS_COMPLETE) && ((ii=(meInt) meStrlen(buff) - 4) > 0))
            {
                meStrcpy(dd,buff+4);
                if(dd[4] == '0')
                    dd[4] = ' ';
                if(dd[6] == '0')
                    dd[6] = ' ';
                if(dd[8] == '0')
                    dd[8] = ' ';
                if(dd[10] == '0')
                    dd[10] = ' ';
                if(dd[12] == '0')
                    dd[12] = ' ';
                dd += ii;
            }
        }
        else
        {
            /* does not exist */
            *dd++ = 'X';
            *dd++ = '|';
        }
        *dd = '\0';
    }
    if(!(rwflag & (meRWFLAG_WRITE|meRWFLAG_READ)))
        return meTRUE;
    
    ii = (meInt) meStrlen(fl);
    if(rwflag & meRWFLAG_FTPNLST)
        dirlist = -1;
    else if(fl[ii-1] == DIR_CHAR)
        dirlist = 1;
    else
        dirlist = 0;
    
    /* send the read command */
    for(;;)
    {
        if(dirlist && (meSockFtpCommand(io,buff,"CWD %s",fl) != ftpPOS_COMPLETE))
            break;
        
        if(meSockFtpGetDataChannel(io,buff) < 0)
            break;
        
        if(rwflag & meRWFLAG_WRITE)
            ii = meSockFtpCommand(io,buff,"STOR %s",fl);
        else if(rwflag & meRWFLAG_FTPNLST)
            ii = meSockFtpCommand(io,buff,(dirlist < 0) ? "NLST -a":"NLST");
        else if(dirlist)
            ii = meSockFtpCommand(io,buff,"LIST");
        else
            ii = meSockFtpCommand(io,buff,"RETR %s",fl);
        
        /* find out if all's well */
        if(ii == ftpPOS_PRELIMIN)
        {
            if(meSockFtpConnectData(io,buff) < 0)
            {
                meSockClose(io,0);
                break;
            }
            if(dirlist)
            {
                io->type |= meIOTYPE_DIR;
                if(bp != NULL)
                {
                    /* for an ftp dir 2 things must be done:
                     * 1) If the file name does not end in a '/' then add one and correct the buffer name
                     * 2) Add the top Directory Listing line
                     */
                    meStrcpy(buff,"Directory listing of: ");
                    dd = buff+22;
                    if(ups != NULL)
                    {
                        ii = (meInt) (ups-url);
                        memcpy(dd,url,ii);
                        meStrcpy(dd+ii,meStrchr(ups,'@'));
                        url = buff;
                    }
                    else
                        meStrcpy(dd,url);
                    ii = (meInt) meStrlen(dd);
                    if(dd[ii-1] != DIR_CHAR)
                    {
                        dd[ii] = DIR_CHAR;
                        dd[ii+1] = '\0';
                    }
                    if(!(rwflag & meRWFLAG_INSERT) && fnamecmp(dd,bp->fileName))
                    {
                        /* the original fname is freed in ffReadFile */
                        bp->fileName = NULL;
                        resetBufferNames(bp,dd);
                    }
                    addLineToEob(bp,buff);
                }
            }
            return meTRUE;
        }
        meSockClose(io,0);
        if((rwflag & (meRWFLAG_WRITE|meRWFLAG_NODIRLIST)) || (dirlist > 0))
            break;
        dirlist = 1;
    }
    if(!(rwflag & meRWFLAG_SILENT))
        mlwrite(MWCLEXEC|MWABORT,(meUByte *)"[Failed to %s file]",(rwflag & meRWFLAG_WRITE) ? "write":"read");
    return (rwflag & meRWFLAG_WRITE) ? -3:-2;
}

/* Splits an http url into urlBuff, setting the host, port, user and password, NULL if not given, and ups the start of a
 * password in url. Returns the path in url or NULL if there is no '/' after the host */
static meUByte *
ffHttpUrlSplit(meUByte *url, meUByte *urlBuff, meUShort flags, meUByte **hstp, meUByte **prtp, meUByte **usrp, meUByte **pswp,
               meUByte **upsp)
{
    meUByte *hst, *prt, *usr, *psw, *ups=NULL, *fl, *dd, cc;
    
    fl = url + ((flags & meSOCKFLG_USE_SSL) ? 8:7);
    usr = psw = prt = NULL;
    hst = dd = urlBuff;
    while(((cc=*fl++) != '\0') && (cc != '/'))
    {
        if(cc == '@')
        {
            *dd++ = '\0';
            if(usr != NULL)
            {
                /* already had an '@' which can't be part of URL so assume part of password or user name if no ':' encountered */
                hst[-1] = '@';
                if((psw == NULL) && ((psw = prt) != NULL))
                    ups = fl-(dd-psw)-1;
            }
            else
            {
                usr = hst;
                if((psw = prt) != NULL)
                    ups = fl-(dd-psw)-1;
            }
            hst = dd;
            prt = NULL;
        }
        else if((cc == ':') && (prt == NULL))
        {
            /* if prt != NULL then this is probably part of the password */
            *dd++ = '\0';
            prt = dd;
        }
        else
            *dd++ = cc;
    }
    fl--;
    *dd = '\0';
    *hstp = hst;
    *prtp = prt;
    *usrp = usr;
    *pswp = psw;
    *upsp = ups;
    return (cc == '\0') ? NULL:fl;
}

/* Works out where a redirect from url (fl its path) to loc goes. Returns the new url, loc or in urlBuff, or NULL with the error
 * reported. A redirect to the url itself is only followed once, after a post */
static meUByte *
ffHttpRedirect(meIo *io, meUInt rwflag, meUByte *url, meUByte *fl, meUByte *loc, meUByte *urlBuff, int posted)
{
    meUByte *dd, tt;
    meInt ii;
    
    io->redirect++;
    meStrcpy(resultStr,meItoa(meSOCKRES_REDIRECT));
    if(io->redirect > 5)
    {
        if(!(rwflag & meRWFLAG_SILENT))
            mlwrite(MWABORT|MWPAUSE,(meUByte *) "[To many redirections - see console]");
        return NULL;
    }
    tt = ffUrlGetType(loc);
    if(tt & meIOTYPE_HTTP)
    {
        ii = 0;
        dd = loc;
    }
    else if(tt == meIOTYPE_NONE)
    {
        if(loc[0] != '/')
        {
            if((dd = meStrrchr(fl,'/')) != NULL)
                fl = dd;
            fl++;
        }
        ii = (meInt) (fl-url);
        dd = urlBuff;
    }
    else if(io->urlOpts & meSOCKOPT_REDIR_HALT)
    {
        ii = 0;
        dd = loc;
    }
    else
    {
        if(!(rwflag & meRWFLAG_SILENT))
            mlwrite(MWABORT|MWPAUSE,(meUByte *)"[Redirection to an unsupported file type - %s]",loc);
        return NULL;
    }
    if((ii + meStrlen(loc)) >= meBUF_SIZE_MAX)
    {
        if(!(rwflag & meRWFLAG_SILENT))
            mlwrite(MWABORT|MWPAUSE,(meUByte *)"[Redirection URL too long]");
        return NULL;
    }
    if(dd == urlBuff)
    {
        memcpy(urlBuff,url,ii);
        meStrcpy(urlBuff+ii,loc);
    }
    if(io->urlOpts & meSOCKOPT_REDIR_HALT)
    {
        meStrcpy(resultStr,dd);
        if(!clexec && !(rwflag & meRWFLAG_SILENT))
            mlwrite(MWABORT|MWPAUSE,(meUByte *) "[Following redirections disabled - see console]");
        return NULL;
    }
    if(!meStrcmp(url,dd) && ((io->redirect > 1) || !posted))
    {
        if(!(rwflag & meRWFLAG_SILENT))
            mlwrite(MWABORT|MWPAUSE,(meUByte *)"[Redirection loop to %s]",loc);
        return NULL;
    }
    if(tt & meIOTYPE_HTTP)
        io->type = tt;
    return dd;
}

/* Returns url without the password at ups, put in buff, or url if there is none */
static meUByte *
ffHttpUrlName(meUByte *url, meUByte *ups, meUByte *buff)
{
    meInt ii;
    if(ups == NULL)
        return url;
    ii = (meInt) (ups-url);
    memcpy(buff,url,ii);
    meStrcpy(buff+ii,meStrchr(ups,'@'));
    return buff;
}

#if MEOPT_EXTENDED
/* Copies a header value to dd as a macro string, control chars are dropped and in a Unicode build bytes which are not valid
 * UTF-8 become raw bytes, so dd needs len*3+1 bytes */
static void
ffHttpHeaderValue(meUByte *dd, meUByte *ss, meInt len)
{
    meUByte cc;
    int ll;
    while(len > 0)
    {
        ll = 1;
        if((cc = *ss) < 0x80)
        {
            if(((cc >= ' ') && (cc != 0x7f)) || (cc == '\t'))
                *dd++ = cc;
        }
#if MEOPT_UNICODE
        else if((ll = meUtf8SeqLen(ss,len)) > 0)
        {
            memcpy(dd,ss,ll);
            dd += ll;
        }
        else
        {
            dd += meUtf8Encode(dd,meUNI_RAW_BASE+cc);
            ll = 1;
        }
#else
        else
            *dd++ = cc;
#endif
        ss += ll;
        len -= ll;
    }
    *dd = '\0';
}

/* Sets bp's :http-* variables from the complete header in io->hdrBuf, once for a load so bp has none unless inserted into, a
 * repeated header's values joined by ", " except set-cookie's, joined by a newline as its dates hold commas. :http_status cannot be a header's.
 * Frees the header */
static void
ffHttpHeaderVarsSet(meIo *io, meBuffer *bp)
{
    meUByte name[meSBUF_SIZE_MAX], *ss, *se, *vv, *val, *nv;
    meVariable *vp;
    meInt nl, vl, ol;
    
    if(io->hdrDone)
    {
        memcpy(name,"http-",5);
        ss = io->hdrBuf;
        se = ss + io->hdrLen;
        while(ss < se)
        {
            nl = (meInt) meStrlen(ss);
            vv = ss + nl + 1;
            vl = (meInt) meStrlen(vv);
            if((nl < meSBUF_SIZE_MAX-6) && ((val = meMalloc((vl*3)+1)) != NULL))
            {
                memcpy(name+5,ss,nl+1);
                ffHttpHeaderValue(val,vv,vl);
                if((vp = getUsrLclCmdVarP(name,bp->varList)) == NULL)
                    SetUsrLclCmdVar(name,val,&(bp->varList));
                else if((nv = meMalloc((ol = (meInt) meStrlen(vp->value)) + meStrlen(val) + 3)) != NULL)
                {
                    memcpy(nv,vp->value,ol);
                    meStrcpy(nv+ol,(meStrcmp(ss,"set-cookie")) ? ", ":"\n");
                    meStrcat(nv+ol,val);
                    meFree(vp->value);
                    vp->value = nv;
                }
                meFree(val);
            }
            ss = vv + vl + 1;
        }
        SetUsrLclCmdVar((meUByte *) "http_status",meItoa(io->hdrStatus),&(bp->varList));
    }
    meNullFree(io->hdrBuf);
    io->hdrBuf = NULL;
    io->hdrLen = io->hdrSize = 0;
    io->hdrDone = 0;
}
#endif

static int
ffHttpFileOpen(meIo *io, meUInt rwflag, meUByte *url, meUByte *hdr, meInt fdLen, meUByte *frmData, meUByte *postFName,
               meUByte *postForm, meBuffer *bp)
{
    meUByte buff[meBUF_SOCK_SIZE_MAX], urlBuff[meBUF_SIZE_MAX], *hst, *prt, *usr, *psw, *ups, *fl, *dd;
    meUShort flags;
    meInt ii;
    
    flags = (ffUrlTypeIsSecure(io->type)) ? meSOCKFLG_USE_SSL:0;
    fl = ffHttpUrlSplit(url,urlBuff,flags,&hst,&prt,&usr,&psw,&ups);
    /* a failure sets $result to a meSOCKRES_* code, documented with find-file */
    meStrcpy(resultStr,meItoa(meSOCKRES_REQUEST));
    if(fl == NULL)
        return mlwrite(MWABORT|MWPAUSE,(meUByte *)"[Invalid URL, missing '/' after host - %s]",url);
    if((prt == NULL) || (prt[0] == '\0'))
    {
        ii = 0;
        prt = (meUByte *) ((flags & meSOCKFLG_USE_SSL) ? "443":"80");
    }
    else
        ii = atoi((char *) prt);
    
    if(ffUrlGetInfo(io,&hst,&prt,&usr,&psw) <= 0)
        return meFALSE;
    
    ii = meSockHttpOpen(io,flags,hst,ii,usr,psw,fl,hdr,fdLen,frmData,postFName,postForm,buff);
#if MEOPT_EXTENDED
    if((ii != 0) && (io->urlOpts & meSOCKOPT_HDRVARS))
        ffHttpHeaderVarsSet(io,bp);
#endif
    if(ii < 0)
    {
        ii = meSockHttpResult(ii);
        meStrcpy(resultStr,meItoa(ii));
        if(!(rwflag & meRWFLAG_SILENT))
            return mlwrite(MWCLEXEC|MWABORT,(meUByte *)"[Failed to read URL, error %d - see console]",ii);
        return meFALSE;
    }
    
    if(ii == 0)
    {
        /* the body is not read so the connection is only reusable if there is none */
        meSockClose(io,(io->conn->urlLen != 0));
        if((dd = ffHttpRedirect(io,rwflag,url,fl,buff,urlBuff,((fdLen != 0) || (postFName != NULL) || (postForm != NULL)))) == NULL)
        {
#if MEOPT_EXTENDED
            if(io->urlOpts & meSOCKOPT_HDRVARS)
                ffHttpHeaderVarsSet(io,bp);
#endif
            return meABORT;
        }
        io->hdrDone = 0;
        return ffHttpFileOpen(io,rwflag,dd,hdr,0,NULL,NULL,NULL,bp);
    }
    meStrcpy(resultStr,meItoa(ii));
    io->length = io->conn->urlLen;
    if(((rwflag & (meRWFLAG_READ|meRWFLAG_INSERT)) == meRWFLAG_READ) && (bp != NULL))
    {
        url = ffHttpUrlName(url,ups,buff);
        if(fnamecmp(url,bp->fileName))
        {
            /* the original fname is freed in ffReadFile */
            bp->fileName = NULL;
            resetBufferNames(bp,url);
        }
    }
    return meTRUE;
}

static int
ffDictFileOpen(meIo *io, meUInt rwflag, meUByte *url, meBuffer *bp)
{
    meUByte buff[meBUF_SOCK_SIZE_MAX], urlBuff[meBUF_SIZE_MAX], *hst, *prt, *wrd, *dct, *dd, cc;
    meUShort flags;
    meInt ii;
    
    wrd = url + 7;
    flags = 0;
    dct = prt = NULL;
    hst = dd = urlBuff;
    while(((cc=*wrd++) != '\0') && (cc != '/'))
    {
        if((cc == ':') && (prt == NULL))
        {
            *dd++ = '\0';
            prt = dd;
        }
        else
            *dd++ = cc;
    }
    if((cc != '/') || (*wrd++ != 'd') || (*wrd++ != ':') || ((cc=*wrd) == '\0') || (cc == ':'))
        return mlwrite(MWABORT|MWPAUSE,(meUByte *)"[Invalid URL, expecting dict://<host>/d:<word>[:<dict>]]",url);
    *dd++ = '\0';
    if((dct=meStrchr(wrd,':')) != NULL)
    {
        ii = (meInt) (dct-wrd);
        memcpy(dd,wrd,ii);
        dd[ii] = '\0';
        wrd = dd;
        if(*++dct == '\0')
            dct = NULL;
    }
    if((prt == NULL) || (prt[0] == '\0'))
    {
        ii = 0;
        prt = (meUByte *) "2628";
    }
    else
        ii = atoi((char *) prt);
    
    if((ii=meSockDictOpen(io,flags,hst,ii,dct,wrd,buff)) < 0)
        return meFALSE;
    
    meStrcpy(resultStr,meItoa(ii));
    io->length = io->conn->urlLen;
    return meTRUE;
}

/* Gets the http request variables, the post data, file and form are taken and cleared so a redirect does not send them again,
 * the caller frees them */
static void
ffHttpVars(meUByte **hdrp, meInt *s1lp, meUByte **s1p, meUByte **s2p, meUByte **s3p)
{
    meVariable *vp;
    meUByte *s1, *s2, *s3, *hdr;
    meInt s1l;
    hdr = ((vp = getUsrLclCmdVarP((meUByte *)"http-header",usrVarList)) == NULL) ? NULL:vp->value;
    if(((vp = getUsrLclCmdVarP((meUByte *)"http-post-data",usrVarList)) == NULL) || ((s1=vp->value) == NULL) || ((s1l=(meInt) meStrlen(s1)) == 0))
    {
        s1 = NULL;
        s1l = 0;
    }
    else
        /* clear the variable value now so the data does not get pushed again on a redirect */
        vp->value = meStrdup((meUByte *)"");
    if(((vp = getUsrLclCmdVarP((meUByte *)"http-post-file",usrVarList)) == NULL) || ((s2=vp->value) == NULL) || (*s2 == '\0'))
        s2 = NULL;
    else
        /* clear the variable value now so the file does not get pushed again on a redirect */
        vp->value = meStrdup((meUByte *)"");
    if(((vp = getUsrLclCmdVarP((meUByte *)"http-post-form",usrVarList)) == NULL) || ((s3=vp->value) == NULL) || (*s3 == '\0'))
        s3 = NULL;
    else
        vp->value = meStrdup((meUByte *)"");
    *hdrp = hdr;
    *s1lp = s1l;
    *s1p = s1;
    *s2p = s2;
    *s3p = s3;
}

static void
ffUrlFileSetupFlags(meIo *io, meUInt rwflag)
{
    meInt ti=(ffUrlTypeIsFtp(io->type)) ? 1:0;
    meUByte *ss;
    
    /* setup the flags and console buffer */
    io->urlBp = NULL;
    io->urlOpts = 0;
    if((ss = getUsrVar(ffUrlFlagsVName[ti])) == errorm)
        ss = ffUrlFlagsVDef[ti];
    else
    {
        if(meStrchr(ss,'i') != NULL)
            io->urlOpts |= meSOCKOPT_IGN_CRT_ERR;
        if(meStrchr(ss,'h') != NULL)
            io->urlOpts |= meSOCKOPT_REDIR_HALT;
    }
    if(meStrchr(ss,'C') != NULL)
        io->urlOpts |= meSOCKOPT_CLOSE;
    if(!(rwflag & meRWFLAG_SILENT))
        io->urlOpts |= meSOCKOPT_LOG_STATUS|meSOCKOPT_LOG_ERROR|meSOCKOPT_SHOW_STATUS;
    if((meStrchr(ss,'c') != NULL) &&
       ((io->urlBp=bfind(ffUrlConsoleBName[ti],BFND_CREAT)) != NULL))
    {
        io->urlOpts |= meSOCKOPT_LOG_STATUS|meSOCKOPT_LOG_ERROR;
        if(meStrchr(ss,'d') != NULL)
            io->urlOpts |= meSOCKOPT_LOG_DETAILS;
        if(meStrchr(ss,'p') != NULL)
            io->urlOpts |= meSOCKOPT_SHOW_PROGRESS;
        if((meStrchr(ss,'s') != NULL) && !(rwflag & meRWFLAG_INSERT))
            io->urlOpts |= meSOCKOPT_SHOW_CONSOLE;
        if(meStrchr(ss,'v') != NULL)
            io->urlOpts |= meSOCKOPT_LOG_VERBOSE;
        if(meStrchr(ss,'w') != NULL)
            io->urlOpts |= meSOCKOPT_LOG_WARNING;
        meModeClear(io->urlBp->mode,MDUNDO);
        if(io->urlBp->lineCount)
            ffUrlConsoleAddText(io,(meUByte *)"",0x04);
        /* must not show the console if inserting a file as the destination buffer will be displayed and unstable */
        if((io->urlOpts & meSOCKOPT_SHOW_CONSOLE) && !(rwflag & meRWFLAG_SILENT))
            meWindowPopup(NULL,ffUrlConsoleBName[ti],0,NULL);
    }
}

static int
ffUrlFileOpen(meIo *io, meUInt rwflag, meUByte *url, meBuffer *bp)
{
    int ii;
    
    io->fp = meBadFile;
    io->length = -1;
    ffUrlFileSetupFlags(io,rwflag);
    if((bp != NULL) && ((rwflag & (meRWFLAG_READ|meRWFLAG_INSERT)) == meRWFLAG_READ) &&
       (bp->fileKeep & (meFILEKEEP_HTTPHDR|meFILEKEEP_COOKIESEND|meFILEKEEP_COOKIEUPDT)))
    {
        /* a find-file's bits, given when the buffer was made */
        if(bp->fileKeep & meFILEKEEP_HTTPHDR)
            rwflag |= meRWFLAG_HTTPHDR;
        if(bp->fileKeep & meFILEKEEP_COOKIESEND)
            rwflag |= meRWFLAG_COOKIESEND;
        if(bp->fileKeep & meFILEKEEP_COOKIEUPDT)
            rwflag |= meRWFLAG_COOKIEUPDT;
        bp->fileKeep &= ~(meFILEKEEP_HTTPHDR|meFILEKEEP_COOKIESEND|meFILEKEEP_COOKIEUPDT);
    }
    if(ffUrlTypeIsHttp(io->type) && (rwflag & meRWFLAG_READ))
    {
#if MEOPT_EXTENDED
        if((rwflag & meRWFLAG_HTTPHDR) && (bp != NULL))
        {
            /* a load which fails before a header must not see the last one */
            io->urlOpts |= meSOCKOPT_HDRVARS;
            io->hdrLen = 0;
            io->hdrDone = 0;
        }
#endif
        if(rwflag & meRWFLAG_COOKIESEND)
            io->urlOpts |= meSOCKOPT_COOKIE_SEND;
        if(rwflag & meRWFLAG_COOKIEUPDT)
            io->urlOpts |= meSOCKOPT_COOKIE_UPDT;
    }
    
    /* is it a http: or ftp: */
    if(!ffUrlTypeIsFtpDict(io->type))
    {
        meUByte *s1, *s2, *s3, *hdr;
        meInt s1l;
        ffHttpVars(&hdr,&s1l,&s1,&s2,&s3);
        ii = ffHttpFileOpen(io,rwflag,url,hdr,s1l,s1,s2,s3,bp);
        if(s1 != NULL)
            free(s1);
        if(s2 != NULL)
            free(s2);
        if(s3 != NULL)
            free(s3);
    }
    else
    {
        if(ffUrlTypeIsFtp(io->type))
            ii = ffFtpFileOpen(io,rwflag,url,bp);
        else
            ii = ffDictFileOpen(io,rwflag,url,bp);
        if(ii <= 0)
            meStrcpy(resultStr,meItoa(meSOCKRES_REQUEST));
    }
    if(ii <= 0)
        io->urlBp = NULL;
    else if((rwflag & (meRWFLAG_READ|meRWFLAG_WRITE)) && (io->urlBp != NULL))
    {
        struct meTimeval tp;
        if(io->urlOpts & meSOCKOPT_SHOW_PROGRESS)
            ffUrlConsoleAddText(io,(meUByte *)"Progress: ",0x02);
        gettimeofday(&tp,NULL);
        io->startTime = (tp.tv_sec * 1000) + (tp.tv_usec/1000);
    }
    return ii;
}

static int
ffUrlFileClose(meIo *io, meUInt rwflag)
{
    /* a kept http connection must have no unread response left */
    if(ffUrlTypeIsHttp(io->type) && meSockIsInUse(io) &&
       ((rwflag & meRWFLAG_READ) ? ((io->length == -1) || ((io->length >= 0) && (ffread < io->length))):(io->conn->urlLen != 0)))
        io->conn->urlFlags |= meSOCKFLG_CLOSE;
    if(rwflag & (meRWFLAG_READ|meRWFLAG_WRITE))
    {
        meUByte buff[meBUF_SOCK_SIZE_MAX];
        if(ffUrlTypeIsFtp(io->type))
        {
            /* close data channel */
            meSockClose(io,0);
            /* get the transfer complete */
            if(meSockFtpReadReply(io,buff) != ftpPOS_COMPLETE)
                mlwrite(MWABORT|MWPAUSE,(meUByte *)"[Problem occurred during download]");
        }
        if(io->urlBp != NULL)
        {
            struct meTimeval tp;
            int dwldtime, kbsec, kbhsec;
            gettimeofday(&tp,NULL);
            dwldtime = (int) (((tp.tv_sec * 1000) + (tp.tv_usec/1000)) - io->startTime);
            if(dwldtime <= 0)
                dwldtime = 1;
            if(ffread > 0x1000000)
            {
                kbsec = (ffread / 128) * 125;
                if(dwldtime > 100)
                    kbhsec = (kbsec/(dwldtime/100)) % 100;
                else
                    kbhsec = 0;
            }
            else
            {
                kbsec = (ffread * 125) / 128;
                kbhsec = ((kbsec*100)/dwldtime) % 100;
            }
            kbsec /= dwldtime;
            sprintf((char *)buff,"Complete: %d bytes %s in %d.%02d seconds (%d.%02d Kbytes/s)",
                    (int) ffread,(rwflag & meRWFLAG_WRITE) ? "sent":"received",
                    dwldtime/1000,(dwldtime/10) % 100,kbsec,kbhsec);
            ffUrlConsoleAddText(io,buff,0);
            io->urlBp = NULL;
        }
    }
    ffCloseSockets(io,0);
    return meTRUE;
}

#endif

#ifdef _DOS
#define MEOPT_EXTENDED_BACKUP 0
#else
#if MEOPT_EXTENDED
#define MEOPT_EXTENDED_BACKUP 1
#else
#define MEOPT_EXTENDED_BACKUP 0
#endif
#endif

#if MEOPT_EXTENDED_BACKUP
meUByte *
createBackupNameStrcpySub(meUByte *dd, meUByte *ss, int subCount, meUByte **subFrom, meUByte **subTo)
{
    if(subCount != 0)
    {
        meUByte cc;
        int ii, ll;
        while((cc=*ss) != '\0')
        {
            for(ii=0 ; ii<subCount ; ii++)
            {
                ll = (int) meStrlen(subFrom[ii]);
                if(!meStrncmp(ss,subFrom[ii],ll))
                {
                    meStrcpy(dd,subTo[ii]);
                    dd += meStrlen(dd);
                    ss += ll;
                    break;
                }
            }
            if((ii == subCount) || (ll == 0))
            {
                *dd++ = cc;
                ss++;
            }
        }
        *dd = '\0';
    }
    else
    {
        meStrcpy(dd,ss);
        dd += meStrlen(dd);
    }
    return dd;
}
#endif

/*
 * creates the standard bckup name with the extra
 * character(s) being backl, where a '~' is used
 * for backups and '#' for auto-saves
 * returns 1 if fails, else 0 and name in filename buffer
 */
int
createBackupName(meUByte *filename, meUByte *fn, meUByte backl, int flag)
{
    meUByte ft, *s, *t;
#if MEOPT_EXTENDED_BACKUP
    static int     backupPathFlag=0;
    static meUByte *backupPath=NULL;
    static int     backupSubCount=0;
    static meUByte **backupSubFrom=NULL;
    static meUByte **backupSubTo=NULL;
    if(!backupPathFlag)
    {
        if(((s=meGetenv("MEBACKUPPATH")) != NULL) && (meStrlen(s) > 0) &&
           ((backupPath=meStrdup(s)) != NULL))
        {
            fileNameConvertDirChar(backupPath);
#ifdef _DRV_CHAR
            if((backupPath[0] == DIR_CHAR) || (isAlpha(backupPath[0]) && (backupPath[1] == _DRV_CHAR)))
#else
            if(backupPath[0] == DIR_CHAR)
#endif
                backupPathFlag = 1;
            else
                backupPathFlag = 2;
        }
	else
	    backupPathFlag = -1;
	if(((s=meGetenv("MEBACKUPSUB")) != NULL) && (meStrlen(s) > 0))
        {
            meUByte cc, dd;
            int ii;
            
            while((dd=*s++) != '\0')
            {
                if(dd == 's')
                {
                    ii=backupSubCount++;
                    if(((dd = *s++) == '\0') ||
                       ((backupSubFrom=meRealloc(backupSubFrom,backupSubCount*sizeof(meUByte *))) == NULL) ||
                       ((backupSubTo  =meRealloc(backupSubTo  ,backupSubCount*sizeof(meUByte *))) == NULL))
                    {
                        backupSubCount = 0;
                        break;
                    }
                    backupSubFrom[ii] = s;
                    while(((cc=*s) != '\0') && (cc != dd))
                        s++;
                    if(cc != '\0')
                    {
                        *s++ = '\0';
                        backupSubTo[ii] = s;
                        while(((cc=*s) != '\0') && (cc != dd))
                            s++;
                        *s++ = '\0';
                    }
                    if(cc == '\0')
                    {
                        backupSubCount = 0;
                        break;
                    }
                }
            }
        }
    }
#endif
    ft = ffUrlGetType(fn);
    if(ffUrlTypeIsPipe(ft))
        return 1;
#if MEOPT_SOCKET
    if((backl == '#') && ffUrlTypeIsHttpFtpDict(ft))
    {
        meUByte tmp[meBUF_SIZE_MAX];
        s = getFileBaseName(fn);
        meStrcpy(tmp,s);
        s = tmp;
        while((s=meStrchr(s,DIR_CHAR)) != NULL)  /* got a '/', -> '_' */
            *s++ = '_';
        mkTempName(filename,tmp,NULL);
    }
    else
#endif
#if MEOPT_EXTENDED_BACKUP
        if((backupPathFlag > 0) && !ffUrlTypeIsHttpFtpDict(ft))
    {
        if(backupPathFlag == 1)
        {
            meStrcpy(filename,backupPath);
            t = filename + meStrlen(backupPath);
            s = fn;
            if(s[0] == DIR_CHAR)
                s++;
            createBackupNameStrcpySub(t,s,backupSubCount,backupSubFrom,backupSubTo);
        }
        else
        {
            int ll;
            s = getFileBaseName(fn);
            ll = (int) ((size_t)s - (size_t)fn);
            meStrncpy(filename,fn,ll);
            t = filename+ll;
            t = createBackupNameStrcpySub(t,backupPath,backupSubCount,
                                          backupSubFrom,backupSubTo);
            createBackupNameStrcpySub(t,s,backupSubCount,backupSubFrom,backupSubTo);
        }
#ifdef _DRV_CHAR
        /* ensure the path has no ':' in it - breaks every thing, change to a '_' */
        while((t=meStrchr(t,_DRV_CHAR)) != NULL)
            *t++ = '_';
#endif
        if(flag & meBACKUP_CREATE_PATH)
        {
            meIo tio;
            int ii=0;
            memset(&tio,0,sizeof(meIo));
            while(((t=meStrrchr(filename,DIR_CHAR)) != NULL) && (t != filename))
            {
                *t = '\0';
                if(!meTestExist(filename))
                {
                    if(meTestDir(filename))
                        return 1;
                    *t = DIR_CHAR;
                    break;
                }
                ii++;
            }
            while(--ii >= 0)
            {
                if(ffWriteFileOpen(&tio,filename,meRWFLAG_MKDIR|meRWFLAG_SILENT,NULL) <= 0)
                    break;
                filename[meStrlen(filename)] = DIR_CHAR;
            }
#if MEOPT_SOCKET
            if(tio.conn != NULL)
            {
                ffCloseSockets(&tio,1);
                meFree(tio.conn);
            }
#endif
            if(ii >= 0)
                return 1;
        }
    }
    else
#endif
        meStrcpy(filename,fn);
    
#ifdef _UNIX
    if((backl == '~') && ((meSystemCfg & (meSYSTEM_DOSFNAMES|meSYSTEM_HIDEBCKUP)) == meSYSTEM_HIDEBCKUP))
    {
        if((t=meStrrchr(filename,DIR_CHAR)) == NULL)
            t = filename;
        else
            t++;
        s = filename + meStrlen(filename) + 1;
        do
            s[0] = s[-1];
        while(--s != t);
        s[0] = '.';
    }
#endif
    t = filename + meStrlen(filename);
#ifndef _DOS
    if(meSystemCfg & meSYSTEM_DOSFNAMES)
#endif
    {
        s = t;
        while(--s != filename)
            if((*s == '.') || (*s == DIR_CHAR))
                break;
        if(*s != '.')
        {
            *t = '.';
            t[1] = backl;
            t[2] = backl;
            t[3] = backl;
            t[4] = '\0';
        }
#ifndef _DOS
        /* In the Win32 environment. If the extension is longer
         * than 3 characters then replace the last character with
         * the backup character. Otherwise behave like a standard
         * DOS name.
         */
        else if ((t - s) > 3)
            t[-1] = backl;
#endif
        else
        {
            t = s;
            if(t[2] == '\0')
                t[2] = backl;
            t[3] = backl;
            t[4] = '\0';
        }
        if(!meStrcmp(filename,fn))
            return 1;
    }
#ifndef _DOS
    else
    {
        *t++ = backl;
        *t   = 0;
    }
#endif
    return 0;
}

int
ffgetBuf(meIo *io,int offset, int len)
{
#if MEOPT_SOCKET
    if(io->flags & meIOFLAG_CHUNK)
    {
        /* the chunk is already in ffbuf, given once */
        meAssert(offset == 0);
        if((ffremain = io->chunkLen) <= 0)
        {
            ffremain = 0;
            return meFALSE;
        }
        io->chunkLen = 0;
    }
    else
#endif
#if MEOPT_TFS
        if(ffUrlTypeIsTfs(io->type))
    {
        if((ffremain = (meInt) tfs_fread(ffbuf+offset,len,io->tfsp)) <= 0)
        {
            if(ffremain < 0)
                return mlwrite(MWABORT,(meUByte *)"[TFS file read error]");
            return meFALSE;
        }
    }
    else
#endif
#if MEOPT_SOCKET
        if(ffUrlTypeIsHttpFtpDict(io->type))
    {
        if(io->length < 0)
        {
            if(io->length == -2)
                return meFALSE;
            ffremain = meFIOBUFSIZ-offset;
        }
        else if((ffremain = io->length-ffread) <= 0)
            return meFALSE;
        else if(ffremain > (meFIOBUFSIZ-offset))
            ffremain = meFIOBUFSIZ-offset;
        if(ffremain > len)
            ffremain = len;
        ffremain = meSockRead(io,ffremain,ffbuf,offset);
        if(ffremain <= 0)
        {
            /* 0 ends a chunked or read to close body, a short body or an http read error is a failure, an ftp data
             * channel may end with an error */
            if((io->length != -1) || ((ffremain < 0) && ffUrlTypeIsHttp(io->type)))
            {
                if(ffUrlTypeIsHttp(io->type))
                    meStrcpy(resultStr,meItoa(meSOCKRES_BODY));
                return mlwrite(MWABORT,(meUByte *)"[File socket read error]");
            }
            io->length = -2;
            return meFALSE;
        }
        if(io->urlOpts & meSOCKOPT_SHOW_PROGRESS)
            ffUrlConsoleAddText(io,(meUByte *)"#",(meLineGetLength(io->urlBp->dotLine) >= frameCur->width - 2) ? 0x02:0x03);
    }
    else
#endif
#ifdef _WIN32
    {
        if(ReadFile(io->fp,ffbuf+offset,len,(DWORD *)&ffremain,NULL) == 0)
        {
            ffremain = 0;
            if((io->fp != GetStdHandle(STD_INPUT_HANDLE)) || (GetLastError() != ERROR_BROKEN_PIPE))
                return mlwrite(MWABORT,(meUByte *)"[File read error %d]",meFileGetError());
        }
        if(ffremain <= 0)
            return meFALSE;
    }
#else
    {
        if((ffremain = fread(ffbuf+offset,1,len,io->fp)) <= 0)
        {
            if(ferror(io->fp))
                return mlwrite(MWABORT,(meUByte *)"[File read error %d]",meFileGetError());
            return meFALSE;
        }
    }
#endif
    ffread += ffremain;
    return meTRUE;
}

#if MEOPT_UNICODE
#define ffDBUFSIZ (3*((meFIOBUFSIZ > meLINE_LLEN_MAX) ? meFIOBUFSIZ:meLINE_LLEN_MAX) + 16)
/* UTF-16/32 transcoded blocks, or a decoded UTF-8/legacy line - never both at once */
static meUByte ffdbuf[ffDBUFSIZ];
static meUByte ffwbuf[meFIOBUFSIZ+8];
/* lines split from a decoded line longer than meLINE_LLEN_MAX still to be returned */
static meLine *ffpending=NULL;

static meUInt
ffGetUnit(meUByte *ss, int usz, int be)
{
    if(usz == 2)
        return (be) ? ((((meUInt) ss[0]) << 8) | ss[1]):((((meUInt) ss[1]) << 8) | ss[0]);
    if(be)
        return (((meUInt) ss[0]) << 24) | (((meUInt) ss[1]) << 16) | (((meUInt) ss[2]) << 8) | ss[3];
    return (((meUInt) ss[3]) << 24) | (((meUInt) ss[2]) << 16) | (((meUInt) ss[1]) << 8) | ss[0];
}

/* Tests whether a BOM-less block is plausibly UTF-16 or UTF-32 text, i.e. it decodes cleanly
 * with no control characters other than white space and, for UTF-16, the zero bytes of the
 * ASCII characters fall predominantly in the high byte - plain 8-bit text has no zero bytes
 * and a UTF-8 file containing NULs has them in both positions */
static int
ffDetectUnits(meUByte *ss, int len, int usz, int be)
{
    meUInt uc;
    int ii, nn, zh=0, zl=0;

    if((nn = len / usz) < 2)
        return 0;
    for(ii=0 ; ii<nn ; ii++, ss+=usz)
    {
        uc = ffGetUnit(ss,usz,be);
        if(usz == 2)
        {
            if(ss[(be) ? 0:1] == 0)
                zh++;
            if(ss[(be) ? 1:0] == 0)
                zl++;
            if((uc >= 0xd800) && (uc <= 0xdbff) && (ii+1 < nn))
            {
                if(((uc = ffGetUnit(ss+2,2,be)) < 0xdc00) || (uc > 0xdfff))
                    return 0;
                ii++;
                ss += 2;
                continue;
            }
            if((uc >= 0xdc00) && (uc <= 0xdfff))
                return 0;
        }
        else if((uc > meUNI_MAX) || ((uc >= 0xd800) && (uc <= 0xdfff)))
            return 0;
        if((uc < 0x20) && (uc != '\t') && (uc != '\n') && (uc != '\r') && (uc != '\f') && (uc != 0x1b))
            return 0;
    }
    if(usz == 2)
        return ((zh >= 2) && ((zh*16) >= nn) && ((zl*8) <= zh));
    return 1;
}

static void
ffDetectEncoding(meIo *io)
{
    static meUByte bomLen[] = { 0, 3, 2, 4 };
    meUByte *ss=ffcur, enc=0;
    int len=ffremain, bb;

    if(len >= 2)
    {
        if(ss[0] == 0)
        {
            if((len >= 4) && (ss[1] == 0) && (ss[2] == 0xfe) && (ss[3] == 0xff))
                enc = meENCODING_UTF32|meENCODING_BE|meENCODING_BOM;
        }
        else if(ss[0] == 0xef)
        {
            if((len > 2) && (ss[1] == 0xbb) && (ss[2] == 0xbf))
                enc = meENCODING_UTF8|meENCODING_BOM;
        }
        else if(ss[0] == 0xff)
        {
            if(ss[1] == 0xfe)
                enc = ((len >= 4) && (ss[2] == 0) && (ss[3] == 0)) ? (meENCODING_UTF32|meENCODING_BOM):(meENCODING_UTF16|meENCODING_BOM);
        }
        else if((ss[0] == 0xfe) && (ss[1] == 0xff))
            enc = meENCODING_UTF16|meENCODING_BE|meENCODING_BOM;
    }
    
    if(io->encoding & meENCODING_FORCE)
    {
        /* only a BOM of the given encoding is skipped */
        if((enc == 0) || ((enc ^ io->encoding) & (meENCODING_TYPE|meENCODING_BE)) ||
           ((io->encoding & meENCODING_TYPE) == meENCODING_LEGACY))
            enc = io->encoding & ~(meENCODING_START|meENCODING_BOM);
        else
            enc = (io->encoding & ~meENCODING_START) | meENCODING_BOM;
    }
    else if(enc == 0)
    {
        /* UTF-16 and UTF-32 text has zero bytes */
        if(memchr(ss,0,len) == NULL)
            enc = meENCODING_DETECT;
        else if(ffDetectUnits(ss,len,4,0))
            enc = meENCODING_UTF32;
        else if(ffDetectUnits(ss,len,4,1))
            enc = meENCODING_UTF32|meENCODING_BE;
        else if(ffDetectUnits(ss,len,2,0))
            enc = meENCODING_UTF16;
        else if(ffDetectUnits(ss,len,2,1))
            enc = meENCODING_UTF16|meENCODING_BE;
        else
            enc = meENCODING_DETECT;
    }
    io->encoding = enc;
    if(enc & meENCODING_BOM)
    {
        bb = bomLen[enc & meENCODING_TYPE];
        ffcur += bb;
        ffremain -= bb;
    }
}

/* Converts UTF-16/32 to internal text in ffdbuf, a partial unit or surrogate pair is carried to
 * the next block. Invalid data is kept as raw bytes so the file still saves unchanged */
static int
ffTranscode(meIo *io, meUByte *ss, int len, int eof)
{
    meUByte *ws=ffwbuf, *dd=ffdbuf;
    int usz, be, wl, ii;
    meUInt uc, u2;

    usz = ((io->encoding & meENCODING_TYPE) == meENCODING_UTF32) ? 4:2;
    be = io->encoding & meENCODING_BE;
    memcpy(ws,io->carry,io->carryLen);
    memcpy(ws+io->carryLen,ss,len);
    wl = io->carryLen + len;
    io->carryLen = 0;
    while(wl >= usz)
    {
        uc = ffGetUnit(ws,usz,be);
        if(usz == 2)
        {
            if((uc >= 0xd800) && (uc <= 0xdbff))
            {
                if(wl < 4)
                {
                    if(!eof)
                        break;
                }
                else if(((u2 = ffGetUnit(ws+2,2,be)) >= 0xdc00) && (u2 <= 0xdfff))
                {
                    uc = 0x10000 + ((uc - 0xd800) << 10) + (u2 - 0xdc00);
                    ws += 2;
                    wl -= 2;
                }
            }
        }
        else if(uc > meUNI_MAX)
        {
            for(ii=0 ; ii<4 ; ii++)
                dd += meUtf8Encode(dd,meUNI_RAW_BASE+ws[ii]);
            ws += 4;
            wl -= 4;
            io->rawCount += 4;
            continue;
        }
        if(uc == 0)
            io->nulCount++;
        dd += meUtf8Encode(dd,uc);
        ws += usz;
        wl -= usz;
    }
    if(wl > 0)
    {
        if(eof)
        {
            io->rawCount += wl;
            while(--wl >= 0)
                dd += meUtf8Encode(dd,meUNI_RAW_BASE+*ws++);
        }
        else
        {
            memcpy(io->carry,ws,wl);
            io->carryLen = (meUByte) wl;
        }
    }
    return (int) (dd - ffdbuf);
}
#endif

/* Reads the next block into ffcur/ffremain, ffremain is 0 at the end of the file */
static int
ffgetBlock(meIo *io)
{
#if MEOPT_CRYPT
    int ii;
#endif
#if MEOPT_UNICODE
    int eof;
    for(;;)
    {
#endif
        ffcur = ffbuf;
#if MEOPT_CRYPT
        if(io->flags & meIOFLAG_CRYPT)
        {
            if(cryCtx.blk[5])
                ffremain = 0;
            else
            {
                /* always read 1 byte more than a block so we know when we hit the end of file */
                ii=(2*meCRYPT_BLK_SIZE)+1;
                ffbuf[2*meCRYPT_BLK_SIZE] = (meUByte) cryCtx.blk[4];
                do {
                    if(ffgetBuf(io,ii,meFIOBUFSIZ+1-ii) < 0)
                        return meABORT;
                    if(ffremain <= 0)
                    {
                        /* no more to read, must sort out padding after decrypt */
                        cryCtx.blk[5] = 1;
                        break;
                    }
                } while((ii += ffremain) <= meFIOBUFSIZ);
                if(ii > meFIOBUFSIZ)
                {
                    meAssert(ii == meFIOBUFSIZ+1);
                    cryCtx.blk[4] = ffbuf[meFIOBUFSIZ];
                    ii--;
                }
                else if((ii & (meCRYPT_BLK_SIZE-1)) != 0)
                    return mlwrite(MWABORT,(meUByte *)"[File block read error %d]",ii);
                ffremain = ii-(2*meCRYPT_BLK_SIZE);
                meDecrypt(ffbuf,ffremain);
                if(cryCtx.blk[5])
                    /* remove padding */
                    ffremain -= ffbuf[ffremain-1];
            }
        }
        else
#endif
            if(ffgetBuf(io,0,meFIOBUFSIZ) < 0)
            return meABORT;
#if MEOPT_UNICODE
        if(io->encoding & meENCODING_RAW)
            return meTRUE;
        if(io->encoding & meENCODING_START)
        {
            if(ffremain <= 0)
                return meTRUE;
            ffDetectEncoding(io);
        }
        if((io->encoding & meENCODING_TYPE) < meENCODING_UTF16)
            return meTRUE;
        eof = (ffremain <= 0);
#if MEOPT_SOCKET
        /* the end of a chunk is not the end of the file, the carry waits for the next */
        if(eof && (io->flags & meIOFLAG_CHUNK) && !(io->chunkFlags & meCHUNK_EOF))
            return meTRUE;
#endif
        ffremain = ffTranscode(io,ffcur,(eof) ? 0:ffremain,eof);
        ffcur = ffdbuf;
        if((ffremain > 0) || eof)
            return meTRUE;
    }
#else
    return meTRUE;
#endif
}

#if MEOPT_UNICODE
/* 8 byte word tests: a byte with its top bit set, a 0 byte, a byte equal to bb */
#define ffWordHigh(ww)     ((ww) & 0x8080808080808080ULL)
#define ffWordZero(ww)     (((ww) - 0x0101010101010101ULL) & ~(ww) & 0x8080808080808080ULL)
#define ffWordByte(ww,bb)  ffWordZero((ww) ^ (0x0101010101010101ULL * (bb)))

/* Returns the length of the valid UTF-8 sequence at ss, before se, the common 2 and 3 byte forms
 * tested here, the others by meUtf8SeqLen */
#define ffUtf8Len(ss,se)                                                     \
    ((((ss)[0] >= 0xc2) && ((ss)[0] < 0xe0) && (((se)-(ss)) >= 2) && (((ss)[1] & 0xc0) == 0x80)) ? 2: \
     (((ss)[0] > 0xe0) && ((ss)[0] < 0xf0) && ((ss)[0] != 0xed) && (((se)-(ss)) >= 3) && \
      (((ss)[1] & 0xc0) == 0x80) && (((ss)[2] & 0xc0) == 0x80)) ? 3:meUtf8SeqLen((ss),(int) ((se)-(ss))))

/* Counts the valid UTF-8 sequences, stopping at the first invalid byte, returns 1 if the last
 * sequence is cut short by the end of the data */
static int
ffDecideEncoding(meUByte *ss, int len, int *valid, int *invalid)
{
    int ll;
    while(len > 0)
    {
        if(*ss < 0x80)
            ll = 1;
        else if((ll = meUtf8SeqLen(ss,len)) > 0)
            (*valid)++;
        else if(ll < 0)
            return 1;
        else
        {
            /* one invalid byte means it is not UTF-8 */
            (*invalid)++;
            break;
        }
        ss += ll;
        len -= ll;
    }
    return 0;
}

/* Converts a UTF-8 or legacy line read from the file to internal text from ss, its first non-ASCII or NUL byte. The choice
 * between UTF-8 and legacy is made at the first non-ASCII byte as everything before it reads the same either way, using the
 * rest of the line and the current block */
static meLine *
ffDecodeLineRest(meIo *io, meLine *lp, meUByte *ss)
{
    meUByte *se=lp->text+lp->length, *dd, cc=*ss;
    meLine *nlp, *flp=NULL, *plp=NULL;
    meUInt uc;
    int ll, cl, utf8;

    if(io->encoding & meENCODING_DETECT)
    {
        /* decided at the first non-ASCII byte, a NUL before it does not count; UTF-8 only if the
         * rest of the line and of the block hold a valid UTF-8 sequence and no invalid byte, as a
         * code page file seldom forms only valid sequences but a UTF-8 file always does */
        meUByte *fs=ss;
        while((fs < se) && (*fs < 0x80))
            fs++;
        if(fs < se)
        {
            int valid=0, invalid=0;
            if(ffDecideEncoding(fs,(int) (se-fs),&valid,&invalid) && (lp->flag & meLINE_EOL_MASK))
                /* a line ending cannot continue a sequence, only a split long line or the end of the file */
                invalid++;
            if((ffremain > 0) && (invalid == 0))
                ffDecideEncoding(ffcur,ffremain,&valid,&invalid);
            io->encoding = ((valid > 0) && (invalid == 0)) ? meENCODING_UTF8:meENCODING_LEGACY;
        }
    }
    utf8 = ((io->encoding & (meENCODING_TYPE|meENCODING_DETECT)) == meENCODING_UTF8);
    if(utf8)
    {
        meULong ww;
        while(ss < se)
        {
            /* skip 8 ASCII bytes with no NUL at a time */
            if((se - ss) >= 8)
            {
                memcpy(&ww,ss,8);
                if(!ffWordHigh(ww) && !ffWordZero(ww))
                {
                    ss += 8;
                    continue;
                }
            }
            if(((cc=*ss) != 0) && (cc < 0x80))
                ll = 1;
            else if((cc == 0) || ((ll = ffUtf8Len(ss,se)) <= 0))
                break;
            ss += ll;
        }
        if(ss == se)
            return lp;
    }
    ll = (int) (ss - lp->text);
    memcpy(ffdbuf,lp->text,ll);
    dd = ffdbuf + ll;
    while(ss < se)
    {
        if((cc=*ss) == 0)
        {
            dd += meUtf8Encode(dd,0);
            ss++;
            io->nulCount++;
        }
        else if(cc < 0x80)
            *dd++ = *ss++;
        else if(utf8 && ((ll = ffUtf8Len(ss,se)) > 0))
        {
            memcpy(dd,ss,ll);
            dd += ll;
            ss += ll;
        }
        else
        {
            /* a code page character mapped below 0x80 would not save back the same */
            if(utf8 || (io->encoding & meENCODING_DETECT) || ((uc = io->codePage->chrToUni[cc-128]) < 0x80))
            {
                uc = meUNI_RAW_BASE + cc;
                if(utf8)
                    io->rawCount++;
            }
            dd += meUtf8Encode(dd,uc);
            ss++;
        }
    }
    ll = (int) (dd - ffdbuf);
    dd = ffdbuf;
    for(;;)
    {
        if((cl = ll) > meLINE_LLEN_MAX)
        {
            cl = meLINE_LLEN_MAX;
            while((dd[cl] & 0xc0) == 0x80)
                cl--;
        }
        if((nlp = meLineMalloc(cl,0)) == NULL)
        {
            while((plp = flp) != NULL)
            {
                flp = flp->next;
                meFree(plp);
            }
            meFree(lp);
            return NULL;
        }
        memcpy(nlp->text,dd,cl);
        nlp->next = NULL;
        if(flp == NULL)
            flp = nlp;
        else
            plp->next = nlp;
        plp = nlp;
        dd += cl;
        if((ll -= cl) == 0)
            break;
        nlp->flag |= meLINE_NOEOL;
        io->longCount++;
    }
    nlp->flag |= lp->flag & (meLINE_NOEOL|meLINE_EOL_MASK);
    meFree(lp);
    ffpending = flp->next;
    return flp;
}

/* A line all ASCII with no NUL, nearly every line, is returned as it is, checked 8 bytes at a time and inlined */
static meLine *
ffDecodeLine(meIo *io, meLine *lp)
{
    meUByte *ss=lp->text, *se=ss+lp->length;
    meULong ww;
    while((se - ss) >= 8)
    {
        memcpy(&ww,ss,8);
        if(ffWordHigh(ww) || ffWordZero(ww))
            break;
        ss += 8;
    }
    while((ss < se) && (*ss != 0) && (*ss < 0x80))
        ss++;
    return (ss == se) ? lp:ffDecodeLineRest(io,lp,ss);
}
#endif

/*
 * Read a line from a file and create a new line to hold it.
 * If mode & MDBINARY then loading it in binary mode an a line
 * is upto 16 bytes long.
 *
 * Returns meABORT if a serious system problem arose (read or malloc
 * failure).
 * Returns Error is nothing was read cos at the end of the file
 * Else success so returns meTRUE.
 */
static int
ffgetline(meIo *io, meLine **line)
{
    meLine  *lp=NULL;
    meUByte *text, *endp, *lle=NULL;
    meUByte cc, cs, ecc=0;
    int len=0, newl, ii;
    
#if MEOPT_UNICODE
    if((lp = ffpending) != NULL)
    {
        ffpending = lp->next;
        *line = lp;
        return meTRUE;
    }
#endif
    do {
        if(ffremain <= 0)
        {
            if(ffgetBlock(io) < 0)
            {
                /* a read error, the partial line is lost */
                meNullFree(lp);
                return meABORT;
            }
            if(ffremain <= 0)
            {
                if(ecc)
                {
                    ffremain = 0;
                    *ffcur = '\0';
                }
                else
                    ffremain = -1;
                break;
            }
            ffcur[ffremain]='\n';
        }
        if(io->flags & (meIOFLAG_BINMOD|meIOFLAG_RBNMOD))
        {
            int bpl = (io->flags & meIOFLAG_BINMOD) ? meBINARY_BPL : meRBIN_BPL;
#if MEOPT_SOCKET
            /* an rbin chunk's first line continues the last, which holds chunkLine hex digits */
            if(io->flags & meIOFLAG_CHUNK)
                bpl -= io->chunkLine >> 1;
#endif
            if(len == 0)
            {
                ii = (io->flags & meIOFLAG_BINMOD) ? (meBINARY_BPL*4)+14 : 2*meRBIN_BPL;
                if((lp = meLineMalloc(ii,0)) == NULL)
                    return meABORT;
            }
            if(ffremain < (bpl-len))
            {
                memcpy(lp->text+len,ffcur,ffremain);
                len += ffremain;
                ffremain = -1;
            }
            else
            {
                ii = bpl-len;
                memcpy(lp->text+len,ffcur,ii);
                ffremain -= ii;
                ffcur += ii;
                len = bpl;
            }
        }
        else
        {
            endp = ffcur;
            newl = 0;
            if(ecc == 0)
            {
                ii = meLINE_LLEN_MAX-len;
#if MEOPT_SOCKET
                /* a chunk's first line continues the last, split where it would have been */
                if((io->flags & meIOFLAG_CHUNK) && ((ii -= io->chunkLine) < 0))
                    ii = 0;
#endif
                if(ii < ffremain)
                {
                    lle = ffcur+ii;
#if MEOPT_UNICODE
                    if(((io->encoding & meENCODING_TYPE) != meENCODING_LEGACY) || (io->encoding & meENCODING_DETECT))
                    {
                        /* don't split a UTF-8 character across lines */
                        for(cc=0 ; (cc < 3) && (lle > ffcur) && ((*lle & 0xc0) == 0x80) ; cc++)
                            lle--;
                    }
#endif
                    cs = *lle;
                    *lle = '\n';
                }
#if MEOPT_UNICODE
                {
                    /* skip 8 bytes with no \n or \r at a time, never reading past the data */
                    meUByte *fe=ffcur+ffremain;
                    meULong ww;
                    while((fe - ffcur) >= 8)
                    {
                        memcpy(&ww,ffcur,8);
                        if(ffWordByte(ww,'\n') || ffWordByte(ww,'\r'))
                            break;
                        ffcur += 8;
                    }
                    newl = (int) (ffcur - endp);
                }
                while(((ecc=*ffcur++) != '\n') && (ecc != '\r'))
                    newl++;
#else
                while(((ecc=*ffcur++) != '\n') && (ecc != '\r'))
                    if(ecc == '\0')
                        io->flags |= meIOFLAG_BINARY;
                    else
                        newl++;
#endif
                
                ffremain -= (meInt) (((size_t) ffcur) - ((size_t) endp));
                
                if(newl)
                {
                    if(lp == NULL)
                    {
                        len = newl;
                        if((lp = (meLine *) meLineMalloc(len,0)) == NULL)
                            return meABORT;
                        text = lp->text;
                    }
                    else
                    {
                        size_t ss;
                        ii = len;
                        len += newl;
                        ss = meLineMallocSize(len);
                        if((lp = (meLine *) meRealloc(lp,ss)) == NULL)
                            return meABORT;
                        text = lp->text + ii;
                        lp->unused = (meUByte) (ss - len - meLINE_SIZE);
                        lp->length = len;
                    }
#if MEOPT_UNICODE
                    memcpy(text,endp,newl);
                    text[newl] = '\0';
#else
                    if(ecc == '\r')
                        ffcur[-1] = '\n';
                    while((cc = *endp++) != '\n')
                        if(cc != '\0')
                            *text++ = cc;
                    *text = '\0';
#endif
                }
                else if((lp == NULL) && ((lp = (meLine *) meLineMalloc(0,0)) == NULL))
                    return meABORT;
                if(lle != NULL)
                {
                    *lle = cs;
                    if(ffcur > lle)
                    {
                        ffcur--;
                        ffremain++;
                    }
                    else
                        lle = NULL;
                }
            }
            if(ffremain >= 0)
            {
                if((ffremain == 0) && (ecc == '\r'))
                    /* the cr is the last char in the buffer, we cannot check if the next char is a '\r' so must get more */
                    ffremain = -1;
            }
            else
                ecc = 0;
        }
    } while(ffremain < 0);
    
    if(io->flags & (meIOFLAG_BINMOD|meIOFLAG_RBNMOD))
    {
        if(len == 0)
            return meFALSE;
        
        if(io->flags & meIOFLAG_BINMOD)
        {
            meUInt cpos;
            meUByte cc;
            
            text = lp->text;
            newl = meBINARY_BPL;
            while(--newl >= 0)
            {
                if(newl < len)
                {
                    cc = text[newl];
                    text[(newl*3)+10] = hexdigits[cc >> 4];
                    text[(newl*3)+11] = hexdigits[cc & 0x0f];
                    text[(newl*3)+12] = ' ';
#if MEOPT_UNICODE
                    if(!isDisplayable(cc) || (cc & 0x80))
#else
                    if(!isDisplayable(cc))
#endif
                        cc = '.';
                }
                else
                {
                    text[(newl*3)+10] = ' ';
                    text[(newl*3)+11] = ' ';
                    text[(newl*3)+12] = ' ';
                    cc = ' ';
                }
                text[newl+(meBINARY_BPL*3)+14] = cc;
            }
            cpos = io->offset + (meUInt) ((ffread - ffremain - 1) & ~((meInt) (meBINARY_BPL-1)));
            newl=8;
            while(--newl >= 0)
            {
                text[newl] = hexdigits[cpos&0x0f];
                cpos >>= 4;
            }
            text[8] = ':';
            text[9] = ' ';
            
            text[(meBINARY_BPL*3)+10] = ' ';
            text[(meBINARY_BPL*3)+11] = '|';
            text[(meBINARY_BPL*3)+12] = ' ';
            text[(meBINARY_BPL*3)+13] = ' ';
            text[(meBINARY_BPL*4)+14] = '\0';
        }
        else
        {
            meUByte cc;
            
            text = lp->text;
            lp->length = len*2;
            text[len*2] = '\0';
            while(--len >= 0)
            {
                cc = text[len];
                text[(len*2)]   = hexdigits[cc >> 4];
                text[(len*2)+1] = hexdigits[cc & 0x0f];
            }
#if MEOPT_SOCKET
            /* cut short by the end of a chunk, the next continues it */
            if((ffremain < 0) && (io->flags & meIOFLAG_CHUNK) && !(io->chunkFlags & meCHUNK_EOF))
                lp->flag = meLINE_NOEOL;
#endif
        }
        *line = lp;
        return meTRUE;
    }
    if(ffremain < 0)
    {
        /* had to break */
        if(len == 0)
        {
            /* the 8-bit build drops NULs so a last line of them has an empty lp */
            if(lp != NULL)
                meFree(lp);
            return meFALSE;
        }
        /* a chunk's last line is not the file's, ffReadChunk checks the end */
        if((len == 1) && (lp->text[0] == 26) && !(io->flags & meIOFLAG_CHUNK))
        {
            io->flags |= meIOFLAG_CTRLZ;
            meFree(lp);
            return meFALSE;
        }
        /* Don't flag as the end, otherwise we won't get a proper linep */
        /* mlwrite(MWCURSOR|MWPAUSE,"Warning - Incomplete last line");*/
        /* line has no \n */
        lp->flag = meLINE_NOEOL;
    }
    else if(lle != NULL)
    {
        /* had to break because line was too long - this 'line' therefore has no \n  */
        lp->flag = meLINE_NOEOL;
        io->longCount++;
    }
    else
    {
        /* line bits record the terminator read, ffReadFile makes them relative to the buffer's style */
        meAssert((ecc == '\n') || (ecc == '\r'));
        if(ecc == '\n')
        {
            lp->flag |= meLINE_EOLLF;
            io->eolCount[1]++;
        }
        else if(*ffcur == '\n')
        {
            lp->flag |= meLINE_EOLCR|meLINE_EOLLF;
            io->eolCount[2]++;
            ffremain--;
            ffcur++;
        }
        else
        {
            lp->flag |= meLINE_EOLCR;
            io->eolCount[0]++;
        }
    }
#if MEOPT_UNICODE
    if(((io->encoding & meENCODING_TYPE) < meENCODING_UTF16) && !(io->encoding & meENCODING_RAW) &&
       ((lp = ffDecodeLine(io,lp)) == NULL))
        return meABORT;
#endif
    *line = lp;
    
    return meTRUE;
}

/* Sets up io to read into bp: the binary modes, counts and encoding. Returns flags with meRWFLAG_CRYPT added for a crypt buffer */
static meUInt
ffReadSetup(meIo *io, meUInt flags, meBuffer *bp)
{
    io->flags = 0;
    if(bp != NULL)
    {
        if(meModeTest(bp->mode,MDBINARY))
            io->flags = meIOFLAG_BINMOD;
        else if(meModeTest(bp->mode,MDRBIN))
            io->flags = meIOFLAG_RBNMOD;
#if MEOPT_CRYPT
        if(meModeTest(bp->mode,MDCRYPT))
            flags |= meRWFLAG_CRYPT;
#endif
    }
    io->eolCount[0] = io->eolCount[1] = io->eolCount[2] = 0;
    io->longCount = 0;
#if MEOPT_UNICODE
    io->carryLen = 0;
    io->unrep = 0;
    io->nulCount = 0;
    io->rawCount = 0;
    if(io->flags & (meIOFLAG_BINMOD|meIOFLAG_RBNMOD))
        io->encoding = meENCODING_RAW;
    else if(flags & meRWFLAG_CODEPAGE)
        io->encoding = meENCODING_START|meENCODING_LEGACY|meENCODING_FORCE;
    else if((bp != NULL) && !(flags & meRWFLAG_INSERT) && (bp->encoding & meENCODING_FORCE))
        io->encoding = meENCODING_START | (bp->encoding & meENCODING_USER);
    else
        io->encoding = meENCODING_START;
    /* a single byte file uses the given code page, the buffer's when inserting into one or forced,
     * else the current one */
    if(flags & meRWFLAG_CODEPAGE)
        ;
    else if((bp != NULL) && (bp->codePage != NULL) && ((flags & meRWFLAG_INSERT) || (bp->encoding & meENCODING_FORCE)))
        io->codePage = bp->codePage;
    else
        io->codePage = codePageCur;
    meAssert(ffpending == NULL);
#endif
    return flags;
}

int
ffReadFileOpen(meIo *io, meUByte *fname, meUInt flags, meBuffer *bp)
{
    flags = ffReadSetup(io,flags,bp);
#ifdef _UNIX
    /* must stop any signals or a socket connection may fail or a read */
    meSigHold();
#endif
    /* If meIOTYPE_PIPE the fp handle must be already set, if file type should be NONE as any file: prefix should have been removed by now */
    if(ffUrlTypeIsHttpFtpDict(io->type))
    {
#if MEOPT_SOCKET
        int rr;
        io->redirect = 0;
        if((rr=ffUrlFileOpen(io,flags,fname,bp)) <= 0)
        {
#ifdef _UNIX
            meSigRelease();
#endif
            return rr;
        }
#else
#ifdef _UNIX
        meSigRelease();
#endif
        return mlwrite(MWABORT|MWPAUSE,(meUByte *) "[No url support in this version]");
#endif
    }
    else if (ffUrlTypeIsTfs(io->type))
    {
#if MEOPT_TFS
        tfsMount *tfsh;
        meUByte *fn;
        if((fn=meStrstr(fname,"?/")) != NULL)
        {
            *fn = '\0';
            tfsh = tfs_mount(fname+6);
            *fn++ = '?';
        }
        else
        {
            tfsh = tfsdev;
            fn = fname+5;
        }
        if(tfsh != NULL)
        {
            io->tfsp = tfs_fopen(tfsh,fn);
            if(tfsh != tfsdev)
                tfs_umount(tfsh);
        }
        else
            io->tfsp = NULL;
        if(io->tfsp == NULL)
        {
            if(!(flags & meRWFLAG_SILENT))
                /* File not found.      */
                mlwrite(MWCLEXEC,(meUByte *)"[%s: No such TFS file]",fname);
#ifdef _UNIX
            meSigRelease();
#endif
            return -2;
        }
#else
#ifdef _UNIX
        meSigRelease();
#endif
        return mlwrite(MWABORT|MWPAUSE,(meUByte *) "[No tfs support in this version]");
#endif
    }
    else if(!ffUrlTypeIsPipe(io->type))
    {
#ifdef _WIN32
        /* On windows a file could be temporarily lock be another process (e.g. virus scanner)
         * so if the failure is ERROR_SHARING_VIOLATION wait and try again */
        int retries=10;
        for(;;)
        {
            if(((io->fp=CreateFile((const char *) fname,GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_WRITE,NULL,OPEN_EXISTING,
                                   FILE_ATTRIBUTE_NORMAL,NULL)) != INVALID_HANDLE_VALUE) ||
               (GetLastError() != ERROR_SHARING_VIOLATION) ||
               (--retries == 0))
                break;
            Sleep(100);
        }
        if(io->fp == INVALID_HANDLE_VALUE)
#else
        if ((io->fp=fopen((char *)fname, "rb")) == NULL)
#endif
        {
            if(!(flags & meRWFLAG_SILENT))
                /* File not found.      */
                mlwrite(MWCLEXEC,(meUByte *)"[%s: No such file]", fname);
#ifdef _UNIX
            meSigRelease();
#endif
            return -2;
        }
    }
#if MEOPT_CRYPT
    if(flags & meRWFLAG_CRYPT)
    {
        int ii=0, ll;
        do {
            ffgetBuf(io,ii,meCRYPT_BLK_SIZE-ii);
            ii += ffremain;
        } while(ii < meCRYPT_BLK_SIZE);
        memcpy(cryCtx.blk,ffbuf,meCRYPT_BLK_SIZE);
        ll = ((cryCtx.blk[1] >> 17) & 0x00f) + 1;
        ii = 0;
        do
        {
            ffgetBuf(io,ii,ll-ii);
            ii += ffremain;
        } while(ii < ll);
        cryCtx.blk[4] = ffbuf[ll-1];
        cryCtx.blk[5] = 0;
        io->flags |= meIOFLAG_CRYPT;
    }
#endif
    ffremain = 0;
    ffread = 0;
    io->flags |= meIOFLAG_OPEN;
    return meTRUE;
}

/* close the read file handle, Ignore any close error */
void
ffReadFileClose(meIo *io, meUInt flags)
{
    io->flags &= ~meIOFLAG_OPEN;
    /* Windows pipeCommand comes in as a pipe because the source file
     * has already been opened, but from now one treat it as a normal
     * file.
     * The output file has been set up as a temporary file with the
     * 'delete when closed' flag.
     */
    if(ffUrlTypeIsHttpFtpDict(io->type))
    {
#if MEOPT_SOCKET
        ffUrlFileClose(io,meRWFLAG_READ);
#endif
    }
    else if (ffUrlTypeIsTfs(io->type))
    {
#if MEOPT_TFS
        tfs_fclose(io->tfsp);
        io->tfsp = NULL;
#endif
    }
    else
    {
        /* If meIOTYPE_PIPE the fp handle must be closed by caller (if required) */
        if(!ffUrlTypeIsPipe(io->type))
        {
#ifdef _WIN32
            if((CloseHandle(io->fp) == 0) && !(flags & meRWFLAG_SILENT))
#else
            if((fclose(io->fp) != 0) && !(flags & meRWFLAG_SILENT))
#endif
                mlwrite(MWABORT|MWPAUSE,(meUByte *)"Error closing file");
        }
        io->fp = meBadFile;
    }
#ifdef _UNIX
    meSigRelease();
#endif
    io->type = meIOTYPE_NONE;
#if MEOPT_UNICODE
    while(ffpending != NULL)
    {
        meLine *lp=ffpending;
        ffpending = lp->next;
        meFree(lp);
    }
#endif
}

/* Sets bp's line ending modes from the terminators read */
static void
ffReadEolModes(meIo *io, meBuffer *bp)
{
    int *ec=io->eolCount;
    if(io->flags & meIOFLAG_CTRLZ)
    {
        /* this must be a dos file */
        meModeSet(bp->mode,MDCR);
        meModeSet(bp->mode,MDLF);
        meModeSet(bp->mode,MDCTRLZ);
    }
    else if(ec[0] || ec[1] || ec[2])
    {
        /* the most common terminator sets the style, ties prefer \n then \r\n */
        meModeClear(bp->mode,MDCTRLZ);
        if((ec[1] >= ec[2]) && (ec[1] >= ec[0]))
        {
            meModeClear(bp->mode,MDCR);
            meModeSet(bp->mode,MDLF);
        }
        else if(ec[2] >= ec[0])
        {
            meModeSet(bp->mode,MDCR);
            meModeSet(bp->mode,MDLF);
        }
        else
        {
            meModeSet(bp->mode,MDCR);
            meModeClear(bp->mode,MDLF);
        }
    }
}

int
ffReadFile(meIo *io, meUByte *fname, meUInt flags, meBuffer *bp, meLine *hlp,
           meUInt uoffset, meUInt loffset, meInt length)
{
    meLine *lp0, *lp1, *lp2, *lpb;
    meLineFlag oeol, neol;
    int   ss, eolStd, nline;
#if MEOPT_SOCKET
    int ff = ((bp != NULL) && (fname != NULL) && (bp->fileName == fname));
#endif
    io->type = ffUrlGetType(fname);
    if(ffReadFileOpen(io,fname,flags,bp) <= 0)
        return meABORT;
    
    io->offset = 0;
    if(length != 0)
    {
        /* partial reading only supported by the insert-file command on regular files */
        if(length < 0)
        {
            meUInt fsu, fsl;
#ifdef _WIN32
            fsl = GetFileSize(io->fp,(DWORD *) &fsu);
#else
#ifdef _LARGEFILE_SOURCE
            off_t fs;
            fseeko(io->fp,0,SEEK_END);
            fs = ftello(io->fp);
            fsu = (meUInt) (fs >> 32);
            fsl = (meUInt) fs;
#else
            fseek(io->fp,0,SEEK_END);
            fsl = ftell(io->fp);
            fsu = 0;
#endif
#endif
            /* ignore the upper offset if moving from the end of the file -
             * can't be bothered to do the maths */
            uoffset = fsu;
            if(loffset <= fsl)
                loffset = fsl - loffset;
            else if(fsu == 0)
                loffset = 0;
            else
            {
                uoffset--;
                loffset = 0xffffffff - (loffset - fsl - 1);
            }
            length = -length;
        }
        io->offset = loffset;
        if(io->flags & (meIOFLAG_BINMOD|meIOFLAG_RBNMOD))
        {
            loffset &= (io->flags & meIOFLAG_BINMOD) ? meBINARY_BPL-1:meRBIN_BPL-1;
            io->offset -= loffset;
            length += loffset;
        }
#ifdef _WIN32
        SetFilePointer(io->fp,io->offset,(PLONG) &uoffset,FILE_BEGIN);
#else
#ifdef _LARGEFILE_SOURCE
        fseeko(io->fp,(((off_t) uoffset) << 32) | ((off_t) io->offset),SEEK_SET);
#else
        fseek(io->fp,io->offset,SEEK_SET);
#endif
#endif
    }
    
    nline = 0;
    lp2 = hlp;	        /* line after  insert */
    lp0 = lp2->prev;	/* line before insert */
    lpb = lp0;
    while((ss=ffgetline(io,&lp1)) == meTRUE)
    {
        /* re-link new line between lp0 and lp1 */
        lp0->next = lp1;
        lp1->prev = lp0;
        lp0 = lp1;
        nline++;
        if((length > 0) && ((ffread-ffremain) >= length))
            break;
        if(TTbreakTest(1))
        {
            ss = ctrlg(meFALSE,1);
            break;
        }
    }
    /* complete the link */
    lp2->prev = lp0;
    lp0->next = lp2;
    
#if MEOPT_SOCKET
    /* loading an ftp or http file can lead to a file name change, free
     * off the old one now that we don't need it any more */
    if(ff && (bp->fileName != fname))
        free(fname);
#endif
    if(bp != NULL)
    {
        bp->lineCount += nline;
        oeol = meBufferEolStyle(bp);
        if((flags & meRWFLAG_PRESRVFMOD) == 0)
        {
            int *ec=io->eolCount;
            bp->fileKeep = 0;
            bp->fileFlag = 0;
            if(((ec[0] != 0) + (ec[1] != 0) + (ec[2] != 0)) > 1)
                bp->fileFlag |= meBFFLAG_LTDIFF;
            if(io->type & meIOTYPE_DIR)
                bp->fileFlag |= meBFFLAG_DIR;
            ffReadEolModes(io,bp);
        }
        /* an insert of a binary file makes the buffer binary too */
#if MEOPT_UNICODE
        if(io->nulCount)
#else
        if(io->flags & meIOFLAG_BINARY)
#endif
            bp->fileFlag |= meBFFLAG_BINARY;
        neol = meBufferEolStyle(bp);
        if(oeol != neol)
        {
            /* re-base any existing lines so their terminators are unchanged */
            for(lp1=meLineGetNext(bp->baseLine) ; lp1 != bp->baseLine ; lp1=meLineGetNext(lp1))
            {
                if((nline > 0) && (lp1 == lpb->next))
                    lp1 = lp0;
                else if(!(lp1->flag & meLINE_NOEOL))
                    lp1->flag ^= oeol ^ neol;
            }
        }
#if MEOPT_UNICODE
        if(!(flags & meRWFLAG_INSERT) && !(io->encoding & meENCODING_RAW))
        {
            if(io->encoding & meENCODING_START)
                /* empty file */
                bp->encoding = (bp->encoding & meENCODING_FORCE) ? bp->encoding:meENCODING_UTF8;
            else if(io->encoding & meENCODING_DETECT)
                bp->encoding = meENCODING_UTF8;
            else
                bp->encoding = (io->encoding & (meENCODING_TYPE|meENCODING_BE|meENCODING_BOM)) | (bp->encoding & meENCODING_FORCE);
            bp->codePage = ((bp->encoding & meENCODING_TYPE) == meENCODING_LEGACY) ? io->codePage:NULL;
        }
#elif MEOPT_EXTENDED
        if(!(flags & meRWFLAG_INSERT))
            bp->codePage = codePageCur;
#endif
    }
    else
        neol = 0;
    /* a plain insert takes the buffer's line ending style, a read, an insert that sets the
     * modes, a partial read or an insert into a binary buffer keeps each line's own ending */
    eolStd = ((bp == NULL) || ((flags & meRWFLAG_PRESRVFMOD) && (length == 0) && !(bp->fileFlag & meBFFLAG_BINARY)));
    for(lp1=lpb->next ; lp1 != lp2 ; lp1=meLineGetNext(lp1))
    {
        if(eolStd || (lp1->flag & meLINE_NOEOL))
            lp1->flag &= ~meLINE_EOL_MASK;
        else
            lp1->flag ^= neol;
    }
    /* a last line with no newline inserted before another would save joined to it */
    if(eolStd && (bp != NULL) && (lp0 != lpb) && (lp2 != bp->baseLine))
        lp0->flag &= ~meLINE_NOEOL;
    if(length > 0)
    {
        meUInt el, eu=uoffset;
        el = io->offset + (meUInt) (ffread-ffremain);
        if(el < io->offset)
        {
            eu--;
            el = 0xffffffff - (((meUInt) (ffread-ffremain)) - io->offset - 1);
        }
        sprintf((char *)resultStr,"|0x%x|0x%x|0x%x|0x%x|",io->offset,el,uoffset,eu);
    }
    ffReadFileClose(io,flags);
    return ss;
}

#if MEOPT_SOCKET
/* An async load's text is decoded a chunk at a time by ffgetline, ffgetBuf giving it the chunk and then the end, so the end of a
 * chunk is not the end of the file. The start of a UTF-8 character or a BOM is held for the next chunk, a last line which ran to
 * the end of the chunk is joined with the next chunk's first line and a CR ending a chunk becomes a CRLF if the next starts with
 * a LF. Lines are added to the end of bp outside undo, ffbuf and the read globals are only used within a call */

/* Returns meTRUE or meABORT on a malloc failure */
int
ffReadChunkStart(meIo *io, meUInt flags, meBuffer *bp)
{
    if((io->holdBuf = meMalloc(meFIOBUFSIZ)) == NULL)
        return meABORT;
    ffReadSetup(io,flags|meRWFLAG_READ,bp);
    io->flags |= meIOFLAG_CHUNK;
    io->holdLen = 0;
    io->chunkLen = 0;
    io->chunkLine = 0;
    io->chunkFlags = 0;
    io->read = 0;
    bp->fileKeep = 0;
    bp->fileFlag = 0;
    return meTRUE;
}

/* Frees the hold buffer, done by the last ffReadChunk */
void
ffReadChunkFree(meIo *io)
{
    meNullFree(io->holdBuf);
    io->holdBuf = NULL;
    io->flags &= ~meIOFLAG_CHUNK;
}

/* Returns where the next chunk goes, after the bytes held from the last, with room for *len bytes */
meUByte *
ffReadChunkBuffer(meIo *io, int *len)
{
    memcpy(ffbuf,io->holdBuf,io->holdLen);
    *len = meFIOBUFSIZ - io->holdLen;
    return ffbuf + io->holdLen;
}

/* Replaces bp's line lp with nlp, linked in its place, and frees lp */
static void
ffReadChunkSwap(meBuffer *bp, meLine *lp, meLine *nlp)
{
    nlp->prev = lp->prev;
    nlp->next = lp->next;
    lp->prev->next = nlp;
    lp->next->prev = nlp;
    meLineSwap(bp,lp,nlp);
    if(bp->dotLine == lp)
        bp->dotLine = nlp;
    if(bp->markLine == lp)
        bp->markLine = nlp;
    meFree(lp);
}

/* Joins lp, the first line of a chunk, to bp's last line plp, splitting the result at meLINE_LLEN_MAX. Returns the line holding
 * the end, linked in at the end of bp, or NULL on a malloc failure */
static meLine *
ffReadChunkJoin(meIo *io, meBuffer *bp, meLine *plp, meLine *lp)
{
    meLine *nlp, *flp=NULL, *llp=NULL;
    meUByte *ss;
    int ll, pl, cl;
    
    pl = meLineGetLength(plp);
    ll = pl + meLineGetLength(lp);
    ss = NULL;
    do {
        if((cl = ll) > meLINE_LLEN_MAX)
        {
            cl = meLINE_LLEN_MAX;
#if MEOPT_UNICODE
            /* the pieces are in plp then lp, cl is never in plp as its length is at most meLINE_LLEN_MAX */
            while((cl > pl) && ((lp->text[cl-pl] & 0xc0) == 0x80))
                cl--;
#endif
        }
        if((nlp = meLineMalloc(cl,0)) == NULL)
        {
            while((nlp = flp) != NULL)
            {
                flp = flp->next;
                meFree(nlp);
            }
            return NULL;
        }
        if(ss == NULL)
        {
            memcpy(nlp->text,plp->text,pl);
            memcpy(nlp->text+pl,lp->text,cl-pl);
            ss = lp->text+cl-pl;
        }
        else
        {
            memcpy(nlp->text,ss,cl);
            ss += cl;
        }
        nlp->next = NULL;
        if(flp == NULL)
            flp = nlp;
        else
        {
            llp->next = nlp;
            nlp->prev = llp;
            llp->flag |= meLINE_NOEOL;
            io->longCount++;
        }
        llp = nlp;
    } while((ll -= cl) > 0);
    llp->flag |= lp->flag & (meLINE_NOEOL|meLINE_EOL_MASK);
    meFree(lp);
    /* the first piece replaces plp, the rest follow it */
    if(flp != llp)
    {
        nlp = flp->next;
        llp->next = plp->next;
        plp->next->prev = llp;
        plp->next = nlp;
        nlp->prev = plp;
        for(nlp=flp->next ; nlp != bp->baseLine ; nlp=nlp->next)
            bp->lineCount++;
    }
    ffReadChunkSwap(bp,plp,flp);
    return llp;
}

/* Sets the line ending modes, at the first terminator or the end, and the file flags and encoding as far as they are known */
static void
ffReadChunkModes(meIo *io, meBuffer *bp, int final)
{
    int *ec=io->eolCount;
    meLineFlag oeol, neol;
    meLine *lp;
    
    if(final || (!(io->chunkFlags & meCHUNK_EOLSET) && (ec[0] || ec[1] || ec[2])))
    {
        io->chunkFlags |= meCHUNK_EOLSET;
        oeol = meBufferEolStyle(bp);
        ffReadEolModes(io,bp);
        if((neol = meBufferEolStyle(bp)) != oeol)
        {
            /* the line bits are relative to the style */
            for(lp=meLineGetNext(bp->baseLine) ; lp != bp->baseLine ; lp=meLineGetNext(lp))
                if(!(lp->flag & meLINE_NOEOL))
                    lp->flag ^= oeol ^ neol;
        }
    }
    if(((ec[0] != 0) + (ec[1] != 0) + (ec[2] != 0)) > 1)
        bp->fileFlag |= meBFFLAG_LTDIFF;
#if MEOPT_UNICODE
    if(io->nulCount)
#else
    if(io->flags & meIOFLAG_BINARY)
#endif
        bp->fileFlag |= meBFFLAG_BINARY;
#if MEOPT_UNICODE
    if(!(io->encoding & meENCODING_RAW) && (final || !(io->encoding & (meENCODING_START|meENCODING_DETECT))))
    {
        if(io->encoding & meENCODING_START)
            bp->encoding = (bp->encoding & meENCODING_FORCE) ? bp->encoding:meENCODING_UTF8;
        else if(io->encoding & meENCODING_DETECT)
            bp->encoding = meENCODING_UTF8;
        else
            bp->encoding = (io->encoding & (meENCODING_TYPE|meENCODING_BE|meENCODING_BOM)) | (bp->encoding & meENCODING_FORCE);
        bp->codePage = ((bp->encoding & meENCODING_TYPE) == meENCODING_LEGACY) ? io->codePage:NULL;
    }
#elif MEOPT_EXTENDED
    bp->codePage = codePageCur;
#endif
}

/* Decodes the len bytes put at ffReadChunkBuffer onto the end of bp, mode is a meCHUNK_NEXT, FLUSH or END. Returns the number of
 * lines added, or meABORT on a malloc failure */
int
ffReadChunk(meIo *io, meBuffer *bp, int len, int mode)
{
    meLine *lp, *plp, *blp=bp->baseLine, *flp=NULL;
    meLineFlag eol;
    meWindow *wp;
    int ss, eof=(mode == meCHUNK_END), first=1, nline=0, empty=(bp->lineCount == 0);
    
    len += io->holdLen;
    io->holdLen = 0;
    if(eof)
        io->chunkFlags |= meCHUNK_EOF;
#if MEOPT_UNICODE
    else if(!(io->encoding & meENCODING_RAW))
    {
        /* as a file's first block, the encoding is detected once there is enough to go on */
        ss = 0;
        if(io->encoding & meENCODING_START)
        {
            if((len < meCHUNK_DETECT) && (mode == meCHUNK_NEXT))
                ss = len;
            else if(len > 0)
            {
                ffcur = ffbuf;
                ffremain = len;
                ffDetectEncoding(io);
                if((len = ffremain) > 0)
                    memmove(ffbuf,ffcur,len);
            }
        }
        if((ss == 0) && (io->encoding & meENCODING_DETECT))
        {
            /* UTF-8 or a code page is decided at the first non-ASCII byte, from what follows */
            meUByte *fs=ffbuf, *fe=ffbuf+len;
            while((fs < fe) && (*fs < 0x80))
                fs++;
            if(fs < fe)
            {
                if(((fe-fs) < meCHUNK_DETECT) && (mode == meCHUNK_NEXT))
                    ss = (int) (fe-fs);
                else
                {
                    int valid=0, invalid=0;
                    /* a flush holding only the start of that byte's character has nothing to go on yet, it
                     * waits for the rest rather than take the byte for a code page's */
                    if(ffDecideEncoding(fs,(int) (fe-fs),&valid,&invalid) && (valid == 0) && (invalid == 0))
                        ss = (int) (fe-fs);
                    else
                        io->encoding = ((valid > 0) && (invalid == 0)) ? meENCODING_UTF8:meENCODING_LEGACY;
                }
            }
        }
        if((ss == 0) && ((io->encoding & (meENCODING_TYPE|meENCODING_DETECT)) == meENCODING_UTF8))
        {
            /* the start of a UTF-8 character */
            for(ss=1 ; (ss <= 3) && (ss <= len) && ((ffbuf[len-ss] & 0xc0) == 0x80) ; ss++)
                ;
            if((ss > 3) || (ss > len) || (ffbuf[len-ss] < 0xc2) ||
               (((ffbuf[len-ss] >= 0xf0) ? 4:((ffbuf[len-ss] >= 0xe0) ? 3:2)) <= ss))
                ss = 0;
        }
        if(ss)
        {
            len -= ss;
            memcpy(io->holdBuf,ffbuf+len,ss);
            io->holdLen = ss;
        }
    }
#endif
    /* a binary line is 16 bytes, only the last can be short */
    if(!eof && (io->flags & meIOFLAG_BINMOD) && ((ss = len & (meBINARY_BPL-1)) != 0))
    {
        len -= ss;
        memcpy(io->holdBuf,ffbuf+len,ss);
        io->holdLen = ss;
    }
    ffcur = ffbuf;
    ffremain = 0;
    ffread = io->read;
    io->chunkLen = len;
    eol = meBufferEolStyle(bp);
#if MEOPT_UNICODE == 0
    /* a NUL is dropped so an empty first line does not mean the chunk started with the LF */
    if((len > 0) && (ffbuf[0] != '\n'))
        io->chunkFlags &= ~meCHUNK_CR;
#endif
    plp = meLineGetPrev(blp);
    io->chunkLine = ((io->chunkFlags & meCHUNK_PARTIAL) && (plp != blp) && (plp->flag & meLINE_NOEOL)) ? meLineGetLength(plp):0;
    while((ss=ffgetline(io,&lp)) == meTRUE)
    {
        plp = meLineGetPrev(blp);
        if(first)
        {
            first = 0;
            io->chunkLine = 0;
            if((io->chunkFlags & meCHUNK_CR) && (lp->length == 0) && ((lp->flag & (meLINE_NOEOL|meLINE_EOL_MASK)) == meLINE_EOLLF) &&
               (plp != blp) && !(plp->flag & meLINE_NOEOL) && (((plp->flag & meLINE_EOL_MASK) ^ eol) == meLINE_EOLCR))
            {
                /* the CR ending the last chunk and this LF are one CRLF */
                plp->flag = (plp->flag & ~meLINE_EOL_MASK) | ((meLINE_EOLCR|meLINE_EOLLF) ^ eol);
                io->eolCount[0]--;
                io->eolCount[1]--;
                io->eolCount[2]++;
                meFree(lp);
                io->chunkFlags &= ~meCHUNK_CR;
                continue;
            }
            io->chunkFlags &= ~meCHUNK_CR;
            if((io->chunkFlags & meCHUNK_PARTIAL) && (plp != blp) && (plp->flag & meLINE_NOEOL))
            {
                if(!(lp->flag & meLINE_NOEOL))
                    lp->flag ^= eol;
                if((lp = ffReadChunkJoin(io,bp,plp,lp)) == NULL)
                {
                    ss = meABORT;
                    break;
                }
                lp->flag |= meLINE_CHANGED;
                goto chunk_next;
            }
        }
        if(!(lp->flag & meLINE_NOEOL))
            lp->flag ^= eol;
        lp->flag |= meLINE_CHANGED;
        lp->prev = plp;
        lp->next = blp;
        plp->next = lp;
        blp->prev = lp;
        bp->lineCount++;
        nline++;
        if(flp == NULL)
            flp = lp;
chunk_next:
        io->chunkFlags &= ~meCHUNK_PARTIAL;
#if MEOPT_UNICODE
        if(ffpending == NULL)
#endif
        {
            if(ffremain < 0)
                io->chunkFlags |= meCHUNK_PARTIAL;
            else if(!eof && (ffremain == 0) && !(lp->flag & meLINE_NOEOL) && (((lp->flag & meLINE_EOL_MASK) ^ eol) == meLINE_EOLCR))
                io->chunkFlags |= meCHUNK_CR;
        }
    }
    io->read = ffread;
    ffremain = 0;
    if(ss == meABORT)
    {
#if MEOPT_UNICODE
        while(ffpending != NULL)
        {
            lp = ffpending;
            ffpending = lp->next;
            meFree(lp);
        }
#endif
    }
    else if(eof)
    {
        lp = meLineGetPrev(blp);
        if(io->flags & meIOFLAG_RBNMOD)
        {
            /* a short last line is complete, as find-file reads it */
            if((lp != blp) && (lp->flag & meLINE_NOEOL))
                lp->flag = (lp->flag & ~meLINE_NOEOL) ^ eol;
        }
        /* a DOS file's final ^Z is not text */
        else if((lp != blp) && (lp->flag & meLINE_NOEOL) && (lp->length == 1) && (lp->text[0] == 26))
        {
            if(flp == lp)
                flp = NULL;
            if(nline > 0)
                nline--;
            lp->prev->next = blp;
            blp->prev = lp->prev;
            bp->lineCount--;
            meLineSwap(bp,lp,blp);
            if(bp->dotLine == lp)
            {
                bp->dotLine = blp;
                bp->dotOffset = 0;
            }
            if(bp->markLine == lp)
            {
                bp->markLine = blp;
                bp->markOffset = 0;
            }
            meFree(lp);
            io->flags |= meIOFLAG_CTRLZ;
        }
    }
    io->chunkLine = 0;
    ffReadChunkModes(io,bp,eof);
    
    /* positions at the end move down with it, at the start of an empty buffer they stay at the top */
    if(empty && (flp != NULL))
    {
        if(bp->dotLine == blp)
        {
            bp->dotLine = flp;
            bp->dotOffset = 0;
            bp->dotLineNo = 0;
        }
        if(bp->markLine == blp)
        {
            bp->markLine = flp;
            bp->markOffset = 0;
            bp->markLineNo = 0;
        }
    }
    else
    {
        if(bp->dotLine == blp)
            bp->dotLineNo = bp->lineCount;
        if(bp->markLine == blp)
            bp->markLineNo = bp->lineCount;
    }
    meFrameLoopBegin();
    for(wp=loopFrame->windowList ; wp != NULL ; wp=wp->next)
    {
        if(wp->buffer == bp)
        {
            if(wp->dotLine == blp)
            {
                if(empty && (flp != NULL))
                {
                    wp->dotLine = flp;
                    wp->dotOffset = 0;
                    wp->dotLineNo = 0;
                }
                else
                    wp->dotLineNo = bp->lineCount;
            }
            if(wp->markLine == blp)
            {
                if(empty && (flp != NULL))
                {
                    wp->markLine = flp;
                    wp->markOffset = 0;
                    wp->markLineNo = 0;
                }
                else
                    wp->markLineNo = bp->lineCount;
            }
            wp->updateFlags |= WFMAIN|WFSBOX;
        }
    }
    meFrameLoopEnd();
    if(eof || (ss == meABORT))
        ffReadChunkFree(io);
    return (ss == meABORT) ? meABORT:nline;
}

#if MEOPT_IPIPES
/* An ipipe-find-file load, an ipipe with no process: ffUrlIpipeStart makes the request, the event loop steps it when its socket
 * is ready and the socket timer when a request wait times out or held data is due. Once the body flows a wait has no time limit,
 * a long running server process may be silent for a while, ipipe-kill stops it. A step never prompts or pauses and a load is
 * not stepped while a sync read or write is open, as both use ffbuf and the read globals */
#define meURLST_REQUEST 1                       /* the request is running, want is what it waits for */
#define meURLST_BODY    2                       /* reading the body */
#define meURLST_END     3

#define meURL_START     0                       /* the ways a load is stepped */
#define meURL_READY     1
#define meURL_TIMEOUT   2
#define meURL_FLUSH     3

#define meURL_READS     16                      /* body reads in a step before other loads get a turn */
#define meURL_FLUSHTIME 500                     /* ms before data held to detect the encoding is decoded anyway */
#define meURL_KILLED    -1009                   /* the $result of a killed load, as for a killed process */

typedef struct meUrlLoad {
    meIo           io;
    meSockHttpReq *req;
    meIPipe       *ipipe;
    meUByte       *url;
    meUByte       *hdr;
    meTime         flush;                       /* when the held data is decoded anyway, 0 if none */
    meInt          bodyLen;
    int            want;
    int            status;                      /* the HTTP status, the meSOCKRES_* error if it failed */
    meUInt         pass;
    meUByte        state;
    meUByte        ready;                       /* has data without waiting, a step stopped short */
    meUByte        busy;                        /* being stepped */
    meUByte        notify;                      /* running its macros */
    meUByte        kill;                        /* ipipe-kill while running its macros */
    meUByte        posted;                      /* the first request had a body */
    meUByte        ctxDone;                     /* the major mode has been assessed */
} meUrlLoad;

static meUInt ffUrlPass;

#define ffUrlIoOpen()  ((meior.flags | meiow.flags) & meIOFLAG_OPEN)

/* Returns true if ipipe is still the running ipipe of load ld, a macro may have killed it */
static int
ffUrlIpipeValid(meIPipe *ipipe, meUrlLoad *ld)
{
    meIPipe *ip;
    for(ip=ipipes ; ip != NULL ; ip=ip->next)
        if(ip == ipipe)
            return (ip->url == ld);
    return 0;
}

/* Makes the request for ld->url, the post data only for the first. Returns as meSockHttpBegin */
static int
ffUrlIpipeRequest(meUrlLoad *ld, meInt fdLen, meUByte *frmData, meUByte *postFName, meUByte *postForm)
{
    meUByte urlBuff[meBUF_SIZE_MAX], *hst, *prt, *usr, *psw, *ups, *fl;
    meIo *io=&ld->io;
    meUShort flags;
    meInt port;
    
    meSockHttpEnd(ld->req);
    ld->req = NULL;
    io->type = ffUrlGetType(ld->url);
    flags = (ffUrlTypeIsSecure(io->type)) ? meSOCKFLG_USE_SSL:0;
    if((meStrlen(ld->url) >= meBUF_SIZE_MAX) || ((fl = ffHttpUrlSplit(ld->url,urlBuff,flags,&hst,&prt,&usr,&psw,&ups)) == NULL))
    {
        if(io->urlOpts & meSOCKOPT_LOG_ERROR)
            ffSUrlLogger(io,meSOCKOPT_LOG_ERROR,(meUByte *) "meSock Error: Invalid URL, missing '/' after host");
        return -1;
    }
    if((prt == NULL) || (prt[0] == '\0'))
    {
        port = 0;
        prt = (meUByte *) ((flags & meSOCKFLG_USE_SSL) ? "443":"80");
    }
    else
        port = atoi((char *) prt);
    if(ffUrlGetInfo(io,&hst,&prt,&usr,&psw) <= 0)
    {
        if(io->urlOpts & meSOCKOPT_LOG_ERROR)
            ffSUrlLogger(io,meSOCKOPT_LOG_ERROR,(meUByte *) "meSock Error: No password for the URL");
        return -1;
    }
    return meSockHttpBegin(io,flags,hst,port,usr,psw,fl,ld->hdr,fdLen,frmData,postFName,postForm,&ld->req);
}

/* Ends the load with the HTTP status, or a failure's meSOCKRES_* code */
static void
ffUrlIpipeEnd(meUrlLoad *ld, int status, int failed)
{
    meIo *io=&ld->io;
    meBuffer *bp=ld->ipipe->bp;
    
    ld->state = meURLST_END;
    ld->status = status;
    ld->ready = 0;
    ld->flush = 0;
    meSockHttpEnd(ld->req);
    ld->req = NULL;
    if(io->flags & meIOFLAG_CHUNK)
        ffReadChunkFree(io);
    if(failed)
    {
        bp->ipipeFlags |= meBUFFER_IPIPE_FAIL;
        ffCloseSockets(io,1);
    }
    else
    {
        bp->ipipeFlags |= meBUFFER_IPIPE_DONE;
        ffread = ld->bodyLen;
        ffUrlFileClose(io,meRWFLAG_READ);
    }
    if(io->conn != NULL)
    {
        meFree(io->conn);
        io->conn = NULL;
    }
}

/* The response header has been read, starts the body or follows a redirect. Returns the request's return for a redirect, 1 to
 * read the body or 0 when it has ended */
static int
ffUrlIpipeHeader(meUrlLoad *ld)
{
    meUByte loc[meSOCK_BUFF_SIZE], urlBuff[meBUF_SIZE_MAX], rdBuff[meBUF_SIZE_MAX], nbuff[meBUF_SIZE_MAX], *hst, *prt, *usr, *psw, *ups;
    meUByte *fl, *dd;
    meIo *io=&ld->io;
    meBuffer *bp=ld->ipipe->bp;
    struct meTimeval tp;
    int status;
    
    fl = ffHttpUrlSplit(ld->url,urlBuff,(ffUrlTypeIsSecure(io->type)) ? meSOCKFLG_USE_SSL:0,&hst,&prt,&usr,&psw,&ups);
    if((status = meSockHttpStatus(ld->req,loc)) == 0)
    {
        /* the body is not read so the connection is only reusable if there is none */
        meSockClose(io,(io->conn->urlLen != 0));
        meStrcpy(nbuff,resultStr);
        dd = ffHttpRedirect(io,meRWFLAG_SILENT,ld->url,fl,loc,rdBuff,ld->posted);
        meStrcpy(resultStr,nbuff);
        if(dd == NULL)
        {
#if MEOPT_EXTENDED
            if(io->urlOpts & meSOCKOPT_HDRVARS)
                ffHttpHeaderVarsSet(io,bp);
#endif
            ffUrlIpipeEnd(ld,meSOCKRES_REDIRECT,1);
            return 0;
        }
        io->hdrDone = 0;
        meStrrep(&ld->url,dd);
        bp->ipipeFlags &= ~meBUFFER_IPIPE_STAGES;
        return ffUrlIpipeRequest(ld,0,NULL,NULL,NULL);
    }
    ld->status = status;
#if MEOPT_EXTENDED
    if(io->urlOpts & meSOCKOPT_HDRVARS)
        ffHttpHeaderVarsSet(io,bp);
#endif
    io->length = io->conn->urlLen;
    meSockHttpEnd(ld->req);
    ld->req = NULL;
    bp->ipipeFlags |= meBUFFER_IPIPE_CONN|meBUFFER_IPIPE_SENT|meBUFFER_IPIPE_HEAD;
    dd = ffHttpUrlName(ld->url,ups,loc);
    if(fnamecmp(dd,bp->fileName))
        resetBufferNames(bp,dd);
    gettimeofday(&tp,NULL);
    io->startTime = (tp.tv_sec * 1000) + (tp.tv_usec/1000);
    if(ffReadChunkStart(io,0,bp) <= 0)
    {
        ffUrlIpipeEnd(ld,meSOCKRES_REQUEST,1);
        return 0;
    }
    ld->state = meURLST_BODY;
    return 1;
}

/* Reads and decodes the body until it would wait, ends or has had its turn */
static void
ffUrlIpipeBody(meUrlLoad *ld, int how)
{
    meIo *io=&ld->io;
    meBuffer *bp=ld->ipipe->bp;
    meInt nn;
    int ll, err, reads=0;
    
    if(how == meURL_FLUSH)
    {
        ld->flush = 0;
        /* the held bytes go back to the start of ffbuf first, other loads and reads use it meanwhile */
        ffReadChunkBuffer(io,&ll);
        if(ffReadChunk(io,bp,0,meCHUNK_FLUSH) < 0)
            ffUrlIpipeEnd(ld,meSOCKRES_REQUEST,1);
        return;
    }
    for(;;)
    {
        ffReadChunkBuffer(io,&ll);
        err = 0;
        if((nn = meSockBodyRead(io,ll,ffbuf,io->holdLen,&err)) <= 0)
            break;
        ld->bodyLen += nn;
        bp->ipipeFlags |= meBUFFER_IPIPE_BODY;
        if(ffReadChunk(io,bp,nn,meCHUNK_NEXT) < 0)
        {
            ffUrlIpipeEnd(ld,meSOCKRES_REQUEST,1);
            return;
        }
        if(++reads >= meURL_READS)
        {
            ld->ready = 1;
            return;
        }
    }
    if((nn == meSOCKRET_WANT_READ) || (nn == meSOCKRET_WANT_WRITE))
    {
        ld->want = nn;
        return;
    }
    /* the end, or a failure which keeps what was read */
    if(io->length == -1)
        io->length = -2;
    /* a failed read logs its error in ffbuf, over the held bytes */
    ffReadChunkBuffer(io,&ll);
    ffReadChunk(io,bp,0,meCHUNK_END);
    if(nn == 0)
        ffUrlIpipeEnd(ld,ld->status,0);
    else
        ffUrlIpipeEnd(ld,meSOCKRES_BODY,1);
}

/* After a step: the major mode once there is enough to go on, the i and I marks around the new text, from line sLine offset sOff,
 * and the $buffer-ipipe call if call. At the end the ipipe is removed and the call has an argument of 0. ld may be freed */
static void
ffUrlIpipeNotify(meUrlLoad *ld, meInt sLine, meUShort sOff, int call)
{
    meIPipe *ipipe=ld->ipipe;
    meBuffer *bp=ipipe->bp;
    meUByte rbuff[meBUF_SIZE_MAX];
    meLine *lp;
    meInt nn;
    int status, func;
    
    ld->notify = 1;
    if(!ld->ctxDone && ((ld->state == meURLST_END) || setBufferContextReady(bp)))
    {
        ld->ctxDone = 1;
        if(!(bp->intFlag & BIFNOHOOK) && (bp->majorMode == NULL))
        {
            setBufferContext(bp);
            if(!ffUrlIpipeValid(ipipe,ld))
                return;
        }
    }
    for(;;)
    {
        if(ld->kill && (ld->state != meURLST_END))
        {
            ffUrlIpipeEnd(ld,meURL_KILLED,1);
            call = 1;
        }
        ld->kill = 0;
        if((sLine < 0) || (sLine > bp->lineCount))
        {
            sLine = bp->lineCount;
            sOff = 0;
        }
        lp = bp->baseLine;
        for(nn=bp->lineCount ; nn > sLine ; nn--)
            lp = meLineGetPrev(lp);
        if(sOff > meLineGetLength(lp))
            sOff = meLineGetLength(lp);
        meAnchorSet(bp,'i',lp,sLine,sOff,1);
        lp = meLineGetPrev(bp->baseLine);
        if((lp != bp->baseLine) && (lp->flag & meLINE_NOEOL))
            meAnchorSet(bp,'I',lp,bp->lineCount-1,meLineGetLength(lp),1);
        else
            meAnchorSet(bp,'I',bp->baseLine,bp->lineCount,0,1);
        if(ld->state == meURLST_END)
        {
            status = ld->status;
            func = bp->ipipeFunc;
            if((bp->ipipeFlags & meBUFFER_IPIPE_FAIL) && (status != meURL_KILLED))
                mlwrite(MWABORT,(meUByte *)"[Failed to read %s, error %d - see console]",bp->name,status);
            ipipeRemove(ipipe);
            if(func >= 0)
            {
                meStrcpy(rbuff,resultStr);
                meStrcpy(resultStr,meItoa(status));
                execBufferFunc(bp,func,(meEBF_ARG_GIVEN|meEBF_HIDDEN),0);
                meStrcpy(resultStr,rbuff);
            }
            return;
        }
        if(!call || (bp->ipipeFunc < 0))
            break;
        meStrcpy(rbuff,resultStr);
        if(bp->ipipeFlags & meBUFFER_IPIPE_HEAD)
            meStrcpy(resultStr,meItoa(ld->status));
        execBufferFunc(bp,bp->ipipeFunc,(meEBF_ARG_GIVEN|meEBF_HIDDEN),1);
        meStrcpy(resultStr,rbuff);
        if(!ffUrlIpipeValid(ipipe,ld))
            return;
        if(!ld->kill)
            break;
        /* killed by the call, the next call is the last, with no new text */
        sLine = bp->lineCount;
        sOff = 0;
        if(((lp = meLineGetPrev(bp->baseLine)) != bp->baseLine) && (lp->flag & meLINE_NOEOL))
        {
            sLine--;
            sOff = meLineGetLength(lp);
        }
    }
    ld->notify = 0;
}

/* Steps load ld as given by how, then updates the buffer and makes its $buffer-ipipe call if anything changed */
static void
ffUrlIpipeStep(meUrlLoad *ld, int how)
{
    meIo *io=&ld->io;
    meBuffer *bp=ld->ipipe->bp;
    meLine *lp;
    meInt sLine, eLine;
    meUShort sOff=0, eOff=0, oflags=bp->ipipeFlags;
    int ret, st;
    
    ld->busy = 1;
    ld->ready = 0;
    if((io->urlBp != NULL) && ((io->urlBp = bfind(ffUrlConsoleBName[0],0)) == NULL))
        io->urlOpts &= ~(meSOCKOPT_LOG_STATUS|meSOCKOPT_LOG_ERROR|meSOCKOPT_LOG_WARNING|meSOCKOPT_LOG_DETAILS|meSOCKOPT_LOG_VERBOSE);
    sLine = bp->lineCount;
    if(((lp = meLineGetPrev(bp->baseLine)) != bp->baseLine) && (lp->flag & meLINE_NOEOL))
    {
        sLine--;
        sOff = meLineGetLength(lp);
    }
    if(ld->state == meURLST_REQUEST)
    {
        ret = (how == meURL_START) ? ld->want:meSockHttpContinue(io,ld->req,ld->want,(how == meURL_READY));
        for(;;)
        {
            if(ld->req != NULL)
            {
                if((st = meSockHttpState(ld->req)) >= meSOCKST_SEND)
                    bp->ipipeFlags |= meBUFFER_IPIPE_CONN;
                if(st >= meSOCKST_HEADER)
                    bp->ipipeFlags |= meBUFFER_IPIPE_SENT;
            }
            if((ret == meSOCKRET_WANT_READ) || (ret == meSOCKRET_WANT_WRITE))
            {
                ld->want = ret;
                break;
            }
            if(ret < 0)
            {
                if(ret != -1)
                    ret = meSockHttpResult(ret);
#if MEOPT_EXTENDED
                if(io->urlOpts & meSOCKOPT_HDRVARS)
                    ffHttpHeaderVarsSet(io,bp);
#endif
                ffUrlIpipeEnd(ld,ret,1);
                break;
            }
            if((ret = ffUrlIpipeHeader(ld)) == 1)
            {
                ffUrlIpipeBody(ld,meURL_READY);
                break;
            }
            if(ret == 0)
                break;
        }
    }
    else if(ld->state == meURLST_BODY)
        ffUrlIpipeBody(ld,how);
#if MEOPT_UNICODE
    /* data held to detect the encoding is decoded anyway if no more comes */
    if((ld->state == meURLST_BODY) && (io->holdLen > 0) && (io->encoding & (meENCODING_START|meENCODING_DETECT)))
    {
        if(ld->flush == 0)
            ld->flush = meTimeOffsetNow() + meURL_FLUSHTIME;
    }
    else
#endif
        ld->flush = 0;
    ld->busy = 0;
    if(how != meURL_START)
    {
        /* a call only for new text, as the i and I marks will show it, or a new stage, not for data held back */
        eLine = bp->lineCount;
        if(((lp = meLineGetPrev(bp->baseLine)) != bp->baseLine) && (lp->flag & meLINE_NOEOL))
        {
            eLine--;
            eOff = meLineGetLength(lp);
        }
        ffUrlIpipeNotify(ld,sLine,sOff,((eLine != sLine) || (eOff != sOff) || (bp->ipipeFlags != oflags) || (ld->state == meURLST_END)));
    }
}

/* Starts an ipipe-find-file load of url into ipipe's buffer, the caller then shows the buffer and calls ffUrlIpipeStarted.
 * Returns meTRUE */
int
ffUrlIpipeStart(meIPipe *ipipe, meUByte *url)
{
    meUrlLoad *ld;
    meIo *io;
    meUByte *s1, *s2, *s3;
    meInt s1l;
    
    if((ld = meMalloc(sizeof(meUrlLoad))) == NULL)
        return meABORT;
    memset(ld,0,sizeof(meUrlLoad));
    if((ld->url = meStrdup(url)) == NULL)
    {
        meFree(ld);
        return meABORT;
    }
    ipipe->url = ld;
    ld->ipipe = ipipe;
    io = &ld->io;
    io->fp = meBadFile;
    io->length = -1;
    io->type = ffUrlGetType(url);
    ffUrlFileSetupFlags(io,meRWFLAG_READ);
    io->urlOpts &= ~(meSOCKOPT_SHOW_STATUS|meSOCKOPT_SHOW_CONSOLE|meSOCKOPT_SHOW_PROGRESS);
#if MEOPT_EXTENDED
    if(ipipe->bp->fileKeep & meFILEKEEP_HTTPHDR)
        io->urlOpts |= meSOCKOPT_HDRVARS;
#endif
    if(ipipe->bp->fileKeep & meFILEKEEP_COOKIESEND)
        io->urlOpts |= meSOCKOPT_COOKIE_SEND;
    if(ipipe->bp->fileKeep & meFILEKEEP_COOKIEUPDT)
        io->urlOpts |= meSOCKOPT_COOKIE_UPDT;
    ipipe->bp->fileKeep &= ~(meFILEKEEP_HTTPHDR|meFILEKEEP_COOKIESEND|meFILEKEEP_COOKIEUPDT);
    ffHttpVars(&ld->hdr,&s1l,&s1,&s2,&s3);
    if(ld->hdr != NULL)
        ld->hdr = meStrdup(ld->hdr);
    ld->posted = ((s1l != 0) || (s2 != NULL) || (s3 != NULL));
    ld->state = meURLST_REQUEST;
    ld->want = ffUrlIpipeRequest(ld,s1l,s1,s2,s3);
    meNullFree(s1);
    meNullFree(s2);
    meNullFree(s3);
    io->urlOpts |= meSOCKOPT_ASYNC;
    ffUrlIpipeStep(ld,meURL_START);
    meSockConnectTimer();
    return meTRUE;
}

/* The buffer is shown, makes the first $buffer-ipipe call and, if the load has already ended, the last. Returns the load's state
 * as meTRUE if running or ended well, meFALSE if it failed, with $result set */
int
ffUrlIpipeStarted(meIPipe *ipipe)
{
    meUrlLoad *ld=ipipe->url;
    meBuffer *bp=ipipe->bp;
    int status=ld->status, ended=(ld->state == meURLST_END), failed=(bp->ipipeFlags & meBUFFER_IPIPE_FAIL);
    
    if((bp->ipipeFunc >= 0) && ended)
    {
        /* the first call, then the last */
        execBufferFunc(bp,bp->ipipeFunc,(meEBF_ARG_GIVEN|meEBF_HIDDEN),1);
        if(!ffUrlIpipeValid(ipipe,ld))
            return meTRUE;
    }
    ffUrlIpipeNotify(ld,0,0,1);
    if(!ended)
        return meTRUE;
    meStrcpy(resultStr,meItoa(status));
    return (failed) ? meFALSE:meTRUE;
}

/* ipipe-kill of a load */
void
ffUrlIpipeKill(meIPipe *ipipe)
{
    meUrlLoad *ld=ipipe->url;
    meBuffer *bp=ipipe->bp;
    meInt sLine;
    meUShort sOff=0;
    meLine *lp;
    
    if(ld->notify || ld->busy)
        ld->kill = 1;
    else if(ld->state != meURLST_END)
    {
        sLine = bp->lineCount;
        if(((lp = meLineGetPrev(bp->baseLine)) != bp->baseLine) && (lp->flag & meLINE_NOEOL))
        {
            sLine--;
            sOff = meLineGetLength(lp);
        }
        ffUrlIpipeEnd(ld,meURL_KILLED,1);
        ffUrlIpipeNotify(ld,sLine,sOff,1);
    }
}

/* Frees ipipe's load, cancelling it if running */
void
ffUrlIpipeFree(meIPipe *ipipe, int cancel)
{
    meUrlLoad *ld=ipipe->url;
    
    ipipe->url = NULL;
    if(ld->state != meURLST_END)
    {
        meSockHttpEnd(ld->req);
        if(ld->io.flags & meIOFLAG_CHUNK)
            ffReadChunkFree(&ld->io);
        ffCloseSockets(&ld->io,1);
    }
    meNullFree(ld->io.conn);
    meNullFree(ld->io.hdrBuf);
    meNullFree(ld->url);
    meNullFree(ld->hdr);
    meFree(ld);
}

/* The earliest deadline or flush of the loads, 0 if none */
meTime
ffUrlIpipeNext(void)
{
    meIPipe *ip;
    meUrlLoad *ld;
    meTime nxt=0, tt;
    
    for(ip=ipipes ; ip != NULL ; ip=ip->next)
    {
        if((ld = ip->url) == NULL)
            continue;
        tt = (ld->state == meURLST_REQUEST) ? meSockHttpDeadline(ld->req):0;
        if((ld->flush != 0) && ((tt == 0) || (ld->flush < tt)))
            tt = ld->flush;
        if((tt != 0) && ((nxt == 0) || (tt < nxt)))
            nxt = tt;
    }
    return nxt;
}

/* Steps the next load not stepped this pass which is due: one with data ready or whose socket is set in rfds or wfds, or for the
 * timer one whose wait has timed out or held data is due. Returns 1 if one was stepped */
static int
ffUrlIpipeNextDue(meUInt pass, fd_set *rfds, fd_set *wfds, int timer, meTime now)
{
    meIPipe *ip;
    meUrlLoad *ld;
    meSOCKET sck;
    meTime dl;
    int how;
    
    for(ip=ipipes ; ip != NULL ; ip=ip->next)
    {
        if(((ld = ip->url) == NULL) || (ld->pass == pass) || ld->busy || ld->notify || (ld->state == meURLST_END))
            continue;
        how = -1;
        if(!timer)
        {
            if(ld->ready)
                how = meURL_READY;
            else if((ld->io.conn != NULL) && ((sck = ld->io.conn->sck) != meBadSocket) &&
                    FD_ISSET(sck,(ld->want == meSOCKRET_WANT_WRITE) ? wfds:rfds))
                how = meURL_READY;
        }
        else
        {
            /* the timer can go off up to TIMER_MIN early, a time due within it is due or the timer is set again at once */
            if((ld->state == meURLST_REQUEST) && ((dl = meSockHttpDeadline(ld->req)) != 0) && (now+TIMER_MIN >= dl))
                how = (meSockReady(&ld->io,ld->want)) ? meURL_READY:meURL_TIMEOUT;
            else if((ld->flush != 0) && (now+TIMER_MIN >= ld->flush))
                how = meURL_FLUSH;
        }
        if(how >= 0)
        {
            ld->pass = pass;
            ffUrlIpipeStep(ld,how);
            return 1;
        }
    }
    return 0;
}

/* The socket timer, steps the loads which have timed out or have held data due */
void
ffUrlIpipeTimer(void)
{
    meTime now;
    int nn=0;
    
    if(ffUrlIoOpen())
        return;
    now = meTimeOffsetNow();
    ++ffUrlPass;
    while(ffUrlIpipeNextDue(ffUrlPass,NULL,NULL,1,now))
        nn++;
    if(nn)
        update(meFALSE);
}

#if (!defined _WIN32) || (defined _WINSOCK2)
/* Adds the sockets of the loads to rfds or wfds for select, sets *poll if one has data ready. Returns the highest fd */
int
ffUrlIpipeFdSet(fd_set *rfds, fd_set *wfds, int maxfd, int *poll)
{
    meIPipe *ip;
    meUrlLoad *ld;
    meSOCKET sck;
    
    if(ffUrlIoOpen())
        return maxfd;
    for(ip=ipipes ; ip != NULL ; ip=ip->next)
    {
        if(((ld = ip->url) == NULL) || ld->busy || ld->notify || (ld->state == meURLST_END))
            continue;
        if(ld->ready)
            *poll = 1;
        else if((ld->io.conn != NULL) && ((sck = ld->io.conn->sck) != meBadSocket))
        {
            FD_SET(sck,(ld->want == meSOCKRET_WANT_WRITE) ? wfds:rfds);
            if((int) sck > maxfd)
                maxfd = (int) sck;
        }
    }
    return maxfd;
}

/* Steps the loads whose sockets select found ready or which have data ready. Returns the number stepped */
int
ffUrlIpipeService(fd_set *rfds, fd_set *wfds)
{
    int nn=0;
    
    if(ffUrlIoOpen())
        return 0;
    ++ffUrlPass;
    while(ffUrlIpipeNextDue(ffUrlPass,rfds,wfds,0,0))
        nn++;
    if(nn)
    {
        meSockConnectTimer();
        update(meFALSE);
    }
    return nn;
}
#endif
#endif
#endif

int
ffReadFileToBuffer(meUByte *sfname, meUByte *buff, meInt buffLen)
{
    int rr;
    buff[0] = '\0';
    meior.type = ffUrlGetType(sfname);
    meAssert((meior.type & meIOTYPE_FILE) == 0);
    if((rr=ffReadFileOpen(&meior,sfname,meRWFLAG_READ|meRWFLAG_SILENT,NULL)) <= 0)
        return rr;
    if(((rr=ffgetBuf(&meior,0,meFIOBUFSIZ)) >= 0) && (ffremain > 0))
    {
        
        if(ffremain >= buffLen)
            ffremain = buffLen-1;
        memcpy(buff,ffcur,ffremain);
        buff[ffremain] = '\0';
    }
    ffReadFileClose(&meior,meRWFLAG_READ|meRWFLAG_SILENT);
    return (rr < 0) ? meABORT:meTRUE;
}

static int
ffputBuf(meIo *io)
{
#if MEOPT_CRYPT
    if(io->flags & meIOFLAG_CRYPT)
        meEncrypt(ffbuf,ffremain);
#endif
#if MEOPT_SOCKET
    if(io->memBuf != NULL)
    {
        if((io->memLen + ffremain) > io->memSize)
        {
            meUByte *mb;
            meInt ss=io->memSize;
            while((io->memLen + ffremain) > ss)
                ss <<= 1;
            if((mb = meRealloc(io->memBuf,ss)) == NULL)
            {
                io->flags |= meIOFLAG_ERROR;
                return meABORT;
            }
            io->memBuf = mb;
            io->memSize = ss;
        }
        memcpy(io->memBuf+io->memLen,ffbuf,ffremain);
        io->memLen += ffremain;
    }
    else if(ffUrlTypeIsFtp(io->type))
    {
        if(meSockWrite(io,ffremain,ffbuf,0) < 0)
        {
            io->flags |= meIOFLAG_ERROR;
            return meABORT;
        }
        else if(io->urlOpts & meSOCKOPT_SHOW_PROGRESS)
            ffUrlConsoleAddText(io,(meUByte *)"#",(meLineGetLength(io->urlBp->dotLine) >= frameCur->width - 2) ? 0x02:0x03);
    }
    else
#endif
    {
#ifdef _WIN32
        meInt written;
        if((WriteFile(io->fp,ffbuf,ffremain,(DWORD *)&written,NULL) == 0) || (written != ffremain))
        {
            io->flags |= meIOFLAG_ERROR;
            return mlwrite(MWABORT,(meUByte *)"[Write failed - Error %d]",meFileGetError());
        }
#else
        if(((int) fwrite(ffbuf,1,ffremain,io->fp)) != ffremain)
        {
            io->flags |= meIOFLAG_ERROR;
            return mlwrite(MWABORT,(meUByte *)"[Write failed - Error %d]",meFileGetError());
        }
#endif
    }
    ffremain = 0;
    return 0;
}

#if MEOPT_EXTENDED
/* Returns the buffer's $buffer-encoding name, e.g. "utf16le-bom" written to buf, or a single byte
 * file's code page name (the current code page if it has none) */
meUByte *
meEncodingName(meBuffer *bp, meUByte *buf)
{
#if MEOPT_UNICODE
    static char *encId[] = { "", "utf8", "utf16", "utf32" };
    meUByte *dd;
    if((bp->encoding & meENCODING_TYPE) != meENCODING_LEGACY)
    {
        dd = buf + sprintf((char *) buf,"%s",encId[bp->encoding & meENCODING_TYPE]);
        if((bp->encoding & meENCODING_TYPE) >= meENCODING_UTF16)
            dd += sprintf((char *) dd,(bp->encoding & meENCODING_BE) ? "be":"le");
        if(bp->encoding & meENCODING_BOM)
            sprintf((char *) dd,"-bom");
        return buf;
    }
#endif
    return (bp->codePage != NULL) ? bp->codePage->name:codePageCur->name;
}
#endif

#if MEOPT_UNICODE
/* Returns the meENCODING_* bits of a UTF encoding id, -1 if it is not one */
int
meEncodingFromId(meUByte *ss)
{
    int enc;
    if(meStrncmp(ss,"utf",3))
        return -1;
    ss += 3;
    if(*ss == '8')
    {
        enc = meENCODING_UTF8;
        ss++;
    }
    else if(((ss[0] == '1') && (ss[1] == '6')) || ((ss[0] == '3') && (ss[1] == '2')))
    {
        enc = (ss[0] == '1') ? meENCODING_UTF16:meENCODING_UTF32;
        ss += 2;
        if(!meStrncmp(ss,"be",2))
            enc |= meENCODING_BE;
        else if(meStrncmp(ss,"le",2))
            return -1;
        ss += 2;
    }
    else
        return -1;
    if(!meStrcmp(ss,"-bom"))
        enc |= meENCODING_BOM;
    else if(*ss != '\0')
        return -1;
    return enc;
}
#endif

int
meLineGetEolFlag(meBuffer *bp, meLine *lp)
{
    meLineFlag ff;
    if(lp->flag & meLINE_NOEOL)
        return 0;
    ff = (lp->flag & meLINE_EOL_MASK) ^ meBufferEolStyle(bp);
    return ((ff & meLINE_EOLCR) ? meIOFLAG_CR:0) | ((ff & meLINE_EOLLF) ? meIOFLAG_LF:0);
}

void
meBufferEolNormalise(meBuffer *bp)
{
    meLine *lp;
    for(lp=meLineGetNext(bp->baseLine) ; lp != bp->baseLine ; lp=meLineGetNext(lp))
        lp->flag &= ~meLINE_EOL_MASK;
    bp->fileFlag &= ~meBFFLAG_LTDIFF;
    bp->fileKeep &= ~meFILEKEEP_EOL;
}

/* Returns non-zero if any line will be saved with a terminator other than the buffer's style */
int
meBufferEolCheck(meBuffer *bp)
{
    meLine *lp;
    for(lp=meLineGetNext(bp->baseLine) ; lp != bp->baseLine ; lp=meLineGetNext(lp))
        if((lp->flag & meLINE_EOL_MASK) && !(lp->flag & meLINE_NOEOL)
#if MEOPT_EXTENDED
           && !(lp->flag & meLINE_MARKUP)
#endif
           )
            return 1;
    return 0;
}

#if MEOPT_UNICODE
/* Returns the code page byte of char uc, -1 if the page does not have it */
int
ffCharFromUnicode(meCodePage *cp, meUInt uc)
{
    int ii;
    if(uc < 0x80)
        return (int) uc;
    ii = 127;
    while((cp->chrToUni[ii] != uc) && (--ii >= 0))
        ;
    return (ii < 0) ? -1:(ii+128);
}

#endif

#define ffputc(io,c)                                                         \
(((ffbuf[ffremain++]=c),(ffremain == meFIOBUFSIZ))? ffputBuf(io):0)

#if MEOPT_UNICODE
static int
ffputUni(meIo *io, meUInt uc)
{
    meUByte bb[meUTF8_LEN_MAX];
    int ii, ll;
    
    /* ASCII is the byte in UTF-8 and every code page */
    if((uc < 0x80) && ((io->encoding & meENCODING_TYPE) <= meENCODING_UTF8))
        return ffputc(io,uc);
    if(meUniIsRaw(uc))
        return ffputc(io,meUniRawByte(uc));
    switch(io->encoding & meENCODING_TYPE)
    {
    case meENCODING_UTF8:
        if(uc == 0)
            return ffputc(io,0);
        ll = meUtf8Encode(bb,uc);
        for(ii=0 ; ii<ll ; ii++)
            if(ffputc(io,bb[ii]))
                return meABORT;
        return 0;
    case meENCODING_UTF16:
        if(uc >= 0x10000)
        {
            uc -= 0x10000;
            ii = 0xd800 | (uc >> 10);
            if((io->encoding & meENCODING_BE) ? (ffputc(io,ii >> 8) || ffputc(io,ii & 0xff)):(ffputc(io,ii & 0xff) || ffputc(io,ii >> 8)))
                return meABORT;
            uc = 0xdc00 | (uc & 0x3ff);
        }
        if(io->encoding & meENCODING_BE)
            return (ffputc(io,uc >> 8) || ffputc(io,uc & 0xff)) ? meABORT:0;
        return (ffputc(io,uc & 0xff) || ffputc(io,uc >> 8)) ? meABORT:0;
    case meENCODING_UTF32:
        if(io->encoding & meENCODING_BE)
            return (ffputc(io,0) || ffputc(io,uc >> 16) || ffputc(io,(uc >> 8) & 0xff) || ffputc(io,uc & 0xff)) ? meABORT:0;
        return (ffputc(io,uc & 0xff) || ffputc(io,(uc >> 8) & 0xff) || ffputc(io,uc >> 16) || ffputc(io,0)) ? meABORT:0;
    }
    if((ii = ffCharFromUnicode(io->codePage,uc)) < 0)
    {
        io->unrep++;
        ii = '?';
    }
    return ffputc(io,ii);
}

/* Returns non-zero if internal UTF-8 text contains a NUL or raw byte escape, 8 bytes with no
 * 0xc0, 0xc1 or 0xe0 byte, which every escape starts with, are skipped at a time */
static int
ffNeedsEncode(meUByte *ss, int len)
{
    meUByte *se=ss+len, cc;
    meULong ww;
    while(ss < se)
    {
        if((se - ss) >= 8)
        {
            memcpy(&ww,ss,8);
            if(!ffWordHigh(ww) || (!ffWordByte(ww & 0xfefefefefefefefeULL,0xc0) && !ffWordByte(ww,0xe0)))
            {
                ss += 8;
                continue;
            }
        }
        if(((cc=*ss++) & 0xfe) == 0xc0)
            return 1;
        if((cc == 0xe0) && (ss < se) && (*ss < 0x83))
            return 1;
    }
    return 0;
}
#endif

int
ffWriteFileOpen(meIo *io, meUByte *fname, meUInt flags, meBuffer *bp)
{
    int ii;
    
    io->flags = 0;
#if MEOPT_CRYPT
    if((bp != NULL) && meModeTest(bp->mode,MDCRYPT) && (meCryptBufferInit(bp) <= 0))
       return meFALSE;
#endif
    if(flags & meRWFLAG_MEMORY)
        /* io->memBuf receives the data, there is no file */
        io->type = meIOTYPE_NONE;
    else if(ffUrlTypeIsPipe(io->type = ffUrlGetType(fname)))
    {
#ifdef _WIN32
        io->fp = GetStdHandle(STD_OUTPUT_HANDLE);
#else
        io->fp = stdout;
#endif
#ifdef _UNIX
        meSigHold();
#endif
    }
    else if(ffUrlTypeIsHttpFtpDict(io->type))
    {
#if MEOPT_SOCKET
        io->redirect = 0;
        if(io->type & (meIOTYPE_HTTP|meIOTYPE_DICT))
            return mlwrite(MWABORT|MWPAUSE,(meUByte *) "[Cannot write to urls of this type]");
#ifdef _UNIX
        /* must stop any signals or the connection will fail */
        meSigHold();
#endif
        if((ii=ffUrlFileOpen(io,(flags & (meRWFLAG_WRITE|meRWFLAG_BACKUP|meRWFLAG_DELETE|meRWFLAG_MKDIR|meRWFLAG_STAT|meRWFLAG_SILENT)),fname,bp)) <= 0)
        {
#ifdef _UNIX
            meSigRelease();
#endif
            return ii;
        }
        if(!(flags & meRWFLAG_WRITE))
        {
            ii = ffUrlFileClose(io,flags & (meRWFLAG_WRITE|meRWFLAG_BACKUP|meRWFLAG_DELETE|meRWFLAG_MKDIR|meRWFLAG_STAT|meRWFLAG_SILENT));
#ifdef _UNIX
            meSigRelease();
#endif
            return ii;
        }
#else
        return mlwrite(MWABORT|MWPAUSE,(meUByte *) "[No url support in this version]");
#endif
    }
    else if(ffUrlTypeIsTfs(io->type))
    {
        return mlwrite(MWABORT|MWPAUSE,(meUByte *) "[Cannot write to TFS]");
    }
    else
    {
#ifdef _WIN32
        meUInt fa = meFileGetAttributes(fname);
        if(fa == INVALID_FILE_ATTRIBUTES)
#elif (defined _UNIX)
        /* not meTestExist as that follows links, so a dangling link would never be deleted */
        struct stat statbuf;
        if(lstat((char *)fname,&statbuf) != 0)
#else
        if(meTestExist(fname))
#endif
            io->flags |= meIOFLAG_NEWFILE;
        else if(flags & meRWFLAG_BACKUP)
        {
            meUByte filename[meBUF_SIZE_MAX];
            
            ii = createBackupName(filename,fname,'~',1);
            if(!ii)
            {
#ifdef _WIN32
                /* Win95 first version has nasty bug in MoveFile, doing
                 *
                 * MoveFile("a.bbb","a.bbb~")
                 * CreateFile("a.bbb",..)
                 *
                 * Resulted in a.bbb backing up to a.bbb~ and then for some unknown bloody
                 * reason opening a.bbb opens a.bbb~ instead of creating a new file.
                 *
                 * So alternatively do:
                 *
                 * MoveFile("a.bbb","a.bbb~.~_~")
                 * MoveFile("a.bbb~.~_~","a.bbb~")
                 * CreateFile("a.bbb",..)
                 *
                 * Which sadly works (we love you bill!)
                 *
                 * This is done for all flavours of windows as these drives can be networked
                 */
                meUByte filenameOldB[meBUF_SIZE_MAX], *filenameOld;
                
                if(!(meSystemCfg & meSYSTEM_DOSFNAMES))
                {
                    meStrcpy(filenameOldB,fname);
                    meStrcat(filenameOldB,".~a~");
                    filenameOld = filenameOldB;
                    if(!meTestExist(filenameOld) && meUnlink(filenameOld))
                        mlwrite(MWABORT|MWPAUSE,(meUByte *)"[Unable to remove backup file %s]", filenameOld);
                    else if(meRename(fname,filenameOld) && (ffFileOp(fname,filenameOld,meRWFLAG_DELETE,-1) <= 0))
                        mlwrite(MWABORT|MWPAUSE,(meUByte *)"[Unable to backup file to %s]",filenameOld);
                }
                else
                    filenameOld = fname;
#else
#define filenameOld fname
#endif
#if MEOPT_EXTENDED_BACKUP
                if(!(meSystemCfg & meSYSTEM_DOSFNAMES) && (keptVersions > 0))
                {
                    int ll;
                    
                    ll = (int) meStrlen(filename)-1;
                    filename[ll++] = '.';
                    filename[ll++] = '~';
                    for(ii=0 ; ii<keptVersions ; ii++)
                    {
                        sprintf((char *)filename+ll,"%d~",ii);
                        if(meTestExist(filename))
                            break;
                    }
                    if(ii == keptVersions)
                    {
                        if(meUnlink(filename))
                            mlwrite(MWABORT|MWPAUSE,(meUByte *)"[Unable to remove backup file %s]", filename);
                        ii--;
                    }
                    if(ii)
                    {
                        meUByte filename2[meBUF_SIZE_MAX];
                        meStrcpy(filename2,filename);
                        while(ii > 0)
                        {
                            sprintf((char *)filename2+ll,"%d~",ii--);
                            sprintf((char *)filename+ll,"%d~",ii);
                            if(meRename(filename,filename2) && (ffFileOp(filename,filename2,meRWFLAG_DELETE,-1) <= 0))
                            {
                                mlwrite(MWABORT|MWPAUSE,(meUByte *)"[Unable to backup file to %s (%d)]",filename2,meFileGetError());
                                if(meUnlink(filename))
                                {
                                    mlwrite(MWABORT|MWPAUSE,(meUByte *)"[Unable to remove backup file %s]", filename);
                                    break;
                                }
                            }
                        }
                    }
                }
#endif
                if(!meTestExist(filename) && meUnlink(filename))
                    mlwrite(MWABORT|MWPAUSE,(meUByte *)"[Unable to remove backup file %s]", filename);
                else if(meRename(filenameOld,filename) && (ffFileOp(filenameOld,filename,meRWFLAG_DELETE,-1) <= 0))
                    mlwrite(MWABORT|MWPAUSE,(meUByte *)"[Unable to backup file to %s (%d)]",filename,meFileGetError());
                else if(bp != NULL)
                {
                    meUShort ss;
#ifdef _DOS
                    ss = bp->stats.stmode & ~(meFILE_ATTRIB_READONLY|meFILE_ATTRIB_HIDDEN);
                    if(meSystemCfg & meSYSTEM_HIDEBCKUP)
                        ss |= meFILE_ATTRIB_HIDDEN;
#endif
#ifdef _WIN32
                    ss = bp->stats.stmode & ~(FILE_ATTRIBUTE_HIDDEN|FILE_ATTRIBUTE_READONLY);
                    if((meSystemCfg & (meSYSTEM_DOSFNAMES|meSYSTEM_HIDEBCKUP)) == meSYSTEM_HIDEBCKUP)
                        ss |= FILE_ATTRIBUTE_HIDDEN;
#endif
#ifdef _UNIX
                    ss = bp->stats.stmode | S_IWUSR;
#endif
                    if(ss != bp->stats.stmode)
                        meFileSetAttributes(filename,ss);
                }
            }
            else
                mlwrite(MWABORT|MWPAUSE,(meUByte *)"[Unable to backup file %s]",fname);
        }
        else if(flags & meRWFLAG_DELETE)
        {
            /* if not backing up as well then file is to be deleted */
#ifdef _WIN32
            if(fa & (FILE_ATTRIBUTE_READONLY|FILE_ATTRIBUTE_HIDDEN|FILE_ATTRIBUTE_SYSTEM))
                meFileSetAttributes(fname,FILE_ATTRIBUTE_NORMAL);
            if(fa & FILE_ATTRIBUTE_DIRECTORY)
#else
            if(!meTestDir(fname))
#endif
            {
                io->type |= meIOTYPE_DIR;
#ifdef _WIN32
                ii = (RemoveDirectory((const char *)fname) == 0);
#else
                ii = rmdir((char *) fname);
#ifdef _UNIX
                if(ii && (errno == ENOTDIR))
                    /* this happens when its a symbolic link */
                    ii = meUnlink(fname);
#endif
#endif
            }
            else
                ii = meUnlink(fname);
            if(ii)
            {
                mlwrite(MWCLEXEC|MWABORT,(meUByte *)"[Failed to delete file \"%s\"]",fname);
                return -5;
            }
        }
        if(!(flags & meRWFLAG_WRITE))
        {
            if(flags & meRWFLAG_MKDIR)
            {
                io->type |= meIOTYPE_DIR;
#ifdef _WIN32
                if(CreateDirectory((const char *)fname,NULL) == 0)
#else
#ifdef _DOS
                if(mkdir((char *)fname,0) != 0)
#else
                if(mkdir((char *)fname,meXUmask) != 0)
#endif
#endif
                {
                    mlwrite(MWABORT,(meUByte *)"[Failed to create directory \"%s\"]",fname);
                    return -4;
                }
            }
            return meTRUE;
        }
#ifdef _WIN32
        {
            DWORD create;
            if(flags & meRWFLAG_OPENTRUNC)
                create = TRUNCATE_EXISTING;
            else if(flags & meRWFLAG_OPENEND)
                create = OPEN_ALWAYS;
            else
                create = CREATE_ALWAYS;
            
            /* Cannot write to a readonly file, and cannot write to hidden or system file if attribs dont include these flag */
            if(!(io->flags & meIOFLAG_NEWFILE) && (fa & (FILE_ATTRIBUTE_READONLY|FILE_ATTRIBUTE_HIDDEN|FILE_ATTRIBUTE_SYSTEM)))
                meFileSetAttributes(fname,FILE_ATTRIBUTE_NORMAL);
            
            /* Windows must open the file with the correct permissions to support the compress attribute */
            if((io->fp=CreateFile((const char *) fname,GENERIC_READ|GENERIC_WRITE,FILE_SHARE_READ,NULL,create,
                                  ((bp == NULL) ? meUmask:bp->stats.stmode),
                                  NULL)) == INVALID_HANDLE_VALUE)
            {
                mlwrite(MWABORT,(meUByte *)"[Cannot open file \"%s\" for writing - %d]",fname,GetLastError());
                return -3;
            }
            if(flags & meRWFLAG_OPENEND)
                SetFilePointer(io->fp,0,NULL,FILE_END);
        }
#else
        {
            char *ss;
            if(flags & meRWFLAG_OPENEND)
                ss = "ab";
            else
                ss = "wb";
            if((io->fp=fopen((char *)fname,ss)) == NULL)
            {
                mlwrite(MWABORT,(meUByte *)"[Cannot open file \"%s\" for writing]",fname);
                return -3;
            }
        }
#endif
        mlwrite(MWCURSOR|MWCLEXEC,(meUByte *)"[%sriting %s]",
                (flags & meRWFLAG_AUTOSAVE) ? "Auto-w":"W",fname);	/* tell us were writing */
#ifdef _UNIX
        meSigHold();
#endif
    }
    ffremain = 0;
    if(bp != NULL)
    {
#if MEOPT_CRYPT
        if(meModeTest(bp->mode,MDCRYPT))
            flags |= meRWFLAG_CRYPT;
#endif
        if(meModeTest(bp->mode,MDBINARY))
            io->flags = meIOFLAG_BINMOD;
        else if(meModeTest(bp->mode,MDRBIN))
            io->flags = meIOFLAG_RBNMOD;
        else
        {
            io->flags = 0;
            if(meModeTest(bp->mode,MDCR))
                io->flags |= meIOFLAG_CR;
            if(meModeTest(bp->mode,MDLF))
                io->flags |= meIOFLAG_LF;
            if(meModeTest(bp->mode,MDCTRLZ))
                io->flags |= meIOFLAG_CTRLZ;
        }
#if MEOPT_NARROW
        if((bp->narrow != NULL) && !(flags & meRWFLAG_IGNRNRRW))
            meBufferExpandNarrowAll(bp);
#endif
#if MEOPT_TIMSTMP
        if(!(flags & meRWFLAG_AUTOSAVE))
            set_timestamp(bp);
#endif
    }
    else
        io->flags = meIOFLAG_CR;
#if MEOPT_UNICODE
    io->unrep = 0;
    /* text written without a buffer (registry etc.) is UTF-8, binary writers must set RAW */
    if(bp == NULL)
        io->encoding = meENCODING_UTF8;
    else if(io->flags & (meIOFLAG_BINMOD|meIOFLAG_RBNMOD))
        io->encoding = meENCODING_RAW;
    else
        io->encoding = bp->encoding & (meENCODING_TYPE|meENCODING_BE|meENCODING_BOM);
    io->codePage = ((bp != NULL) && (bp->codePage != NULL)) ? bp->codePage:codePageCur;
#endif
    
#if (defined _DOS)
    /* the directory time stamps on dos are not updated so the best
     * we can do is flag that the dirLists are out of date when WE
     * create a new file. Obviously if something else creates a file
     * then that file many be missed in the completion lists etc
     */
    if(io->flags & meIOFLAG_NEWFILE)
    {
#if MEOPT_EXTENDED
        extern meDirList fileNames;
        fileNames.stmtime = 1;
#endif
        curDirList.stmtime = 1;
    }
#endif
#if MEOPT_CRYPT
    if(flags & meRWFLAG_CRYPT)
    {
        /* create random junk to start the file which must not be encypted
         * so must do this before setting the crypt flag */
        ffremain = meCRYPT_BLK_SIZE + ((cryCtx.blk[1] >> 17) & 0x00f);
        memcpy(ffbuf,cryCtx.blk,ffremain);
        if(ffputBuf(io))
            return meABORT;
        io->flags |= meIOFLAG_CRYPT;
    }
#endif
#if MEOPT_UNICODE
    if((io->encoding & meENCODING_BOM) && ((io->encoding & meENCODING_TYPE) != meENCODING_LEGACY) &&
       ffputUni(io,0xfeff))
        return meABORT;
#endif
    io->flags |= meIOFLAG_OPEN;
    return meTRUE;
}

int
ffWriteFileWrite(meIo *io, int len, meUByte *buff, int eolFlag)
{
    meUByte cc, dd;
    
    if(io->flags & (meIOFLAG_BINMOD|meIOFLAG_RBNMOD))
    {
        if(io->flags & meIOFLAG_BINMOD)
        {
            while(--len >= 0)
                if(*buff++ == ':')
                    break;
            for(;;)
            {
                while((--len >= 0) && ((cc = *buff++) == ' '))
                    ;
                if((len < 0) || (cc == '|'))
                    break;
                if(!isXDigit(cc) || (--len < 0) || ((dd = *buff++),!isXDigit(dd)))
                {
                    io->flags |= meIOFLAG_ERROR;
                    return mlwrite(MWABORT|MWPAUSE,(meUByte *)"Binary format error");
                }
                cc = (hexToNum(cc)<<4) | hexToNum(dd);
                if(ffputc(io,cc))
                    return meABORT;
            }
        }
        else
        {
            while(--len >= 0)
            {
                cc = *buff++;
                if(!isXDigit(cc) || (--len < 0) || ((dd = *buff++),!isXDigit(dd)))
                {
                    io->flags |= meIOFLAG_ERROR;
                    return mlwrite(MWABORT|MWPAUSE,(meUByte *)"[rbin format error]");
                }
                cc = (hexToNum(cc)<<4) | hexToNum(dd);
                if(ffputc(io,cc))
                    return meABORT;
            }
        }
    }
    else
    {
#if MEOPT_UNICODE
        if(!(io->encoding & meENCODING_RAW) &&
           (((io->encoding & meENCODING_TYPE) != meENCODING_UTF8) || ffNeedsEncode(buff,len)))
        {
            meUInt uc;
            int ll;
            while(len > 0)
            {
                ll = meUtf8Decode(buff,len,&uc);
                buff += ll;
                len -= ll;
                if(ffputUni(io,uc))
                    return meABORT;
            }
        }
        else
#endif
        if((ffremain+len) < meFIOBUFSIZ)
        {
            memcpy(ffbuf+ffremain,buff,len);
            ffremain += len;
        }
        else
        {
            while(--len >= 0)
            {
                cc=*buff++;
                if(ffputc(io,cc))
                    return meABORT;
            }
        }
        if(eolFlag)
        {
            /* eolFlag is meIOFLAG_CR and/or meIOFLAG_LF, or 1 for the file's style */
            if(eolFlag == 1)
                eolFlag = io->flags;
#if MEOPT_UNICODE
            if(!(io->encoding & meENCODING_RAW))
            {
                if(((eolFlag & meIOFLAG_CR) && ffputUni(io,'\r')) ||
                   ((eolFlag & meIOFLAG_LF) && ffputUni(io,'\n')))
                    return meABORT;
            }
            else
#endif
            if(((eolFlag & meIOFLAG_CR) && ffputc(io,'\r')) ||
               ((eolFlag & meIOFLAG_LF) && ffputc(io,'\n')))
                return meABORT;
        }
    }
    return meTRUE;
}

int
ffWriteFileClose(meIo *io, meUInt flags, meBuffer *bp)
{
    int ret;
    
    io->flags &= ~meIOFLAG_OPEN;
    /* add a ^Z at the end of the file if needed */
    ret = meABORT;
    if(!(io->flags & meIOFLAG_ERROR) && (!(io->flags & meIOFLAG_CTRLZ) || !ffputc(io,26)))
    {
#if MEOPT_CRYPT
        /* Add padding to cope with all file lengths - this code relies on meCRYPT_BLK_SIZE being a power of 2 */
        meAssert(meCRYPT_BLK_SIZE == 16);
        if(io->flags & meIOFLAG_CRYPT)
        {
            int ps=meCRYPT_BLK_SIZE-(ffremain&(meCRYPT_BLK_SIZE-1));
            memset(ffbuf+ffremain,ps,ps);
            ffremain += ps;
        }
#endif
        if((ffremain == 0) || (ffputBuf(io) >= 0))
            ret = meTRUE;
    }
    
#if MEOPT_SOCKET
    if(flags & meRWFLAG_MEMORY)
        ;
    else if(ffUrlTypeIsHttpFtpDict(io->type))
    {
        if(ffUrlFileClose(io,flags) <= 0)
            ret = meABORT;
#ifdef _UNIX
        meSigRelease();
#endif
    }
    else
#endif
    {
        if(!ffUrlTypeIsPipe(io->type))
        {
#ifdef _WIN32
            if((CloseHandle(io->fp) == 0) && !(io->flags & meIOFLAG_ERROR))
#else
            if((fclose(io->fp) != 0) && !(io->flags & meIOFLAG_ERROR))
#endif
                ret = mlwrite(MWABORT|MWPAUSE,(meUByte *)"[Error closing file - %d]",meFileGetError());
        }
        io->fp = meBadFile;
#ifdef _UNIX
        meSigRelease();
#endif
    }
    
#if MEOPT_NARROW
    if((bp != NULL) && (bp->narrow != NULL) && !(flags & meRWFLAG_IGNRNRRW))
        meBufferCollapseNarrowAll(bp);
#endif
    return ret;
}

int
ffWriteFile(meIo *io, meUByte *fname, meUInt flags, meBuffer *bp)
{
    meLine *blp, *lp;
    flags |= meRWFLAG_WRITE;
    blp = bp->baseLine;
    {
        if(ffWriteFileOpen(io,fname,flags,bp) > 0)
        {
            long noLines;
            
            /* store the number of lines now cos the close may narrow the buffer and the number of
             * lines will be wrong */
            noLines = bp->lineCount+1;
            lp = meLineGetNext(blp);            /* First line.          */
            while(lp != blp)
            {
#if MEOPT_EXTENDED
                if(lp->flag & meLINE_MARKUP)
                    noLines--;
                else
#endif
                {
                    if(ffWriteFileWrite(io,meLineGetLength(lp),meLineGetText(lp),
                                        meLineGetEolFlag(bp,lp)) <= 0)
                        break;
                }
                lp = meLineGetNext(lp);
            }
            if(ffWriteFileClose(io,flags,bp) > 0)
            {
#if MEOPT_UNICODE
                if(io->unrep)
                    mlwrite(MWCLEXEC,(meUByte *)"[%sWrote %d lines, %d characters could not be encoded]",
                            (io->flags & meIOFLAG_NEWFILE) ? "New file, ":"",noLines,io->unrep);
                else
#endif
                if(io->flags & meIOFLAG_NEWFILE)
                    mlwrite(MWCLEXEC,(meUByte *)"[New file %s, Wrote %d lines]",fname,noLines);
                else
                    mlwrite(MWCLEXEC,(meUByte *)"[Wrote %d lines]",noLines);
                return meTRUE;
            }
        }
    }
    return meFALSE;
}

#if MEOPT_SOCKET
/* Writes buffer bp to memory exactly as write-buffer would save it, but quietly and without a backup or time stamp, for an http
 * request body, noFinalEol drops the last line's line end. Returns the malloc'd data with its length in *len, or NULL. The
 * globals of a file being read are kept */
meUByte *
ffWriteBufferMemory(meBuffer *bp, meInt *len, int noFinalEol)
{
    meIo mio;
    meLine *lp, *llp;
    int ok=0, ofr=ffremain;
    
    memset(&mio,0,sizeof(meIo));
    mio.fp = meBadFile;
    if((mio.memBuf = meMalloc(mio.memSize = 4096)) == NULL)
        return NULL;
    if(ffWriteFileOpen(&mio,NULL,meRWFLAG_WRITE|meRWFLAG_MEMORY|meRWFLAG_AUTOSAVE|meRWFLAG_SILENT,bp) > 0)
    {
        llp = meLineGetPrev(bp->baseLine);
#if MEOPT_EXTENDED
        while((llp != bp->baseLine) && (llp->flag & meLINE_MARKUP))
            llp = meLineGetPrev(llp);
#endif
        for(lp = meLineGetNext(bp->baseLine) ; lp != bp->baseLine ; lp = meLineGetNext(lp))
        {
#if MEOPT_EXTENDED
            if(lp->flag & meLINE_MARKUP)
                continue;
#endif
            if(ffWriteFileWrite(&mio,meLineGetLength(lp),meLineGetText(lp),
                                ((lp == llp) && noFinalEol) ? 0:meLineGetEolFlag(bp,lp)) <= 0)
                break;
        }
        ok = (lp == bp->baseLine);
        if(ffWriteFileClose(&mio,meRWFLAG_WRITE|meRWFLAG_MEMORY,bp) <= 0)
            ok = 0;
    }
    ffremain = ofr;
    if(!ok)
    {
        meFree(mio.memBuf);
        return NULL;
    }
    *len = mio.memLen;
    return mio.memBuf;
}
#endif

#if MEOPT_EXTENDED
int
ffFileOp(meUByte *sfname, meUByte *dfname, meUInt dFlags, meInt fileMode)
{
    int rr=meTRUE, r1;
    
    if((dfname != NULL) || ((dFlags & (meRWFLAG_DELETE|meRWFLAG_MKDIR|meRWFLAG_STAT)) != 0))
    {
        /* By now sfname & dfname should have had a 'file:' URL prefix removed */
        meior.type = ffUrlGetType(sfname);
        meAssert((meior.type & meIOTYPE_FILE) == 0);
    }
    if((dfname != NULL) && (dFlags & meRWFLAG_DELETE))
    {
        /* simply move the file if the source is to be deleted and they are regular files,
         * the WriteOpen will handle backups etc (ignore delete failures when dfname is an
         * ftp location as the failure is likely caused by the file not existing */
        if((rr=ffWriteFileOpen(&meiow,dfname,(dFlags & (meRWFLAG_DELETE|meRWFLAG_BACKUP|meRWFLAG_SILENT)),NULL)) <= 0)
        {
            if((rr != -5) || !ffUrlTypeIsFtp(meiow.type))
                return rr;
            rr = meTRUE;
        }
        if(!ffUrlTypeIsNotFile(meior.type) && !ffUrlTypeIsNotFile(meiow.type))
        {
            if(!meRename(sfname,dfname))
            {
                dFlags &= ~meRWFLAG_DELETE;
                dfname = NULL;
            }
#ifdef _UNIX
            else if(!S_ISREG(fileMode))
#else
#ifdef _WIN32
            else if((fileMode & (0xf0000000|FILE_ATTRIBUTE_DIRECTORY)) == FILE_ATTRIBUTE_DIRECTORY)
#else
#ifdef _DOS
            else if((fileMode & 0xf0000010) == 0x010)
#else
            else
#endif
#endif
#endif
                return mlwrite(MWABORT,(meUByte *)"[Failed to rename file]");
        }
#if MEOPT_SOCKET
        else if(ffUrlTypeIsFtp(meior.type) && (meior.type == meiow.type))
        {
            meUByte cc, *fn, fnb[meBUF_SIZE_MAX], buff[meBUF_SOCK_SIZE_MAX];
            int ll;
            
            ll = 6;
            if(ffUrlTypeIsSecure(meior.type))
                ll++;
            while(((cc = sfname[ll]) != '\0') && (cc != '/') && (dfname[ll] == cc))
                ll++;
            if((cc == '/') && (dfname[ll] == '/'))
            {
                /* special case, moving a file on a same ftp site (i.e. rename a file) */
                if(ffReadFileOpen(&meior,sfname,(dFlags & meRWFLAG_SILENT),NULL) <= 0)
                    return meABORT;
                fn = sfname + ll;
                if((fn[1] == '~') && (fn[2] == '/'))
                {
                    if(meior.conn->urlHome != NULL)
                    {
                        meStrcpy(fnb,meior.conn->urlHome);
                        r1 = (int) meStrlen(fnb);
                    }
                    else
                        r1 = 0;
                    meStrcpy(fnb+r1,fn+2);
                    fn = fnb;
                }
                if(meSockFtpCommand(&meior,buff,"RNFR %s",fn) != ftpPOS_INTERMED)
                    rr = meFALSE;
                else
                {
                    fn = dfname + ll;
                    if((fn[1] == '~') && (fn[2] == '/'))
                    {
                        if(meior.conn->urlHome != NULL)
                        {
                            meStrcpy(buff,meior.conn->urlHome);
                            r1 = (int) meStrlen(fnb);
                        }
                        else
                            r1 = 0;
                        meStrcpy(fnb+r1,fn+2);
                        fn = fnb;
                    }
                    if(meSockFtpCommand(&meior,buff,"RNTO %s",fn) != ftpPOS_COMPLETE)
                        rr = meFALSE;
                }
                if(rr == meFALSE)
                    rr = mlwrite(MWABORT,(meUByte *)"[Failed to rename ftp file]");
                ffCloseSockets(&meior,0);
#ifdef _UNIX
                meSigRelease();
#endif
                dFlags &= ~meRWFLAG_DELETE;
                dfname = NULL;
            }
        }
#endif
    }
    if(dfname != NULL)
    {
#ifdef _UNIX
        struct utimbuf fileTimes;
#endif
#ifdef _WIN32
        FILETIME creationTime, lastAccessTime, lastWriteTime;
#endif
        int presTimeStamp;
        
        if((rr=ffReadFileOpen(&meior,sfname,meRWFLAG_READ|(dFlags & (meRWFLAG_NODIRLIST|meRWFLAG_SILENT|meRWFLAG_COOKIESEND|meRWFLAG_COOKIEUPDT)),
                               NULL)) <= 0)
            return rr;
        if((rr=ffWriteFileOpen(&meiow,dfname,meRWFLAG_WRITE|(dFlags & (meRWFLAG_BACKUP|meRWFLAG_SILENT)),NULL)) <= 0)
        {
            ffReadFileClose(&meior,meRWFLAG_READ|(dFlags & meRWFLAG_SILENT));
            return rr;
        }
        presTimeStamp = ((dFlags & meRWFLAG_PRESRVTS) && (meior.fp != meBadFile) && (meiow.fp != meBadFile));
        if(presTimeStamp)
        {
#ifdef _UNIX
            struct stat stt;
            if((presTimeStamp = (fstat(fileno(meior.fp),&stt) == 0)))
            {
                fileTimes.actime = stt.st_atime;
                fileTimes.modtime = stt.st_mtime;
            }
#endif
#ifdef _WIN32
            presTimeStamp = GetFileTime(meior.fp,&creationTime,&lastAccessTime,&lastWriteTime);
#endif
        }
        while(((r1=ffgetBuf(&meior,0,meFIOBUFSIZ)) > 0) && (ffremain > 0) && (ffputBuf(&meiow) >= 0))
            ;
        ffReadFileClose(&meior,meRWFLAG_READ|(dFlags & meRWFLAG_SILENT));
        ffremain = 0;
#ifdef _WIN32
        if(presTimeStamp)
            SetFileTime(meiow.fp,&creationTime,&lastAccessTime,&lastWriteTime);
#endif
        rr = ffWriteFileClose(&meiow,meRWFLAG_WRITE|(dFlags & meRWFLAG_SILENT),NULL);
        if(r1 < 0)
            rr = r1;
        else if((rr > 0) && (fileMode >= 0) && !ffUrlTypeIsNotFile(meiow.type))
        {
            meFileSetAttributes(dfname,fileMode);
#ifdef _UNIX
            if(presTimeStamp)
                utime((char *) dfname,&fileTimes);
#endif
        }
    }
    if((rr > 0) && (dFlags & (meRWFLAG_DELETE|meRWFLAG_MKDIR|meRWFLAG_STAT)))
    {
        rr = ffWriteFileOpen(&meior,sfname,dFlags & (meRWFLAG_DELETE|meRWFLAG_MKDIR|meRWFLAG_STAT|meRWFLAG_BACKUP|meRWFLAG_SILENT),NULL);
    }
#if MEOPT_SOCKET
    /* Potential issue: could read from ftp, wait 59 seconds then write to ftp - could get into here to close read io but
     * also closes write io, or read is not closed when it should. In reality this shouldn't happen because on UNIX signals
     * are held during write and on Windows the the timer object is not polled. */
    if((rr > 0) && (dFlags & meRWFLAG_SOCKCLOSE))
    {
        timerClearExpired(SOCKET_TIMER_ID);
#if MEOPT_IPIPES
        if(!(dFlags & meRWFLAG_ATEXIT))
            ffUrlIpipeTimer();
#endif
#ifdef _UNIX
        meSigHold();
#endif
        if(dFlags & meRWFLAG_ATEXIT)
        {
            meior.urlBp = NULL;
            meiow.urlBp = NULL;
        }
        ffCloseSockets(&meior,1);
        ffCloseSockets(&meiow,1);
        meSockConnectExpire(dFlags & meRWFLAG_ATEXIT);
#ifdef _UNIX
        meSigRelease();
#endif
        if(dFlags & meRWFLAG_ATEXIT)
            meSockEnd();
    }
#endif
    return rr;
}

#endif
