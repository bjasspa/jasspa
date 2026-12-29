/* -*- c -*-
 *
 * JASSPA MicroEmacs - www.jasspa.com
 * buffer.c - Buffer operations.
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
 * Synopsis:    Buffer operations.
 * Authors:     Unknown, Jon Green & Steven Phillips
 * Description:
 *     Buffer management.
 *     Some of the functions are internal, and some are actually attached to user
 *     keys. Like everyone else, they set hints for the display system.
 */

#define __BUFFERC                       /* Define filename */

#include "emain.h"
#include "efunc.h"
#include "esearch.h"

int
getBufferName(meUByte *prompt, int opt, int defH, meUByte *buf)
{
    /* Only setup the history to a specific buffer if we're
     * told to and we're not running a macro
     */
    if(defH && (clexec != meTRUE))
    {
        register meBuffer *bp=frameCur->windowCur->buffer;
        if(defH != 1)
        {
            bp = replacebuffer(bp);
            defH = 1;
        }
        addHistory(MLBUFFER,bp->name,meFALSE);
    }
    return meGetString(prompt,opt|MLBUFFERCASE,defH,buf,meBUF_SIZE_MAX);
}

#if MEOPT_MAJORMODE
static meUByte       fileCidCount;
static meUByte     **fileCidRegex;
static meMajorMode **fileCidMjrMd;
static meUShort     *fileCidFlags;
static meMajorMode  *mmDefault;
static meMajorMode  *mmBinary;
static meMajorMode  *mmRbin;
static meUByte       mmDefaultId[] = "default";
static meUByte       mmBinaryId[] = "binary";
static meUByte       mmRbinId[] = "rbin";

/*
 * assignMajorMode.
 * Given a buffer and a major-mode:
 * - Check the mode is define, if not load.
 * - If matched via extension and mode has ftest then test and return result if not a definite match.
 * - Assign f/b/e & d hooks associated with the mode.
 */
static int
assignMajorMode(meBuffer *bp, meMajorMode *mm, int tstF)
{
    /* the hook must be a macro so must have ID > 0 */
    if(mm->fhook <= 0)
    {
        meUByte buff[meMAJORMODE_ID_SIZE+6];
        memcpy(buff,"fhook-",6);
        meStrcpy(buff+6,mm->id);
        if((mm->fhook = decode_fncname(buff,1)) <= 0)
        {
            meUByte fn[meBUF_SIZE_MAX];
        
            buff[4] = 'h';
            buff[5] = 'k';
            if(!fileLookup(buff+4,extMacroCnt,extMacroLst,meFL_CHECKPATH|meFL_USESRCHPATH,fn))
                return mlwrite(MWABORT|MWWAIT,(meUByte *)"Failed to find major-mode file [%s]",buff+4);
            execFile(fn,0,1);
            buff[4] = 'k';
            buff[5] = '-';
            if((mm->fhook = decode_fncname(buff,1)) <= 0)
                return mlwrite(MWABORT|MWWAIT,(meUByte *)"Major-mode file [%s] failed to define fhook-%s",fn,buff+6);
        }
        buff[0] = 'b';
        mm->bhook = decode_fncname(buff,1);
        buff[0] = 'e';
        mm->ehook = decode_fncname(buff,1);
        buff[0] = 'd';
        mm->dhook = decode_fncname(buff,1);
        buff[0] = 'f';
        buff[1] = 't';
        buff[2] = 'e';
        buff[3] = 's';
        buff[4] = 't';
        mm->ftest = decode_fncname(buff,1);
    }
    if(tstF && (mm->ftest > 0))
    {
        meUByte *vv;
        int rr;
        if(!execBufferFunc(bp,mm->ftest,0,1))
            return -1;
        if(((vv=getUsrLclCmdVar((meUByte *)"result",cmdTable[mm->ftest]->varList)) != errorm) && ((rr=meAtoi(vv)) < 100))
            return (rr <= 0) ? -1:rr;
    }
    if(bp->ehook >= 0)
        execBufferFunc(bp,bp->ehook,0,1);
    bp->majorMode = mm;
    bp->fhook = mm->fhook;
    bp->bhook = mm->bhook;
    bp->ehook = mm->ehook;
    bp->dhook = mm->dhook;
    return 0;
}

/* Check extent.
   Check the extent string for the filename extent. */
static int
checkExtent(meUByte *filename, int len, meUByte *sptr)
{
    meUByte cs, ce, *fe;
    int extLen;
    
    if(sptr == NULL)
        return 0 ;              /* Exit - fail */
    fe = filename + len;
    /*---       Run through the list, checking the extents as we go. */
    for(;;)
    {
        for(;;)
        {
            if((cs=*sptr) == '\0')
                return 0;
            if(cs != ' ')
                break;
            sptr++;
        }
        extLen = 1;
        while(((ce=sptr[extLen]) != '\0') && (ce != ' '))
            extLen++;
        /* Always ignore case as extsions are never case sensitive in file type IDing */
        if((extLen > 1) && ((cs == '/') || (cs == '^')))
        {
            sptr++;
            extLen--;
            if((extLen <= len) && ((cs == '^') || (extLen == len)) && !meStrnicmp(sptr,filename,extLen))
                return 1;
        }
        else if((extLen <= len) && !meStrnicmp(sptr,fe-extLen,extLen))
            return 1;
        if(ce == '\0')
            return 0;
        sptr += extLen+1;
    }
}

/* Return the length of the buffer name to use with checkExtent */
static int
getExtentNameLen(meBuffer *bp)
{
    meUByte *bn, *sp;
    int ii, ll, bnll;
    
    /* Find the length of the string to pass into check_extension.
     * Check if its name has a <?> and/or a backup ~, if so reduce
     * the length so '<?>' & '~'s not inc. */
    sp = bp->name;
    ll = (int) meStrlen(sp);
    if((sp[ll-1] == '>') && (bp->fileName != NULL) && ((bn = getFileBaseName(bp->fileName)) != NULL) &&
       ((bnll = (int) meStrlen(bn)) > 0) && (ll > bnll) && (sp[bnll] == '<')  && !meStrncmp(sp,bn,bnll))
        ll = bnll;
    if(sp[ll-1] == '~')
        ll--;
    if(ll)
    {
        meUByte cc = sp[ll-1];
        if(cc == '~')
        {
            ll--;
            if((ll > 2) && (sp[ll-1] == '~') && (sp[ll-2] == '.'))
                ll -= 2;
        }
        else if(isDigit(cc))
        {
            ii = ll-2;
            while(ii > 0)
            {
                cc = sp[ii--];
                if(!isDigit(cc))
                {
                    if((cc == '~') && (sp[ii] == '.'))
                        ll = ii;
                    break;
                }
            }
        }
    }
    return ll;
}

/*
 * findBufferContext - buffer context hook identification.
 *
 * Search for buffer context hook information this informs MicroEmacs
 * at the last knockings what buffer hook it should be using. This
 * over-rides the file extension buffer hook which is used as a
 * fall-back.
 *
 * The first line is searched for magic strings embedded in the text
 * performing a case insensitive search for a magic string as defined
 * by add-magic-hook. This is higher priority than the file extension, but
 * lower priority than than the explit mode string.
 *
 * Search for information on the first non-blank line of the form
 * "-*- name -*-" or "-*- mode: name -*-" in much the same way as
 * GNU Emacs. There are so many files in Linux with these attributes
 * we may as well use them.
 */
#if MEOPT_IPIPES && MEOPT_SOCKET
/* Returns true when an ipipe-find-file buffer has enough lines for setBufferContext: the first non-blank line and the most
 * lines a magic string is matched over, all complete, a last line with no line end may continue */
int
setBufferContextReady(meBuffer *bp)
{
    meLine *lp, *elp=bp->baseLine;
    meUByte *pp, cc;
    int ii, nn=1;
    
    if(!(bp->intFlag & BIFFILE) || meModeTest(bp->mode,MDBINARY) || meModeTest(bp->mode,MDRBIN) || (fileCidCount == 0))
        return 1;
    for(ii=0 ; ii<fileCidCount ; ii++)
        if((fileCidFlags[ii] & 0x000ff) > nn)
            nn = fileCidFlags[ii] & 0x000ff;
    if(((lp = meLineGetPrev(elp)) != elp) && (lp->flag & meLINE_NOEOL))
        elp = lp;
    for(lp=meLineGetNext(bp->baseLine) ; lp != elp ; lp=meLineGetNext(lp))
    {
        pp = lp->text;
        while(((cc = *pp++) != '\0') && isSpace(cc))
            ;
        if(cc != '\0')
            break;
    }
    for( ; (lp != elp) && (nn > 0) ; lp=meLineGetNext(lp))
        nn--;
    return (nn == 0);
}
#endif

void
setBufferContext(meBuffer *bp)
{
    meLine *lp, *tlp;
    meMajorMode *mm=NULL;
    int ii, ms=0, ml=0;
    
#if MEOPT_COLOR
    /* First setup the global scheme - this can be missed by buffers loaded with -c */
    bp->scheme = globScheme;
#endif
    
    /* Search the buffer for alternative hook information */
    if ((bp->intFlag & BIFFILE) && !meModeTest(bp->mode,MDBINARY) &&
        !meModeTest(bp->mode,MDRBIN) && ((bp->fileFlag & meBFFLAG_DIR) == 0) &&
        ((ii = fileCidCount) > 0))
    {
        meUByte *pp, cc;
        int nn, gg, si, ll;
        
        /* search for the first non-blank line */
        lp = meLineGetNext(bp->baseLine);
        while(lp != bp->baseLine)
        {
            pp = lp->text;
            while(((cc = *pp++) != '\0') && isSpace(cc))
                ;
            if(cc != '\0')
            {
                ii--;
                do
                {
                    if(meRegexComp(&meRegexStrCmp,fileCidRegex[ii],(fileCidFlags[ii] & 0x08000) ? meREGEX_ICASE:0) == meREGEX_OKAY)
                    {
                        nn = (fileCidFlags[ii] & 0x000ff);
                        tlp = lp;
                        do {
                            if(meRegexMatch(&meRegexStrCmp,meLineGetText(tlp),meLineGetLength(tlp),0,meLineGetLength(tlp),0))
                            {
                                if(((mm = fileCidMjrMd[ii]) == NULL) &&
                                   ((gg=(fileCidFlags[ii] & 0x00f00) >> 8),((si=meRegexStrCmp.group[gg].start) >= 0)) &&
                                   ((ll = meRegexStrCmp.group[gg].end - si) > 0) && (ll < meMAJORMODE_ID_SIZE))
                                {
                                    meIFuncSSI cmpF=(fileCidFlags[ii] & 0x08000) ? meStrnicmp:(meIFuncSSI) memcmp;
                                    if(gg)
                                        si += meRegexStrCmp.group[0].start;
                                    pp = meLineGetText(tlp) + si;
                                    mm = majorModeHead;
                                    while((mm != NULL) && ((mm->cidLabelLen != ll) || cmpF((mm->cidLabel != NULL) ? mm->cidLabel:mm->id,pp,ll)))
                                        mm = mm->next;
                                }
                                if(mm != NULL)
                                {
                                    /* loading the mode can run macros which reuse meRegexStrCmp, so on failure move on to the next magic string */
                                    si = meRegexStrCmp.group[0].start;
                                    ll = meRegexStrCmp.group[0].end - si;
                                    if(assignMajorMode(bp,mm,0) == 0)
                                    {
                                        ms = si;
                                        ml = ll;
                                        ii = 0;
                                    }
                                    else
                                        mm = NULL;
                                    break;
                                }
                            }
                        } while((--nn > 0) && ((tlp=meLineGetNext(tlp)) != bp->baseLine));
                    }
                } while((mm == NULL) && (--ii >= 0));
                break;
            }
            lp = meLineGetNext(lp);
        }
    }
    if(mm == NULL)
    {
        meMajorMode *bmm=NULL;
        /* Do file hooks */
        if(meModeTest(bp->mode,MDBINARY))
            bmm = mmBinary;
        else if(meModeTest(bp->mode,MDRBIN))
            bmm = mmRbin;
        else
        {
            meUByte *sp;
            int ll, bmms=0, pmmc=0;
            
            sp = bp->name;
            ll = getExtentNameLen(bp);
            mm = majorModeHead;
            while(mm != NULL)
            {
                if((mm->extList != NULL) && checkExtent(sp,ll,mm->extList) &&
                   ((ii=assignMajorMode(bp,mm,1)) >= 0))
                {
                    if(ii == 0)
                        break;
                    if((bmm == NULL) || (ii > bmms))
                    {
                        bmm = mm;
                        bmms = ii;
                    }
                    pmmc++;
                }
                mm = mm->next;
            }
            if(mm == NULL)
            {
                if(bmm == NULL)
                    bmm = mmDefault;
                else if(pmmc > 1)
                    mlwrite(0,(meUByte *) "Warning - file name maps to multiple major-modes, use major-mode to change");
            }
        }
        if((mm == NULL) && (bmm != NULL) && (assignMajorMode(bp,bmm,0) == 0))
            mm = bmm;
    }
    if(mm != NULL)
    {
        /* copy the magic string identifier or "" to fhook's #l9 */
        ii = ((bp->intFlag & BIFFILE) || (bp->lineCount > 0)) ? 1:0;
        if(ml)
        {
            if(ml >= meBUF_SIZE_MAX)
                ml = meBUF_SIZE_MAX - 1;
            memcpy(meRegCurr->next->val[9],meLineGetText(tlp)+ms,ml);
            ii |= 2;
        }
        meRegCurr->next->val[9][ml] = '\0';
        execBufferFunc(bp,bp->fhook,meEBF_ARG_GIVEN,ii);
    }
}

int
majorMode(int f, int n)
{
    meMajorMode *mm;
    meUByte id[meMAJORMODE_ID_SIZE], lbl[meMAJORMODE_CIDL_SIZE], extList[meMAJORMODE_EXTL_SIZE], name[128], cidr[256];
    int cidl;

    if(!f)
    {
        meBuffer *bp=frameCur->windowCur->buffer;
        if((mm = bp->majorMode) != NULL)
        {
            addHistory(0,mm->id,meFALSE);
            cidl = 1;
        }
        else
            cidl = 0;
        if(meGetString((meUByte *)"Major-mode",MLLOWER|MLMAJORMODE,cidl,id,meMAJORMODE_ID_SIZE) <= 0)
            return meFALSE;
        if(id[0] == '\0')
        {
            if(mm == NULL)
                return mlwrite(0,(meUByte *) "Current major-mode is default (not defined)");
            if(bp->ehook >= 0)
                execBufferFunc(bp,bp->ehook,0,1);
            bp->majorMode = NULL;
            bp->fhook = -1;
            bp->bhook = -1;
            bp->dhook = -1;
            bp->ehook = -1;
            return meTRUE;
        }
        else if((mm != NULL) && !meStrcmp(id,mm->id))
        {
            f = sprintf((char *) cidr,"Current major-mode is %s",mm->name);
            if(mm->cidLabelLen)
                f += sprintf((char *) cidr+f," (%s)",(mm->cidLabel != NULL) ? mm->cidLabel:mm->id);
            if(meStrchr(mm->id,'-') == NULL)
                sprintf((char *) cidr+f,", defined in hk%s.emf",mm->id);
            return mlwrite(MWSPEC,cidr);
        }
    }
    else if(n == -2)
    {
        /* list the major-modes whose extension list matches the buffer name, highest priority first */
        meBuffer *bp=frameCur->windowCur->buffer;
        int ll=getExtentNameLen(bp), ii, len=1;
        
        resultStr[0] = '\x08';
        for(mm=majorModeHead ; mm != NULL ; mm=mm->next)
        {
            if((mm->extList != NULL) && checkExtent(bp->name,ll,mm->extList) &&
               (len+(ii=(int) meStrlen(mm->id)) < meBUF_SIZE_MAX-2))
            {
                memcpy(resultStr+len,mm->id,ii);
                len += ii;
                resultStr[len++] = '\x08';
            }
        }
        resultStr[len] = '\0';
        return meTRUE;
    }
    else if(n < 0)
    {
        setBufferContext(frameCur->windowCur->buffer);
        return meTRUE;
    }
    else if((meGetString((meUByte *)"Major-mode",MLLOWER|MLMAJORMODE,0,id,32) <= 0) || (id[0] == '\0'))
        return meFALSE;
    if(((n & 2) && (meGetString((meUByte *)"CID label",0,0,lbl,meMAJORMODE_CIDL_SIZE) <= 0)) ||
       ((n & 4) && (meGetString((meUByte *)"Extension list",0,0,extList,meMAJORMODE_EXTL_SIZE) <= 0)) ||
       ((n & 8) && (meGetString((meUByte *)"Name",0,0,name,128) <= 0)) ||
       ((n & 16) && ((meGetString((meUByte *)"CID lines",0,0,cidr,16) <= 0) || ((cidl = meAtoi(cidr)) == 0) ||
                     (cidl < -255) || (cidl > 255) ||
                     (meGetString((meUByte *)"CID regex",0,0,cidr,256) <= 0))))
        return meFALSE;
    if((n & 16) && (cidl < 0))
        cidl = 0x08000 | (0-cidl);
    
    if((n == 16) && (id[0] =='\\') && (id[2] == '\0'))
    {
        /* This is a regex replace based content regex-id, handle separately */
        if(((f = ((int) id[1]) - '0') < 0) || (f > 7))
            return meFALSE;
        cidl |= (f << 8);
        mm = NULL;
    }
    else
    {
        meMajorMode *pmm=NULL;
        mm = majorModeHead;
        while((mm != NULL) && meStrcmp(mm->id,id))
            mm = (pmm = mm)->next;
        if(mm == NULL)
        {
            if((f == 0) || ((n & 1) == 0))
                return mlwrite(MWABORT,(meUByte *) "[Error: Major-mode \"%s\" not defined]",id);
            f = (int) meStrlen(id);
            if((mm = (meMajorMode*) meMalloc(((size_t) (&(((meMajorMode *) 0)->id[1])))+f)) == NULL)
                return meFALSE;
            /* add to the head as newer modes have higher priority */
            mm->next = majorModeHead;
            mm->cidLabel = NULL;
            mm->extList = NULL;
            mm->name = NULL;
            mm->fhook = 0;
            memcpy(mm->id,id,f+1);
            majorModeHead = mm;
            if(f == 5)
            {
                if((mmRbin == NULL) && !memcmp(id,mmRbinId,5))
                    mmRbin = mm;
            }
            else if(f == 6)
            {
                if((mmBinary == NULL) && !memcmp(id,mmBinaryId,6))
                    mmBinary = mm;
            }
            else if((f == 7) && (mmDefault == NULL) && !memcmp(id,mmDefaultId,7))
                mmDefault = mm;
            mm->cidLabelLen = ((n & 2) == 0) ? f:0;
            if((n & 4) == 0)
            {
                extList[0] = '.';
                memcpy(extList+1,id,f+1);
                n |= 4;
            }
            if((n & 8) == 0)
            {
                meUByte cc,*dd=name,*ss=((n & 2) && (lbl[0] != '\0')) ? lbl:id;
                cc = *ss;
                *dd++ = toUpper(cc);
                if((meStrchr(ss,'a') != NULL) || (meStrchr(ss,'e') != NULL) || (meStrchr(ss,'i') != NULL) || (meStrchr(ss,'o') != NULL) || (meStrchr(ss,'u') != NULL))
                    meStrcpy(dd,ss+1);
                else
                {
                    while((cc=*++ss) != '\0')
                        *dd++ = toUpper(cc);
                    *dd = '\0';
                }
                n |= 8;
            }
        }
        else if(f == 0)
        {
            meBuffer *bp=frameCur->windowCur->buffer;
            if(assignMajorMode(bp,mm,0) != 0)
                return meFALSE;
            meRegCurr->next->val[9][0] = '\0';
            /* When run manually the insert-template flag is determined by whether the buffer is empty and unedited */
            return execBufferFunc(bp,bp->fhook,meEBF_ARG_GIVEN,(bp->lineCount || meModeTest(bp->mode,MDEDIT)) ? 1:0);
        }
        else if(n == 0)
        {
            if(mm->fhook > 0)
                n = 3 + ((mm->ftest > 0) ? 4:0) + ((mm->bhook > 0) ? 8:0) + ((mm->ehook > 0) ? 16:0) + ((mm->dhook > 0) ? 32:0);
            else if(mm->fhook < 0)
                n = 1;
            sprintf((char *) resultStr,"\x08%s\x08%d\x08%s\x08%s\x08%s\x08",mm->id,n,(mm->cidLabelLen == 0) ? "":(char *) ((mm->cidLabel != NULL) ? mm->cidLabel:mm->id),(mm->extList != NULL) ? (char *) mm->extList:"",(mm->name != NULL) ? (char *) mm->name:"");
            return meTRUE;
        }
        else if((n & 1) && (pmm != NULL))
        {
            /* push this back to the head so it takes priority */
            pmm->next = mm->next;
            mm->next = majorModeHead;
            majorModeHead = mm;
        }
    }
    if(n & 2)
    {
        if(((lbl[0] != '\0') || (mm->cidLabelLen > 0)) &&
           ((lbl[0] == '\0') || (mm->cidLabelLen == 0) || meStrcmp((mm->cidLabel != NULL) ? mm->cidLabel:mm->id,lbl)))
        {
            if(mm->cidLabel != NULL)
            {
                meFree(mm->cidLabel);
                mm->cidLabel = NULL;
            }
            if(lbl[0] != '\0')
            {
                if(meStrcmp(mm->id,lbl) && ((mm->cidLabel = meStrdup(lbl)) == NULL))
                   return meFALSE;
                mm->cidLabelLen = (meUByte) meStrlen(lbl);
            }
            else
                mm->cidLabelLen = 0;
            mm->fhook = 0;
        }
    }
    if(n & 4)
    {
        if((mm->extList != NULL) && ((extList[0] == '\0') || meStrcmp(mm->extList,extList)))
        {
            meFree(mm->extList);
            mm->extList = NULL;
        }
        if((mm->extList == NULL) && (extList[0] != '\0') && ((mm->extList = meStrdup(extList)) == NULL))
            return meFALSE;
    }
    if(n & 8)
    {
        if((mm->name != NULL) && ((name[0] == '\0') || meStrcmp(mm->name,name)))
        {
            meFree(mm->name);
            mm->name = NULL;
        }
        if((mm->name == NULL) && (name[0] != '\0') && ((mm->name = meStrdup(name)) == NULL))
            return meFALSE;
    }
    if(n & 16)
    {
        f = fileCidCount;
        while((--f >= 0) && meStrcmp(fileCidRegex[f],cidr))
            ;
        if(f < 0)
        {
            if((((f=fileCidCount) & 0x07) == 0) &&
               (((fileCidRegex = meRealloc(fileCidRegex,(f+8)*sizeof(meUByte *))) == NULL) ||
                ((fileCidMjrMd = meRealloc(fileCidMjrMd,(f+8)*sizeof(meMajorMode *))) == NULL) ||
                ((fileCidFlags = meRealloc(fileCidFlags,(f+8)*sizeof(meUShort))) == NULL)))
            {
                fileCidCount=0;
                return meFALSE;
            }
            if((fileCidRegex[f] = meStrdup(cidr)) == NULL)
                return meFALSE;
            fileCidCount++;
        }
        fileCidMjrMd[f] = mm;
        fileCidFlags[f] = cidl;
    }
    if(n & 1)
    {
        meMacro *mac;
        name[0] = 'h';
        name[1] = 'k';
        meStrcpy(name+2,mm->id);
        while((mac=createMacro(NULL)) != NULL)
        {
            mac->hlp->flag |= meMACRO_FILE;
            mac->fname = meStrdup(name);
        }
    }
    return meTRUE ;
}

#endif

int
swbuffer(meWindow *wp, meBuffer *bp)        /* make buffer BP current */
{
    meWindow *twp ;
    meBuffer *tbp ;
    meInt     dotLineNo=0, markLineNo ;
    meUShort  dotCol, markCol ;
    int       reload=0, ii, rr=meTRUE ;
    
    if(meModeTest(bp->mode,MDNACT) && ((bp->intFlag & BIFNACT) == 0))
    {   
        /* buffer not active yet */
        if(bp->intFlag & BIFFILE)
        {
            /* The buffer is linked to a file, load it in */
            dotLineNo = bp->dotLineNo ;
            dotCol = bp->dotOffset;
            markLineNo = bp->markLineNo ;
            markCol = bp->markOffset;
            bp->dotLineNo = 0 ;
            bp->dotOffset = 0;
            bp->markLineNo = 0 ;
            bp->markOffset = 0;
            /* a failed read still makes the buffer current, only the return reports it */
            rr = readin(bp,bp->fileName);
            /* if this is also the current buffer then we have an out-of-date
             * buffer being reloaded. We must be careful of what hooks we
             * execute and the state stored */
            if((reload = (wp->buffer == bp)) != 0)
            {
                /* the buffer was empty, it now probably isn't and the window
                 * is wrong (dotLine is the base, lineNo is 0). Must correct this
                 * before the call to setBufferContext */
                meAssert(wp->markLine == NULL) ;
                meAssert(wp->dotLineNo == 0) ;
                wp->dotLine = meLineGetNext(bp->baseLine) ;
            }
        }
        meModeClear(bp->mode,MDNACT) ;
#if MEOPT_MAJORMODE
        /* Now set the buffer context (this could be an ipipe and the buffer-ipipe macro could have assign a major-mode */
        if(((bp->intFlag & BIFNOHOOK) == 0) && (bp->majorMode == NULL))
        {
            setBufferContext(bp);
            /* the buffer's fhook could have done some really whacky things like
             * delete the buffer. If it has avoid crashing by checking the buffer
             * is still a buffer! */
            tbp = bheadp ;
            while(tbp != bp)
                if((tbp=tbp->next) == NULL)
                    return meFALSE ;
        }
#endif
    }
    tbp = wp->buffer;
#if MEOPT_MAJORMODE
    /* If this is an out-of-date reload find-file, the call to bclear will
     * have executed the ehook and dhook so do do this now. */
    if((wp == frameCur->windowCur) && !reload && (tbp->ehook >= 0))
    {
        execBufferFunc(tbp,tbp->ehook,0,1);
        if(wp->buffer != tbp)
            return mlwrite(MWABORT|MWWAIT,(meUByte *)"[Error: Buffer ehook has altered windows]");
    }
#endif
    tbp->histNo = ++bufHistNo ;
    tbp->intFlag &= ~BIFNACT ;
    if((--tbp->windowCount == 0) && !reload)
    {
        /* don't do this on a reload as the bclear means the window state is
         * rubbish! */
        storeWindBSet(tbp,wp) ;
    }
    
    /* Switch. reset any scroll */
    wp->buffer = bp;
    wp->horzScrollRest = 0;
    wp->horzScroll = 0;
    wp->updateFlags |= WFMODE|WFMAIN|WFSBOX;
    
    if(wp == frameCur->windowCur)
    {
#if MEOPT_EXTENDED
        if(isWordMask != bp->isWordMask)
        {
            isWordMask = bp->isWordMask;
#if MEOPT_MAGIC
            mereRegexClassChanged() ;
#endif
        }
#endif
        meCursorUpdate();
    }
    if((bp->windowCount++ == 0) || reload)
    {
        /* First use.           */
        restoreWindBSet(wp,bp);
        if(meModeTest(bp->mode,MDPIPE))
        {
            /* if its a piped command we can't rely on the bp markp being correct,
             * reset */
            wp->markLine = NULL;                 /* Invalidate "mark"    */
            wp->markOffset = 0;
            wp->markLineNo = 0;
        }            
        if(dotLineNo > 0)
        {
            if(markLineNo > 0)
            {
                meWindowGotoLine(wp,markLineNo);
                wp->markLine = wp->dotLine;
                wp->markLineNo = wp->dotLineNo;
                /* the columns are char indexes */
                if(markCol > 0)
                {
                    if((ii = meLineCharOffset(wp->markLine,markCol)) < 0)
                        wp->markOffset = meLineGetLength(wp->markLine);
                    else
                        wp->markOffset = (meUShort) ii;
                }
            }
            meWindowGotoLine(wp,dotLineNo);
            if(dotCol > 0)
            {
                if((ii = meLineCharOffset(wp->dotLine,dotCol)) < 0)
                    wp->dotOffset = meLineGetLength(wp->dotLine);
                else
                    wp->dotOffset = (meUShort) ii;
            }
        }
        /* on a reload reset all other windows displaying this buffer to the tob */
        if(reload && (bp->windowCount > 1))
        {
            meFrameLoopBegin();
            twp = loopFrame->windowList;
            while(twp != NULL)
            {
                if((twp != wp) && (twp->buffer == bp)) 
                    restoreWindWSet(twp,wp);
                twp = twp->next;
            }
            meFrameLoopEnd();
        }
    }
    else if(bp != tbp)
    {
        meFrameLoopBegin();
        twp = loopFrame->windowList;                            /* Look for old.        */
        while (twp != NULL)
        {
            if (twp!=wp && twp->buffer==bp) 
            {
                restoreWindWSet(wp,twp);
                break;
            }
            twp = twp->next;
        }
        meFrameLoopBreak(twp!=NULL);
        meFrameLoopEnd() ;
    }
#if MEOPT_IPIPES
    if(meModeTest(bp->mode,MDPIPE) &&
       ((wp == frameCur->windowCur) || (bp->windowCount == 1)))
        ipipeSetSize(wp,bp);
#endif        
#if MEOPT_MAJORMODE
    if((wp == frameCur->windowCur) && (bp->bhook >= 0))
        execBufferFunc(bp,bp->bhook,0,1);
#endif        
    
    if((bp->intFlag & (BIFLOAD|BIFNACT)) == BIFLOAD)
    {
        int ood;
        bp->intFlag &= ~BIFLOAD;
        if((ood = bufferOutOfDate(bp)) > 0)
        {
            update(meTRUE);
            dotLineNo = wp->dotLineNo;
            if(((bp->fileFlag & meBFFLAG_DIR) || (mlyesno((meUByte *)"File changed on disk, reload") > 0)) && (bclear(bp) > 0))
            {
                /* achieve cheekily by calling itself as the bclear make it inactive,
                 * This ensures the re-evaluation of the hooks etc.
                 */
                /* SWP 7/7/98 - If the file did not exist to start with, i.e. new file,
                 * and now it does then we need to set the BIFFILE flag */
                bp->intFlag |= BIFFILE;
                bp->dotLineNo = dotLineNo+1;
                return swbuffer(wp,bp);
            }
        }
        else
            mlwrite(MWCLEXEC,(meUByte *) ((ood == 0) ? "[Old buffer]":"[Old buffer, file has been moved or deleted]"));
    }
    return rr ;
}


static int
HideBuffer(meBuffer *bp, int forceAll)
{
    meBuffer *bp1 ;
    meWindow *wp ;
    
    if(bp->windowCount > 0)
    {
#if MEOPT_FRAME
        meFrame *fc=frameCur ;
        for(frameCur=frameList ; frameCur!=NULL ; frameCur=frameCur->next)
        {
#endif
            for(wp = frameCur->windowList; wp != (meWindow*) NULL; wp = wp->next)
            {
                if(wp->buffer == bp)
                {
#if MEOPT_EXTENDED
                    if(forceAll || ((wp->flags & meWINDOW_LOCK_BUFFER) == 0))
#endif
                    {
                        /* find a replacement buffer */
                        /* if its the same then can't replace so return */
                        if((bp1 = replacebuffer(bp)) == bp)
                        {
                            /* this is true if only *scratch* is left, ensure
                             * the buffer hooks are correctly setup and
                             * executed */
#if MEOPT_MAJORMODE
                            setBufferContext(bp);
#endif
#if MEOPT_FRAME
                            frameCur = fc;
#endif
                            return meFALSE ;
                        }
                        
                        /* the replacement is shown even if its file failed to load */
                        if((swbuffer(wp,bp1) <= 0) && (wp->buffer != bp1))
                        {
#if MEOPT_FRAME
                            frameCur = fc;
#endif
                            return meFALSE;
                        }
                    }
                }
            }
#if MEOPT_FRAME
        }
        frameCur = fc;
#endif
    }
    bp->histNo = 0;
    
    return meTRUE ;
}


/*
 * Attach a buffer to a window. The
 * values of dot and mark come from the buffer
 * if the use count is 0. Otherwise, they come
 * from some other window.
 */
int
findBuffer(int f, int n)
{
    meBuffer *bp, *cbp;
    meUByte bufn[meBUF_SIZE_MAX];
    meInt chistNo;
    int s;
    
    if((s = getBufferName((meUByte *)"Find buffer",0,2,bufn)) <= 0)
        return s;
    if(n < 0)
        n = (n < -1) ? 24:8;
#if MEOPT_EXTENDED
    if(n & 2)
    {
        bp = bheadp;
        while(bp != NULL)
        {
            if((bp->fileName != NULL) &&
#ifdef _FILE_CASE_INSENSE
               (meStricmp(bp->fileName,bufn) == 0)
#else
               (meStrcmp(bp->fileName,bufn) == 0)
#endif
               )
                break ;
            bp = bp->next;
        }
        if(bp == NULL)
        {
            if(((n & 5) != 5) || ((bp = bfind(bufn,BFND_CREAT)) == NULL))
                return meFALSE;
            meModeSet(bp->mode,MDNACT);
            bp->fileName = meStrdup(bufn);
            bp->intFlag |= BIFFILE;
        }
    }
    else
#endif
    {
        if(n & 1)
            f = BFND_CREAT;
        else
            f = 0;
        if(n & 64)
            f |= BFND_NOHOOK;
        if((bp = bfind(bufn,f)) == NULL)
            return meFALSE ;
    }
    if(n & 8)
        return HideBuffer(bp,(n & 16) ? 1:0);
    if((n & 4) && meModeTest(bp->mode,MDNACT))
        bp->intFlag |= BIFNACT;
    if(n & 32)
        chistNo = (cbp = frameCur->windowCur->buffer)->histNo;
    s = swbuffer(frameCur->windowCur,bp);
    if(n & 32)
        cbp->histNo = chistNo;
    return s;
}

#if MEOPT_EXTENDED
/*
 * Find a buffer into another window. This is an alternative to mapping
 * ^X2 (ie C-x 2) onto windowSplitDepth().
 *
 *                                      Tony Bamford 31/8/86 tony@root.UUCP
 */
int     
nextWndFindBuf(int f, int n)
{
    meBuffer *bp;
    meUByte bufn[meBUF_SIZE_MAX];
    int s;
    
    if((s = getBufferName((meUByte *)"Use buffer", 0, 2, bufn)) <= 0)
        return(s);
    if(n)
        n = BFND_CREAT;
    if((meWindowPopup(NULL,NULL,WPOP_MKCURR,NULL) == NULL) || ((bp=bfind(bufn,n)) == NULL))
        return meFALSE;
    return swbuffer(frameCur->windowCur,bp);
}
#endif

int     
nextBuffer(int f, int n)   /* switch to the next buffer in the buffer list */
{
    meBuffer *bp, *cbp, *pbp;
    
    bp = cbp = frameCur->windowCur->buffer;
    if(n < 0)
    {
        /* cycle backward through the buffers to find an eligable one */
        while(n < 0)
        {
            if(bp == bheadp)
                bp = NULL;
            pbp = bheadp;
            while(pbp->next != bp)
                pbp = pbp->next;
            bp = pbp;
            if(bp == cbp)
                break;
            if(!meModeTest(bp->mode,MDHIDE))
                n++;
        }
    }
    else
    {
        /* cycle forwards through the buffers to find an eligable one */
        while(n > 0)
        {
            bp = bp->next;
            if(bp == NULL)
                bp = bheadp;
            if(bp == cbp)
                break;
            if(!meModeTest(bp->mode,MDHIDE))
                n--;
        }
    }
    if(bp == cbp)
        return meTRUE;
    return swbuffer(frameCur->windowCur,bp);
}


/*
** Find a replacement buffer.
** given a buffer oldbuf (assumed to be displayed), then find the best
** buffer to replace it by. There are 3 main catagories
** 1) undisplayed normal buffer.
** 2) displayed normal buffer.
** 3) default buffer main. (created).
** buffers higher in the history have preference.
** returns a pointer to the replacement (guaranteed not to be the oldbuf).
*/
meBuffer *
replacebuffer(meBuffer *oldbuf)
{
    meBuffer *bp, *best=NULL, *next=NULL ;
    int histNo=-1, nextNo=-1, wc ;
    
    for(bp=bheadp ; bp != NULL;bp = bp->next)
    {
        if((bp != oldbuf) && !meModeTest(bp->mode,MDHIDE))
        {
            if(bp->histNo > histNo)
            {
                wc = bp->windowCount ;
#if MEOPT_MWFRAME
                if(wc)
                {
                    /* check that the buffer is visible on the current frame */
                    meWindow *wp ;
                    for(wc = 0, wp = frameCur->windowList ; wp != NULL ; wp = wp->next)
                    {
                        if(wp->buffer == bp)
                        {
                            wc = 1 ;
                            break ;
                        }
                    }
                }
#endif
                if(wc == 0)
                {
                    histNo = bp->histNo ;
                    best = bp ;
                }
                else if(nextNo <= bp->histNo)
                {
                    nextNo = bp->histNo ;
                    next = bp ;
                }
            }
        }
    }
    /* if didnt find a buffer, create a new *scratch* */
    if(best == NULL)
        best = next ;
    if(best == NULL)
        best = bfind(BmainN,BFND_CREAT) ;
    
    return best ;
}


void
resetBufferWindows(meBuffer *bp)
{
    register meWindow *wp ;
    
    meFrameLoopBegin() ;
    wp = loopFrame->windowList ;
    while(wp != NULL)
    {
        if(wp->buffer == bp)
        {
            restoreWindBSet(wp,bp) ;
            wp->updateFlags |= WFMOVEL|WFREDRAW|WFSBOX ;
        }
        wp = wp->next ;
    }   
    meFrameLoopEnd() ;
}
/*
 * This routine blows away all of the text
 * in a buffer. If the buffer is marked as changed
 * then we ask if it is ok to blow it away; this is
 * to save the user the grief of losing text. The
 * window chain is nearly always wrong if this gets
 * called; the caller must arrange for the updates
 * that are required. Return meTRUE if everything
 * looks good.
 */
/* Note for Dynamic file names
 * bclear does not touch the file name.
 */
int
bclear(register meBuffer *bp)
{
    meMode bmode;
    register meAnchor *mk, *nmk;
    register meLine    *lp;
    register int      s;
    
    lineEditCount++;
#if MEOPT_IPIPES
    if(meModeTest(bp->mode,MDPIPE))
    {
        meIPipe *ipipe;
        
        if(!(bp->intFlag & BIFBLOW) &&
           ((s=mlyesno((meUByte *)"Kill active process")) <= 0))
            return s;
        
        /* while waiting for a Yes from the user, the process may
         * have finished, so be careful */
        ipipe = ipipes;
        while(ipipe != NULL)
        {
            if(ipipe->bp == bp)
            {
                ipipeRemove(ipipe);
                break;
            }
            ipipe = ipipe->next;
        }
    }
#endif        
    if(bufferNeedSaving(bp) && !(bp->intFlag & BIFBLOW))
    {   /* Something changed    */
        meUByte prompt[meBUF_SIZE_MAX+20];
        
        if(bp->fileName != NULL)
            meStrcpy(prompt,bp->fileName);
        else
            meStrcpy(prompt,bp->name);
        meStrcat(prompt,": Discard changes");
        s = mlyesno(prompt);
        if(s <= 0)
            return s;
        autowriteremove(bp);
    }
    
#if MEOPT_MAJORMODE
    if(!meModeTest(bp->mode,MDNACT))
    {
        /* There is a problem when we kill a buffer, if it is the current
         * buffer (frameCur->windowCur) then the end hook needs to be executed before
         * the local variables are blown away. It would seem sensible that
         * it is done here. Execute the end hook and then kill off the end
         * hook to ensure that it is not executed again. On a re-read of
         * a file the file hooks are re-assigned so this should not cause
         * a problem - I hope !!.
         * 
         * Note that this problem has been introduced by local variables
         * it is not a problem if global variables are used.
         * 
         * zotbuf() calls bclear; hence any operation to delete a buffer
         * will cause the end hook to be executed.
         */
        if((bp->ehook >= 0) && (frameCur->windowCur->buffer == bp))
        {
            execBufferFunc(bp,bp->ehook,0,1);       /* Execute the end hook */
            bp->ehook = -1;                         /* Disable the end hook */
        }
        if(bp->dhook >= 0)
            execBufferFunc(bp,bp->dhook,0,1);       /* Execute the delete hook */
    }
#endif    
    /* Continue the destruction of the buffer space. */
    /* The following modes to preserve are: MDBINARY, MDRBIN, MDCRYPT, MDDEL */
    meModeCopy(bmode,bp->mode);
    meModeCopy(bp->mode,globMode);
    meModeSet(bp->mode,MDNACT);
    if(meModeTest(bmode,MDBINARY))
        meModeSet(bp->mode,MDBINARY);
    else if(meModeTest(bmode,MDRBIN))
        meModeSet(bp->mode,MDRBIN);
    if(meModeTest(bmode,MDCRYPT))
        meModeSet(bp->mode,MDCRYPT);
    bp->intFlag &= ~(BIFLOAD|BIFBLOW|BIFLOCK);
    lp = bp->baseLine;
    meLineLoopFree(lp,0);
    lp->flag = 0;
    bp->dotLine = lp;
    bp->vertScroll = 0;
    bp->dotOffset  = 0;
    bp->dotLineNo = 0;
    bp->markLine = NULL;                     /* Invalidate "mark"    */
    bp->markOffset = 0;
    bp->markLineNo = 0;
    bp->lineCount = 0;
    bp->tabWidth = tabWidth;
    bp->indentWidth = indentWidth;
#if MEOPT_WORDPRO
    bp->fillcol = fillcol;
    bp->fillmode = fillmode;
#endif
#if MEOPT_MAJORMODE
    bp->majorMode = NULL;
    bp->fhook = bp->dhook = bp->bhook = bp->ehook = -1;
#endif
#if MEOPT_HILIGHT
    bp->hilight = 0;
    bp->indent = 0;
#endif
#if MEOPT_IPIPES
    bp->ipipeFunc = -1;
    bp->ipipeFlags = 0;
#endif
#if MEOPT_UNDO
    meUndoRemove(bp) ;
#endif
#if MEOPT_EXTENDED
    /* Clean out the local buffer variables */
    if (bp->varList != NULL)
    {
        meVariable *bv, *tv;
        bv = bp->varList;
        do
        {
            tv = bv;
            bv = bv->next;
            meNullFree(tv->value);
            free(tv);
        } while (bv != NULL);
        bp->varList = NULL ;
    }
#endif
    mk = bp->anchorList;
    while(mk != NULL)
    {
        nmk = mk->next;
        meFree(mk);
        mk = nmk;
    }
    bp->anchorList = NULL;
#if MEOPT_LOCALBIND
    if(bp->bindList != NULL)
        meFree(bp->bindList);
    bp->bindList = NULL;
    bp->bindCount = 0;
#endif
#if MEOPT_NARROW
    if(bp->narrow != NULL)
    {
        meNarrow *nw, *nnw;
        nnw = bp->narrow;
        do
        {
            nw = nnw;
            nnw = nw->next;
            /* Create the loop for freeing */
            nw->elp->next = nw->slp;
            meLineLoopFree(nw->slp,1);
            meFree(nw);
        } while(nnw != NULL);
        bp->narrow = NULL;
    }
#endif
    resetBufferWindows(bp);
    return meTRUE;
}


void
linkBuffer(meBuffer *bp)
{    
    register meBuffer *sb, *lb;   /* buffer to insert after */
    register meUByte  *bname=bp->name;
    
    /* find the place in the list to insert this buffer */
    lb = NULL;
    sb = bheadp;
    while(sb != NULL)
    {
#ifdef _CMPLT_CASE_INSENSE
        if(meStridif(sb->name,bname) >= 0)
#else
        if(meStrcmp(sb->name,bname) >= 0)
#endif
            break;
        lb = sb;
        sb = sb->next;
    }
    /* and insert it */
    bp->next = sb;
    if(lb == NULL)
        /* insert at the begining */
        bheadp = bp;
    else
        lb->next = bp;
}

void
unlinkBuffer(meBuffer *bp)
{
    register meBuffer *bp1;
    register meBuffer *bp2;
    
    bp1 = NULL;                             /* Find the header.     */
    bp2 = bheadp;
    while (bp2 != bp)
    {
        bp1 = bp2;
        bp2 = bp2->next;
    }
    bp2 = bp2->next;                      /* Next one in chain.   */
    if (bp1 == NULL)                        /* Unlink it.           */
        bheadp = bp2;
    else
        bp1->next = bp2;
}

/* Note for Dynamic file names
 * zotbuf frees the file name so it must be dynamic and unique to buffer 
 *        or NULL.
 */
int      
zotbuf(register meBuffer *bp, int silent) /* kill the buffer pointed to by bp */
{
    register int s;
    
    /* Blow text away. last chance for user to abort so do first */
    if((s=bclear(bp)) <= 0)
        return s;
    /* if this is the scratch and the only buffer then don't delete */
    
    /*
    ** If the buffer we want to kill is displayed on the screen, make
    ** it the current window and then remove it from the screen. Once
    ** this has been done, we can then go about zapping it.
    */
    if(HideBuffer(bp,1) <= 0)
        /* only scratch left */
        return meTRUE;
    
    meFree(bp->baseLine);             /* Release header line. */
    unlinkBuffer(bp);
    meNullFree(bp->fileName);
#if MEOPT_CRYPT
    meNullFree(bp->cryptKey);
#endif
#if MEOPT_EXTENDED
    meNullFree(bp->modeLineStr);
#endif
    if(!silent)
        /* say it went ok       */
        mlwrite(0,(meUByte *)"[buffer %s killed]", bp->name);
    meNullFree(bp->name);
    meFree(bp);                             /* Release buffer block */
    return meTRUE;
}

/*
 * Dispose of a buffer, by name.
 * Ask for the name. Look it up (don't get too
 * upset if it isn't there at all!). Get quite upset
 * if the buffer is being displayed. Clear the buffer (ask
 * if the buffer has been changed). Then free the header
 * line and the buffer header. Bound to "C-X K".
 */
int
bufferDelete(int f, int n)
{
    register meBuffer *bp;
    register int s;
    meUByte bufn[meBUF_SIZE_MAX];
    
    if((s = getBufferName((meUByte *)"Delete buffer", MLNOSTORE,1,bufn)) <= 0)
        return(s);
    
    if((bp=bfind(bufn, 0)) == NULL) 
        /* Easy if unknown.     */
        return mlwrite(MWABORT|MWCLEXEC,(meUByte *)"[%s: no such buffer]", bufn);
    if(bp->intFlag & BIFNODEL)
        return mlwrite(MWABORT|MWCLEXEC,(meUByte *)"[%s cannot be deleted]", bufn);
    
    if(!(n & 0x01))
        bp->intFlag |= BIFBLOW;
    
    return zotbuf(bp,clexec);
}


#if MEOPT_EXTENDED
int
deleteSomeBuffers(int f, int n)
{
    meBuffer *bp, *nbp;
    meUByte prompt[meBUF_SIZE_MAX];
    int s;
    
    bp = bheadp;
    while(bp != NULL)
    {
        nbp = bp->next;
        if(meModeTest(bp->mode,MDNACT))
        {
            if((n & 0x06) == 0)
            {
                if((s = mlCharReply((meUByte *)"Delete buffers not yet active (?/y/n/a) ? ",mlCR_LOWER_CASE,(meUByte *)"yna",(meUByte *)"(Y)es, (N)o, Yes to (a)ll, (C-g)Abort ? ")) < 0)
                    return ctrlg(meFALSE,1);
                if(s == 'n')
                    break ;
                n |= (s == 'a') ? 2:4;
            }
            bp->intFlag |= BIFBLOW;
            zotbuf(bp,clexec);
        }
        bp = nbp;
    }
    bp = bheadp;
    while(bp != NULL)
    {
        nbp = bp->next;
        if(!meModeTest(bp->mode,MDHIDE))
        {
            if(n & 0x02)
                s = meTRUE;
            else
            {
                sprintf((char *)prompt,"Delete buffer [%s]  (?/y/n/a) ? ",bp->name);
                if((s = mlCharReply(prompt,mlCR_LOWER_CASE,(meUByte *)"yna",(meUByte *)"(Y)es, (N)o, Yes to (a)ll, (C-g)Abort ? ")) < 0)
                    return ctrlg(meFALSE,1);
                if(s == 'n')
                    s = meFALSE;
                else
                {
                    if(s == 'a')
                        n |= 2;
                    s = meTRUE;
                }
            }
            if(s)
            {
                if((n & 0x01) == 0)
                    bp->intFlag |= BIFBLOW;
                if(zotbuf(bp,clexec) < 0)
                    return meABORT;
            }
        }
        bp = nbp;
    }
    return meTRUE;
}

int
changeBufName(int f, int n)     /*      Rename the current buffer       */
{
    meUByte bufn[meBUF_SIZE_MAX], *nn;     /* buffer to hold buffer name */
    meBuffer *bp1, *bp2;
    int s;
    
    /* prompt for and get the new buffer name */
    if((s = getBufferName((meUByte *)"New buffer name", 0, 0, bufn)) <= 0)
        return s;
    
    bp1 = frameCur->windowCur->buffer;
    unlinkBuffer(bp1);
    
    /* check for duplicates */
    if((bp2 = bfind(bufn,0)) != NULL)
    {
        if(n & 1)
        {
            /* if the names the same */
            linkBuffer(bp1);
            return mlwrite(MWABORT|MWCLEXEC,(meUByte *)"[Already exists!]");
        }
        /* if bit one is clear then make it a valid name by generating a
         * valid name or by moving the other buffer out of the way */
        nn = bufn;
        if(n & 2)
        {
            meUByte *name;
            unlinkBuffer(bp2);
            name = bp1->name;
            bp1->name = bp2->name;
            bp2->name = name;
            linkBuffer(bp1);
            bp1 = bp2;
            if(bp1->fileName != NULL)
                nn = bp1->fileName;
        }
        makename(bufn,nn);
    }
    
    frameAddModeToWindows(WFMODE);
    if((nn = meStrdup(bufn)) == NULL)
    {
        linkBuffer(bp1);
        return meABORT;
    }
    meFree(bp1->name);
    bp1->name = nn;
    linkBuffer(bp1);
    
    return meTRUE;
}
#endif


/*
 * The argument "text" points to
 * a string. Append this line to the
 * given buffer. Handcraft the EOL
 * on the end. Return meTRUE if it worked and
 * meFALSE if you ran out of room.
 * if pos is meTRUE then insert to current line
 * else to the end of the buffer
 */
int 
addLine(register meLine *ilp, meUByte *text)
{
    meUByte cc, *stext ;
    meLine *lp, *plp ;
    int len, lineCount=0 ;
    
    plp = ilp->prev ;
    do
    {
        len = 0 ;
        stext = text ;
        while(((cc=*text++) != '\0') && (cc != '\n'))
            len++ ;
        if((len > 0) && (text[-2] == '\r'))
            len--;
        if((lp=meLineMalloc(len,0)) == NULL)
            break ;
        lp->text[len] = '\0' ;
        while(--len >= 0)
            lp->text[len] = stext[len] ;
        plp->next = lp ;
        lp->prev = plp ;
        plp = lp ;
        lineCount++ ;
    } while(cc != '\0') ;
    ilp->prev = lp;
    lp->next = ilp ;
    return lineCount ;
}

/*
 * This routine rebuilds the
 * text in the given buffer
 * that holds the buffer list. It is called
 * by the list buffers command. Return meTRUE
 * if everything works. Return meFALSE if there
 * is an error (if there is no memory).
 */
static void
makelist(meBuffer *blistp, int verb)
{
    register meBuffer *bp ;
    register meUByte   cc, *cp1, *cp2 ;
    register int     ii, ff ;
    meUByte line[meBUF_SIZE_MAX] ;
    
#if MEOPT_EXTENDED
    if(verb & 0x02)
    {
        addLineToEob(blistp,(meUByte *)
                     "AC    Size Buffer              File Size  Mem Size   Undo Size\n"
                     "--    ---- ------              ---------  --------   ---------") ;
    }
    else
#endif
    {
        addLineToEob(blistp,(meUByte *)
                     "AC    Size Buffer          File\n"
                     "--    ---- ------          ----") ;
    }
    
    bp = bheadp;                            /* For all buffers      */
    
    /* output the list of buffers */
    while (bp != NULL)
    {
        if((verb & 0x01) && meModeTest(bp->mode,MDHIDE))
        {
            bp = bp->next;
            continue;
        }
        cp1 = line ;                      /* Start at left edge   */
        
        /* output status of ACTIVE flag (has the file been read in? */
        if(meModeTest(bp->mode,MDNACT))   /* "@" if activated     */
            *cp1++ = ' ';
        else
            *cp1++ = '@';
        
        /* output status of changed flag */
        if(meModeTest(bp->mode,MDEDIT))       /* "*" if changed       */
            *cp1++ = '*';
        else if(meModeTest(bp->mode,MDVIEW))  /* "%" if in view mode  */
            *cp1++ = '%';
        else
            *cp1++ = ' ';
        if((bp == blistp) || meModeTest(bp->mode,MDNACT))
            cp2 = (meUByte *) "-";
        else
            cp2 = meItoa(bp->lineCount+1);
        ii = 8 - (int) meStrlen(cp2);
        while(ii-- > 0)
            *cp1++ = ' ' ;
        while((cc = *cp2++) != '\0')
            *cp1++ = cc;
        cp2 = bp->name;
        ii = 16 ;
        if((ff=(meStrchr(cp2,' ') != NULL)))
            *cp1 = '"';
        else
            *cp1 = ' ';
        while((*++cp1 = *cp2++) != 0)
            ii-- ;
        if(ff)
            *cp1++ = '"';
        else
            *cp1++ = ' ';
        ii--;
        
        for( ; ii>0 ; ii--)
            *cp1++ = ' ';
        
#if MEOPT_EXTENDED
        if(verb & 0x02)
        {
#if MEOPT_UNDO
            meUndoNode *nn ;
#endif
            meLine *ll;
            int jj;
            
            ii = 0;
            jj = 0;
            ll = bp->baseLine;
            do
            {
                ii += meLineGetLength(ll) + 1;
                jj += meLineGetMaxLength(ll);
                ll = meLineGetNext(ll);
            } while(ll != bp->baseLine);
            ff = (int) (line + 30 - cp1);
            while(--ff >= 0)
                *cp1++ = ' ';
            *cp1++ = ' ';
            cp2 = meItoa(ii);
            while((cc = *cp2++) != '\0')
                *cp1++ = cc ;
            ff = (int) (line + 42 - cp1);
            while(--ff >= 0)
                *cp1++ = ' ';
            jj += (int) ((meLINE_SIZE*(bp->lineCount+1)) + sizeof(meBuffer));
            cp2 = meItoa(jj) ;
            while((cc = *cp2++) != '\0')
                *cp1++ = cc ;
#if MEOPT_UNDO
            ff = (int) (line + 53 - cp1);
            while(--ff >= 0)
                *cp1++ = ' ';
            ii = 0 ;
            nn = bp->undoHead;
            while(nn != NULL)
            {
                if(meUndoIsLineSort(nn))
                    ii += sizeof(meUndoNode) + (sizeof(meInt) * (nn->count + 1));
#if MEOPT_NARROW
                else if(meUndoIsNarrow(nn))
                    ii += sizeof(meUndoNarrow);
#endif
                else
                {
                    ii += sizeof(meUndoNode);
                    if(nn->type & meUNDO_DELETE)
                        ii += (int) meStrlen(nn->str);
                    if(meUndoIsReplace(nn))
                        ii += sizeof(meUndoCoord)*nn->doto;
                }
                nn = nn->next;
            }
            cp2 = meItoa(ii) ;
            while((cc = *cp2++) != '\0')
                *cp1++ = cc ;
#endif
        }
        else
#endif
            if((bp->name[0] != '*') &&
               ((cp2 = bp->fileName) != NULL))
        {
            if((ii=(int) meStrlen(cp2))+((int) (cp1-line)) > frameCur->width)
            {
                *cp1++ = '$' ;
                cp2 += ii - (frameCur->width-(1+cp1-line)) ;
            }
            while((cc = *cp2++) != '\0')
                *cp1++ = cc ;
        }
        *cp1 = '\0' ;
        addLineToEob(blistp,line) ;
        bp = bp->next;
    }
    meModeSet(blistp->mode,MDVIEW) ;        /* put this buffer view mode */
}


/*---   List all  of the  active buffers.   First update  the special buffer
   that holds the list.  Next make sure at least 1 window is displaying
   the buffer  list, splitting  the screen  if this  is what  it takes.
   Lastly, repaint  all of  the windows  that are  displaying the list.
   Bound to "C-X C-B".   */

int
listBuffers (int f, int n)
{
    meBuffer *bp ;
    
    if((bp=bfind(BbuffersN,BFND_CREAT|BFND_CLEAR)) == NULL)
        return mlwrite(MWABORT,(meUByte *)"[Failed to create blist]");
    makelist(bp,n);
    
    bp->dotLine = meLineGetNext(bp->baseLine);
    bp->dotOffset = 0;
    bp->dotLineNo = 0;
    
    resetBufferWindows(bp);
    meWindowPopup(bp,NULL,WPOP_USESTR,NULL);
    return meTRUE;
}

/*
** Returns :-
** meTRUE  if the given buffer needs saving
** meFALSE if it doesnt
*/
int
bufferNeedSaving(meBuffer *bp)
{
    /* If changed (edited) and valid buffer name (not system) */
    if(meModeTest(bp->mode,MDEDIT) && (bp->name[0] != '*'))
        return meTRUE ;
    return meFALSE ;
}

/*
 * Look through the list of
 * buffers. Return meTRUE if there
 * are any changed buffers. Buffers
 * that hold magic internal stuff are
 * not considered; who cares if the
 * list of buffer names is hacked.
 * Return meFALSE if no buffers
 * have been changed.
 */
int
anyChangedBuffer(void)
{
    register meBuffer *bp;
    
    bp = bheadp;
    while (bp != NULL)
    {
        if(bufferNeedSaving(bp))
            return (meTRUE);
        bp = bp->next;
    }
    return (meFALSE);
}

meBuffer *
createBuffer(register meUByte *bname)
{
    register meBuffer *bp;
    register meLine   *lp;
    
    if((bp=(meBuffer *)meMalloc(sizeof(meBuffer))) == NULL)
        return NULL ;
    if((lp=meLineMalloc(0,0)) == NULL)
    {
        meFree(bp);
        return NULL ;
    }
    /* set everything to 0 */
    memset(bp,0,sizeof(meBuffer)) ;
    if((bp->name = meStrdup(bname)) == NULL)
        return NULL ;
    linkBuffer(bp) ;
    
    /* and set up the non-zero buffer fields */
    meModeCopy(bp->mode,globMode) ;
    meModeSet(bp->mode,MDNACT) ;
    meFiletimeInit(bp->stats.stmtime) ;
    bp->dotLine = bp->baseLine = lp;
    bp->autoTime = -1 ;
    bp->stats.stmode  = meUmask ;
#ifdef _UNIX
    bp->stats.stuid = meUid ;
    bp->stats.stgid = meGid ;
    bp->stats.stdev = -1 ;
    bp->stats.stino = -1 ;
#endif
#if MEOPT_IPIPES
    bp->ipipeFunc = -1 ;
#endif
#if MEOPT_EXTENDED
    bp->inputFunc = -1 ;
    bp->isWordMask = CHRMSK_DEFWORDMSK ;
#endif
#if MEOPT_UNICODE
    bp->encoding = meENCODING_UTF8 ;
#endif
#if MEOPT_MAJORMODE
    bp->fhook = -1 ;
    bp->bhook = -1 ;
    bp->dhook = -1 ;
    bp->ehook = -1 ;
#endif
#if MEOPT_COLOR
    /* set the colors of the new window */
    bp->scheme = globScheme;
#endif
    bp->indentWidth = indentWidth;
    bp->tabWidth = tabWidth;
#if MEOPT_WORDPRO
    bp->fillcol = fillcol;
    bp->fillmode = fillmode;
#endif
    lp->next = lp;
    lp->prev = lp;
    
    return bp ;
}


/*
 * Find a buffer, by name. Return a pointer to the meBuffer structure associated with it.
 * If the buffer is not found and the "cflag" is meTRUE, create it. The "bflag" is
 * the settings for the flags in in buffer.
 */
meBuffer *
bfind(register meUByte *bname, int cflag)
{
    meBuffer *bp;
    meMode  sglobMode;
    meUByte intFlag=0;
    meUByte *bnm;
    meUByte bn[meBUF_SIZE_MAX];
    int ii;
    
    if(cflag & BFND_MKNAM)
    {
        makename(bn,bname);
        bnm = bn;
    }
    else
    {
        bp = bheadp;
        while(bp != NULL)
        {
#ifdef _FILE_CASE_INSENSE
            if((ii=meStricmp(bp->name,bname)) == 0)
#else
#ifdef _CMPLT_CASE_INSENSE
            if((ii=meStridif(bp->name,bname)) == 0)
#else
            if((ii=meStrcmp(bp->name,bname)) == 0)
#endif
#endif
            {
                if(cflag & BFND_CLEAR)
                {
                    bp->intFlag |= BIFBLOW;             /* Don't complain!      */
                    bclear(bp);
                    /* The BFND_CLEAR functionality is only used for system buffers such as *help*
                     * *command* etc. i.e. not user loaded buffer. These buffers do not and must
                     * not be linked to a filename. This can happen if the user renames "./foo" to
                     * *compile* say and then runs another compile, if its still linked to foo then
                     * it gets loaded */
                    bp->intFlag &= ~BIFFILE;
                    if(bp->fileName != NULL)
                    {
                        meFree(bp->fileName);
                        bp->fileName = NULL;
                    }
                    /* set the modes correctly */
                    if(cflag & BFND_BINARY)
                        meModeSet(bp->mode,MDBINARY);
                    else if(cflag & BFND_RBIN)
                        meModeSet(bp->mode,MDRBIN);
                    if(cflag & BFND_CRYPT)
                        meModeSet(bp->mode,MDCRYPT);
                }
                return bp;
            }
            if(ii>0)
                break;
            bp = bp->next;
        }
        if(!cflag)
            return NULL;
        bnm = bname;
    }
    meModeCopy(sglobMode,globMode);
    if(cflag & BFND_BINARY)
        meModeSet(globMode,MDBINARY);
    else if(cflag & BFND_RBIN)
        meModeSet(globMode,MDRBIN);
    if(cflag & BFND_CRYPT)
        meModeSet(globMode,MDCRYPT);
    /* don't create a view only buffer, global view mode only applies to files, see findFileSingle */
    meModeClear(globMode,MDVIEW);
    bp = createBuffer(bnm);
    bp->intFlag |= intFlag;
    if(cflag & BFND_NOHOOK)
        bp->intFlag |= BIFNOHOOK;
    meModeCopy(globMode,sglobMode);
    return bp ;
}



int
adjustMode(meBuffer *bp, int nn)  /* change the editor mode status */
{
    meMode  mode ;
    int     func ;
    meUByte prompt[50];            /* string to prompt user with */
    meUByte cbuf[meSBUF_SIZE_MAX];            /* buffer to recieve mode name into */
    
    if(nn >= 128)
    {
        nn -= 128 ;
        func = 0 ;
    }
    else if(nn < 0)
    {
        nn = 0 - nn ;
        func = -1 ;
    }
    else if(nn == 0)
        func = 0 ;
    else
        func = 1 ;
    
    if(nn < 2)
    {
        /* build the proper prompt string */
        meStrcpy(prompt,"Buffer mode to ");
        if(bp == NULL)
            memcpy(prompt,"Global",6);
        
        if(func == 0)
            meStrcpy(prompt+15, "toggle");
        else if(func > 0)
            meStrcpy(prompt+15, "add");
        else
            meStrcpy(prompt+15, "delete");
        
        /* Setup the completion */
        mlgsStrList = modeName ;
        mlgsStrListSize = MDNUMMODES ;
        
        /* prompt the user and get an answer */
        if(meGetString(prompt,MLLOWER|MLMODE,0,cbuf,meSBUF_SIZE_MAX) == meABORT)
            return meFALSE ;
        
        /* test it against the modes we know */
        for (nn=0; nn < MDNUMMODES ; nn++) 
            if(meStrcmp(cbuf,modeName[nn]) == 0) 
                break ;
    }
    else
        nn -= 2 ;
    
    if(nn >= MDNUMMODES)
        return mlwrite(MWABORT,(meUByte *)"[No such mode]");
    
    switch(nn)
    {
    case MDEDIT:
        if(bp == NULL)
            goto invalid_global ;
        
        if(meModeTest(bp->mode,MDEDIT))
        {
            if(func <= 0)
            {
                autowriteremove(bp) ;
#if MEOPT_UNDO
                meUndoRemove(bp) ;
#endif
                meModeClear(bp->mode,MDEDIT) ;
                frameAddModeToWindows(WFMODE) ;
            }
        }
        else if(func >= 0)
        {
            register meWindow *cwp = frameCur->windowCur;
            register meBuffer *cbp = cwp->buffer;
            if(bp != cbp)
            {
                storeWindBSet(cbp,cwp);
                swbuffer(cwp,bp);
                
                nn = bufferSetEdit();
                
                swbuffer(cwp,cbp);
                restoreWindBSet(cwp,cbp);
            }
            else
                nn = bufferSetEdit();
            
            if(nn <= 0)
                return nn ;
        }
        if((func == 0) && !clexec)
            mlwrite(0,(meUByte *)"[Buffer edit mode is now %s]",
                    meModeTest(bp->mode,MDEDIT) ? "on":"off");
        return meTRUE ;
        
    case MDLOCK:
        if((bp == NULL) || !meModeTest(bp->mode,MDPIPE))
            goto invalid_global ;
        break ;

    case MDUNDO:
        /* an active ipipe changes its buffer directly, its edits are never in the undo chain */
        if((bp != NULL) && meModeTest(bp->mode,MDPIPE) && !meModeTest(bp->mode,MDUNDO) && (func >= 0))
            return mlwrite(MWABORT,(meUByte *)"[Cannot change this mode]");
        break ;

    case MDHIDE:
        if(bp != NULL)
            break ;
    case MDNACT:
    case MDNARROW:
    case MDPIPE:
invalid_global:
        return mlwrite(MWABORT,(meUByte *)"[Cannot change this mode]");
    }
    /* make the mode change */
    if (bp == NULL)
        meModeCopy(mode,globMode) ;
    else
        meModeCopy(mode,bp->mode) ;
    if(func == 0)
    {
        meModeToggle(mode,nn) ;
        if(!clexec)
            mlwrite(0,(meUByte *)"[%s %s mode is now %s]",
                    (bp == NULL) ? "Global":"Buffer",modeName[nn],
                    meModeTest(mode,nn) ? "on":"off");
    }
    else if(func > 0)
        meModeSet(mode,nn) ;
    else
        meModeClear(mode,nn) ;
    
    if(meModeTest(mode,nn))
    {
        /* make sure that, if setting RBIN the clear BINARY and vice versa */
        if(nn == MDBINARY)
            meModeClear(mode,MDRBIN) ;
        else if(nn == MDRBIN)
            meModeClear(mode,MDBINARY) ;
    }
    else if(bp != NULL)
    {
#if MEOPT_UNDO
        if(nn == MDUNDO)
            meUndoRemove(bp) ;
        else
#endif
            if(nn == MDAUTOSV)
            bp->autoTime = -1 ;
    }
    if (bp == NULL)
        meModeCopy(globMode,mode) ;
    else
    {
        if(((nn == MDCR) || (nn == MDLF)) && (meModeTest(mode,nn) != meModeTest(bp->mode,nn)))
            /* changing the line ending style normalises every line to it */
            meBufferEolNormalise(bp) ;
        meModeCopy(bp->mode,mode) ;
        /* update  mode line in all buffer windows */
        meBufferAddModeToWindows(bp,WFMODE) ;
        if((nn == MDCURSOR) && (bp == frameCur->windowCur->buffer))
            meCursorUpdate() ;
    }
    return meTRUE ;
}

int     
bufferMode(int f, int n)        /* prompt and set an editor mode */
{
    return adjustMode(frameCur->windowCur->buffer,(f) ? n:0);
}

int     
globalMode(int f, int n)        /* prompt and set a global editor mode */
{
    return adjustMode(NULL,(f) ? n:0);
}

#if MEOPT_EXTENDED
int     
namedBufferMode(int f, int n)   /* prompt and set an editor mode */
{
    register meBuffer *bp;
    register int s;
    meUByte bufn[meBUF_SIZE_MAX];
    
    if((s = getBufferName((meUByte *)"Buffer name", MLNOSTORE,1,bufn)) <= 0)
        return s ;
    
    if((bp=bfind(bufn, 0)) == NULL) 
        /* Easy if unknown.     */
        return mlwrite(MWABORT|MWCLEXEC,(meUByte *)"[No such buffer %s]", bufn);
    return adjustMode(bp,(f) ? n:0) ;
}
#endif
