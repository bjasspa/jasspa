/* -*- c -*-
 *
 * JASSPA MicroEmacs - www.jasspa.com
 * random.c - Random Routines.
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
 * Synopsis:    Random Routines.
 * Authors:     Unknown, Jon Green & Steven Phillips
 */

#define	__RANDOMC		/* Define filename */

#include "emain.h"
#include "efunc.h"
#include "eskeys.h"

#if (defined _UNIX) || (defined _DOS)
#include <sys/types.h>
#endif

#ifdef _LINUX_BASE
#include <malloc.h>
#define malloc_blk_size(a)  malloc_usable_size(a)
#endif
#ifdef _MACOS
#include <malloc/malloc.h>
#define malloc_blk_size(a)  malloc_size(a)
#endif
#ifdef _WIN32
#include <malloc.h>
#define malloc_blk_size(a)  _msize(a)
#endif

#ifndef _ME_USE_STD_MALLOC
void *
meMalloc(size_t s)
{
    void *r;
    if((r = malloc(s)) == NULL)
        mlwrite(MWCURSOR|MWABORT|MWWAIT,(meUByte *)"Warning! Malloc failure");
    return r;
}

void *
meRealloc(void *r, size_t s)
{
    if((r = realloc(r,s)) == NULL)
        mlwrite(MWCURSOR|MWABORT|MWWAIT,(meUByte *)"Warning! Malloc failure");
    return r;
}

void *
meStrdup(const meUByte *ss)
{
    size_t ll = strlen((char *) ss) + 1;
    void *rr;
    if((rr = malloc(ll)) == NULL)
        mlwrite(MWCURSOR|MWABORT|MWWAIT,(meUByte *)"Warning! Malloc failure");
    else
        memcpy(rr,ss,ll);
    return rr;
}
#endif

void
meStrrep(meUByte **dd, const meUByte *ss)
{
    size_t ll;
    void *rr;
    ll = strlen((char *) ss) + 1;
    if(*dd != NULL)
    {
#ifdef malloc_blk_size
        if(malloc_blk_size(*dd) >= ll)
        {
            memcpy(*dd,ss,ll);
            return;
        }
#endif
        free(*dd);
    }
    if((rr = malloc(ll)) == NULL)
        mlwrite(MWCURSOR|MWABORT|MWWAIT,(meUByte *)"Warning! Malloc failure");
    else
        memcpy(rr,ss,ll);
    *dd = (meUByte *) rr;
}

/* case insensitive str compare
 * done by simply turning all letters to lower case
 */
int
meStrnicmp(const meUByte *str1, const meUByte *str2, size_t nn)
{
    meUByte cc, dd;
    int ii;
    nn++;
    while(--nn > 0)
    {
        cc = *str1++;
        dd = *str2++;
        if((cc != dd) &&
           ((ii=((int) toLower(cc)) - ((int) toLower(dd))) != 0))
            return ii;
        if(cc == 0)
            break;
    }
    return 0;
}

/* case insensitive str compare
 * done by simply turning all letters to lower case
 */
int
meStricmp(const meUByte *str1, const meUByte *str2)
{
#if MEOPT_UNICODE
    meUInt cc, dd, fc, fd;
    
    for(;;)
    {
        str1 += meUtf8Decode(str1,meUTF8_LEN_MAX,&cc);
        str2 += meUtf8Decode(str2,meUTF8_LEN_MAX,&dd);
        if(cc != dd)
        {
            fc = (cc < 0x80) ? (meUInt) toLower(cc):meUniFold(cc);
            fd = (dd < 0x80) ? (meUInt) toLower(dd):meUniFold(dd);
            if(fc != fd)
                return (fc < fd) ? -1:1;
        }
        /* an internal NUL decodes to 0 but is not the end */
        if((cc == 0) && ((str1[-1] == 0) || (str2[-1] == 0)))
            return (str1[-1] == str2[-1]) ? 0:((str1[-1] == 0) ? -1:1);
    }
#else
    meUByte cc, dd;
    int ii;

    do {
        cc = *str1++;
        dd = *str2++;
        if((cc != dd) &&
           ((ii=((int) toLower(cc)) - ((int) toLower(dd))) != 0))
            return ii;
    } while(cc != 0);
    return 0;
#endif
}

/* case insensitive str compare/diff
 * This is slightly different to the above as if the
 * strings are the same when ignore the case, it then returns
 * the case sensitive result.
 */
int
meStridif(const meUByte *str1, const meUByte *str2)
{
#if MEOPT_UNICODE
    meUInt cc, dd, fc, fd;
    int rr=0;

    for(;;)
    {
        str1 += meUtf8Decode(str1,meUTF8_LEN_MAX,&cc);
        str2 += meUtf8Decode(str2,meUTF8_LEN_MAX,&dd);
        if(cc != dd)
        {
            fc = (cc < 0x80) ? (meUInt) toLower(cc):meUniFold(cc);
            fd = (dd < 0x80) ? (meUInt) toLower(dd):meUniFold(dd);
            if(fc != fd)
                return (fc < fd) ? -1:1;
            if(!rr)
                rr = (cc < dd) ? -1:1;
        }
        /* an internal NUL decodes to 0 but is not the end */
        if((cc == 0) && ((str1[-1] == 0) || (str2[-1] == 0)))
        {
            if(str1[-1] != str2[-1])
                return (str1[-1] == 0) ? -1:1;
            break;
        }
    }
    return rr;
#else
    int cc, dd, rr=0, ss, tt;

    do {
        cc = *str1++;
        dd = *str2++;
        if((ss = cc - dd) != 0)
        {
            if((tt = ((int) toLower(cc)) - ((int) toLower(dd))) != 0)
                return tt;
            if(!rr)
                rr = ss;
        }
    } while(cc != 0);
    return rr;
#endif
}

/* Encode exactly 3 input bytes as 4 base64 characters into dd. Caller is
 * responsible for padding ('=') when encoding the final, short group of a
 * stream. */
void
meStrBase64Encode3(meUByte *dd, meUByte c1, meUByte c2, meUByte c3)
{
    static meUByte base64Table[]="ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    dd[0] = base64Table[(c1 >> 2)];
    dd[1] = base64Table[((c1 << 4) & 0x30) | ((c2 >> 4) & 0x0f)];
    dd[2] = base64Table[((c2 << 2) & 0x3c) | ((c3 >> 6) & 0x03)];
    dd[3] = base64Table[(c3 & 0x3f)];
}

/* sort the given list of strings out on the nth plus character. Can be used
 * on lines by adding (sizeof(meLine)-1) to the offset. */
#ifdef _NOQSORT
void
sortStrings(int noStr, meUByte **strs, int offset, meIFuncSS cmpFunc)
{
    int chng, i;
    meUByte *tmp;

    if(offset < 0)
    {
        offset = -1-offset;
        do
        {
            chng=0;
            for(i=0 ; i<noStr-1 ; i++)
                if(cmpFunc(strs[i]+offset,strs[i+1]+offset) < 0)
                {
                    tmp = strs[i];
                    strs[i] = strs[i+1];
                    strs[i+1] = tmp;
                    chng=1;
                }
        } while(chng);
    }
    else
    {
        do
        {
            chng=0;
            for(i=0 ; i<noStr-1 ; i++)
                if(cmpFunc(strs[i]+offset,strs[i+1]+offset) > 0)
                {
                    tmp = strs[i];
                    strs[i] = strs[i+1];
                    strs[i+1] = tmp;
                    chng=1;
                }
        } while(chng);
    }
}

#else

meIFuncSS sortStringsCmpFunc;
int sortStringsOffset;
int sortStringsBackward;

static int
sortStringsCmp(const void *v1, const void *v2)
{
    int ii;

    ii = sortStringsCmpFunc(*((const meUByte **) v1)+sortStringsOffset,*((const meUByte **) v2)+sortStringsOffset);
    if(sortStringsBackward)
        ii = 0-ii;
    return ii;
}

void
sortStrings(int noStr, meUByte **strs, int offset, meIFuncSS cmpFunc)
{
    if((sortStringsBackward=(offset < 0)))
        offset = -1-offset;
    sortStringsOffset = offset;
    sortStringsCmpFunc = cmpFunc;
    qsort(strs, noStr, sizeof(char *), sortStringsCmp);
}

#endif

#if MEOPT_UNICODE
/* A line to sort from a column, key is the text from the column's char, which is at a different
 * byte offset in each line */
typedef struct {
    meUByte *key;
    meLine  *line;
} meSortKey;

static meIFuncSS sortKeyCmpFunc;
static int sortKeyBackward;

static int
sortKeyCmp(const void *v1, const void *v2)
{
    int ii;

    ii = sortKeyCmpFunc(((const meSortKey *) v1)->key,((const meSortKey *) v2)->key);
    return (sortKeyBackward) ? 0-ii:ii;
}
#endif

int
sortLines(int f, int n)
{
    meWindow *cwp=frameCur->windowCur;
    meIFuncSS cmpFunc;
    meLine *sL, *eL, *l, **list;
    meInt sln, noL, ii, jj, offs, col;
    int bk;
#if MEOPT_UNICODE
    meSortKey *keys;
    meInt kk, cc, bo;
#endif
#if MEOPT_UNDO
    meInt *undoInfo;
#endif

    if(cwp->markLine == NULL)
        return noMarkSet();

    if((noL=cwp->dotLineNo-cwp->markLineNo) == 0)
        return meTRUE;
    if((ii=bufferSetEdit()) <= 0)               /* Check we can change the buffer */
        return ii;
    if(noL < 0)
    {
        noL = 0 - noL;
        sln = cwp->dotLineNo;
        sL = meLineGetPrev(cwp->dotLine);
        eL = cwp->markLine;
    }
    else
    {
        sln = cwp->markLineNo;
        sL = meLineGetPrev(cwp->markLine);
        eL = cwp->dotLine;
        cwp->dotLine  = cwp->markLine;
        cwp->dotLineNo = sln;
    }
    if(f == meFALSE)
        n = 0;
    offs = (meInt) (((size_t) sL->text) - ((size_t) sL));
    /* a negative n sorts backwards from column -1-n, sortStrings takes a backward offset o as -1-o */
    col = ((bk = (n < 0))) ? -1-n:n;
    if((list = (meLine **) meMalloc(noL*sizeof(meLine *))) == NULL)
        return meFALSE;
#if MEOPT_UNICODE
    keys = NULL;
    if((col != 0) && ((keys = (meSortKey *) meMalloc(noL*sizeof(meSortKey))) == NULL))
    {
        meFree(list);
        return meFALSE;
    }
#endif
    for(ii=0, l=meLineGetNext(sL) ; ii<noL ; l=meLineGetNext(l),ii++)
    {
        list[ii] = l;
#if MEOPT_UNDO
        l->prev = (meLine *) mePtrFromInt(ii);
#endif
    }
    meAssert(l == eL);
    cwp->dotOffset = 0;
#if MEOPT_UNDO
    undoInfo = meUndoAddLineSort(noL);
#endif
    cwp->dotLine = eL;
    cwp->dotLineNo = sln+noL;

    if(meModeTest(cwp->buffer->mode,MDEXACT))
        cmpFunc = (meIFuncSS) strcmp;
    else
        cmpFunc = meStridif;
    /* lines shorter than col chars go first, sorted from column 0 */
    if(col != 0)
    {
#if MEOPT_UNICODE
        /* the column is a char index, so each line's key starts at its own byte offset */
        for(ii=0,jj=0,kk=0 ; ii<noL ; ii++)
        {
            l = list[ii];
            for(cc=0,bo=0 ; (cc < col) && (bo < meLineGetLength(l)) ; cc++)
                bo = meLineNextChar(l,bo);
            if(cc < col)
                list[jj++] = l;
            else
            {
                keys[kk].key = l->text+bo;
                keys[kk++].line = l;
            }
        }
        sortStrings(jj,(meUByte **)list,(bk) ? -1-offs:offs,cmpFunc);
        sortKeyCmpFunc = cmpFunc;
        sortKeyBackward = bk;
        qsort(keys,kk,sizeof(meSortKey),sortKeyCmp);
        for(ii=0 ; ii<kk ; ii++)
            list[jj+ii] = keys[ii].line;
        meFree(keys);
#else
        for(ii=0,jj=0 ; ii<noL ; ii++)
        {
            if(meLineGetLength(list[ii]) < col)
            {
                l = list[jj];
                list[jj] = list[ii];
                list[ii] = l;
                jj++;
            }
        }
        sortStrings(jj,(meUByte **)list,(bk) ? -1-offs:offs,cmpFunc);
        sortStrings(noL-jj,(meUByte **)(list+jj),(bk) ? -1-offs-col:offs+col,cmpFunc);
#endif
    }
    else
        sortStrings(noL,(meUByte **)list,(bk) ? -1-offs:offs,cmpFunc);

    for(ii=0, l=sL ; ii<noL ; l=meLineGetNext(l),ii++)
    {
#if MEOPT_UNDO
        if(undoInfo != NULL)
            *undoInfo++ = meIntFromPtr(list[ii]->prev);
#endif
        l->next = list[ii];
        list[ii]->prev = l;
    }
    l->next = eL;
    eL->prev = l;

    cwp->markLine = *list;
    cwp->markOffset = 0;
    cwp->markLineNo = sln;

    meFree(list);
    lineSetChanged(WFMOVEL|WFMAIN);

    return meTRUE;
}


int
getBufferInfo(meInt *numlines, meInt *predlines,
              meInt *numchars, meInt *predchars)
{
    meWindow *cwp=frameCur->windowCur;
    register meLine *lp;	/* current line */
    register int curchar = 0;	/* character under cursor */

    /* starting at the beginning of the buffer */
    lp = meLineGetNext(cwp->buffer->baseLine);

    /* start counting chars and lines */
    *numchars = *numlines = 0;
    while (lp != cwp->buffer->baseLine)
    {
        if(lp->text[meLineGetLength(lp)] != '\0')
        {
            lp->text[meLineGetLength(lp)] = '\0';
            fprintf(stderr,"We've got problems on line [%s]\n",lp->text);
        }
        /* if we are on the current line, record it */
        if (lp == cwp->dotLine)
        {
            *predlines = *numlines;
            *predchars = *numchars + cwp->dotOffset;
            if((curchar = meLineGetChar(lp, cwp->dotOffset)) == '\0')
                curchar = meCHAR_NL;
        }
        /* on to the next line */
        (*numlines)++;
        *numchars += meLineGetLength(lp) + 1;
        lp = meLineGetNext(lp);
    }

    /* if at end of file, record it */
    if (cwp->dotLine == cwp->buffer->baseLine)
    {
        *predlines = *numlines;
        *predchars = *numchars;
        curchar = meCHAR_NL;
    }
    return curchar ;
}


/* Writes the line end under the cursor for buffer-info, returns 0 if not at one */
static int
bufferInfoEol(meWindow *wp, meUByte *ss)
{
    int ff;
    
    if(wp->dotLine == wp->buffer->baseLine)
        return sprintf((char *) ss,"no char (end of buffer)");
    if(wp->dotOffset < meLineGetLength(wp->dotLine))
        return 0;
    ff = meLineGetEolFlag(wp->buffer,wp->dotLine);
    if(ff == (meIOFLAG_CR|meIOFLAG_LF))
        return sprintf((char *) ss,"char 13, 10 (0D, 0A - CRLF)");
    if(ff == meIOFLAG_CR)
        return sprintf((char *) ss,"char 13 (0D - CR)");
    if(ff == meIOFLAG_LF)
        return sprintf((char *) ss,"char 10 (0A - LF)");
    return sprintf((char *) ss,"no char (no line end)");
}

/* buffer-info. Display the current position of the cursor, in origin 1 X-Y
 * coordinates, the character that is under the cursor (in hex), and the
 * fraction of the text that is before the cursor. The displayed column is not
 * the current column, but the column that would be used on an infinite width
 * display. Normally bound to C-x = */
int
bufferInfo(int f, int n)
{
    meWindow *cwp;
    meInt numchars;			/* # of chars in file */
    meInt numlines;			/* # of lines in file */
    meInt predchars;			/* # chars preceding point */
    meInt predlines;			/* # lines preceding point */
    int   curchar;			/* character under cursor */
    int   ratio;
    int   coff;
    int   ccol;
    int   eoff;
    int   ecol;

    curchar = getBufferInfo(&numlines,&predlines,&numchars,&predchars);
    cwp = frameCur->windowCur;

    /* Get real column and end-of-line column. */
    coff = cwp->dotOffset;
    ccol = getiwcol(cwp,coff);
    eoff = meLineGetLength(cwp->dotLine);
    ecol = (eoff == coff) ? ccol:getiwcol(cwp,eoff);

    ratio = 0;              /* Ratio before dot. */
    if (numchars != 0)
        ratio = (100L*predchars) / numchars;

#if MEOPT_UNICODE
    {
        /* the existing fields count bytes as macros compare them with file sizes, chars are added */
        meLine *lp=meLineGetNext(cwp->buffer->baseLine);
        meInt numuc=0, preduc=0;
        int cuoff, euoff;
        
        while(lp != cwp->buffer->baseLine)
        {
            if(lp == cwp->dotLine)
                preduc = numuc + meLineCharIndex(lp,coff);
            numuc += meLineCharIndex(lp,meLineGetLength(lp)) + 1;
            lp = meLineGetNext(lp);
        }
        if(cwp->dotLine == cwp->buffer->baseLine)
            preduc = numuc;
        else
            curchar = meWindowGetUni(cwp);
        cuoff = meLineCharIndex(cwp->dotLine,coff);
        euoff = meLineCharIndex(cwp->dotLine,eoff);
        if((cwp->buffer->encoding & meENCODING_TYPE) == meENCODING_LEGACY)
        {
            /* a single byte file has a byte per char, so the file's byte counts are the char counts */
            predchars = preduc;
            numchars = numuc;
            ratio = (numchars != 0) ? ((100L*predchars) / numchars):0;
        }
        if(n == 0)
        {
            sprintf((char *)resultStr,"|%d|%d|%d|%d|%d|%d|%d|%d|%d|%d|%d|0x%02x|%d|%d|%d|%d|",
                    predlines+1,numlines+1,coff,eoff,predchars,numchars,ratio,
                    (int) (cwp->dotLineNo-cwp->vertScroll),cwp->textDepth-1,ccol,ecol,curchar,
                    cuoff,euoff,preduc,numuc);
            return meTRUE;
        }
        n = sprintf((char *)resultStr,"Line %d/%d Col %d/%d Char %d/%d Byte %d/%d (%d%%) Win Line %d/%d ACol %d/%d ",
                    predlines+1,numlines+1,cuoff,euoff,preduc,numuc,predchars,numchars,ratio,
                    (int) (cwp->dotLineNo-cwp->vertScroll),cwp->textDepth-1,ccol,ecol);
        if(bufferInfoEol(cwp,resultStr+n))
            ;
        else if(meUniIsRaw(curchar))
            sprintf((char *)resultStr+n,"raw byte (0x%02X)",meUniRawByte(curchar));
        else if(((cwp->buffer->encoding & meENCODING_TYPE) == meENCODING_LEGACY) && (cwp->buffer->codePage != NULL))
        {
            /* a single byte file shows the byte first */
            int cb;
            if((cb = ffCharFromUnicode(cwp->buffer->codePage,curchar)) < 0)
                sprintf((char *)resultStr+n,"char U+%04X (not in %s)",curchar,cwp->buffer->codePage->name);
            else
                sprintf((char *)resultStr+n,"char %d (%02X, U+%04X)",cb,cb,curchar);
        }
        else
            sprintf((char *)resultStr+n,"char %d (U+%04X)",curchar,curchar);
        return mlwrite(MWSPEC,resultStr);
    }
#endif
    if(n == 0)
    {
        /* macro call - put info into $result only and in a more usable form */
        sprintf((char *)resultStr,"|%d|%d|%d|%d|%d|%d|%d|%d|%d|%d|%d|0x%02x|",
                predlines+1,numlines+1,coff,eoff,predchars,numchars,ratio,
                (int) (cwp->dotLineNo-cwp->vertScroll),cwp->textDepth-1,ccol,ecol,curchar);
        return meTRUE;
    }
    /* summarize and report the info */
    n = sprintf((char *)resultStr,"Line %d/%d Col %d/%d Char %d/%d (%d%%) Win Line %d/%d ACol %d/%d ",
                predlines+1,numlines+1,coff,eoff,predchars,numchars,ratio,
                (int) (cwp->dotLineNo-cwp->vertScroll),cwp->textDepth-1,ccol,ecol);
    if(bufferInfoEol(cwp,resultStr+n) == 0)
    {
#if MEOPT_EXTENDED
        /* the char's Unicode value in the buffer's code page */
        meCodePage *cp=(cwp->buffer->codePage != NULL) ? cwp->buffer->codePage:codePageCur;
        if((curchar >= 0x80) && cp->chrToUni[curchar-0x80])
            sprintf((char *)resultStr+n,"char %d (0x%02x U+%04X)",curchar,curchar,cp->chrToUni[curchar-0x80]);
        else
#endif
            sprintf((char *)resultStr+n,"char %d (0x%02x)",curchar,curchar);
    }
    return mlwrite(MWSPEC,resultStr);
}

int
getcline(meWindow *wp)	/* get the current line number */
{
    register meLine	*lp;		/* current line */
    register int	numlines;	/* # of lines before point */

    /* starting at the beginning of the buffer */
    lp = meLineGetNext(wp->buffer->baseLine);

    /* start counting lines */
    numlines = 0;
    while (lp != wp->buffer->baseLine)
    {
        /* if we are on the current line, record it */
        if (lp == wp->dotLine)
            break;
        ++numlines;
        lp = meLineGetNext(lp);
    }

    /* and return the resulting count */
    return numlines;
}

#if MEOPT_UNICODE
/* Returns the display width of the char at ss which starts at column col and sets *len to its
 * length, relies on the text being nul terminated */
static int
getCharWidth(meUByte *ss, int col, int tabWidth, int *len)
{
    meUInt uc;
    int cc=*ss;
    
    *len = 1;
    if(cc & 0x80)
    {
        *len = meUtf8Decode(ss,meUTF8_LEN_MAX,&uc);
        return renderUniChar(NULL,uc);
    }
    if(isDisplayable(cc))
        return 1;
    if(cc == meCHAR_TAB)
        return get_tab_pos(col,tabWidth) + 1;
    if(cc < 0x20)
        return 2;
    return 4;
}

int
getcol(meUByte *ss,register int off, int tabWidth)
{
    int col=0, len;
    
    while(off > 0)
    {
        col += getCharWidth(ss,col,tabWidth,&len);
        ss += len;
        off -= len;
    }
    return col;
}

int
setccol(meWindow *wp,register int pos)
{
    meUByte *ss=wp->dotLine->text;
    int col=0, len, ii=0, llen;
    
    llen = meLineGetLength(wp->dotLine);
    /* scan the line until we are at or past the target column */
    while(ii < llen)
    {
        col += getCharWidth(ss+ii,col,wp->buffer->tabWidth,&len);
        ii += len;
        if(col > pos)
        {
            ii -= len;
            break;
        }
    }
    wp->dotOffset = ii;
    return ((col < pos) ? meFALSE:meTRUE);
}
#else
int
getcol(meUByte *ss,register int off, int tabWidth)
{
    register int c, col=0;

    while(off--)
    {
        c = *ss++;
        if(isDisplayable(c))
            col++;
        else if(c == meCHAR_TAB)
            col += get_tab_pos(col,tabWidth) + 1;
        else if (c  < 0x20)
            col += 2;
        else
            col += 4;
    }
    return col;
}

int
setccol(meWindow *wp,register int pos)
{
    register int c;	/* character being scanned */
    register int i;	/* index into current line */
    register int col;	/* current cursor column   */
    register int llen;	/* length of line in bytes */

    col = 0;
    llen = meLineGetLength(wp->dotLine);

    /* scan the line until we are at or past the target column */
    for(i = 0; i < llen; ++i)
    {
        /* advance one character */
        c = meLineGetChar(wp->dotLine,i);
        if(isDisplayable(c))
            col++;
        else if(c == meCHAR_TAB)
            col += get_tab_pos(col,wp->buffer->tabWidth) + 1;
        else if (c  < 0x20)
            col += 2;
        else
            col += 4;
        /* upon reaching the target, drop out */
        if (col > pos)
            break;

    }
    /* set the new position */
    wp->dotOffset = i;
    /* if not long enough return an error */
    return ((col < pos) ? meFALSE:meTRUE);
}
#endif

int
getiwcol(meWindow *wp, register int off)
{
    int col=0;
    if(off > 0)
    {
        register meUByte *cOff = windCurLineOffsetEval(wp);
        do {
            col += *cOff++;
        } while(--off > 0);
    }
    return col;
}

/* The offset table may hold a char's width against any of its bytes, so a char reached part way
 * is finished; the widths are summed a byte at a time as the other bytes hold 0 */
int
setcwcol(meWindow *wp,register int col)
{
    int ii=0, jj;

    if((col > 0) && ((jj = wp->dotLine->length) > 0))
    {
        register meUByte *off = windCurLineOffsetEval(wp);
        do
            col -= off[ii];
        while((++ii < jj) && (col > 0));
#if MEOPT_UNICODE
        {
            register meUByte *text = wp->dotLine->text;
            while((ii < jj) && ((text[ii] & 0xc0) == 0x80))
                col -= off[ii++];
        }
#endif
    }
    wp->dotOffset = ii;
    return ((col) ? meFALSE:meTRUE);
}

/* transpose-character. Twiddle the two characters on either side of dot. If
 * dot is at the end of the line transChars the two characters before it.
 * Return with an error if dot is at the beginning of line; it seems to be a
 * bit pointless to make this work. This fixes up a very common typo with a
 * single stroke. Normally bound to C-t. */
int
transChars(int f, int n)
{
    meWindow *cwp=frameCur->windowCur;
    meLine *dotp;
    meUByte buf[meCHAR_LEN_MAX*2];
    int doto, lo, ro, eo, ii;

    dotp = cwp->dotLine;
    doto = cwp->dotOffset;
    if((doto==meLineGetLength(dotp)) && (doto > 0))
        ro = meLinePrevChar(dotp,doto);
    else
        ro = doto;
    if(ro == 0)
        return meFALSE;
    if(bufferSetEdit() <= 0)               /* Check we can change the buffer */
        return meABORT;
    /* swap the chars lo-ro & ro-eo, the total length does not change */
    lo = meLinePrevChar(dotp,ro);
    eo = meLineNextChar(dotp,ro);
    memcpy(buf,dotp->text+ro,eo-ro);
    memcpy(buf+eo-ro,dotp->text+lo,ro-lo);
    lineSetChanged(WFMAIN);
    for(ii=lo ; ii<eo ; ii++)
    {
        if(meLineGetChar(dotp,ii) != buf[ii-lo])
        {
#if MEOPT_UNDO
            cwp->dotOffset = ii;
            meUndoAddRepChar();
#endif
            meLineSetChar(dotp,ii,buf[ii-lo]);
        }
    }
    cwp->dotOffset = (doto == eo) ? doto:(lo+eo-ro);
    return (meTRUE);
}

/* transpose-lines. Swap the line before with dot and move down (unless at the
 * end where there is no advance. If dot is the top the move down 1 to start.
 * Normally bound C-x C-t. */
int
transLines(int f, int n)
{
    meWindow *cwp;
    meLine *ln1, *ln2;
    meInt i, j, ret;

    if(n == 0)
        return meTRUE;
    cwp = frameCur->windowCur;
    if(n < 0)
    {
        if(windowBackwardLine(meTRUE,1) <= 0)
            return meFALSE;
    }
    else if(cwp->dotLineNo+1 >= cwp->buffer->lineCount)
        return meErrorEob();
    if((i=bufferSetEdit()) <= 0)               /* Check we can change the buffer */
        return i;
    lineSetChanged(WFMAIN|WFMOVEL);
    cwp->dotOffset = 0;

    for(i=0,j=abs(n) ; ; )
    {
        if(((ln1 = cwp->dotLine) == cwp->buffer->baseLine) ||
           ((ln2 = meLineGetNext(ln1)) == cwp->buffer->baseLine))
            break;
        meLineGetPrev(meLineGetNext(ln2)) = ln1;
        meLineGetNext(meLineGetPrev(ln1)) = ln2;
        meLineGetPrev(ln2) = meLineGetPrev(ln1);
        meLineGetNext(ln1) = meLineGetNext(ln2);
        meLineGetPrev(ln1) = ln2;
        meLineGetNext(ln2) = ln1;
        cwp->dotLineNo++;
        if(++i == j)
        {
            if(n < 0)
                windowBackwardLine(meTRUE, 1);
            break;
        }
        if((n<0) && (windowBackwardLine(meTRUE, 2) <= 0))
            /* move back over one swapped aswell */
            break;
    }
    ret = (i == j);
#if MEOPT_UNDO
    if(i > 0)
    {
        meInt *undoInfo;
        if((undoInfo = meUndoAddLineSort(i+1)) != NULL)
        {
            if(n < 0)
            {
                j=0;
                *undoInfo++ = i--;
            }
            else
            {
                j=1;
                /* meUndoAddLineSort returned array[-1] == start line no, as we are at the end, ajust */
                undoInfo[-1] -= i;
                undoInfo[i] = 0;
            }
            do
                *undoInfo++ = j++;
            while(j<=i);
        }
    }
#endif
    lineSetChanged(WFMOVEL|WFMAIN);
    return ret;
}

int
quoteKeyToChar(meKey cc)
{
    if(!meKeyIsChar(cc))
    {
        switch(cc)
        {
        case ME_SPECIAL|SKEY_backspace:
            cc = 0x08;
            break;
        case ME_SPECIAL|SKEY_delete:
            cc = 0x7f;
            break;
        case ME_SPECIAL|SKEY_esc:
            cc = 0x1b;
            break;
        case ME_SPECIAL|SKEY_return:
            cc = 0x0d;
            break;
        case ME_SPECIAL|SKEY_tab:
            cc = 0x09;
            break;
        case ME_SPECIAL|SKEY_up:
            cc = 'P' - '@';
            break;
        case ME_SPECIAL|SKEY_down:
            cc = 'N' - '@';
            break;
        case ME_SPECIAL|SKEY_left:
            cc = 'B' - '@';
            break;
        case ME_SPECIAL|SKEY_right:
            cc = 'F' - '@';
            break;
#if MEOPT_UNICODE
        case ME_CONTROL|' ':
        case ME_CONTROL|'@':
            /* a NUL, a terminal sends C-@ as C-space */
            cc = 0;
            break;
#endif
        default:
            return -1;
        }
    }
    return cc;
}


#if !MEOPT_UNICODE
#define meUNI_MAX 0x10ffff
#endif
/* Parses a char code reply, a hex code point optionally U+ prefixed, xHH or rHH. Returns -1 if
 * invalid, 0 if it has no digit yet, else 1 with the code type ('u', 'x' or 'r') and value */
static int
charCodeParse(meUByte *ss, int *type, meUInt *uc)
{
    meUInt vv=0, lim=0xff;
    int tt, nn=0;

    if(((tt = (*ss | 0x20)) == 'x') || (tt == 'r'))
        ss++;
    else
    {
        if(tt == 'u')
        {
            if(*++ss == '\0')
                return 0;
            if(*ss++ != '+')
                return -1;
        }
        tt = 'u';
        lim = meUNI_MAX;
    }
    for(; *ss != '\0' ; ss++, nn++)
        if(!isXDigit(*ss) || ((vv = (vv << 4) | hexToNum(*ss)) > lim))
            return -1;
    *type = tt;
    *uc = vv;
    return (nn > 0);
}

/* Writes the char of a parsed code to buf as internal text, returns its length, 0 if the code
 * page has no char for it or -1 for a NUL in the 8-bit build, which cannot hold one */
static int
charCodeChar(int tt, meUInt uc, meUByte *buf)
{
#if MEOPT_UNICODE
    if(uc >= 0x80)
    {
        if(tt == 'r')
            uc += meUNI_RAW_BASE;
        else if((tt == 'x') && ((uc = charToUnicode[uc-0x80]) == 0))
            return 0;
    }
    return meUtf8Encode(buf,uc);
#else
    if(uc == 0)
        return -1;
    if((tt == 'u') && (uc >= 0x80))
    {
        int ii = -1;
#if MEOPT_EXTENDED
        ii = 127;
        while((ii >= 0) && (charToUnicode[ii] != uc))
            ii--;
#endif
        if(ii < 0)
            return 0;
        uc = ii + 128;
    }
    buf[0] = (meUByte) uc;
    return 1;
#endif
}

/* Prompts for a char by its code (see charCodeParse), the default prompt when prompt is NULL, and
 * writes it to buf as internal text, a raw byte and a NUL in their internal form. Returns the
 * length written, 0 if the user backed out (Esc or an empty reply) or the code has no char, or
 * meABORT on an abort */
int
meGetCharCode(meUByte *prompt, meUByte *buf)
{
    meUByte reply[16], line[meBUF_SIZE_MAX];
    meUInt uc=0;
    int ll=0, cc, tt, rr;

    if(prompt == NULL)
        prompt = (meUByte *) "Char code (hex, U+hex, xHH, rHH)";
    if(clexec)
    {
        if(meGetString(prompt,0,0,line,meBUF_SIZE_MAX) <= 0)
            return meABORT;
        if(line[0] == '\0')
            return 0;
        if(charCodeParse(line,&tt,&uc) <= 0)
        {
            mlwrite(0,(meUByte *)"[Invalid char code %s]",line);
            return 0;
        }
        if((rr = charCodeChar(tt,uc,buf)) < 0)
        {
            mlwrite(0,(meUByte *)"[NUL not supported]");
            rr = 0;
        }
        else if(rr == 0)
            mlwrite(0,(meUByte *)"[Code page has no char %s]",line);
        return rr;
    }
    else
    {
        meUByte *msg=NULL;
        meUInt arg;
        int idx;
#if MEOPT_LOCALBIND
        meUByte oldUseMlBinds=useMlBinds;
        useMlBinds = 1;
#endif
        sprintf((char *) line,"%s: ",prompt);
        reply[0] = '\0';
        for(;;)
        {
            /* a rejected key is beeped and the reason shown after the reply */
            mlDisp(line,reply,msg,ll);
            msg = NULL;
            cc = meGetKeyFromUser(meFALSE,0,meGETKEY_SILENT|meGETKEY_SINGLE);
            frameCur->mlStatus &= ~(MLSTATUS_KEEP|MLSTATUS_RESTORE|MLSTATUS_POSML);
            idx = decode_key((meKey) cc,&arg);
            if((cc == breakc) || (idx == CK_ABTCMD))
            {
                rr = meABORT;
                break;
            }
            if((cc == (ME_SPECIAL|SKEY_esc)) || (cc == 0x1b))
            {
                rr = 0;
                break;
            }
            if((cc == (ME_SPECIAL|SKEY_return)) || (cc == 0x0d) || (idx == CK_NEWLIN))
            {
                if(ll == 0)
                {
                    rr = 0;
                    break;
                }
                if(charCodeParse(reply,&tt,&uc) <= 0)
                    msg = (meUByte *) " [incomplete]";
                else if((rr = charCodeChar(tt,uc,buf)) > 0)
                    break;
                else if(rr < 0)
                    msg = (meUByte *) " [NUL not supported]";
                else
                    msg = (meUByte *) " [not in code page]";
            }
            else if((cc == (ME_SPECIAL|SKEY_backspace)) || (cc == 0x08) || (idx == CK_DELBAK))
            {
                if(ll > 0)
                    reply[--ll] = '\0';
                else
                    TTbell();
                continue;
            }
            else if(idx == CK_YANK)
            {
                /* a yank must leave a valid reply, surrounding spaces are ignored */
                meKillNode *kp;
                meUByte *ss, *se;
                int kl=ll;
#ifdef _CLIPBRD
                TTgetClipboard((kbdmode == mePLAY) ? 0:1);
#endif
                kp = (klhead == NULL) ? NULL:klhead->kill;
                for(; kp != NULL ; kp=kp->next)
                {
                    for(ss=kp->data ; (*ss != '\0') && (kl < (int) sizeof(reply)-1) ; ss++)
                        if((kl > ll) || !isSpace(*ss))
                            reply[kl++] = *ss;
                    if(*ss != '\0')
                        break;
                }
                for(se=reply+kl ; (se > reply+ll) && isSpace(se[-1]) ; se--)
                    ;
                *se = '\0';
                if((kp == NULL) && (se > reply+ll) && (charCodeParse(reply,&tt,&uc) >= 0))
                {
                    ll = (int) (se - reply);
                    continue;
                }
                reply[ll] = '\0';
                msg = (meUByte *) " [not a char code]";
            }
            else if(meKeyIsChar(cc) && (cc > ' ') && (cc < 0x7f) && (ll < (int) sizeof(reply)-1))
            {
                reply[ll] = (meUByte) cc;
                reply[ll+1] = '\0';
                if(charCodeParse(reply,&tt,&uc) >= 0)
                {
                    ll++;
                    continue;
                }
                if(!isXDigit(cc))
                    msg = (meUByte *) " [not hex]";
                else if(((reply[0] | 0x20) == 'x') || ((reply[0] | 0x20) == 'r'))
                    msg = (meUByte *) " [too large, max FF]";
                else
                    msg = (meUByte *) " [too large, max 10FFFF]";
                reply[ll] = '\0';
            }
            else if(meKeyIsChar(cc) && (cc > ' ') && (cc < 0x7f))
                msg = (meUByte *) " [too long]";
            else
                msg = (meUByte *) " [not hex]";
            TTbell();
        }
#if MEOPT_LOCALBIND
        useMlBinds = oldUseMlBinds;
#endif
        if(rr == meABORT)
            return ctrlg(meFALSE,1);
        frameCur->mlStatus &= ~(MLSTATUS_KEEP|MLSTATUS_RESTORE|MLSTATUS_POSML);
        mlerase(0);
        return rr;
    }
}

/* quote-char. Quote the next character, and insert it into the buffer. All
 * the characters are taken literally, with the exception of the C-j,
 * which always has its line splitting meaning. The character is always read,
 * even if it is inserted 0 times. A -ve n prompts for the char's code and
 * inserts it -n times. Normally bound to C-q
 */
int
quote(int f, int n)
{
    register int s;
    register int c;

    if(n == 0)
        return meTRUE;
    if(n < 0)
    {
        meUByte buf[meCHAR_LEN_MAX];
        if((c = meGetCharCode(NULL,buf)) <= 0)
            return (c == 0) ? meTRUE:meABORT;
#if MEOPT_UNICODE
        {
            meUInt uc;
            meUtf8Decode(buf,c,&uc);
            c = (int) uc;
        }
#else
        c = buf[0];
#endif
        n = -n;
    }
    else if((c = mlCharReply((meUByte *)"Quote: ",mlCR_QUOTE_CHAR,NULL, NULL)) < 0)
        return mlwrite(MWABORT,(meUByte *)"[Cannot quote this key]");
    if((s=bufferSetEdit()) <= 0)               /* Check we can change the buffer */
        return s;
    if(c == meCHAR_NL)
    {
        f = n;
        do
            s = lineInsertNewline(0);
        while((s > 0) && --n);
#if MEOPT_UNDO
        meUndoAddInsChars(f-n);
#endif
    }
    else
    {
        /* insert the required number of chars */
        s = insertChar(c,n);
    }
    return s;
}


/* tab. Insert n tabs or pseudo tabs. Normally bound to tab.
 */
int
meTab(int f, int n)
{
    meWindow *cwp=frameCur->windowCur;
    meBuffer *cbp=cwp->buffer;
    int ii;
#if MEOPT_HILIGHT
    int jj;
#endif

    if(n<=0)
        return meTRUE;

#if MEOPT_HILIGHT
    if((cbp->indent) &&
       ((meSystemCfg & meSYSTEM_TABINDANY) ||
        ((meSystemCfg & meSYSTEM_TABINDFST) && (cwp->dotOffset == 0))) &&
       ((ii=indentLine(INDENT_TAB,&jj)) != INDENT_NONE))
        return ii;
#endif

    if((ii=bufferSetEdit()) <= 0)               /* Check we can change the buffer */
        return ii;

#if MEOPT_WORDPRO
    /* If a newline was typed, fill column is defined, the argument is non-
     * negative, wrap mode is enabled, and we are now past fill column,
     * and we are not read-only, perform word wrap.
     */
    if(meModeTest(cbp->mode,MDWRAP) &&
       (cbp->fillcol > 0) &&
       (getwcol(cwp) > cbp->fillcol))
        wrapWord(meFALSE, 1);
#endif
    if(!meModeTest(cbp->mode,MDTAB))
    {
        /* insert the required number of TABs */
        ii = insertChar(meCHAR_TAB,n);
    }
    else
    {
        int bufIndentWidth = (int)(cbp->indentWidth);
        int ss = (bufIndentWidth*(n-1)) + (bufIndentWidth - (getwcol(cwp)%bufIndentWidth)) - n;
        /* insert the required number of TABs as spaces first - this handles over mode
         * The extra spaces required are inserted next */
        if(((ii = insertChar(' ',n)) > 0) && ss &&
           ((ii = lineInsertChar(ss,' ')) > 0))
        {
#if MEOPT_UNDO
            meUndoAddInsChars(ss);
#endif
        }
    }
    return ii;
}

#if MEOPT_EXTENDED
/* backward-delete-tab. If the previous character was a <TAB> then delete. If
 * the pseudo tabs are in operation then delete spaces to the next tab stop
 * position. Normally bound to S-tab */
int
meBacktab(int f, int n)
{
    meWindow *cwp=frameCur->windowCur;
    meUByte cc;		/* Character buffer */
    int tabspace;	/* Count of the size of the TAB space */
    int delspace;	/* Count of the size of the delete space */
    int doto;		/* Current position in line - 1 */

    /*---	If we are at the beginning of the line or the line has no length then
       ignore the request */

    if ((meLineGetLength(cwp->dotLine) == 0) ||	/* Zero line length ?? */
        ((doto = cwp->dotOffset-1) < 0))	/* At start of line ?? */
        return (meFALSE);			/* Yes - quit out */

    if(bufferSetEdit() <= 0)               /* Check we can change the buffer */
        return meABORT;

    /* Delete the tabular space. */

    if(meModeTest(cwp->buffer->mode,MDTAB))
    {
        /*---	Forced tab spacing is in operation.
           Get the tabular spacing from our current position */
        int bufIndentWidth = (int) cwp->buffer->indentWidth;
        if ((tabspace = (getwcol(cwp) % bufIndentWidth)) == 0)
            tabspace = bufIndentWidth;

        /*---	Scan back through the characters in the line and determine the
           number of characters to remove */

        for (delspace = 0; delspace < tabspace; delspace++)
        {
            if (doto < 0)		/* At start of line ?? */
                break;		/* Yes - quit out */

            /*---	Get the character. If it is a <TAB> or any other
               character other than space then exit */

            cc = meLineGetChar (cwp->dotLine, doto);
            if (cc != ' ')
            {
                if (cc == meCHAR_TAB)
                    delspace++;	/* Remove <TAB> char */
                break;			/* Quit */
            }
            else
                doto--;		/* Approaching start of line */
        }

        /*---	If there are characters to delete then adjust 'dot' and then
           remove in one go. */

        if (delspace)
        {
            cwp->dotOffset -= delspace;
            return (ldelete((meInt) delspace, 2));
        }
    }
    else
    {
        /*---	Natural tab spacing. If the previous character is a <TAB> then
           delete the <TAB> character from the line */

        if (meLineGetChar(cwp->dotLine, doto) == meCHAR_TAB)
        {   /* Tab char ?? */
            cwp->dotOffset = doto;		/* Yes - back up */
            return(ldelete(1L,2));	/* and delete */
        }
    }
    return (meFALSE);		/* Nothing to remove !!! */
}

/* delete-blank-lines. What this command does depends if dot is sitting on a
 * blank line. If dot is sitting on a blank line, this command deletes all the
 * blank lines above and below the current line. If it is sitting on a non
 * blank line then it deletes all of the blank lines after the line. Normally
 * this command is bound to C-x C-o. */
int
windowDeleteBlankLines(int f, int n)
{
    meWindow *cwp=frameCur->windowCur;
    register meLine *lp1;
    register meLine *lp2;
    long nld, lld=0;

    lp1 = cwp->dotLine;
    while((meLineGetLength(lp1) == 0) && ((lp2=meLineGetPrev(lp1)) != cwp->buffer->baseLine))
    {
        lp1 = lp2;
        lld++;
    }
    lp2 = lp1;
    nld = 0;
    while(((lp2=meLineGetNext(lp2)) != cwp->buffer->baseLine) && (meLineGetLength(lp2) == 0))
        ++nld;
    if (nld == 0)
        return (meTRUE);
    if(bufferSetEdit() <= 0)               /* Check we can change the buffer */
        return meABORT;
    cwp->dotLine = meLineGetNext(lp1);
    cwp->dotOffset = 0;
    cwp->dotLineNo -= lld-1;
    return (ldelete(nld,2));
}

#endif

#if MEOPT_WORDPRO
int
winsert(void)	/* insert a newline and indentation for Wrap indent mode */
{
    /*---	This is nasty if the user is not using tab because we expect
       to drop a tab position when  we come back. Hence on spaced tab we need
       to consume to the previous tab stop.  */

    register meUByte *cptr;	/* string pointer into text to copy */
    register int tptr;	        /* index to scan into line */
    register int i;
    meUByte ichar[meSBUF_SIZE_MAX];	/* buffer to hold indent of last line */

    /* grab a pointer to text to copy indentation from */
    cptr = &frameCur->windowCur->dotLine->text[0];

    /* check for a brace */
    tptr = frameCur->windowCur->dotOffset;

    /* save the indent of the previous line */
    i = 0;
    while ((i != tptr) && (cptr[i] == ' ' || cptr[i] == '\t')
           && (i < meSBUF_SIZE_MAX - 1))
    {
        ichar[i] = cptr[i];
        i++;
    }
    /* put in the newline */
    if (lineInsertNewline(0) <= 0)
        return meFALSE;

    if(i && (i != tptr))
    {
        /* and the saved indentation */
        if(lineInsertString(i, ichar) <= 0)
            return meFALSE;
#if MEOPT_UNDO
        meUndoAddInsChars(i+1);
#endif
    }
#if MEOPT_UNDO
    else
        meUndoAddInsChars(1);
#endif
    return(meTRUE);
}
#endif

#if MEOPT_HILIGHT
/* insert a newline and indentation for current buffers indent scheme */
int
indentInsert(void)
{
    meWindow *cwp=frameCur->windowCur;
    int inComment, doto, python, keep=-1;
    meUByte *str, *comCont;

    if((python = (meIndentGetFlags(indents[cwp->buffer->indent]) & (HICMODE|HICPYTHON)) == (HICMODE|HICPYTHON)) != 0)
    {
        doto = cwp->dotOffset;
        cwp->dotOffset = 0;
        inComment = gotoFrstNonWhite();
        if((inComment == 0) || (cwp->dotOffset >= doto))
        {
            /* The line is blank or being moved down, keep its indent */
            keep = getwcol(cwp);
            if(meLineSetIndent(cwp->dotOffset,0,1) <= 0)
                return meFALSE;
        }
        else
            cwp->dotOffset = doto;
    }
    if(!python)
        indentLine(INDENT_TYPED,&inComment);

    /* put in the newline */
    if(lineInsertNewline(0) <= 0)
        return meFALSE;
#if MEOPT_UNDO
    meUndoAddInsChar(1);
#endif
    if(keep >= 0)
        return (keep) ? meLineSetIndent(0,keep,1):meTRUE;
    if(indentLine(INDENT_NEW,&inComment) <= 0)
        return meFALSE;

    if(inComment && ((comCont=meIndentGetCommentContinue(indents[cwp->buffer->indent])) != NULL))
    {
        doto = cwp->dotOffset;
        if(gotoFrstNonWhite() == 0)
        {
            int newInd;
            cwp->dotOffset = doto;
            if((newInd = getwcol(cwp) - 3) < 0)
                newInd = 0;
            if(meLineSetIndent(doto,newInd,1) <= 0)
                return meFALSE;
            str = comCont;
            while(*str != '\0')
                lineInsertChar(1, *str++);
            if((doto=(int) (((size_t) str) - ((size_t) comCont))) > 0)
            {
#if MEOPT_UNDO
                meUndoAddInsChars(doto);
#endif
            }
        }
        else
            cwp->dotOffset = doto;
    }
    return meTRUE;
}
#endif

int
meLineSetIndent(int curInd, int newInd, int undo)
{
    meWindow *cwp;
    meBuffer *cbp;
    register int ss, curOff;
    if((ss=bufferSetEdit()) <= 0)               /* Check we can change the buffer */
        return ss;
    cwp = frameCur->windowCur;
    curOff = cwp->dotOffset;
    cwp->dotOffset = 0;
    curOff -= curInd;
    ldelete(curInd,(undo) ? 6:0);
    cbp = cwp->buffer;
    if(meModeTest(cbp->mode,MDTAB))
        ss = 0;
    else
    {
        ss = newInd / cbp->tabWidth;
        newInd -= ss * cbp->tabWidth;
        lineInsertChar(ss,'\t');
    }
    lineInsertChar(newInd,' ');
    ss += newInd;
    curOff += ss;
#if MEOPT_UNDO
    if(undo && meModeTest(cbp->mode,MDUNDO))
    {
        meUndoAddReplaceEnd(ss);
        cbp->undoHead->doto = ss;
    }
#endif
    cwp->dotOffset = curOff;
    return meTRUE;
}

/* newline. If we are in CMODE or have an indent rule, do automatic
 * indentation as specified. Normally bound to C-m */
int
meNewline(int f, int n)
{
#if MEOPT_WORDPRO || MEOPT_HILIGHT
    meBuffer *cbp;
#endif
    register int s;

    if (n == 0)
        return meTRUE;
    if (n < 0)
        return meFALSE;
    if((s=bufferSetEdit()) <= 0)               /* Check we can change the buffer */
        return s;
#if MEOPT_WORDPRO || MEOPT_HILIGHT
    cbp = frameCur->windowCur->buffer;
#endif

#if MEOPT_WORDPRO
    /* If a newline was typed, fill column is defined, the argument is non-
     * negative, wrap mode is enabled, and we are now past fill column,
     * and we are not read-only, perform word wrap.
     */
    if(meModeTest(cbp->mode,MDWRAP) &&
       (cbp->fillcol > 0) &&
       (getwcol(frameCur->windowCur) > cbp->fillcol))
        wrapWord(meFALSE, 1);

    if(meModeTest(cbp->mode,MDJUST) &&
       ((cbp->fillmode == 'c') || (cbp->fillmode == 'r')))
        f = 1;
    else
        f = 0;
#endif
    while (n--)
    {
#if MEOPT_HILIGHT
        if(cbp->indent)
            s = indentInsert();
        else
#endif
#if MEOPT_WORDPRO
            if(meModeTest(cbp->mode,MDINDENT))
            s = winsert();
        else
#endif
        {
            s = lineInsertNewline(0);
#if MEOPT_UNDO
            if (s > 0)
                meUndoAddInsChar(1);
#endif
        }
        if (s <= 0)
            return s;
#if MEOPT_WORDPRO
        if(f)
        {
            f = 0;
            justify(-1,-1,cbp->fillmode);
        }
#endif
    }

    return meTRUE;
}

#if MEOPT_FENCE
static int cbkIsValid(void);
static void cbkKeepAbove(long lno);
#endif

/* forward-delete-char. This is real easy, because the basic delete routine
 * does all of the work. Watches for negative arguments, and does the right
 * thing. If any argument is present, it kills rather than deletes, to prevent
 * loss of text if typed with a big argument. Normally bound to C-d. */
int
forwDelChar(int f, int n)
{
    int s, keep;
#if MEOPT_FENCE
    long lno;
    int cbk;
#endif

    if(n == 0)
        return meTRUE;
    if(n < 0)
    {
        n = -n;
        if((s = meWindowBackwardChar(frameCur->windowCur, n)) <= 0)
            return s;
    }
#if MEOPT_FENCE
    lno = frameCur->windowCur->dotLineNo;
    cbk = cbkIsValid();
#if MEOPT_NARROW
    /* this could remove a narrow from above the line */
    if(frameCur->windowCur->buffer->narrow != NULL)
        cbk = 0;
#endif
#endif
    if((s = bufferSetEdit()) <= 0)             /* Check we can change the buffer */
        return s;

    if(f != meFALSE)
        keep = 3;                      /* Save in kill */
    else
        keep = 2;

    /* Always make ldelete save the deleted stuff in a kill buffer
     * unless only one character and not in letter kill mode. */
    s = ldelete(meWindowCharsToBytes(frameCur->windowCur,n),keep);
#if MEOPT_FENCE
    if(cbk)
        cbkKeepAbove(lno);
#endif
    return s;
}

/* backward-delete-char. Normally bound to C-h */
int
backDelChar(int f, int n)
{
    return forwDelChar(f,-n);
}


/* kill-line. Kill or delete n lines. Normally bound to C-k */
int
killLine(int f, int n)
{
    meWindow *cwp;
    meBuffer *cbp;
    meLine *nextp;
    meInt chunk;
    int s;

    if(n == 0)
        return meTRUE;
    if((s=bufferSetEdit()) <= 0)               /* Check we can change the buffer */
        return s;
    cwp = frameCur->windowCur;
    cbp = cwp->buffer;

    if(n < 0)
    {
        nextp = meLineGetPrev(cwp->dotLine);
        if((chunk = cwp->dotOffset) == 0)
        {
            if(nextp == cbp->baseLine)
                meErrorBob();
            n--;
        }
        cwp->dotOffset = 0;
        while((++n < 0) && (nextp != cbp->baseLine))
        {
            chunk += meLineGetLength(nextp)+1;
            cwp->dotLine = nextp;
            cwp->dotLineNo--;
            nextp = meLineGetPrev(cwp->dotLine);
        }
    }
    else if(cwp->dotLine == cbp->baseLine)
        return meErrorEob();
    else if(f == meFALSE)
    {
        chunk = meLineGetLength(cwp->dotLine)-cwp->dotOffset;
        if (chunk == 0)
            chunk = 1;
    }
    else
    {
        if((chunk = cwp->dotOffset) == 0)
            chunk = meLineGetLength(cwp->dotLine) + 1;
        else if((chunk = meLineGetLength(cwp->dotLine) - chunk) == 0)
            chunk = 1;
        nextp = meLineGetNext(cwp->dotLine);
        while(--n && (nextp != cbp->baseLine))
        {
            chunk += meLineGetLength(nextp)+1;
            nextp = meLineGetNext(nextp);
        }
    }

    return ldelete(chunk,3);
}


/* ml-write. This function writes a string on the message line mainly for macro usage */
int
mlWrite(int f, int n)
{
    register int status;
    meUByte buf[meBUF_SIZE_MAX];	/* buffer to recieve message into */

    if(n == 0)
    {
        mlerase(0);
        return meTRUE;
    }
    if((status = meGetString((meUByte *)"Message", 0, 0, buf, meBUF_SIZE_MAX)) > 0)
    {
        status = MWSPEC;
        if(f == meFALSE)
            n = 0;
        else if(n < 0)
        {
            f = 0-n;
            if((f & 0x03) && ((alarmState & meALARM_PIPED) || (f & 0x04)))
                status |= (f & 0x01) ? MWSTDOUTWRT:MWSTDERRWRT;
            if(f & 0x08)
                status |= MWABORT;
            if(f & 0x10)
                status |= MWWAIT;
        }
        status = mlwrite(status,buf);
        if(n > 0)
            TTsleep(n,0,NULL);
    }
    return status;
}

#if MEOPT_FENCE

/* List of fense id chars, close (or move backward) first then open */
meUByte fenceString[] = "##/*><)(}{][\"'" ; /* */
#define meFENCE_BRACKET_OFFSET 6

meUByte
gotoFrstNonWhite(void)
{
    meWindow *cwp=frameCur->windowCur;
    register meUByte ch;

    while(((ch = meLineGetChar(cwp->dotLine,cwp->dotOffset)) != '\0') &&
          ((ch == ' ') || (ch == '\t')))
        cwp->dotOffset++;
    return ch;
}

static int
findfence(meUByte ch, meUByte forwFlag, meInt depth);

/* move forward of backward the the next non-white char
 * skipping '#' lines and comments
 *
 * Flags passed in are
 *
 * 0x01 - dont skip # lines
 * 0x02 - currently in a #define with '\'s
 * 0x04 - in a C comment, so dont skip other comments
 */
#define MTNW_INCOM     0x01
#define MTNW_KNOWN     0x02
#define MTNW_NOTINHASH 0x04
#define MTNW_SKIPHASH  0x08
#define MTNW_SIMPLE    0x10

/* Support for the strings which can go over several lines, the """ ... """ of Java & C#, C# @"..." and C++ R"x( ... )x".
 * The number of lines looked back is limited so files which don't have any are not slowed down */
#define mlsMAX_LINES 1000
#define mlsMAX_DELIM 16

/* set while indenting a line which has none of these strings before it, so there is no need to look for them */
static meUByte mlsNone=0, mlsSeen=0;

/* the last few lines looked at while indenting a line, the line being indented is needed many times but few others are so
 * having more makes little difference. Only valid when used is mlsCount and mlsKeep set */
#define mlsKEPT 16
typedef struct {
    meLine *lp, *olp;
    meUInt  used;
    int     off;
    meUByte close[mlsMAX_DELIM+3];
} mlsLINE;
static mlsLINE mlsLines[mlsKEPT];
static meUInt mlsCount=0;
static int mlsKeep=0;
/* The open brackets found while indenting a line are kept for the next, otherwise restyling a long function scans back over
 * all of it for every line. Each entry gives where scanning back from a character gets to, this is either:
 *   CBK_NEXT - the next character getCoffset acts on, i.e. the open bracket it is in, skipping all the matched ones
 *   CBK_PAIR - the open bracket matching a close bracket
 * An entry replaces any within the text it skips so there are only a few for each level of nesting. They are kept in order,
 * the last in the buffer first, and are all above the line being indented so indenting or deleting text there only loses
 * those from that line on, any other change (see lineEditCount) drops them all */
#define cbkMAX   128
#define CBK_NEXT 0
#define CBK_PAIR 1
typedef struct {
    meLine  *lp, *tlp;
    long     lno, tlno;
    meUShort off, toff;
    meUByte  type, flags, cc;
} cbkENTRY;
static cbkENTRY cbkList[cbkMAX];
static int cbkNo=0;
static int cbkOn=0;             /* set while indenting a line */
static meBuffer *cbkBuff=NULL;
static meUInt cbkEdit=0;
static int cbkIndent=0, cbkFlags=0, cbkTypes=0;

#define cbkBefore(l1,o1,l2,o2) (((l1) < (l2)) || (((l1) == (l2)) && ((o1) < (o2))))

/* lose all entries on or after the given line */
static void
cbkTrim(long lno)
{
    int ii=0;
    while((ii < cbkNo) && (cbkList[ii].lno >= lno))
        ii++;
    if(ii && ((cbkNo -= ii) > 0))
        memmove(cbkList,cbkList+ii,cbkNo*sizeof(cbkENTRY));
}

static int
cbkIsValid(void)
{
    return (cbkNo && (cbkBuff == frameCur->windowCur->buffer) && (cbkEdit == lineEditCount));
}

/* Call after a change to the text of the current buffer from the given line on if cbkIsValid was true before it */
static void
cbkKeepAbove(long lno)
{
    cbkTrim(lno);
    cbkEdit = lineEditCount;
}

/* If there is an entry for the current position move to where it goes and return the character there */
static int
cbkGoto(meWindow *cwp, int type, meUByte flags, meUByte *cc)
{
    cbkENTRY *cb=cbkList, *ce=cbkList+cbkNo;
    
    while((cb != ce) && cbkBefore(cwp->dotLineNo,cwp->dotOffset,cb->lno,cb->off))
        cb++;
    for( ; (cb != ce) && (cb->lp == cwp->dotLine) && (cb->off == cwp->dotOffset) ; cb++)
    {
        if((cb->type == type) && (cb->flags == flags))
        {
            cwp->dotLine = cb->tlp;
            cwp->dotLineNo = cb->tlno;
            cwp->dotOffset = cb->toff;
            *cc = cb->cc;
            return meTRUE;
        }
    }
    return meFALSE;
}

static void
cbkAdd(int type, meUByte flags, meUByte cc, meLine *lp, long lno, meUShort off, meLine *tlp, long tlno, meUShort toff)
{
    cbkENTRY *cb;
    int ii=0, jj;
    
    while((ii < cbkNo) && cbkBefore(lno,off,cbkList[ii].lno,cbkList[ii].off))
        ii++;
    /* replace those from here to where it goes, keep the other type if at the same place */
    for(jj=ii ; (jj < cbkNo) && cbkBefore(tlno,toff,cbkList[jj].lno,cbkList[jj].off) ; jj++)
        if((cbkList[jj].type != type) && (cbkList[jj].lno == lno) && (cbkList[jj].off == off))
            cbkList[ii++] = cbkList[jj];
    if((jj == ii) && (cbkNo == cbkMAX))
    {
        /* full, lose the outer most */
        if(ii == cbkNo)
            return;
        cbkNo--;
    }
    memmove(cbkList+ii+1,cbkList+jj,(cbkNo-jj)*sizeof(cbkENTRY));
    cbkNo += ii+1-jj;
    cb = cbkList+ii;
    cb->type = type;
    cb->flags = flags;
    cb->cc = cc;
    cb->lp = lp;
    cb->lno = lno;
    cb->off = off;
    cb->tlp = tlp;
    cb->tlno = tlno;
    cb->toff = toff;
}

/* offset of the open quote of the last C# @"..." found by mlsGetOpen */
static int mlsVerbOff=0;

/* the types of multi-line string the buffer's indent supports, set by mlsGetTypes */
static meUByte mlsTypes=0;

static int
mlsGetTypes(meBuffer *bp)
{
#if MEOPT_HILIGHT
    if(bp->indent && (meIndentGetFlags(indents[bp->indent]) & HICMODE))
        mlsTypes = meIndentGetStringTypes(indents[bp->indent]);
    else
#endif
        mlsTypes = 0;
    return mlsTypes;
}

/* is this a comment line? These are not checked for strings */
static int
mlsIsComment(meUByte *ss)
{
    while((*ss == ' ') || (*ss == '\t'))
        ss++;
    return ((ss[0] == '*') || ((ss[0] == '/') && ((ss[1] == '/') || (ss[1] == '*'))));
}

/* find the " which closes a C# @"..." string, a "" is a quote within it */
static meUByte *
mlsVerbClose(meUByte *ss)
{
    while((ss = meStrchr(ss,'"')) != NULL)
    {
        if(ss[1] != '"')
            return ss;
        ss += 2;
    }
    return NULL;
}

/* find the next C# @"..." string from ss, which must be in code. Returns the position of the open quote and sets close
 * to its close quote, or NULL if it goes on to the next line */
static meUByte *
mlsFindVerb(meUByte *text, meUByte *ss, meUByte **close)
{
    meUByte cc, *es;

    if(!(mlsTypes & HICSTRVERB) || (meStrchr(ss,'@') == NULL) || mlsIsComment(text))
        return NULL;
    for( ; (cc=*ss) != '\0' ; ss++)
    {
        if(cc == '/')
        {
            if(ss[1] == '/')
                break;
            if((ss[1] == '*') && ((ss = meStrstr(ss+2,"*/")) == NULL))
                break;
        }
        else if(cc == '\'')
        {
            if((ss[1] == '\\') && (ss[2] != '\0') && ((es = meStrchr(ss+3,'\'')) != NULL))
                ss = es;
            else if((ss[1] != '\0') && (ss[2] == '\''))
                ss += 2;
        }
        else if(cc == '"')
        {
            if((ss != text) && ((ss[-1] == '@') || ((ss[-1] == '$') && (ss-1 != text) && (ss[-2] == '@'))))
            {
                *close = mlsVerbClose(ss+1);
                return ss;
            }
            if((mlsTypes & HICSTRTRIPLE) && (ss[1] == '"') && (ss[2] == '"'))
            {
                if((ss = meStrstr(ss+3,"\"\"\"")) == NULL)
                    break;
                ss += 2;
            }
            else
            {
                while(((cc=*++ss) != '\0') && (cc != '"'))
                    if((cc == '\\') && (*++ss == '\0'))
                        break;
                if(*ss == '\0')
                    break;
            }
        }
    }
    return NULL;
}

/* Does a C# @"..." string opened on line lp go over the end of the line? Returns -1 if not, 0 if it is closed before the
 * start of line tlp, or 1 if tlp starts within it (or one opened after it) and sets olp and open to its open quote */
static int
mlsVerbOpen(meLine *lp, meLine *tlp, meLine **olp, meUByte **open)
{
    meUByte *ss=lp->text, *es;
    int ret=-1;

    for(;;)
    {
        while(((ss=mlsFindVerb(lp->text,ss,&es)) != NULL) && (es != NULL))
            ss = es+1;
        if(ss == NULL)
            return ret;
        *olp = lp;
        *open = ss;
        ret = 0;
        do {
            if((lp=meLineGetNext(lp)) == tlp)
                return 1;
        } while((ss=mlsVerbClose(lp->text)) == NULL);
        ss++;
    }
}

/* find the next """ which is not \""" or part of a C# @"..." string */
static meUByte *
mlsFindTriple(meUByte *text, meUByte *ss)
{
    meUByte *vs, *es;

    if(!(mlsTypes & HICSTRTRIPLE))
        return NULL;
    while((ss = meStrstr(ss,"\"\"\"")) != NULL)
    {
        if((ss == text) || (ss[-1] != '\\'))
        {
            if(mlsIsComment(text))
                return NULL;
            vs = text;
            while(((vs=mlsFindVerb(text,vs,&es)) != NULL) && (es != NULL) && (es < ss))
                vs = es+1;
            if((vs == NULL) || (vs > ss))
                return ss;
            if(es == NULL)
                return NULL;
            ss = es+1;
        }
        else
            ss += 3;
    }
    return NULL;
}

/* find the next R"x(, sets close to )x" and returns the position of the quote */
static meUByte *
mlsFindRaw(meUByte *text, meUByte *ss, meUByte *close)
{
    if(!(mlsTypes & HICSTRRAW))
        return NULL;
    while((ss = meStrstr(ss,"R\"")) != NULL)
    {
        int ii=0;
        ss++;
        while((ii < mlsMAX_DELIM) && (ss[ii+1] > ' ') && (ss[ii+1] != '(') && (ss[ii+1] != ')') &&
              (ss[ii+1] != '\\') && (ss[ii+1] != '"'))
            ii++;
        /* the prefix can only be u8, u, U or L */
        if((ss[ii+1] == '(') && ((ss-1 == text) || !isWord(ss[-2]) || (ss[-2] == '8') ||
                                 (ss[-2] == 'u') || (ss[-2] == 'U') || (ss[-2] == 'L')))
        {
            if(mlsIsComment(text))
                break;
            close[0] = ')';
            memcpy(close+1,ss+1,ii);
            close[ii+1] = '"';
            close[ii+2] = '\0';
            return ss;
        }
    }
    return NULL;
}

/* Is the start of the given line within a multi-line string? If so returns the line it was opened on and sets close
 * to the string which closes it, looking back at most max lines. Sets mlsSeen if there are any multi-line strings */
static meLine *mlsGetOpen(meBuffer *bp, meLine *tlp, meUByte *close, int max);

static meLine *
mlsLookBack(meBuffer *bp, meLine *tlp, meUByte *close, int max)
{
    meLine *lp=tlp, *olp=NULL, *vlp;
    meUByte *ss, *ts, *es, cc;
    int ii, nn, odd=0;

    mlsSeen = 0;
    for(ii=0 ; (ii < max) && ((lp=meLineGetPrev(lp)) != bp->baseLine) ; ii++)
    {
        if(meStrchr(lp->text,'"') == NULL)
            continue;
        ss = lp->text;
        while((ss=mlsFindRaw(lp->text,ss,close)) != NULL)
        {
            meLine *clp=lp;
            mlsSeen = 1;
            es = ss;
            while(((es=meStrstr(es,close)) == NULL) && ((clp=meLineGetNext(clp)) != tlp))
                es = clp->text;
            if(es == NULL)
                return lp;
            if(clp != lp)
                return NULL;
            ss = es+1;
        }
        if(mlsFindVerb(lp->text,lp->text,&es) != NULL)
        {
            /* it is not an open if it is within another multi-line string */
            nn = mlsVerbOpen(lp,tlp,&vlp,&es);
            if((nn >= 0) && (mlsGetOpen(bp,lp,close,max-ii-1) != NULL))
                nn = -1;
            mlsSeen = 1;
            if(nn >= 0)
            {
                close[0] = '"';
                close[1] = '\0';
                mlsVerbOff = (int) (es - vlp->text);
                return (nn) ? vlp:NULL;
            }
        }
        nn = 0;
        ss = lp->text;
        while((es=mlsFindTriple(lp->text,ss)) != NULL)
        {
            ts = es;
            ss = es+3;
            nn++;
        }
        if(nn == 0)
            continue;
        mlsSeen = 1;
        if(olp == NULL)
            olp = lp;
        /* An open must be the last thing on the line, so if there is something after the last """ it is a close. If not
         * then it is an open if there is an operator before it, otherwise it could be either so keep looking */
        while((*ss == ' ') || (*ss == '\t'))
            ss++;
        if(*ss != '\0')
            break;
        while((ts != lp->text) && isSpace(ts[-1]))
            ts--;
        cc = (ts == lp->text) ? 0:ts[-1];
        if(((cc != 0) && (meStrchr("=(,+?:>{[&|$@",cc) != NULL)) ||
           ((ts-lp->text >= 6) && !meStrncmp(ts-6,"return",6)))
        {
            odd ^= 1;
            break;
        }
        odd ^= (nn & 1);
    }
    if(!odd)
        return NULL;
    meStrcpy(close,"\"\"\"");
    return olp;
}

static meLine *
mlsGetOpen(meBuffer *bp, meLine *tlp, meUByte *close, int max)
{
    mlsLINE *kl=mlsLines + ((((size_t) tlp) >> 4) % mlsKEPT);

    if(!mlsKeep || (kl->used != mlsCount) || (kl->lp != tlp))
    {
        meLine *olp=mlsLookBack(bp,tlp,close,max);
        if(!mlsKeep)
            return olp;
        kl->used = mlsCount;
        kl->lp = tlp;
        kl->off = mlsVerbOff;
        if((kl->olp=olp) != NULL)
            meStrcpy(kl->close,close);
        return olp;
    }
    mlsVerbOff = kl->off;
    if(kl->olp != NULL)
        meStrcpy(close,kl->close);
    return kl->olp;
}

/* If the line starts within a multi-line string which it closes return the text after the close, else NULL */
static meUByte *
mlsGetLineClose(meBuffer *bp, meLine *lp)
{
    meUByte close[mlsMAX_DELIM+3], *ss=lp->text;

    if(mlsNone || !mlsGetTypes(bp) || (meStrchr(ss,'"') == NULL) || (mlsGetOpen(bp,lp,close,mlsMAX_LINES) == NULL))
        return NULL;
    if(close[0] != '"')
        ss = meStrstr(ss,close);
    else if(close[1] == '\0')
        ss = mlsVerbClose(ss);
    else
        ss = mlsFindTriple(lp->text,ss);
    return (ss == NULL) ? NULL:(ss + strlen((char *) close));
}

/* The cursor is on a ", if it is the end (start if forwFlag) of a multi-line string move to the other end */
static int
mlsFindFence(meWindow *cwp, meUByte forwFlag)
{
    meUByte close[mlsMAX_DELIM+3], cl2[mlsMAX_DELIM+3], *text=cwp->dotLine->text, *ss=text+cwp->dotOffset, *es;
    meLine *lp=cwp->dotLine, *vlp;
    meUByte *vs;
    int ii, raw=0, off=0;

    if(forwFlag)
    {
        vs = text;
        while(((vs=mlsFindVerb(text,vs,&es)) != NULL) && (vs < ss) && (es != NULL))
            vs = es+1;
        if(vs == ss)
        {
            for(ii=0 ; es == NULL ; es=mlsVerbClose(lp->text))
                if((++ii > mlsMAX_LINES) || ((lp=meLineGetNext(lp)) == cwp->buffer->baseLine))
                    return meFALSE;
            off = (int) (es - lp->text);
            goto found;
        }
        if((ss != text) && (ss[-1] == 'R') && (mlsFindRaw(text,ss-1,close) == ss))
            raw = 1;
        else if(mlsFindTriple(text,ss) != ss)
            return meFALSE;
        ss += (raw) ? 1:3;
        for(ii=0 ; ii < mlsMAX_LINES ; ii++)
        {
            if((es=(raw) ? meStrstr(ss,close):mlsFindTriple(lp->text,ss)) != NULL)
            {
                off = (int) (es - lp->text) + ((raw) ? (int) strlen((char *) close):3) - 1;
                goto found;
            }
            if((lp=meLineGetNext(lp)) == cwp->buffer->baseLine)
                return meFALSE;
            ss = lp->text;
        }
        return meFALSE;
    }
    vs = text;
    if(((vlp=mlsGetOpen(cwp->buffer,lp,close,mlsMAX_LINES)) != NULL) && (close[0] == '"') && (close[1] == '\0'))
    {
        if((es=mlsVerbClose(text)) == NULL)
            return meFALSE;
        if(es == ss)
        {
            off = mlsVerbOff;
            for(ii=0 ; lp != vlp ; ii++)
                lp = meLineGetPrev(lp);
            goto found;
        }
        vs = es+1;
    }
    while(((vs=mlsFindVerb(text,vs,&es)) != NULL) && (es != NULL) && (es < ss))
        vs = es+1;
    if((vs != NULL) && (es == ss))
    {
        ii = 0;
        off = (int) (vs - text);
        goto found;
    }
    off = 0;
    if((cwp->dotOffset >= 2) && (mlsFindTriple(text,ss-2) == ss-2))
        off = -1;
    else
    {
        if(!(mlsTypes & HICSTRRAW))
            return meFALSE;
        for(es=ss ; (es != text) && (ss-es < mlsMAX_DELIM) && (es[-1] > ' ') && (es[-1] != ')') ; es--)
            ;
        if((es == text) || (es[-1] != ')'))
            return meFALSE;
        raw = 1;
        es--;
        memcpy(close,es,ss-es+1);
        close[ss-es+1] = '\0';
    }
    for(ii=0 ; ii < mlsMAX_LINES ; ii++)
    {
        meUByte *ls=NULL, *ts=lp->text;
        while((ts=(raw) ? mlsFindRaw(lp->text,ts,cl2):mlsFindTriple(lp->text,ts)) != NULL)
        {
            if((ii == 0) && (ts >= ss-2))
                break;
            if(!raw || !meStrcmp(close,cl2))
                ls = ts;
            ts += (raw) ? 1:3;
        }
        if(ls != NULL)
        {
            if(raw)
            {
                /* must be the first close after the open */
                meLine *clp=lp;
                ts = ls;
                while(((ts=meStrstr(ts,close)) == NULL) && (clp != cwp->dotLine))
                {
                    clp = meLineGetNext(clp);
                    ts = clp->text;
                }
                if((clp != cwp->dotLine) || (ts != es))
                    return meFALSE;
            }
            off = (int) (ls - lp->text);
            goto found;
        }
        if((lp=meLineGetPrev(lp)) == cwp->buffer->baseLine)
            return meFALSE;
    }
    return meFALSE;

found:
    cwp->dotLineNo += (forwFlag) ? ii:-ii;
    cwp->dotLine = lp;
    cwp->dotOffset = (meUShort) off;
    return meTRUE;
}

static int
getLineIndentCol(meWindow *cwp, meLine *lp)
{
    cwp->dotLine = lp;
    cwp->dotOffset = 0;
    gotoFrstNonWhite();
    return getwcol(cwp);
}

/* Leave the indent of a line in a multi-line string alone, but start a new line off in line with the last */
static int
mlsIndentLine(int why, int inText)
{
    meWindow *cwp=frameCur->windowCur;
    meLine *lp=cwp->dotLine;
    meUShort off=cwp->dotOffset;
    int ind;

    if(why == INDENT_NEW)
    {
        ind = getLineIndentCol(cwp,meLineGetPrev(lp));
        cwp->dotLine = lp;
        cwp->dotOffset = off;
        return (ind > 0) ? meLineSetIndent(0,ind,1):meTRUE;
    }
    if((why == INDENT_TAB) && inText)
        return INDENT_NONE;
    return meTRUE;
}

/* A quick check for the last line with any text before lp not ending with a '\', only returns true if it is certain, i.e.
 * there is no '\' and as there is no '/' the end can not be in a comment */
static int
noLineContinue(meBuffer *bp, meLine *lp)
{
    meUByte *ss;

    while((lp=meLineGetPrev(lp)) != bp->baseLine)
    {
        for(ss=lp->text ; (*ss == ' ') || (*ss == '\t') ; ss++)
            ;
        if(*ss != '\0')
            return ((meStrchr(ss,'\\') == NULL) && (meStrchr(ss,'/') == NULL));
    }
    return meTRUE;
}

static int
moveToNonWhite(meUByte forwFlag, meUByte *flags, meInt depth)
{
    register meWindow *cwp=frameCur->windowCur;
    register meUByte ch;
    register meLine *lp;
    meUByte *ss, lc;
    int inq;

    for(;;)
    {
        if(forwFlag)
        {
            for(;;)
            {
                if(cwp->dotOffset >= meLineGetLength(cwp->dotLine))
                {
                    /* Go back lines until we find a line which
                     * 1) Doesn't start with a '#'
                     * 2) Has some text on it
                     * Move cursor to end or if we find a c++ "//" comment
                     * then to the char before that
                     */
                    if(!((*flags) & MTNW_KNOWN))
                        *flags |= MTNW_KNOWN|MTNW_NOTINHASH;
                    if((lp = meLineGetNext(cwp->dotLine)) == cwp->buffer->baseLine)
                        return 0;
                    cwp->dotLine = lp;
                    cwp->dotLineNo++;
                    ss=lp->text;
                    while((ch = *ss++) != '\0')
                        if((ch != ' ') && (ch != '\t'))
                            break;
                    if(ch == '\0')
                        continue;
                    if((ch == '#') && ((*flags) & MTNW_NOTINHASH) && !((*flags) & MTNW_SIMPLE))
                    {
                        if((ss[0] == 'e') && (ss[1] == 'l'))
                        {
                            /* Moving forwards, we want to skip #else & #elifs,
                             * but findfence moves to the next #e? if it was an #elif
                             * so we must check it is an endif
                             */
                            cwp->dotOffset = (meUShort) ((size_t) ss - (size_t) lp->text - 1);
                            do {
                                if(findfence('#',forwFlag,depth) <= 0)
                                    return 0;
                            } while(meLineGetChar(cwp->dotLine,cwp->dotOffset+2) != 'n');
                        }
                        /* skip the hash line itself, and if line has a \ then next etc */
                        inq = 0;
                        lc = ' ';
                        do
                        {
                            if((ch == '"') && (lc != '\\') && !(inq & 0x2))
                                inq ^= 1;
                            else if((ch == '*') && (lc == '/') && !inq)
                                inq = 2;
                            else if((ch == '/') && (lc == '*') && (inq == 2))
                                inq = 0;
                            else if(!inq)
                            {
                                /* Exit if we're at a c++ comment */
                                if((ch == '/') && (lc == '/'))
                                    ss = lp->text + meLineGetLength(lp);
                                /* Exit if we're in a hash define and we're at a '\' */
                                else if((ch == '\\') && (lc != '\\') && (lc != '\''))
                                {
                                    if((lp = meLineGetNext(cwp->dotLine)) == cwp->buffer->baseLine)
                                        return 0;
                                    cwp->dotLine = lp;
                                    cwp->dotLineNo++;
                                    ss=lp->text;
                                    ch = ' ';
                                }
                            }
                            lc = ch;
                        } while((ch = *ss++) != '\0');
                        cwp->dotOffset = meLineGetLength(cwp->dotLine);
                        continue;
                    }
                    cwp->dotOffset = (meUShort) ((size_t) ss - (size_t) lp->text - 1);
                    ch = meLineGetChar(cwp->dotLine,cwp->dotOffset);
                    break;
                }
                else
                {
                    cwp->dotOffset++;
                    ch = meLineGetChar(cwp->dotLine,cwp->dotOffset);
                    if(ch == '\\')
                    {
                        if(!((*flags) & MTNW_KNOWN))
                            *flags |= MTNW_KNOWN;
                        if(!((*flags) & MTNW_NOTINHASH))
                            continue;
                    }
                    break;
                }
            }

        }
        else
        {
            if(cwp->dotOffset == 0)
            {
                for(;;)
                {
                    int comCont;
                    meUByte *fss, *ts, lns;
newline_skip:
                    /* Go back lines until we find a line which
                     * 1) Doesn't start with a '#'
                     * 2) Has some text on it
                     * Move cursor to end or if we find a c++ "//" comment
                     * then to the char before that
                     */
                    if((lp = meLineGetPrev(cwp->dotLine)) == cwp->buffer->baseLine)
                        return 0;
                    cwp->dotLine = lp;
                    cwp->dotLineNo--;
                    ss=lp->text;
                    while((ch = *ss++) != '\0')
                        if((ch != ' ') && (ch != '\t'))
                            break;
                    fss = ss;
                    comCont = 0;
                    if(ch == '\0')
                        ss = lp->text;
                    else if((*flags) & MTNW_SIMPLE)
                        ss = lp->text + meLineGetLength(lp) + 1;
                    else
                    {
                        if(((*flags) & MTNW_NOTINHASH) && (ch == '#') && !((*flags) & MTNW_SKIPHASH))
                        {
hash_skip:
                            /* Moving backwards, we want to skip #else & #elifs
                             * find fence does this nicely for us
                             */
                            if((ss[0] == 'e') && (ss[1] == 'l'))
                            {
                                cwp->dotOffset = (meUShort) ((size_t) ss - (size_t) lp->text - 1);
                                if(findfence('#',forwFlag,depth) <= 0)
                                    return 0;
                            }
                            /* skip the hash line itself */
                            continue;
                        }
                        inq = 0;
                        lc = ' ';
                        if((ts=mlsGetLineClose(cwp->buffer,lp)) != NULL)
                        {
                            /* start after the end of a multi-line string */
                            ss = ts;
                            lns = '"';
                            ch = *ss++;
                        }
                        if(ch != '\0') do
                        {
                            if((ch != ' ') && (ch != '\t'))
                            {
                                lns = ch;
                                if((ch == '"') && (lc != '\\') && (comCont <= 0))
                                    inq ^= 1;
                                else if((ch == '\'') && !inq && (comCont <= 0) && !isAlphaNum(lc))
                                {
                                    /* skip a '...' string as it could contain a "//". An apostrophe in a comment started on
                                     * a previous line, or a digit separator (1'000), also gets here so must not be skipped */
                                    meUByte *es=ss, cc;
                                    while(((cc=*es) != '\0') && (cc != '\''))
                                        es += ((cc == '\\') && (es[1] != '\0')) ? 2:1;
                                    if(cc != '\0')
                                        ss = es+1;
                                }
                                else if((ch == '*') && (lc == '/') && !inq)
                                {
                                    /* change ch from '*' to another bogus char, this stops / * / / /
                                     * being misinterpreted */
                                    comCont++;
                                    ch = 0x01;
                                }
                                else if(!inq && (ch == '/'))
                                {
                                    if(lc == '*')
                                    {
                                        /* change ch from '/' to another bogus char, this stops the double '/'
                                         * created at a stop start c comment being interpreted as a c++ comment */
                                        comCont--;
                                        ch = 0x01;
                                    }
                                    else if((lc == '/') && (comCont <= 0))
                                    {
                                        /* Exit if we're at a c++ comment */
                                        ss--;
                                        break;
                                    }
                                }
                            }
                            lc = ch;
                        } while((ch = *ss++) != '\0');

                        if(lns == '\\')
                        {
                            /* For the line to end with a '\' we must be in a #define - flag we're in a HASH and move to the char before '\' */
                            if(!((*flags) & MTNW_KNOWN))
                                *flags |= MTNW_KNOWN;
                            else if((*flags) & MTNW_NOTINHASH)
                            {
                                /* part of a #define \ line, skip the line */
                                *flags &= ~MTNW_SKIPHASH;
                                goto newline_skip;
                            }
                            while(*--ss != '\\')
                                ;
                            ss++;
                        }
                    }

                    if(!((*flags) & MTNW_KNOWN))
                    {
                        *flags |= MTNW_KNOWN|MTNW_NOTINHASH;
                        if(fss[-1] == '#')
                        {
                            ss = fss;
                            goto hash_skip;
                        }
                    }
                    if((*flags == (MTNW_NOTINHASH|MTNW_KNOWN)) && (comCont >= 0) && !noLineContinue(cwp->buffer,lp))
                    {

                        /* If not in a hash and the current line has no
                         * mismatched close comment, we must check the
                         * previous line to see if it has a trailing '\'. If
                         * so then this line is part of a hash define, so we
                         * must skip to the line before the # */
                        meUByte tflags;
                        long lineNo=cwp->dotLineNo;

                        cwp->dotOffset = 0;
                        tflags = *flags | MTNW_SKIPHASH;
                        if(((ch=moveToNonWhite(forwFlag,&tflags,depth)) != 0) &&
                           !(tflags & MTNW_SKIPHASH))
                            return ch;
                        cwp->dotLine = lp;
                        cwp->dotLineNo = lineNo;
                    }
                    if((inq = (int) ((size_t) ss - (size_t) lp->text) - 2) >= 0)
                    {
                        cwp->dotOffset = inq;
                        break;
                    }
                }
            }
            else
                cwp->dotOffset--;
            ch = meLineGetChar(cwp->dotLine,cwp->dotOffset);
        }
        if(!isSpace(ch))
        {
            if(!((*flags) & (MTNW_INCOM|MTNW_SIMPLE)) && (ch == '/'))
            {
                if(forwFlag)
                {
                    register meUByte c2 = meLineGetChar(cwp->dotLine, cwp->dotOffset+1);
                    if(c2 == '*')
                    {   /* c comment, go to the end of it */
                        if(findfence('*',forwFlag,depth) <= 0)
                            return 0;
                        cwp->dotOffset++;
                        continue;
                    }
                    else if(c2 == '/')
                    {   /* c++ comment, go to the end of the line */
                        cwp->dotOffset = meLineGetLength(cwp->dotLine);
                        continue;
                    }
                }
                else
                {
                    /* are we at the start of a comment?? if so skip it.
                     * One gotcha is a comment of the form / * / / / / / / / */
                    if((cwp->dotOffset > 0) &&
                       (meLineGetChar(cwp->dotLine, cwp->dotOffset-1) == '*') &&
                       ((cwp->dotOffset == 1) ||
                        (meLineGetChar(cwp->dotLine, cwp->dotOffset-2) != '/')))
                    {
                        /* must move back one into the comment */
                        cwp->dotOffset--;
                        if(findfence('/',forwFlag,depth) <= 0)
                            return 0;
                        /* TODO - note that at this point we should check for a # at the start of
                         * the line and do the right stuff */
                        continue;
                    }
                }
            }
            return ch;
        }
    }
}

/* returns true if the ' at the given offset is a digit separator, e.g. 1'000 or 0xff'ff, rather
 * than the start or end of a character. Note L'a' and u8'a' are characters */
static int
isDigitSeparator(meLine *lp, meUShort off)
{
    meUByte cc;

    if((off == 0) || !isXDigit(meLineGetChar(lp,off+1)))
        return meFALSE;
    while((off > 0) && ((cc = meLineGetChar(lp,off-1)),(isAlphaNum(cc) || (cc == '\''))))
        off--;
    return isDigit(meLineGetChar(lp,off));
}

static int
findQuoteFence(meUByte qtype, meUByte flags, meUByte forwFlag)
{
    meWindow *cwp=frameCur->windowCur;
    meUByte c;			/* current character in scan */
    meLine *comlp;	        /* comment line pointer */
    meUShort comoff;	        /* and offset */
    meInt comlno;               /* and line-no */
    int comStt=0;               /* and status */

    if((qtype == '"') && !mlsNone && !(flags & MTNW_SIMPLE) && mlsGetTypes(cwp->buffer) && (mlsFindFence(cwp,forwFlag) > 0))
        return meTRUE;
    /* scan until we find it, or reach the end of file */
    for(;;)
    {
        /* windowBackwardChar & windowForwardChar goes 1 character past the end of the
         * line, therfore want to omit this character in the search.
         * Check for end of line, and go back another character if true.
         */
        if(forwFlag)
        {
            if(cwp->dotOffset < meLineGetLength(cwp->dotLine))
                (cwp->dotOffset)++;
            else if(flags & MTNW_SIMPLE)
                return meFALSE;
            else
            {
                register meLine *lp;
                register meInt ii=0;
                lp = cwp->dotLine;
                do {
                    if((lp = meLineGetNext(lp)) == cwp->buffer->baseLine)
                        return meFALSE;
                    ii++;
                } while(meLineGetLength(lp) == 0);
                cwp->dotLine = lp;
                cwp->dotOffset = 0;
                cwp->dotLineNo += ii;
            }
        }
        else
        {
            if(cwp->dotOffset > 0)
                (cwp->dotOffset)--;
            else if(flags & MTNW_SIMPLE)
                return meFALSE;
            else
            {
                register meLine *lp;
                register meInt ii=0;
                if(comStt > 0)
                    /* if we have found an open comment it is
                     * more likely that the quote is part of a comment
                     * than the open comment being part of a multi-
                     * line string, quit
                     */
                    break;
                lp = cwp->dotLine;
                do {
                    if((lp = meLineGetPrev(lp)) == cwp->buffer->baseLine)
                        return meFALSE;
                    ii++;
                } while(meLineGetLength(lp) == 0);
                cwp->dotLine = lp;
                cwp->dotOffset = meLineGetLength(lp) - 1;
                cwp->dotLineNo -= ii;
            }
        }
        c=meLineGetChar(cwp->dotLine,cwp->dotOffset);
        if(c == qtype)
        {
            /* must count the '\'s before the character to
             * check whether its the close or just quoted in
             * a string, e.g. "\\\"" etc.
             */
            register meInt ii=cwp->dotOffset;
            while((--ii > 0) && (meLineGetChar(cwp->dotLine,ii) == '\\'))
                ;
            /* if its an odd number then its a quote (note that ii is over decr)  */
            if((((int) cwp->dotOffset) - ii) & 0x01)
                return meTRUE;
        }
        if(c == '*')
        {
            if(!comStt && !forwFlag && (meLineGetChar(cwp->dotLine, cwp->dotOffset+1) == '/'))
                comStt = -1;
        }
        else if(c == '/')
        {
            if(!comStt && !forwFlag && (meLineGetChar(cwp->dotLine, cwp->dotOffset+1) == '*'))
            {
                /* save the comment cursor position */
                comlp  = cwp->dotLine;
                comoff = cwp->dotOffset+2;
                comlno = cwp->dotLineNo;
                comStt = 1;
            }
        }
        else if((c == '{') && (cwp->dotOffset == 0))
            break;
    }
    if(comStt <= 0)
        return meFALSE;
    cwp->dotLine = comlp;
    cwp->dotOffset = comoff;
    cwp->dotLineNo = comlno;
    return -1;
}

/* find the matching bracket, brace or comment:
 * Has 4 end points, leave cursor at end point and returns 1 of the following
 * -1    There is no matching bracket as this is inside quotes
 *  0    Failed. There is no match, error.
 *  1    Success.
 *  2    There is no matching bracket as this is inside comments
 */
/* ch - fence type to find ('*' indicates a comment start, '/' an end
 * movenext is the function used to move, sets direction.
 */
static int
findfence(meUByte ch, meUByte forwFlag, meInt depth)
{
    meWindow *cwp;
    meUByte inCom, cc;
    int inAps, useCbk;

    /* safe-guard ME crash caused by too many fences creating recursion nightmare */
    if(++depth > 255)
        return mlwrite(MWABORT,(meUByte *)"[Too many nested fences]");
    /* Separate ', ' & # cases as we can really optimise these */
    if((ch == '"') || (ch == '\''))
        return findQuoteFence(ch,0,forwFlag);
    cwp = frameCur->windowCur;
    if(ch == '#')
    {
        register meLine *lp;
        register meInt ii=0;
        meUByte *ss;
        lp = cwp->dotLine;
        if(forwFlag)
        {
            for(;;)
            {
                if((lp = meLineGetNext(lp)) == cwp->buffer->baseLine)
                    return 0;
                ii++;
                ss=lp->text;
                while(((cc = *ss++) != '\0') && ((cc == ' ') || (cc == '\t')))
                    ;
                if(cc == '#')
                {
                    cwp->dotLine = lp;
                    cwp->dotOffset = (meUShort) ((size_t) ss - (size_t) lp->text - 1);
                    cwp->dotLineNo += ii;
                    if((ss[0] == 'e') && ((ss[1] == 'l') || (ss[1] == 'n')))
                        break;
                    else if((ss[0] == 'i') && (ss[1] == 'f'))
                    {
                        do {
                            if(findfence('#',forwFlag,depth) <= 0)
                                return 0;
                            /* findfence can only succeed with a line containing
                             * #e[nl]
                             */
                            ss = cwp->dotLine->text;
                            while((cc = *ss++) != 'e')
                                ;
                        } while(*ss != 'n');
                    }
                    lp = cwp->dotLine;
                    ii = 0;
                }
            }
        }
        else
        {
            /* Moving backwards we only want to stop at the #if so we can
             * cycly round a #if, #else, #endif
             */
            for(;;)
            {
                if((lp = meLineGetPrev(lp)) == cwp->buffer->baseLine)
                    return 0;
                ii++;
                ss=lp->text;
                while(((cc = *ss++) != '\0') &&
                      ((cc == ' ') || (cc == '\t')))
                    ;
                if(cc == '#')
                {
                    cwp->dotLine = lp;
                    cwp->dotOffset = (meUShort) ((size_t) ss - (size_t) lp->text - 1);
                    cwp->dotLineNo -= ii;
                    if((ss[0] == 'i') && (ss[1] == 'f'))
                        break;
                    else if((ss[0] == 'e') && (ss[1] == 'n') &&
                            (findfence('#',forwFlag,depth) <= 0))
                        return 0;
                    lp = cwp->dotLine;
                    ii = 0;
                }
            }
        }
        return 1;
    }
    useCbk = (cbkOn && !forwFlag && (ch != '*') && (ch != '/'));
    if(useCbk && cbkGoto(cwp,CBK_PAIR,0,&cc))
        return (cc == ch) ? 1:0;
    /* scan until we find it, or reach the end of file */
    /* check the previous char, if its a ' then we could be in a quote */
    if((cwp->dotOffset > 0) && (meLineGetChar(cwp->dotLine, cwp->dotOffset-1) == '\''))
        inAps = -1;
    else
        inAps = 0;
    if((ch == '*') || (ch == '/'))
    {
        inCom = MTNW_INCOM|MTNW_KNOWN;
        if(meLineGetChar(cwp->dotLine, cwp->dotOffset) == '/')
            cwp->dotOffset += (forwFlag) ? 1:-1;
    }
#if MEOPT_HILIGHT
    else if(cwp->buffer->indent && ((meHilightGetFlags(indents[cwp->buffer->indent]) & (HICMODE|HICPYTHON)) == HICMODE))
        inCom = 0;
#endif
    else
        inCom = MTNW_SIMPLE|MTNW_KNOWN;

    for(;;)
    {
        if(!useCbk || !cbkGoto(cwp,CBK_NEXT,inCom,&cc))
            cc = moveToNonWhite(forwFlag,&inCom,depth);
        if(cc == 0)
            break;
        if(cc == '/')
        {
            cc = meLineGetChar(cwp->dotLine, cwp->dotOffset+1);
            if(cc != '*')
                continue;
            if(ch == '/')
                return 1;
            if(!forwFlag)
                /* we've found a double comment, or we're in a comment,
                 * assume the latter.
                 */
                return 2;
            if(findfence('*',forwFlag,depth) <= 0)
                break;
        }
        else if(cc == '*')
        {
            if(meLineGetChar(cwp->dotLine, cwp->dotOffset+1) != '/')
                continue;
            if(ch == '*')
                return 1;
            /* one possible gotcha here is a / * / / / / * / comment - check for it */
            if((ch == '/') && cwp->dotOffset && (meLineGetChar(cwp->dotLine, cwp->dotOffset-1) == '/'))
                continue;
            if(forwFlag)
                /* we've found a double comment, try to report the error */
                break;
            if(findfence('/',forwFlag,depth) <= 0)
                break;
        }
        else if(ch == cc)
            return 1;
        else if(!(inCom & MTNW_INCOM))
        {
            meUByte *ss;

            /* If we're looking for a bracket then check for a bracket,
             * i.e. a ",',(,),[,],{,}
             */
            if((cc == '\'') && isDigitSeparator(cwp->dotLine,cwp->dotOffset))
                ;
            else if((cc == '"') || (cc == '\''))
            {
                meLine *qlp;
                meUShort qoff;
                meInt qlno;

                qlp  = cwp->dotLine;
                qoff = cwp->dotOffset;
                qlno = cwp->dotLineNo;
                if(findQuoteFence(cc,inCom,forwFlag) == meFALSE)
                {

                    if(!(inCom & MTNW_SIMPLE))
                        return -1;
                    /* in a simple buffer (not C) if we failed to find the
                     * end quote on hte same line then it is more likely this
                     * was a single quote, i.e it's like that. Handle them by
                     * ignoring them */
                    cwp->dotLine = qlp;
                    cwp->dotOffset = qoff;
                    cwp->dotLineNo = qlno;
                }
            }
            else if((ss = meStrchr(fenceString+meFENCE_BRACKET_OFFSET,cc)) != NULL)
            {
                int ii=(int) (ss-fenceString);

                /* check for an oposite direction bracket - i.e. a ')' when going forward
                 * If so return a failure
                 */
                if((ii & 1) != forwFlag)
                    return 0;
                /* This is a same direction bracket - i.e. a '(' when going forward
                 * If so find the other side of the bracket (using findfence)
                 */
                if((ii=findfence(fenceString[ii^1],forwFlag,depth)) <= 0)
                {
                    if(!inAps)
                        inAps = ii;
                    break;
                }
                else if((ii == 2) && (ch != '/'))
                    /* we're in a comment going backwards - return 2 unless we are currently looking for this end */
                    return 2;
            }
        }
    }
    return inAps;
}


/* goto-matching-fence. move cursor to a matching fence. Normally bound to
 * esc C-i */
int
gotoFence(int f, int n)
{
    meWindow *cwp=frameCur->windowCur;
    meLine  *oldlp;	/* original line pointer */
    meUShort oldoff;	/* and offset */
    long oldlno;	/* and line-no */
    long oldtln;	/* The window top line-no */
    int ret=meFALSE;	/* return value */
    meUByte ch;	/* open fence */
    meUByte *ss;        /* fenceSting pointer */

    /* save the original cursor position */
    oldlp  = cwp->dotLine;
    oldoff = cwp->dotOffset;
    oldlno = cwp->dotLineNo;
    oldtln = cwp->vertScroll;
    ch = meLineGetChar(oldlp, oldoff);

    /* Check the current char is a valid fence char, if not do nothing */
    if((ch != '\0') && ((ss=meStrchr(fenceString,ch)) != NULL))
    {
        register meUByte forwFlag=1;  /* movement direction */

        if(ch == '*')
        {
            /* if its a comment fence, default is forward, but check for reverse */
            if(meLineGetChar(oldlp, oldoff+1) == '/')
            {
                forwFlag = 0;
                ch = '/';
            }
        }
        else if(ch == '/')
        {
            if(oldoff && meLineGetChar(oldlp, oldoff-1) == '*')
            {
                /* must move back into the comment as well, or we will end up in the wrong place */
                forwFlag = 0;
                cwp->dotOffset--;
            }
            else
                ch = '*';
        }
        else if(ch == '#')
        {
            /* this is a #if, #elif, #else, #endif fence
             * workout which and the direction
             */
            if(meLineGetChar(oldlp, oldoff+1) == 'e')
            {
                if(meLineGetChar(oldlp, oldoff+2) == 'n')
                    /* a #endif, go backwards */
                    forwFlag = 0;
                else if(meLineGetChar(oldlp, oldoff+2) != 'l')
                    goto exit_fence;
            }
            else if((meLineGetChar(oldlp, oldoff+1) != 'i') ||
                    (meLineGetChar(oldlp, oldoff+2) != 'f'))
                goto exit_fence;
        }
        else if((ch == '"') || (ch == '\''))
        {
            /* rely on the numeric arg to determine direction */
            if(n & 4)
                forwFlag = 0;
        }
        else
        {
            /* this is a simple bracket fence, i.e. (,),{,},[,]
             * the direction and close ch can be calculated
             */
            forwFlag = (int) (ss-fenceString);
            ch = fenceString[forwFlag^1];
            forwFlag &= 1;
        }
        /* return must be 1 for match, 2 == in comment */
        if(findfence(ch,forwFlag,0) == 1)
        {
            cwp->updateFlags |= WFMOVEL;
            /* if 2nd bit not set then we want to stay here so simply
             * return at theis point
             */
            if((n & 2) == 0)
                return meTRUE;
            /* We just want to show the location so, update, delay
             * then move back
             */
            update(meFALSE);
            TTsleep(pauseTime,1,NULL);
            cwp->updateFlags |= WFMOVEL;
            if(cwp->vertScroll != oldtln)
                /* the redraw has changed the top line - must do a major update */
                cwp->updateFlags |= (WFREDRAW|WFSBOX);
            ret = meTRUE;
        }
        /* restore the current position */
        cwp->dotLine  = oldlp;
        cwp->dotOffset  = oldoff;
        cwp->dotLineNo = oldlno;
        cwp->vertScroll = oldtln;
    }

exit_fence:
    if((ret == meFALSE) && (n & 1))
        TTbell();
    return ret;
}

#endif /* MEOPT_FENCE */

#if MEOPT_HILIGHT

static int
prevCToken(meWindow *cwp,meUByte *token, int size)
{
    register int offset;

    if(((offset = cwp->dotOffset - size + 1) < 0) ||
       ((offset > 0) && !isSpace(cwp->dotLine->text[offset-1])))
        return 0;
    return !meStrncmp(cwp->dotLine->text+offset,token,size);
}

/* Find the bracket matching the one at the cursor going backwards, returns as findfence. The brackets in a comment may
 * not match, so when it fails check for being in a comment, leaving the cursor at its start */
static int
findCBracket(meUByte ch)
{
    meWindow *cwp=frameCur->windowCur;
    meLine *lp=cwp->dotLine;
    long lno=cwp->dotLineNo;
    int ii, off=cwp->dotOffset;
    meUByte *ss;
    
    if((ii=findfence(ch,0,0)) > 0)
        return ii;
    do {
        ss = lp->text;
        while(--off >= 0)
        {
            if((ss[off] == '*') && (ss[off+1] == '/') && ((off == 0) || (ss[off-1] != '/')))
                return ii;
            if((ss[off] == '/') && (ss[off+1] == '*'))
            {
                cwp->dotLine = lp;
                cwp->dotLineNo = lno;
                cwp->dotOffset = off;
                return 2;
            }
        }
        lp = meLineGetPrev(lp);
        lno--;
        off = meLineGetLength(lp);
    } while(lp != cwp->buffer->baseLine);
    return ii;
}

/* Get the offset of the ')' closing the arguments when only words such as "const" or
 * "throws A, B" are between it and off, -1 if not found */
static int
getArgsClose(meLine *lp, int off)
{
    meUByte cc;
    
    while(((cc=meLineGetChar(lp,off)) == ' ') || (cc == '\t') || isAlphaNum(cc) ||
          (cc == '_') || (cc == ',') || (cc == '.') || (cc == '&'))
        if(--off < 0)
            return -1;
    return (cc == ')') ? off:-1;
}

static int
getCoffset(meHilight *indentDef, int onBrace, int *inComment)
{
    meWindow *cwp=frameCur->windowCur;
    meLine *oldlp;
    meLine *lp, *blp=NULL;
    long lno, oldlno, slno=0, clno;
    int ii, normCont=1, brakCont=0, indent=0, gotsome=0, braceEnd=0;
    meUShort off, soff=0, coff, off2;
    meUByte cc, mtnwFlag=0;
    meLine *slp=NULL, *clp;

    *inComment = 0;
    oldlp = cwp->dotLine;
    oldlno = cwp->dotLineNo;
    cwp->dotOffset = 0;
    /* scan until we find it, or reach the end of file */
    while(!indent)
    {
        /* once the last statement has been looked at only the brackets this is in matter. slp is where the scan back for
         * the next started, it is not set when looking for the 'if' of an 'else' */
        if((slp == NULL) || !cbkGoto(cwp,CBK_NEXT,mtnwFlag,&cc))
            cc = moveToNonWhite(0,&mtnwFlag,0);
        clp = cwp->dotLine;
        clno = cwp->dotLineNo;
        coff = cwp->dotOffset;
        if((slp != NULL) && ((cc == '\0') || (cc == '{') || (cc == '(') || (cc == '[') ||
                             ((cc == '#') && (mtnwFlag == MTNW_KNOWN) && (coff == 0))))
        {
            cbkAdd(CBK_NEXT,mtnwFlag,cc,slp,slno,soff,clp,clno,coff);
            slp = NULL;
        }
        switch(cc)
        {
        case 0:
            if(!(meIndentGetFlags(indentDef)&HICINDTPLV))
            {
                if(brakCont < 0)
                    return -brakCont;
                return 0;
            }
            if(!gotsome)
                normCont &= ~1;
            indent = 1;
            break;

        case ')':
            cc = '(';
            goto find_bracket_fence;
        case ']':
            cc = '[';
            goto find_bracket_fence;
        case '}':
            cc = '{';
find_bracket_fence:
            if((ii=findCBracket(cc)) <= 0)
                return -1;
            if(ii == 2)
            {
                /* in a comment */
                *inComment = 1;
                return getwcol(cwp);
            }
            if(cbkOn && !gotsome && (ii == 1))
                cbkAdd(CBK_PAIR,0,cc,clp,clno,coff,cwp->dotLine,cwp->dotLineNo,cwp->dotOffset);
            if(cc == '{')
            {
                ii = getwcol(cwp);
                if((ii == 0) || (ii < meIndentGetBraceIndent(indentDef,cwp->buffer)))
                {
                    if(slp != NULL)
                    {
                        cbkAdd(CBK_NEXT,mtnwFlag,'}',slp,slno,soff,clp,clno,coff);
                        cbkAdd(CBK_PAIR,0,'{',clp,clno,coff,cwp->dotLine,cwp->dotLineNo,cwp->dotOffset);
                    }
                    if(brakCont < 0)
                        return -brakCont;
                    return 0;
                }
                if(!gotsome)
                    normCont &= ~1;
            }
            break;
        case '{':
            lp = cwp->dotLine;
            lno = cwp->dotLineNo;
            off = cwp->dotOffset;
            if((cc=moveToNonWhite(0,&mtnwFlag,0)) != 0)
            {
                if((cc != ')') && (cwp->dotLine == lp) && ((ii=getArgsClose(lp,cwp->dotOffset)) >= 0))
                {
                    cwp->dotOffset = ii;
                    cc = ')';
                }
                if(cc == ')')
                {
                    meLine *tlp=cwp->dotLine;
                    if((ii=findCBracket('(')) <= 0)
                        return -1;
                    if(ii == 2)
                    {
                        /* in a comment */
                        *inComment = 1;
                        return getwcol(cwp);
                    }
                    if(tlp == lp)
                    {
                        lp  = cwp->dotLine;
                        lno = cwp->dotLineNo;
                        off = cwp->dotOffset;
                    }
                    if(moveToNonWhite(0,&mtnwFlag,0) != 0)
                    {
                        if(!brakCont && prevCToken(cwp,(meUByte *)"switch",6))
                            /* we found a switch */
                            indent = -1;
                        else if(normCont && prevCToken(cwp,(meUByte *)"function",8))
                            normCont = 3;
                    }
                }
                else if(cc == '=')
                    normCont &= ~1;
                else if((cc == 'm') && (cwp->dotOffset >= 3) &&
                        !meStrncmp(cwp->dotLine->text+cwp->dotOffset-3,"enum",4))
                {
                    indent = 3;
                    normCont &= ~1;
                }
                else
                {
                    cwp->dotOffset = 0;
                    if((cc = gotoFrstNonWhite()) == 'e')
                    {
                        if(!meStrncmp(cwp->dotLine->text+cwp->dotOffset,"extern \"C\"",10))
                            indent = 2;
                    }
                    else if((cc == 't') &&
                            !meStrncmp(cwp->dotLine->text+cwp->dotOffset,"typedef",7) &&
                            ((cwp->dotOffset+=7),((cc = gotoFrstNonWhite()) == 'e')) &&
                            !meStrncmp(cwp->dotLine->text+cwp->dotOffset,"enum",4))
                    {
                        indent = 3;
                        normCont &= ~1;
                    }
                    else if((cc == 'n') &&
                            !meStrncmp(cwp->dotLine->text+cwp->dotOffset,"namespace",9))
                        indent = 2;
                    else if(!brakCont)
                        blp = cwp->dotLine;
                    if(indent)
                        off = cwp->dotOffset;
                }
            }
            cwp->dotLine = lp;
            cwp->dotLineNo = lno;
            cwp->dotOffset = 0;
            cc = gotoFrstNonWhite();
            ii = getwcol(cwp);
            if(!gotsome && (normCont & 1))
                normCont = 0;
            if(!brakCont)
            {
                if(indent == 2)
                    brakCont = ii;
                else
                {
                    /* special cases, if the '{' is on left hand side
                     * indent lines by statement unless we are indenting
                     * the closing '}' in which case return 0 */
                    if(ii != 0)
                        brakCont = ii + meIndentGetBraceStatementIndent(indentDef,cwp->buffer);
                    else if(onBrace > 0)
                        brakCont = 0;
                    else
                    {
                        brakCont = meIndentGetStatementIndent(indentDef,cwp->buffer);
                        if(!onBrace && (blp != NULL))
                        {
                            meUByte *ss = blp->text;
                            while(((ss = meStrstr(ss,"class")) != NULL) &&
                                  (!isSpace(ss[5]) || ((ss != blp->text) && !isSpace(ss[-1]))))
                                ss += 5;
                            if(ss != NULL)
                            {
                                brakCont = 0-brakCont;
                                indent = 1;
                                break;
                            }
                        }
                    }
                    if(!onBrace && indent == -1)
                        brakCont += meIndentGetSwitchIndent(indentDef,cwp->buffer);

                    if(brakCont < 0)
                        brakCont = 0;
                }
                blp = cwp->dotLine;
                /* when the '{' ends the line, e.g. foo(x -> {, the body is indented from the start of the line, not the '(' */
                off2 = coff;
                while(((cc=meLineGetChar(clp,++off2)) == ' ') || (cc == '\t'))
                    ;
                braceEnd = ((cc == '\0') || ((cc == '/') && (((cc=meLineGetChar(clp,off2+1)) == '/') || (cc == '*'))));
            }
            else if((blp == lp) && (brakCont > 0))
                brakCont += meIndentGetStatementIndent(indentDef,cwp->buffer);
            cwp->dotOffset = off;
            if(ii <= meIndentGetBraceIndent(indentDef,cwp->buffer))
                indent = 1;
            else if(indent < 0)
                indent = 0;
            break;
        case '#':
            if((mtnwFlag == MTNW_KNOWN) && (cwp->dotOffset == 0))
                indent = 1;
            break;
        case '/':
            if(meLineGetChar(cwp->dotLine,cwp->dotOffset+1) == '*')
            {
                /* in a comment */
                *inComment = 1;
                return getwcol(cwp);
            }
            break;
        case '(':
        case '[':
            if(brakCont == 0)
            {
                /* ignore tabs here cos they will screw up anyway */
                off = cwp->dotOffset;
                while(((cc=meLineGetChar(cwp->dotLine,++(cwp->dotOffset))) == ' ') || (cc == '\t'))
                    ;
		brakCont = getwcol(cwp);
                if((meIndentGetContinueMax(indentDef,cwp->buffer) > 0) && (brakCont > meIndentGetContinueMax(indentDef,cwp->buffer)))
                {
                    cwp->dotOffset = 0;
                    gotoFrstNonWhite();
                    ii = getwcol(cwp) + meIndentGetContinueMax(indentDef,cwp->buffer);
                    if(ii < brakCont)
                        brakCont = ii;
                }
                brakCont = 0-brakCont;
                cwp->dotOffset = off;
            }
            else if((cwp->dotLine == blp) && (brakCont > 0) && !braceEnd)
            {
                off = cwp->dotOffset;
                while(((cc=meLineGetChar(cwp->dotLine,++(cwp->dotOffset))) == ' ') || (cc == '\t'))
                    ;
		ii = getwcol(cwp);
                cwp->dotOffset = 0;
                gotoFrstNonWhite();
                ii -= getwcol(cwp);
                if((meIndentGetContinueMax(indentDef,cwp->buffer) > 0) && (ii > meIndentGetContinueMax(indentDef,cwp->buffer)))
                    ii = meIndentGetContinueMax(indentDef,cwp->buffer);
                brakCont += ii;
                cwp->dotOffset = off;
            }
            break;
        case ';' :
        case ':' :
            if(!gotsome)
                normCont &= ~1;
            break;
        case '\'':
            if(isDigitSeparator(cwp->dotLine,cwp->dotOffset))
                break;
        case '"' :
            /* only return if findQuoteFence returns meFALSE, returns
             * -1 if we could be in a comment */
            if(findQuoteFence(cc,mtnwFlag,0) == meFALSE)
                return -1;
            break;
        default:
            if(onBrace > 1)
            {
                if(cc == 'e')
                {
                    if(((cwp->dotOffset == 0) || isSpace(meLineGetChar(cwp->dotLine, cwp->dotOffset-1))) &&
                       !meStrncmp(cwp->dotLine->text+cwp->dotOffset,"else",4) &&
                       (isSpace(meLineGetChar(cwp->dotLine, cwp->dotOffset+4)) ||
                        (meLineGetChar(cwp->dotLine, cwp->dotOffset+2) == '{')))
                        onBrace++;
                }
                else if(cc == 'i')
                {
                    if(((cwp->dotOffset == 0) || isSpace(meLineGetChar(cwp->dotLine,cwp->dotOffset-1))) &&
                       (cwp->dotLine->text[cwp->dotOffset+1] == 'f') &&
                       (isSpace(meLineGetChar(cwp->dotLine,cwp->dotOffset+2)) ||
                        (meLineGetChar(cwp->dotLine,cwp->dotOffset+2) == '(')) &&
                       (--onBrace == 1))
                    {
                        lp = cwp->dotLine;
                        lno = cwp->dotLineNo;
                        off = cwp->dotOffset;
                        if(((cc=moveToNonWhite(0,&mtnwFlag,0)) != 'e') || !prevCToken(cwp,(meUByte *)"else",4))
                        {
                            cwp->dotLine = lp;
                            cwp->dotLineNo = lno;
                        }
                        else
                            off = cwp->dotOffset-3;
                        cwp->dotOffset = 0;
                        gotoFrstNonWhite();
                        brakCont = getwcol(cwp);
                        cwp->dotOffset = off;
                        onBrace = 0;
                    }
                }
            }
        }
        if(!gotsome)
        {
            if((cc == '=') && onBrace < 0)
                normCont &= ~1;
            gotsome = 1;
        }
        if(cbkOn && (slp == NULL) && (onBrace <= 1))
        {
            slp = cwp->dotLine;
            slno = cwp->dotLineNo;
            soff = cwp->dotOffset;
        }
    }

    if(brakCont < 0)
        return -brakCont;
    if(normCont)
    {
        cwp->dotLine =	oldlp;
        cwp->dotLineNo = oldlno;
        cwp->dotOffset = 0;
        if(moveToNonWhite(0,&mtnwFlag,0) == ')')
        {
            if(findfence('(',0,0) <= 0)
                return -1;
            moveToNonWhite(0,&mtnwFlag,0);
            if(prevCToken(cwp,(meUByte *)"constexpr",9))
            {
                /* C++ if constexpr(...) */
                cwp->dotOffset -= 8;
                moveToNonWhite(0,&mtnwFlag,0);
            }
            if(prevCToken(cwp,(meUByte *)"if",2))
            {
                lp = cwp->dotLine;
                lno = cwp->dotLineNo;
                cwp->dotOffset--;
                if(((cc=moveToNonWhite(0,&mtnwFlag,0)) != 'e') || !prevCToken(cwp,(meUByte *)"else",4))
                {
                    cwp->dotLine = lp;
                    cwp->dotLineNo = lno;
                }
                cwp->dotOffset = 0;
                gotoFrstNonWhite();
                brakCont = getwcol(cwp)+meIndentGetStatementIndent(indentDef,cwp->buffer);
            }
            else if(prevCToken(cwp,(meUByte *)"for",3) || prevCToken(cwp,(meUByte *)"while",5) || prevCToken(cwp,(meUByte *)"switch",6))
            {
                cwp->dotOffset = 0;
                gotoFrstNonWhite();
                brakCont = getwcol(cwp)+meIndentGetStatementIndent(indentDef,cwp->buffer);
            }
            else
            {
                if(onBrace < 0)
                    brakCont += meIndentGetStatementIndent(indentDef,cwp->buffer);
                else if(brakCont)
                    brakCont += meIndentGetContinueIndent(indentDef,cwp->buffer);
            }
        }
        else if(!prevCToken(cwp,(meUByte *)"do",2) && !prevCToken(cwp,(meUByte *)"else",4))
        {
            if(onBrace < 0)
                brakCont += meIndentGetStatementIndent(indentDef,cwp->buffer);
            else if(brakCont || (meIndentGetFlags(indentDef)&HICINDTPLV))
                brakCont += meIndentGetContinueIndent(indentDef,cwp->buffer);
        }
        else
        {
            cwp->dotOffset = 0;
            gotoFrstNonWhite();
            brakCont = getwcol(cwp)+meIndentGetStatementIndent(indentDef,cwp->buffer);
        }
    }
    else if(onBrace < 0)
        /* this is a new context brase (i.e. one not following an if or else
         * etc. used to define a new variable in mid function. The next line
         * should be indented by a Statement not (Brace + BraceStatement) */
        brakCont += (meIndentGetStatementIndent(indentDef,cwp->buffer) << 1) -
          meIndentGetBraceIndent(indentDef,cwp->buffer) - meIndentGetBraceStatementIndent(indentDef,cwp->buffer);
    return brakCont;
}


#define JSS_MAX  256

/* word types */
#define JSW_NONE  0
#define JSW_NAME  1
#define JSW_OPER  2             /* keyword which is followed by a value, e.g. return */
#define JSW_COND  3             /* if, for, while - followed by (...) and a statement */
#define JSW_SWTCH 4
#define JSW_ELSE  5             /* else, do - followed by a statement */

typedef struct {
    meLine *lp;                 /* line whose indent this bracket's contents are relative to */
    meLine *alp;                /* line the bracket is on */
    meLine *wlp;                /* line of the last if, for, while, else or do */
    meLine *plp;                /* lp of the last (...) closed */
    meLine *pclp;               /* and the line it was closed on */
    meUShort aoff;              /* offset of any text following the bracket, else 0 */
    meUByte type;               /* bracket type: ({[ $=${ `=template <=JSX tag >=JSX content */
    meUByte last;               /* last char, 'w'=word, 'v'=other value, 'H'=if (...) etc */
    meUByte word;               /* last word type */
    meUByte swtch;              /* brackets are the body of a switch */
    meUByte decl;               /* in a let, const or var statement */
    meUByte label;              /* in a case or default */
} meJsState;

static meUByte
getJsWordType(meUByte *ss, int len, int first, meJsState *js)
{
    static char *words[]={"return","typeof","yield","await","delete","void","new","throw","in","of","instanceof","extends",
                          "if","for","while","switch","else","do","case","default","let","const","var",NULL};
    int ii;

    if(js->last == '.')
        return JSW_NAME;
    for(ii=0 ; words[ii] != NULL ; ii++)
        if(((int) strlen(words[ii]) == len) && !memcmp(words[ii],ss,len))
            break;
    if(ii < 12)
        /* 'for await (' is still a for */
        return ((ii == 3) && (js->word == JSW_COND)) ? JSW_COND:JSW_OPER;
    if(ii < 15)
        /* '} while(..)' is the end of a do */
        return ((ii == 14) && (js->last == '}') && !first) ? JSW_NAME:JSW_COND;
    if(ii == 15)
        return JSW_SWTCH;
    if(ii < 18)
        return JSW_ELSE;
    if(ii < 20)
    {
        js->label = js->swtch;
        return JSW_OPER;
    }
    if(ii < 23)
        js->decl = 1;
    return JSW_NAME;
}

/* Get the indent of the current line for JavaScript & TypeScript. This works forward from the start of the buffer as
 * the start of template strings, regular expressions & JSX can not be found reliably going backwards. Returns -ve if
 * the line should be left alone, if in a comment sets inComment and returns the column of its start. */
static int
getJsOffset(meHilight *indentDef, int *inComment)
{
    meWindow *cwp=frameCur->windowCur;
    meBuffer *bp=cwp->buffer;
    meJsState stk[JSS_MAX], *js=stk;
    meLine *lp, *clp=NULL, *tlp=cwp->dotLine;
    meUByte *ss, *ws, cc, nc;
    meUShort coff=0;
    int ii, val, jsx, stt;

    *inComment = 0;
    stt = meIndentGetStatementIndent(indentDef,bp);
    jsx = (meIndentGetFlags(indentDef) & HICJSXTAG);
    memset(js,0,sizeof(meJsState));

    for(lp=meLineGetNext(bp->baseLine) ; lp != tlp ; lp=meLineGetNext(lp))
    {
        ss = lp->text;
        if((ss[0] == '#') && (ss[1] == '!'))
            continue;
        while((cc=*ss) != '\0')
        {
            if(clp != NULL)
            {
                if((ss = meStrstr(ss,"*/")) == NULL)
                    break;
                ss += 2;
                clp = NULL;
                continue;
            }
            nc = ss[1];
            if(js->type == '`')
            {
                if((cc == '\\') && (nc != '\0'))
                    ss++;
                else if(cc == '`')
                    (--js)->last = 'v';
                else if((cc == '$') && (nc == '{'))
                {
                    ss++;
                    cc = '$';
                    goto open_bracket;
                }
                ss++;
                continue;
            }
            if(js->type == '>')
            {
                if((cc == '<') && (nc == '/'))
                {
                    while((*ss != '\0') && (*ss != '>'))
                        ss++;
                    (--js)->last = 'v';
                    if(*ss == '\0')
                        break;
                }
                else if((cc == '{') || (cc == '<'))
                    goto open_bracket;
                ss++;
                continue;
            }
            if((cc == ' ') || (cc == '\t'))
            {
                ss++;
                continue;
            }
            if((cc == '/') && (nc == '/'))
                break;
            if((cc == '/') && (nc == '*'))
            {
                clp = lp;
                coff = (meUShort) (ss - lp->text);
                ss += 2;
                continue;
            }
            if((cc == '"') || (cc == '\''))
            {
                while(((nc=*++ss) != '\0') && (nc != cc))
                    if((nc == '\\') && (ss[1] != '\0'))
                        ss++;
                if(nc != '\0')
                    ss++;
                js->last = 'v';
                js->word = JSW_NONE;
                continue;
            }
            if(js->type == '<')
            {
                if((cc == '/') && (nc == '>'))
                {
                    ss++;
                    (--js)->last = 'v';
                }
                else if(cc == '>')
                    js->type = '>';
                else if(cc == '{')
                    goto open_bracket;
                ss++;
                continue;
            }
            if(isWord(cc) || (cc == '$') || (cc == '#') || (cc >= 0x80))
            {
                ws = ss;
                while((ws > lp->text) && isSpace(ws[-1]))
                    ws--;
                ii = (ws == lp->text);
                ws = ss;
                do
                    cc = *++ss;
                while(isWord(cc) || (cc == '$') || (cc >= 0x80));
                js->word = getJsWordType(ws,(int) (ss-ws),ii,js);
                js->last = 'w';
                if((js->word == JSW_COND) || (js->word == JSW_ELSE))
                    js->wlp = lp;
                continue;
            }
            /* could a value start here? */
            val = (js->last == 'w') ? ((js->word == JSW_OPER) || (js->word == JSW_ELSE)):
                ((js->last != 'v') && (js->last != ')') && (js->last != ']') && (js->last != '}'));
            if((cc == '/') && val)
            {
                ii = 0;
                while(((nc=*++ss) != '\0') && ((nc != '/') || ii))
                {
                    if((nc == '\\') && (ss[1] != '\0'))
                        ss++;
                    else if(nc == '[')
                        ii = 1;
                    else if(nc == ']')
                        ii = 0;
                }
                if(nc != '\0')
                    ss++;
                js->last = 'v';
                js->word = JSW_NONE;
                continue;
            }
            if((cc == '<') && val && jsx && (isAlpha(nc) || (nc == '>')))
            {
                /* check it's not a generic, i.e. <T,>(x) or <T extends X>(x) */
                ws = ss+1;
                while(isWord(*ws) || (*ws == '.') || (*ws == '-') || (*ws == ':'))
                    ws++;
                if((*ws == '\0') || (*ws == '>') || (*ws == '/') || (isSpace(*ws) && meStrncmp(ws+1,"extends ",8)))
                    goto open_bracket;
            }
            if((cc == '(') || (cc == '[') || (cc == '{') || (cc == '`'))
            {
open_bracket:
                if((js - stk) >= JSS_MAX-1)
                    return -1;
                js[1].swtch = ((cc == '{') && (js->last == ')') && (js->word == JSW_SWTCH));
                /* for 'if(a &&\n b) {' use the line with the '(' */
                js[1].lp = ((cc == '{') && (js->pclp == lp)) ? js->plp:lp;
                js++;
                js->alp = lp;
                js->wlp = js->plp = js->pclp = NULL;
                js->type = cc;
                js->last = js->word = js->decl = js->label = 0;
                ws = ++ss;
                while((*ws == ' ') || (*ws == '\t'))
                    ws++;
                js->aoff = ((*ws == '\0') || ((*ws == '/') && ((ws[1] == '/') || (ws[1] == '*')))) ? 0:(meUShort) (ws - lp->text);
                continue;
            }
            ss++;
            if((cc == ')') || (cc == ']') || (cc == '}'))
            {
                if((js == stk) || (js->type != ((cc == ')') ? '(':((cc == ']') ? '[':'{'))))
                {
                    if((cc == '}') && (js->type == '$'))
                        js--;
                    /* else a mismatched bracket, ignore it */
                    continue;
                }
                js--;
                if(cc == ')')
                {
                    js->plp = js[1].lp;
                    js->pclp = lp;
                    if((js->last == 'w') && (js->word == JSW_COND))
                    {
                        js->last = 'H';
                        continue;
                    }
                    if(js->word != JSW_SWTCH)
                        js->word = JSW_NONE;
                }
                else
                    js->word = JSW_NONE;
                js->last = cc;
                continue;
            }
            js->word = JSW_NONE;
            if((cc == ';') || ((cc == ':') && js->label))
            {
                js->last = ';';
                js->decl = js->label = 0;
            }
            else if(((cc == '+') || (cc == '-')) && (nc == cc))
            {
                ss++;
                js->last = 'v';
            }
            else if((cc == '>') && ((ss - lp->text) > 1) && (ss[-2] != '=') && !isSpace(ss[-2]))
                /* end of a type, e.g. Array<string> */
                js->last = 'v';
            else if((cc == '!') && !val && (nc != '='))
                /* TypeScript a! */
                js->last = 'v';
            else
                js->last = cc;
        }
    }
    if(clp != NULL)
    {
        *inComment = 1;
        cwp->dotLine = clp;
        cwp->dotOffset = coff;
        return getwcol(cwp);
    }
    if(js->type == '`')
        return -1;

    ss = tlp->text;
    while((*ss == ' ') || (*ss == '\t'))
        ss++;
    cc = ss[0];
    nc = (cc == '\0') ? '\0':ss[1];
    if(js->type == '\0')
        ii = 0;
    else
    {
        ii = getLineIndentCol(cwp,js->lp);
        if((js->type == '<') ? ((cc == '>') || ((cc == '/') && (nc == '>'))):
           (js->type == '>') ? ((cc == '<') && (nc == '/')):
           (cc == ((js->type == '(') ? ')':((js->type == '[') ? ']':'}'))))
            return ii;
        if(((js->type == '(') || (js->type == '[')) && js->aoff)
        {
            val = ii + meIndentGetContinueMax(indentDef,bp);
            cwp->dotLine = js->alp;
            cwp->dotOffset = js->aoff;
            ii = getwcol(cwp);
            if((meIndentGetContinueMax(indentDef,bp) > 0) && (ii > val))
                ii = val;
            /* already aligned so no need to indent a continued line */
            return ii;
        }
        ii += stt;
        if((js->type == '<') || (js->type == '>'))
            return ii;
        if(js->swtch)
        {
            ii += meIndentGetSwitchIndent(indentDef,bp);
            if((!meStrncmp(ss,"case",4) && !isWord(ss[4])) || (!meStrncmp(ss,"default",7) && !isWord(ss[7])))
            {
                ii += meIndentGetCaseIndent(indentDef,bp);
                return (ii < 0) ? 0:ii;
            }
        }
    }
    if((js->last == 'H') || ((js->last == 'w') && (js->word == JSW_ELSE)))
    {
        ii = getLineIndentCol(cwp,js->wlp);
        return ii + ((cc == '{') ? meIndentGetBraceIndent(indentDef,bp):stt);
    }
    switch(js->last)
    {
    case '\0':
    case ';':
        return ii;
    case ',':
        val = js->decl;
        break;
    case 'w':
    case 'v':
    case ')':
    case ']':
    case '}':
        /* As the ';' is optional this is only a continuation if this line starts with an operator */
        if((cc == '+') || (cc == '-') || (cc == '&') || (cc == '|'))
            val = ((cc == '&') || (cc == '|') || (nc != cc));
        else if(cc == '.')
            val = (nc != '.');
        else if((cc == '*') || (cc == '/') || (cc == '<') || (cc == '>'))
            val = ((nc == ' ') || (nc == '=') || (nc == cc && cc != '/'));
        else
            val = ((cc == '?') || (cc == ':') || (cc == '=') || (cc == '%') || (cc == '^'));
        break;
    default:
        val = 1;
    }
    if(val)
        ii += meIndentGetContinueIndent(indentDef,bp);
    return ii;
}

#define PYS_MAX   100           /* max nested brackets & blocks */

/* block types, used to find the line an else etc can go with */
#define PYB_IF    0x01          /* if, elif */
#define PYB_LOOP  0x02          /* for, while */
#define PYB_TRY   0x04
#define PYB_EXCPT 0x08
#define PYB_TELSE 0x10          /* the else of a try */
#define PYB_CASE  0x20

typedef struct {
    meLine *lp;                 /* line the bracket is on */
    int col;                    /* indent of the last line within the bracket, -1 if none */
    meUShort aoff;              /* offset of any text following the bracket, else 0 */
    meUByte type;
} mePyBracket;

typedef struct {
    mePyBracket brk[PYS_MAX];
    int blkCol[PYS_MAX];        /* indent of each block up to the last statement */
    meUByte blkType[PYS_MAX];
    int brkNo, blkNo;
    int width;                  /* indent width */
    int next;                   /* indent for the next statement */
    int cont;                   /* if continued by a '\' the indent for the next line, else -1 */
    meUByte quote;              /* in a multi-line string */
} mePyState;

/* Get the block types a line can follow, 0 if any, and the type of the block it starts */
static int
getPyLineType(meUByte *ss, meUByte *type)
{
    static struct { char *word; meUByte follow, type; } words[]={
        {"if",0,PYB_IF}, {"elif",PYB_IF,PYB_IF}, {"for",0,PYB_LOOP}, {"while",0,PYB_LOOP}, {"try",0,PYB_TRY},
        {"except",PYB_TRY|PYB_EXCPT,PYB_EXCPT}, {"finally",PYB_TRY|PYB_EXCPT|PYB_TELSE,0},
        {"else",PYB_IF|PYB_LOOP|PYB_EXCPT,0}, {"case",PYB_CASE,PYB_CASE}, {NULL,0,0} };
    meUByte *es;
    int ii, ll;

    *type = 0;
    if(!meStrncmp(ss,"async ",6))
        for(ss+=6 ; *ss == ' ' ; ss++)
            ;
    for(es=ss ; isWord(*es) ; es++)
        ;
    ll = (int) (es - ss);
    for(ii=0 ; words[ii].word != NULL ; ii++)
        if(((int) strlen(words[ii].word) == ll) && !memcmp(words[ii].word,ss,ll))
        {
            if(words[ii].type == PYB_CASE)
            {
                /* case is not a reserved word, check it's not a variable */
                while((*es == ' ') || (*es == '\t'))
                    es++;
                if((es == ss+ll) || (*es == '=') || (*es == '\0'))
                    break;
            }
            *type = words[ii].type;
            return words[ii].follow;
        }
    return 0;
}

/* Get the state of Python code at the start of the given line, must work forward from the start of the buffer to know
 * whether the line is within a multi-line string or brackets */
static void
getPyState(meWindow *cwp, meHilight *indentDef, meLine *tlp, mePyState *ps)
{
    static char *ends[]={"return","raise","break","continue","pass",NULL};
    meLine *lp;
    mePyBracket *pb;
    meUByte *ss, *ws, cc, last=0, type;
    int col=0, end=0, ii, ll;

    ps->brkNo = ps->blkNo = ps->next = 0;
    ps->width = meIndentGetStatementIndent(indentDef,cwp->buffer);
    ps->cont = -1;
    ps->quote = 0;
    for(lp=meLineGetNext(cwp->buffer->baseLine) ; lp != tlp ; lp=meLineGetNext(lp))
    {
        ss = lp->text;
        if(!ps->quote)
        {
            while((*ss == ' ') || (*ss == '\t'))
                ss++;
            if(*ss == '\0')
            {
                ps->cont = -1;
                continue;
            }
            ii = getLineIndentCol(cwp,lp);
            if(ps->brkNo && (!meStrncmp(ss,"def ",4) || !meStrncmp(ss,"class ",6)))
                /* must be a missing close bracket */
                ps->brkNo = 0;
            if(ps->brkNo)
            {
                if((*ss != ')') && (*ss != ']') && (*ss != '}'))
                    ps->brk[ps->brkNo-1].col = ii;
            }
            else if(ps->cont >= 0)
                ps->cont = ii;
            else if(*ss == '#')
            {
                ps->next = ii;
                continue;
            }
            else
            {
                /* the start of a statement, use the width the file is using */
                if((last == ':') && (ii > col))
                    ps->width = ii - col;
                col = ii;
                while(ps->blkNo && (ps->blkCol[ps->blkNo-1] > col))
                    ps->blkNo--;
                if(ps->blkNo && (ps->blkCol[ps->blkNo-1] == col))
                    ps->blkNo--;
                else if(ps->blkNo == PYS_MAX)
                    ps->blkNo--;
                ii = getPyLineType(ss,&type);
                if((type == 0) && (ii & PYB_EXCPT) && !(ii & PYB_TRY) && (ps->blkType[ps->blkNo] == PYB_EXCPT))
                    type = PYB_TELSE;
                ps->blkCol[ps->blkNo] = col;
                ps->blkType[ps->blkNo++] = type;
                for(ws=ss ; isWord(*ws) ; ws++)
                    ;
                ll = (int) (ws - ss);
                for(ii=0 ; ends[ii] != NULL ; ii++)
                    if(((int) strlen(ends[ii]) == ll) && !memcmp(ends[ii],ss,ll))
                        break;
                end = (ends[ii] != NULL);
            }
        }
        last = 0;
        while((cc=*ss) != '\0')
        {
            if(ps->quote)
            {
                if((cc == '\\') && (ss[1] != '\0'))
                    ss++;
                else if((cc == ps->quote) && (ss[1] == cc) && (ss[2] == cc))
                {
                    ps->quote = 0;
                    last = cc;
                    ss += 2;
                }
                ss++;
                continue;
            }
            if(cc == '#')
                break;
            ss++;
            if((cc == ' ') || (cc == '\t'))
                continue;
            last = cc;
            if((cc == '"') || (cc == '\''))
            {
                if((ss[0] == cc) && (ss[1] == cc))
                {
                    ps->quote = cc;
                    ss += 2;
                    continue;
                }
                while((*ss != '\0') && (*ss != cc))
                    ss += ((*ss == '\\') && (ss[1] != '\0')) ? 2:1;
                if(*ss != '\0')
                    ss++;
                else if(ss[-1] == '\\')
                    last = '\\';
            }
            else if((cc == '(') || (cc == '[') || (cc == '{'))
            {
                if(ps->brkNo < PYS_MAX)
                {
                    pb = ps->brk + ps->brkNo++;
                    pb->lp = lp;
                    pb->col = -1;
                    pb->type = (cc == '(') ? ')':(cc+2);
                    while((*ss == ' ') || (*ss == '\t'))
                        ss++;
                    pb->aoff = ((*ss == '\0') || (*ss == '#')) ? 0:(meUShort) (ss - lp->text);
                }
            }
            else if(ps->brkNo && (cc == ps->brk[ps->brkNo-1].type))
                ps->brkNo--;
        }
        if(ps->quote || ps->brkNo)
            continue;
        if(last == '\\')
        {
            if(ps->cont < 0)
                ps->cont = col + ps->width;
            continue;
        }
        ps->cont = -1;
        if(last == ':')
            ps->next = col + ps->width;
        else if(end && (ps->blkNo > 1))
            ps->next = ps->blkCol[ps->blkNo-2];
        else
            ps->next = col;
    }
}

/* Indent the current line for Python. As the indent is part of the code existing indents are not changed unless asked
 * for, the action depends on the reason:
 *   INDENT_TYPED - a close bracket or : was typed, line up the bracket or an else etc which is not in line with an if.
 *   INDENT_NEW   - new line, set to the most likely indent.
 *   INDENT_TAB   - tab pressed, step back to the previous block, returning to the most likely after the left hand edge.
 * returns INDENT_NONE if the line is within a string */
int
doPyIndent(meHilight *indentDef, int why)
{
    meWindow *cwp=frameCur->windowCur;
    meLine *lp=cwp->dotLine, *tlp=lp;
    meUShort off=cwp->dotOffset, coff;
    mePyState ps;
    mePyBracket *pb;
    meUByte *ss, type;
    int ii, ind, cind, best, follow;

    getPyState(cwp,indentDef,lp,&ps);
    cind = getLineIndentCol(cwp,lp);
    coff = cwp->dotOffset;
    ss = lp->text + coff;
    if(ps.quote)
    {
        cwp->dotLine = lp;
        cwp->dotOffset = off;
        if(why != INDENT_NEW)
            return INDENT_NONE;
        /* same as the last line with any text, there must be one with the open quotes */
        do
            lp = meLineGetPrev(lp);
        while((getLineIndentCol(cwp,lp) >= 0) && (cwp->dotOffset == meLineGetLength(lp)));
        ind = getwcol(cwp);
        lp = tlp;
    }
    else if(ps.brkNo)
    {
        pb = ps.brk + ps.brkNo - 1;
        if(*ss == pb->type)
            ind = getLineIndentCol(cwp,pb->lp);
        else if(pb->col >= 0)
            ind = pb->col;
        else if(pb->aoff)
        {
            cwp->dotLine = pb->lp;
            cwp->dotOffset = pb->aoff;
            ind = getwcol(cwp);
        }
        else
            ind = getLineIndentCol(cwp,pb->lp) + ps.width;
    }
    else if(ps.cont >= 0)
        ind = ps.cont;
    else
    {
        ind = ps.next;
        if((follow = getPyLineType(ss,&type)) != 0)
        {
            /* find the nearest block this can go with */
            best = -1;
            for(ii=0 ; ii<ps.blkNo ; ii++)
                if((ps.blkType[ii] & follow) && ((why == INDENT_NEW) || (ps.blkCol[ii] <= cind)))
                    best = ps.blkCol[ii];
            if((why == INDENT_TAB) && (best == cind))
            {
                /* move out to the next one */
                best = -1;
                for(ii=0 ; ii<ps.blkNo ; ii++)
                    if((ps.blkType[ii] & follow) && (ps.blkCol[ii] < cind))
                        best = ps.blkCol[ii];
            }
            if((why == INDENT_TAB) && (best < 0))
                for(ii=0 ; ii<ps.blkNo ; ii++)
                    if(ps.blkType[ii] & follow)
                        best = ps.blkCol[ii];
            if(best >= 0)
                ind = best;
            else if(why == INDENT_TYPED)
                ind = cind;
        }
        else if(why == INDENT_TYPED)
            ind = cind;
        else if((why == INDENT_TAB) && (cind > 0) && (cind <= ind))
        {
            for(ind=0,ii=0 ; (ii<ps.blkNo) && (ps.blkCol[ii] < cind) ; ii++)
                ind = ps.blkCol[ii];
        }
    }
    cwp->dotLine = lp;
    cwp->dotOffset = (off < coff) ? coff:off;
    if((ind == cind) || ((why == INDENT_TYPED) && ((ps.brkNo) ? (*ss != ps.brk[ps.brkNo-1].type):(ps.cont >= 0))))
        return meTRUE;
    return meLineSetIndent(coff,ind,1);
}

/* do C indent, returns -ve if failed (god knows how) the indent on success. */
int
doCindent(meHilight *indentDef, int why, int *inComment)
{
    meUByte close[mlsMAX_DELIM+3];
    meWindow *cwp=frameCur->windowCur;
    meLine *oldlp;
    int   ind=1, curOff, curInd, curPos, cc, ii, inText;
    int   addInd=0, comInd=3, onBrace=0;
    long  lineno;

    if(mlsGetTypes(cwp->buffer))
    {
        mlsCount++;
        mlsKeep = 1;
        if(mlsGetOpen(cwp->buffer,cwp->dotLine,close,mlsMAX_LINES) != NULL)
        {
            mlsKeep = 0;
            *inComment = 0;
            return mlsIndentLine(why,(cwp->dotOffset > 0));
        }
        mlsNone = !mlsSeen;
    }
    /* save the original cursor position */
    oldlp = cwp->dotLine;
    lineno = cwp->dotLineNo;
    if((cbkBuff != cwp->buffer) || (cbkEdit != lineEditCount) || (cbkIndent != cwp->buffer->indent) ||
       (cbkFlags != meIndentGetFlags(indentDef)) || (cbkTypes != mlsTypes))
    {
        cbkNo = 0;
        cbkBuff = cwp->buffer;
        cbkEdit = lineEditCount;
        cbkIndent = cwp->buffer->indent;
        cbkFlags = meIndentGetFlags(indentDef);
        cbkTypes = mlsTypes;
    }
    else
        cbkTrim(lineno);
    cbkOn = 1;
    curPos = cwp->dotOffset;
    inText = (curPos > 0);
    cwp->dotOffset = 0;
    cc = gotoFrstNonWhite();
    curOff = cwp->dotOffset;
    curInd = getwcol(cwp);
    /* change the current position to the indent position if to the left */
    if(curPos < curOff)
        curPos = curOff;
    if(isAlpha(cc))
    {
        if((cc == 'c') &&
           !meStrncmp(cwp->dotLine->text+cwp->dotOffset,"case",4) &&
           !isAlpha(cwp->dotLine->text[cwp->dotOffset+4]))
            addInd += meIndentGetCaseIndent(indentDef,cwp->buffer);
        else if((cc == 'e') &&
                !meStrncmp(cwp->dotLine->text+cwp->dotOffset,"else",4) &&
                (!isAlpha(cwp->dotLine->text[cwp->dotOffset+4]) ||
                 (cwp->dotLine->text[cwp->dotOffset+4] == '{')))
            onBrace = 2;
        else if((cc == 'd') &&
                !meStrncmp(cwp->dotLine->text+cwp->dotOffset,"default",7) &&
                !isWord(cwp->dotLine->text[cwp->dotOffset+7]))
            addInd += meIndentGetCaseIndent(indentDef,cwp->buffer);
        else if((cc == 'p') &&
                ((ii=7,!meStrncmp(cwp->dotLine->text+cwp->dotOffset,"private",ii)) ||
                 (ii=6,!meStrncmp(cwp->dotLine->text+cwp->dotOffset,"public",ii)) ||
                 (ii=9,!meStrncmp(cwp->dotLine->text+cwp->dotOffset,"protected",ii))) &&
                !isAlpha(cwp->dotLine->text[cwp->dotOffset+ii]))
        {
            ii += cwp->dotOffset;
            while(((cc = meLineGetChar(cwp->dotLine,ii++)) == ' ') || (cc == '\t'))
                ;
            /* Special test for private/public/protected with a trailing
             * keyword such as "public slots:" as used in Qt */
            if (isWord (cc))
            {
                /* Consume the word */
                while(isWord (cc))
                    cc = meLineGetChar(cwp->dotLine,ii++);
                /* Consume any trailing white space */
                while ((cc == ' ') || (cc == '\t'))
                    cc = meLineGetChar(cwp->dotLine,ii++);
            }
            if(cc == ':')
                addInd -= meIndentGetStatementIndent(indentDef,cwp->buffer);
        }
        else
        {
            /* check to see if its a lable */
            ii = curOff;
            do
                cc = meLineGetChar(cwp->dotLine,++ii);
            while(isAlphaNum(cc) || (cc == '_'));

            while((cc == ' ') || (cc == '\t'))
                cc = meLineGetChar(cwp->dotLine,++ii);

            if(cc == ':')
            {
                cc = meLineGetChar(cwp->dotLine,++ii);
                if(isSpace(cc) && ((addInd = meIndentGetLabelIndent(indentDef,cwp->buffer)) < -65535))
                    ind = 0;
            }
        }
    }
    else if((cc == '#') && !(meIndentGetFlags(indentDef) & HICJSCRIPT))
    {
        *inComment = 0;
        ind = 0;
    }
    else if(cc == '*')
    {
        comInd = 1;
        if((cc=meLineGetChar(cwp->dotLine,cwp->dotOffset+1)) == '*')
        {
            if(meLineGetChar(cwp->dotLine,cwp->dotOffset+2) == '*')
                goto use_prev_line;
            comInd = 0;
        }
        else if(cc == '/')
        {
use_prev_line:
            cwp->dotLine = meLineGetPrev(cwp->dotLine);
            cwp->dotOffset = 0;
            if(((cc=gotoFrstNonWhite()) == '*') &&
               (meLineGetChar(cwp->dotLine,cwp->dotOffset+1) == '*'))
            {
                if(meLineGetChar(cwp->dotLine,cwp->dotOffset+2) == '*')
                    goto use_contcomm;
                comInd = 0;
            }
            else if(cc == '/')
            {
use_contcomm:
                if((meLineGetChar(cwp->dotLine,cwp->dotOffset+1) == '*') &&
                   (meIndentGetCommentContinue(indentDef) != NULL) &&
                   (meIndentGetCommentContinue(indentDef)[0] == '*') &&
                   (meIndentGetCommentContinue(indentDef)[1] == '*'))
                    comInd = 0;
            }
            cwp->dotLine = oldlp;
            cwp->dotOffset = curOff;
        }
    }
    /* This case is a little strange. The comment restyle for C++ comments
     * aligns comments on-top other in a column when placed at the end of a
     * statement line. i.e.
     *
     * >    statement;                   // blah blah blah blah
     * >                                 // more blah blah blah
     *
     * We want to preserve the alignment of the C++ comment if we find them
     * stacked like this. If this lines start position exactly matches the
     * previous line then we say that the comment position is correct. If the
     * comment is in a different column then we assume it is supposed to be
     * aligned with the statement. i.e
     *
     * >    statement;                   // blah blah blah blah
     * >                                 // more blah blah blah
     * >    // Statement aligned comment.
     *
     * So restyling the above should not change the position of the comments.
     */
    else if ((cc == '/') &&
             (((ii=meLineGetChar(cwp->dotLine,cwp->dotOffset+1)) == '/') ||
              (ii == '*')))
    {
        /* We are in a C++ comment, check the previous line to see if this
         * comments is aligned with the previous line, if it is then we must
         * keep the same alignment. */
        cwp->dotLine = meLineGetPrev(cwp->dotLine);
        cwp->dotOffset = 0;
        if(setccol(cwp,curInd))             /* Move to position on prev line */
        {
            /* Checkout the character. Note that we check the previous
             * character to ensure that this is not some sort of block
             * comment which tend to mess things up. */
            if (((cwp->dotOffset == 0) ||
                 (meLineGetChar(cwp->dotLine,cwp->dotOffset-1) != '/')) &&
                (meLineGetChar(cwp->dotLine,cwp->dotOffset+0) == '/') &&
                (meLineGetChar(cwp->dotLine,cwp->dotOffset+1) == ii))
            {
                /* Matched our position with the current position, use this as the indent. */
                if(meIndentGetFlags(indentDef) & HICJSCRIPT)
                {
                    cbkOn = 0;
                    cwp->dotLine = oldlp;
                    cwp->dotLineNo = lineno;
                    cwp->dotOffset = curPos;
                    return meTRUE;
                }
                cwp->dotLineNo = lineno-1;
                if((ii = getCoffset(indentDef,onBrace,inComment)) < 0)
                    ii = 0;
                addInd = curInd - ii;
                if (addInd < 0)
                    /* Correct bad return ! */
                    addInd = 0;
            }
        }
        cwp->dotLine = oldlp;
        cwp->dotLineNo = lineno;
        cwp->dotOffset = curOff;
    }
    else if(cc == '{')
    {
        addInd += meIndentGetBraceIndent(indentDef,cwp->buffer) - meIndentGetStatementIndent(indentDef,cwp->buffer);
        onBrace = -1;
    }
    else if(cc == '}')
    {
        addInd -= meIndentGetBraceStatementIndent(indentDef,cwp->buffer);
        onBrace = 1;
    }
    else if((cc == ':') &&
            (meLineGetChar(cwp->dotLine,cwp->dotOffset+1) != ':'))
    {
        /* C++ ':' starting the next line. Indent the current line
         * temporarily. Found in statements such as:-
         *
         * @ AnalogClock::AnalogClock( QWidget *parent, const char *name )
         *       : QWidget( parent, name )
         *   {
         *       ...
         *   }
         */
        addInd += meIndentGetContinueIndent(indentDef,cwp->buffer);
    }
    if(meIndentGetFlags(indentDef) & HICJSCRIPT)
    {
        ind = getJsOffset(indentDef,inComment);
        if(*inComment)
            ind += comInd;
        else if(ind < 0)
        {
            /* in a template string */
            cbkOn = 0;
            cwp->dotLine = oldlp;
            cwp->dotLineNo = lineno;
            cwp->dotOffset = curPos;
            return mlsIndentLine(why,inText);
        }
    }
    else if(ind)
    {
        ii = getCoffset(indentDef,onBrace,inComment);
        ind = (ii < 0) ? 0:ii;
        if(*inComment)
            ind += comInd;
        else if(((onBrace < 0) && (ii < 0)) || ((ind += addInd) < 0))
            ind = 0;
    }

    mlsNone = 0;
    mlsKeep = 0;
    cbkOn = 0;
    cwp->dotLine = oldlp;
    cwp->dotLineNo = lineno;
    cwp->dotOffset = curPos;
    if(curInd == ind)
        return meTRUE;
#if MEOPT_EXTENDED
    if(((ii=meIndentGetChangeFunc(indentDef)) > 0) && (execFuncHidden(0,ii,ind-0x80000000) <= 0))
    {
        meUByte *vv;
        if(((vv=getUsrLclCmdVar((meUByte *)"indent",cmdTable[ii]->varList)) != errorm) &&
           (((ind=meAtoi(vv)) < 0) || (ind == curInd)))
            return meTRUE;
    }
#endif
    ii = cbkIsValid();
    ind = meLineSetIndent(curOff,ind,1);
    if(ii)
        cbkKeepAbove(lineno);
    return ind;
}

#endif /* MEOPT_HILIGHT */

int
meAnchorDelete(meBuffer *bp, meInt name)
{
    meAnchor *pp=NULL, *aa=bp->anchorList;
    meLineFlag flag;

    while((aa != NULL) && (meAnchorGetName(aa) != name))
    {
        pp = aa;
        aa = meAnchorGetNext(aa);
    }
    if(aa == NULL)
        return meFALSE;
    /* Remove aa from the anchor list */
    if(pp == NULL)
        bp->anchorList = meAnchorGetNext(aa);
    else
        pp->next = meAnchorGetNext(aa);

    flag = meAnchorGetLineFlag(aa);
    meAssert(aa->line->flag & flag);

    /* see if we can remove the anchor flag from the old line */
    pp = bp->anchorList;
    while(pp != NULL)
    {
        if((pp->line == aa->line) && (meAnchorGetLineFlag(pp) == flag))
            break;
        pp = meAnchorGetNext(pp);
    }
    if(pp == NULL)
        aa->line->flag ^= flag;
    meFree(aa);
    return meTRUE;
}

int
meAnchorGet(meBuffer *bp, meInt name)
{
    meAnchor *p = bp->anchorList;

    while(p != NULL)
    {
        if(p->name == name)
        {
            /* found the mark - do the buisness */
            register meLine *plp=p->line, *blp;
            register meInt bln;
#if MEOPT_NARROW
try_again:
#endif
            blp = bp->baseLine;
            if((bp->dotOffset = p->offs) > meLineGetLength(plp))
                bp->dotOffset = meLineGetLength(plp);
            bln = bp->lineCount;
            if(p->frwd)
            {
                do {
                    if((blp = meLineGetNext(blp)) == plp)
                    {
                        bp->dotLine = blp;
                        bp->dotLineNo = bp->lineCount-bln;
                        p->frwd = (bln > bp->dotLineNo);
                        return meTRUE;
                    }
                } while(--bln >= 0);
            }
            else
            {
                do {
                    if(blp == plp)
                    {
                        bp->dotLine = blp;
                        bp->dotLineNo = bln;
                        p->frwd = (bln < (bp->lineCount>>1));
                        return meTRUE;
                    }
                    blp = meLineGetPrev(blp);
                } while(--bln >= 0);
            }
            /* Okay, we failed to find the mark so only chance now is
             * the mark is in a narrow
             */
#if MEOPT_NARROW
            {
                meNarrow *nrrw=bp->narrow;

                while(nrrw != NULL)
                {
                    blp = nrrw->slp;
                    for (;;)
                    {
                        if(blp == plp)
                        {
                            /* We've found the mark in this narrow, remove the
                             * narrow and try again */
                            meBufferRemoveNarrow(bp,nrrw,NULL,0);
                            goto try_again;
                        }
                        if(blp == nrrw->elp)
                            break;
                        blp = meLineGetNext(blp);
                    }
                    nrrw = nrrw->next;
                }
            }
#endif
            break;
        }
        p = p->next;
    }
    /* Failed to find mark - set to the end of file */
    bp->dotLineNo = bp->lineCount;
    bp->dotLine = bp->baseLine;
    bp->dotOffset = 0;
    return meFALSE;
}

int
meAnchorSet(meBuffer *bp, meInt name, meLine *lp, meInt lineNo, meUShort off, int silent)
{
    meAnchor *p = bp->anchorList;

    while((p != NULL) && (p->name != name))
        p = p->next;

    if(p == NULL)
    {
        if((p = (meAnchor*) meMalloc(sizeof(meAnchor))) == NULL)
            return meFALSE;
        p->next = bp->anchorList;
        bp->anchorList = p;
    }
    else
    {
        /* see if we can remove the anchor flag from the old line */
        if(p->line != lp)
        {
            meAnchor *q = bp->anchorList;
            meLineFlag flag = meAnchorGetLineFlag(p);

            meAssert(p->line->flag & flag);
            while(q != NULL)
            {
                if((q != p) && (q->line == p->line) && (meAnchorGetLineFlag(q) == flag))
                    break;
                q = q->next;
            }
            if(q == NULL)
                p->line->flag ^= flag;
        }
        if(!silent)
            mlwrite(MWCLEXEC,(meUByte *)"[overwriting existing mark]");
    }
    p->name = name;
    p->line = lp;
    p->offs = off;
    p->frwd = (lineNo < (bp->lineCount>>1));
    /* mark the line as having an anchor */
    lp->flag |= meAnchorGetLineFlag(p);
    return meTRUE;
}

int
setAlphaMark(int f, int n)
{
    /*
     * Place a mark at the current offset within the buffer. This involves
     * searching down the mark list and tacking a new mark list element on
     * the end.
     */
    meWindow *cwp;
    meInt cc;

    if((cc = mlCharReply((meUByte *)"Place mark: ",mlCR_QUIT_ON_USER,NULL,NULL)) == -2)
        cc = mlCharReply((meUByte *)"Place mark: ",mlCR_ALPHANUM_CHAR,NULL,NULL);

    if(cc < 0)
        return ctrlg(meFALSE,1);

    cwp = frameCur->windowCur;
    return meAnchorSet(cwp->buffer,cc,cwp->dotLine,cwp->dotLineNo,cwp->dotOffset,0);
}

int
gotoAlphaMark(int f, int n)
{
    /*
     * Return to an alphabetic mark (ie make the current line and the
     * current offset equal to the line and offset stored in the mark
     * element with the required name).
     */
    meWindow *cwp=frameCur->windowCur;
    meInt cc;

    if(n == 0)
    {
        meAnchor *p = cwp->buffer->anchorList;
        meUByte  *s = resultStr;

        while(p != NULL)
        {
            if(p->name < 128)
                *s++ = (meUByte) p->name;
            p = p->next;
        }
        *s = '\0';
        return meTRUE;
    }

    if((cc = mlCharReply((meUByte *)"Goto mark: ",mlCR_QUIT_ON_USER,NULL,NULL)) == -2)
        cc = mlCharReply((meUByte *)"Goto mark: ",mlCR_ALPHANUM_CHAR,NULL,NULL);

    if(cc < 0)
        return ctrlg(meFALSE,1);

    if(meAnchorGet(cwp->buffer,cc) <= 0)
    {
        meAnchor *p = cwp->buffer->anchorList;
        meUByte  allmarks[256];	/* record of the marks	*/
        int      ii = 0;

        while(p != NULL)
        {
            if(p->name < 128)
            {
                allmarks[ii++] = ' ';
                allmarks[ii++] = (meUByte) p->name;
            }
            p = p->next;
        }
        if(ii == 0)
            return mlwrite(MWABORT|MWCLEXEC,(meUByte *)"[No marks in buffer]");
        allmarks[ii] = '\0';
        return mlwrite(MWABORT|MWCLEXEC,(meUByte *)"[Marks in buffer:%s]", allmarks);
    }

    /* do the buisness */
    cwp->dotLine = cwp->buffer->dotLine;
    cwp->dotOffset = cwp->buffer->dotOffset;
    cwp->dotLineNo = cwp->buffer->dotLineNo;
    cwp->updateFlags |= WFMOVEL;

    return meTRUE;
}


#ifdef _FILE_SINGLE_CASE
/* make string lower case */
void
makestrlow(meUByte *str)
{
    register meUByte cc, *p=str;

    while((cc=*p) != '\0')
        *p++ = toLower(cc);
}
#endif

int
insFileName(int f, int n)
{
    meUByte *name, *p, cc;
    int s, count=0;

    if(n < 0)
    {
        name = frameCur->windowCur->buffer->name;
        n = 0 - n;
    }
    else if(n > 0)
        name = frameCur->windowCur->buffer->fileName;
    else
        return meTRUE;
    if(name == NULL)
        return ctrlg(meFALSE,1);

    if((s=bufferSetEdit()) > 0)               /* Check we can change the buffer */
    {
        do
        {
            p = name;
            while(((cc = *p++) != 0) && ((s = lineInsertChar(1,cc)) > 0))
                count++;
        } while((s > 0) && (--n > 0));
#if MEOPT_UNDO
        meUndoAddInsChars(count);
#endif
    }
    return s;
}

#if MEOPT_EXTENDED
/* compare-windows. Compare buffers against each other. In no argument is
 * specified then perform a white space insensitive comparison */
int
cmpBuffers(int f, int n)
{
    register meWindow *swp, *wp;
    register meUInt cc;

    swp = NULL;
    wp = frameCur->windowList;
    do {
        if((wp->flags & meWINDOW_NO_CMP) == 0)
        {
            if(swp != NULL)
                break;
            swp = wp;
        }
    } while((wp = wp->next) != NULL);
    if(wp == NULL)
        return mlwrite(MWABORT,(meUByte *)"[Not enough windows to compare]");

    if(n == 0)
    {
        /* Exact match - white space is matched. */
        for(;;)
        {
            wp = swp;
            cc = meWindowGetUni(wp);
            while((wp = wp->next) != NULL)
                if(((wp->flags & meWINDOW_NO_CMP) == 0) &&
                   (meWindowGetUni(wp) != cc))
                    return meFALSE;
            wp = swp;
            cc = meWindowForwardChar(wp,1);
            while((wp = wp->next) != NULL)
                if(((wp->flags & meWINDOW_NO_CMP) == 0) &&
                   (meWindowForwardChar(wp,1) != cc))
                    return meFALSE;
            if(cc == meFALSE)
                break;
        }
    }
    else
    {
        /* Ignore white space */
        for(;;)
        {
            meUByte moreData;
            meUByte winData;
            meUInt  tmpc;

            wp = swp;
            cc = meWindowGetUni(wp);
            if((n & 1) && meUniIsSpace(cc))
                cc = ' ';

            /* Check the current character */
            while((wp = wp->next) != NULL)
            {
                if(((wp->flags & meWINDOW_NO_CMP) == 0) && ((tmpc = meWindowGetUni(wp)) != cc))
                {
                    if(cc == ' ')
                    {
                        if(((n & 1) == 0) || !meUniIsSpace(tmpc))
                            return meFALSE;
                    }
                    else if(((n & 2) == 0) || (meUniCharToLower(cc) != meUniCharToLower(tmpc)))
                        return meFALSE;
                }
            }

            /* Back to the start of the buffers. Advance to the next character
             * in the buffer. if the current character is a space then advance
             * to the next non-white character in the buffer. */
            wp = swp;
            if(((moreData = meWindowForwardChar(wp,1)) > 0) && (cc == ' ') && (n & 1))
            {
                do
                {
                    tmpc = meWindowGetUni(wp);
                    if(!meUniIsSpace(tmpc))
                        break;
                }
                while ((moreData = meWindowForwardChar(wp,1)) > 0);
            }

            /* Advance the rest of the windows. */
            while((wp = wp->next) != NULL)
            {
                if((wp->flags & meWINDOW_NO_CMP) == 0)
                {
                    if(((winData = meWindowForwardChar(wp,1)) > 0) && (cc == ' ') && (n & 1))
                    {
                        do
                        {
                            tmpc = meWindowGetUni(wp);
                            if(!meUniIsSpace(tmpc))
                                break;
                        }
                        while ((winData = meWindowForwardChar(wp,1)) > 0);
                    }
                    if(winData != moreData)
                        return meFALSE;
                }
            }
            if(moreData == meFALSE)
                break;
        }
    }
    return meTRUE;
}
#endif

#if MEOPT_CALLBACK
int
createCallback(int f, int n)
{
    meMacro *mac;
    meUByte buf[meBUF_SIZE_MAX];

    if((mac=userGetMacro(buf,meBUF_SIZE_MAX)) == NULL)
        return meFALSE;
    if(n < 0)
        mac->callback = -1;
    else
    {
        mac->callback = meTimeOffsetNow() + n;
        if(!isTimerExpired(CALLB_TIMER_ID) &&
           (!isTimerSet(CALLB_TIMER_ID) ||
            (meTimerTime[CALLB_TIMER_ID] > mac->callback)))
            timerSet(CALLB_TIMER_ID,mac->callback,n);
    }
    return meTRUE;
}

void
callBackHandler(void)
{
    register meMacro *mac;
    register time_t tim, next;
    register int ii;

    do {
        tim = meTimeOffsetNow();
        next = 0x7fffffff;

        /* Loop through all the macros executing them or getting the time of the next */
        for(ii=CK_MAX ; ii<cmdTableSize ; ii++)
        {
            mac = getMacro(ii);
            if((mac->callback >= 0) && (mac->callback < next))
            {
                if(mac->callback <= tim)
                {
                    mac->callback = -1;
                    /* If the current buffer has an input handler, that macro will
                     * receive the key "callback", this must be bound to this macro,
                     * otherwise the input handler will not know what macro to call
                     */
                    if(frameCur->windowCur->buffer->inputFunc >= 0)
                    {
                        /* binary chop through the key table looking for the character code.
                        ** If found then return the index into the names table.
                        */
                        register meBind *ktp;			/* Keyboard character array */
                        register int     low;			/* Lowest index in table. */
                        register int     hi;			/* Hightest index in table. */
                        register int     mid;			/* Mid value. */
                        register int     status;		/* Status of comparison. */
                        ktp = keytab;
                        hi  = keyTableSize;			/* Set hi water to end of table */
                        low = 0;				/* Set low water to start of table */
                        do
                        {
                            mid = (low + hi) >> 1;		/* Get mid value. */
                            if ((status=(ME_SPECIAL|SKEY_callback)-ktp[mid].code) == 0)
                            {
                                /* Found - return index */
                                ktp[mid].index = ii;
                                break;
                            }
                            else if (status < 0)
                                hi = mid - 1;		/* Discard bottom half */
                            else
                                low = mid + 1;		/* Discard top half */
                        } while (low <= hi);		/* Until converges */
                    }
                    execFuncHidden(ME_SPECIAL|SKEY_callback,ii,0);
                    /* macro could have taken a measurable amount of time to run, so we need to update the current tim and loop through again */
                    next = 0;
                    break;
                }
                next = mac->callback;
            }
        }
    } while(!next);

    if(next != 0x7fffffff)
        timerSet(CALLB_TIMER_ID,next,(meInt) (next-tim));
    else
        timerClearExpired(CALLB_TIMER_ID);
    if(tim & 0x40000000)
        adjustStartTime(tim/1000);
}
#endif

#if MEOPT_MOUSE
/*
 * Mouse intersection values.
 *
 * We set external mouse_pos in here, after working out the intersection
 * with the windows.
 */

#define MITEXT      0                   /* Intersection in the text area */
#define MIMESSAGE   1                   /* Intersection on message line  */
#define MIMODE      2                   /* Intersection on the mode line */
#define MIDIVIDER   3                   /* Intersection on the divider   */
#define MISBSPLIT   4                   /* Intersection with the split   */
#define MISBUP      5                   /* Intersection with up arrow    */
#define MISBUSHAFT  6                   /* Intersection with upper shaft */
#define MISBBOX     7                   /* Intersection with the box     */
#define MISBDSHAFT  8                   /* Intersection with lower shaft */
#define MISBDARROW  9                   /* Intersection with lower arrow */
#define MISBML      10                  /* Intersection on window corner */
#define MIMENU      11                  /* Intersection with the menu    */
#define MICOLUNM2   16                  /* Intersection with 2nd column  */
#define MIREGION    32                  /* Intersection with region      */
#define MIERROR     255                 /* Error value                   */

int
setCursorToMouse(int f, int n)
{
    register meWindow *wp;
    register meLine   *ln;
    int      row, col, ii;
    int      odoto;                     /* Old doto */
    meLine    *odotp;                     /* Old dotp */

    if(!f)
        n = 3;

    /* Handle the message line */
    row = mouse_Y;
    if(row >= frameCur->depth)
    {
        mouse_pos = MIMESSAGE;          /* On the message line */
        return meTRUE;
    }

    /* Handle the menu line */
    if(row < frameCur->menuDepth)
    {
        mouse_pos = MIMENU;
        return meTRUE;
    }

    /* Locate the window associated with the mouse position. */
    col = mouse_X;
    for (wp = frameCur->windowList; wp != NULL; wp = wp->next)
    {
        if (wp->frameRow > row)
            continue;                   /* Above window */
        if ((wp->frameRow + wp->depth) <= row)
            continue;                   /* Below window */
        if (wp->frameColumn > col)
            continue;                   /* Left of window */
        if ((wp->frameColumn + wp->width) > col)
            break;                      /* In the window !! */
    }
    if(wp == NULL)
    {
        mouse_pos = MIERROR;            /* Set bad status */
        return meFALSE;                 /* Fail */
    }

    if(wp != frameCur->windowCur)       /* Current window ?? */
    {
        if((n & 0x01) == 0)
        {
            mouse_pos = MIERROR;        /* Set bad status */
            return meTRUE;
        }
        meWindowMakeCurrent(wp);        /* No - make it so */
    }

    /* Handle the divider */
    col -= wp->frameColumn;             /* Normalise the column count */
    if(col >= wp->textWidth)
    {
        /* Iterate down the scroll positions */
        for (ii = 0; ii <= (WCVSBML-WCVSBSPLIT); ii++)
            if (row < wp->vertScrollBarPos[ii])
                break;

        if (col > wp->textWidth) /* Report if in the second column */
            mouse_pos = MICOLUNM2;
        else
            mouse_pos = 0;
        /* Translate to return code */
        if (wp->vertScrollBarMode & WMSCROL)       /* Scroll bar enabled ?? */
            mouse_pos |= MISBSPLIT+ii;  /* Yes - report scroll bar component */
        else if (ii>=(WCVSBML-WCVSBSPLIT))/* On the corner ?? */
            mouse_pos |= MISBML;        /* Yes - report corner */
        else
            mouse_pos |= MIDIVIDER;     /* Report divider */
        return (meTRUE);                  /* Done */
    }

    /* Handle the mode line */
    row -= wp->frameRow;                 /* Normalise the row count */
    if (row >= wp->textDepth)
    {
        mouse_pos = MIMODE;             /* On the mode line */
        return (meTRUE);                  /* And done */
    }

    /* Must be in the text area !! should we move the cursor */
    mouse_pos = MITEXT;
    if((n & 2) == 0)
        return meTRUE;

    /* Work out the new postion of the cursor in the buffer.
     * Save the old position so that we can later check if we
     * have moved. */
    odoto = wp->dotOffset;
    odotp = wp->dotLine;

    ln = wp->dotLine;
    ii = row - (wp->dotLineNo - wp->vertScroll);
    if(ii > 0)
    {
        if(wp->dotLineNo+ii > wp->buffer->lineCount)
            ii = wp->buffer->lineCount - wp->dotLineNo;
        wp->dotLineNo += ii;
        while(ii--)
            ln = meLineGetNext(ln);
    }
    else if(ii < 0)
    {
        wp->dotLineNo += ii;
        while(ii++)
            ln = meLineGetPrev(ln);
    }

    /* Take into account the fact that the buffer might be horizontally
     * scrolled. Change the base column position to take this into
     * account. Note that this is not perfect since if you click on the
     * dollars you get hyperspaed backwards or forwards - but I am not
     * going to try and work this one out now !! - Jon Green 01/03/97 */
    if (wp->dotLine != ln)
        wp->horzScroll = wp->horzScrollRest;      /* Set the line scroll to the window offset */

    /* Compute the new position */
    wp->dotLine = ln;
    col += wp->horzScroll;
    setcwcol(wp,col);

    /* If we have moved then set Window flag to indicate that we have
     * changed cursor position.
     * Check the line first as WFMOVEL does the column as well
     */
    if(wp->dotLine != odotp)
        wp->updateFlags |= WFMOVEL;               /* Moved from line to line */
    else if(wp->dotOffset != odoto)
        wp->updateFlags |= WFMOVEC;               /* Moved from col to col   */

    /* Determine if we are in the selection region. If so then set
     * $mouse_pos to reflect the fact that we are in a region. */
    if((frameCur->windowCur->buffer == wp->buffer) && (selhilight.flags & SELHIL_ACTIVE))
    {
        if ((selhilight.dotLineNo > selhilight.markLineNo) ||
            ((selhilight.dotLineNo == selhilight.markLineNo) &&
             (selhilight.dotOffset>=selhilight.markOffset)))
        {
            /* Point is below mark */
            if (((wp->dotLineNo > selhilight.markLineNo) ||
                 ((wp->dotLineNo == selhilight.markLineNo) &&
                  (wp->dotOffset >= selhilight.markOffset))) &&
                ((wp->dotLineNo < selhilight.dotLineNo) ||
                 ((wp->dotLineNo == selhilight.dotLineNo) &&
                  (wp->dotOffset <= selhilight.dotOffset))))
                mouse_pos |= MIREGION;
        }
        else
        {
            /* Point is above mark */
            if (((wp->dotLineNo > selhilight.dotLineNo) ||
                 ((wp->dotLineNo == selhilight.dotLineNo) &&
                  (wp->dotOffset >= selhilight.dotOffset))) &&
                ((wp->dotLineNo < selhilight.markLineNo) ||
                 ((wp->dotLineNo == selhilight.markLineNo) &&
                  (wp->dotOffset <= selhilight.markOffset))))
                mouse_pos |= MIREGION;
        }
    }
    return meTRUE;
}
#endif
