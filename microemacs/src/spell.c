/* -*- c -*-
 *
 * JASSPA MicroEmacs - www.jasspa.com
 * spell.c - Spell checking routines.
 *
 * Copyright (C) 1994-2001 Steven Phillips
 * Copyright (C) 2002-2024 JASSPA (www.jasspa.com)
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
 * Created:     21/12/94
 * Synopsis:    Spell checking routines.
 * Authors:     Steven Phillips
 * Notes:
 *      The external input/output mostly complies with ispell, there are a
 *      few extenstions such as the disabling of hypens and auto-replacement
 *      words. The internals, including dictionaries, are completely different.
 *
 * TODO:
 *
 * hunspell aff features not yet implemented:
 *
 * a. CIRCUMFIX, COMPOUNDRULE, COMPOUNDFLAG, COMPOUNDFORBIDFLAG, COMPOUNDWORDMAX, the CHECKCOMPOUND*
 *    options, SIMPLIFIEDTRIPLE and FORCEUCASE; Deutsch needs none of them given ME's hyphen
 *    handling (see add-spell-rule "+"), Svenska uses COMPOUNDWORDMAX, CHECKCOMPOUNDTRIPLE, DUP and
 *    REP, SIMPLIFIEDTRIPLE and FORCEUCASE but each changes only the odd word. EN ordinals are ME
 *    regex rules. CHECKSHARPS (Deutsch, STRASSE for Strasse with a sharp s) is not done either.
 *
 * b. KEEPCASE (used only by Francais)
 *
 * c. COMPLEXPREFIXES support:
 *
 *   The used of COMPLEXPREFIXES rule to allow the removal of two prefixes, see
 *   complexprefixes.aff test for example of twofold stripping of prefixes. However
 *   multi-prefix stripping is associated with right to left languages, e.g. hebrew & arabic
 *   and given ME's lack of basic support for right to left languages, this is not a high
 *   priority in ME.
 *
 * d. Limited 2char and numeric aff rule flags
 *
 * Hunspell allow only the following combination of rules (when COMPLEXPREFIXES is disabled)
 *
 *         <base>
 *         <base>S1(bs)
 *         <base>S1(bs)S2(S1)
 *   P1(S1)<base>S1(bs)
 *   P1(S1)<base>S1(bs)S2(S1)
 *   P1(s2)<base>S1(bs)S2(S1)
 *   P1(bs)<base>S1(bs)
 *   P1(bs)<base>S1(bs)S2(S1)
 *   P1(bs)<base>
 *   P1(bs)<base>S1(P1)
 *   P1(bs)<base>S1(P1)S2(S1)
 *
 * Where P1(bs) is the a prefix flagged on the base word & S2(S1) is a suffix flagged as a subrule of
 * a suffix. S1(bs) is applied before p1(bs). The following are not allowed
 *
 *   P2(bs)P1(bs)<base>
 *   P2(P1)P1(bs)<base>
 *         <base>S1(bs)S2(bs)
 *   P1(bs)<base>S1(P1)S2(bs)
 *   P1(bs)<base>S1(bs)S2(P1)
 *   P1(S1)<base>S1(bs)S2(P1)
 *         <base>S1(bs)S2(S1)S3(S1)
 *         <base>S1(bs)S2(S1)S3(S2)
 *
 * Other differences from hunspell:
 *
 * e. A word in ALL CAPS is not accepted when the dictionary only has a mixed case form, e.g.
 *    MCDONALD for McDonald, NACL for NaCl, CESSON-SÉVIGNÉ for Cesson-Sévigné and D'ABRAHAM for
 *    d'Abraham (Francais elided proper nouns are the most common), hunspell accepts them.
 *
 * f. Hunspell's BREAK patterns are not supported, a hyphenated word is accepted if every part is a
 *    word. Hunspell splits only at its patterns (default -, ^- and -$), each at the first or last
 *    match so a part can be a hyphenated word (afastá-lo-ás); Portugues (BR) only splits at 64
 *    patterns (^ex-, ^não-, -SP$ etc.), other hyphenated words must be in the dictionary, so ME
 *    misses errors such as auto-estima (autoestima).
 *
 */

#define __SPELLC                        /* Define filename */

#include <string.h>
#include "emain.h"
#include "esearch.h"

#if MEOPT_SPELL

#define DTACTIVE        0x01
#define DTCHNGD         0x02
#define DTCREATE        0x04

#define SP_REG_ROOT  "/history/spell"   /* Root of spell in registry */
#define SP_REGI_SAVE "autosave"         /* Registry item - autosave */

#define TBLMINSIZE 128
#define TBLINCSIZE 512

/* Regex special rules are stored in rule slot [0], so rule '!' (0x21) is [1] etc so last rule '\xff' is [0xff-0x21+1] & there are 0xff-0x21+2 rules */
#define SPELLRULE_FIRST 0x21
#define SPELLRULE_LAST  0xff
#define SPELLRULE_SEP   '\x01'
#define SPELLRULE_COUNT (SPELLRULE_LAST-SPELLRULE_FIRST+2)
#define SPELLRULE_OFFST (SPELLRULE_FIRST-1)
#define SPELLRULE_REGEX 0
#define RULE_PREFIX     1
#define RULE_SUFFIX     2
#define RULE_MIXABLE    4
#define RULE_SUBR_REFP  8
#define RULE_SUBR_USEP  16
#define RULE_SUBR_REFS  32
#define RULE_SUBR_USES  64
#define RULE_CAN_GUESS  128

typedef struct meSpellRule {
    struct meSpellRule *next;
    meUByte *ending;
    meUByte *remove;
    meUByte *append;
    meUByte endingLen;
    meUByte removeLen;
    meUByte appendLen;
    meByte  changeLen;
    meUByte subRuleLen;
    /* score is used by guessList to eliminate primary suffixes */
    meUByte score;
    /* rule is used by find-words for continuation & guessList to eliminate twofold suffixes */
    meUByte rule;
    /* offset in ending of the element tested against the word's last (suffix) or first (prefix) char */
    meUByte edge;
    /* set by spellRuleEdgeBuild: the RULEGUESS bits of why the rule is not used for guesses, its
     * continuation flags hold the compound only or permit flag */
    meUByte noGuess;
    meUByte cont;
    meUByte subRule[1];
} meSpellRule;

static meUByte meRuleFlags[SPELLRULE_COUNT];
static meSpellRule *meRuleTable[SPELLRULE_COUNT];
/* For each rule flag and byte c, the flag's rules whose edge element accepts c (or which have no
 * ending), in rule order so guess list ties are unchanged, NULL terminated. Built with meRuleMax */
static meSpellRule ***meRuleEdge[SPELLRULE_COUNT];
/* as meRuleEdge for guessing a compound part, so with the compound only rules */
static meSpellRule ***meRuleEdgePart[SPELLRULE_COUNT];
/* as meRuleEdge but the rules whose append ends (suffix) or starts (prefix) with c, or have none */
static meSpellRule ***meRuleAppend[SPELLRULE_COUNT];
/* the mixable prefix rule flags, in ascending order, built with meRuleEdge */
static meUByte meRulePfxMix[SPELLRULE_COUNT];
static int meRulePfxMixCnt;
/* non-zero for a rule flag with a rule used for guesses (bit 1) or compound part guesses (bit 2),
 * built with meRuleEdge */
static meUByte meRuleGuessable[SPELLRULE_COUNT];
/* bit 1<<role (SPELLROLE_BEGIN to END) set for a rule flag whose rules can give a form that role,
 * directly or through their continuation rules, built with meRuleEdge */
static meUByte meRuleRoles[SPELLRULE_COUNT];
#define ruleContHas(rr,ff) (((rr) != NULL) && ((rr)->subRuleLen > 0) && (memchr((rr)->subRule,(ff),(rr)->subRuleLen) != NULL))
#define RULECONT_ONLY       1
#define RULECONT_PERMIT     2
/* the lowest score and rule of each suffix flag's rules, set by wordGuessScoreSuffixRules */
static meUByte guessMinScore[SPELLRULE_COUNT];
static meUByte guessMinRule[SPELLRULE_COUNT];
static meRegexClass *meRuleClassLst;
static meUShort meRuleClassCnt;
static meUByte meRuleMax=1;

/* Restrict base words to a maximum length of 127 chars, and affix flags to 63 (this could be quite
 * tight as base words can have multiple entries leading to concatenated flags).
 * Also restrict the maximum affix length (remove or append) to 32, so as ME supports twofold
 * suffix removal the maximum length is 127+3*32 (1 pre and 2 suf).
 * However as right to left languages need twofold 'prefix' instead of suffix keep the prefix and
 * suffix padding requirements symetrical.
 *
 * All functions that add/remove affixes should be given the starting word 64 bytes into the buffer
 * and with at least 64 chars after it. This are theoretical limits but, as we still limit all word
 * input meWORD_SIZE_MAX this is purely theoretical and very unlikely to ever be fully required.
 */
#define meWORD_SIZE_MAX  127
#define meWORD_FLAG_MAX  63
#define meAFFIX_SIZE_MAX 32
#define meAFFIXBUF_SIZE_MAX (2*meAFFIX_SIZE_MAX)
#define meWORDBUF_SIZE_MAX (meWORD_SIZE_MAX+(2*meAFFIXBUF_SIZE_MAX)+1)
#define meGUESS_MAX     20
#define meSCORE_MAX     60

typedef meUByte meWordBuf[meWORDBUF_SIZE_MAX];
typedef meUByte meDictAddr[3];
typedef struct {
    meDictAddr  next;
    meUByte     wordLen;
    meUByte     flagLen;
    meUByte     data[1];
} meDictWord;
/* following is the same as above but with a fixed max buffer used for word adding */
typedef struct {
    meDictAddr  next;
    meUByte     wordLen;
    meUByte     flagLen;
    meUByte     data[meWORD_SIZE_MAX+meWORD_SIZE_MAX];
} meDictAddWord;

#define meDICTWORD_SIZE  meIntFromPtr(&((meDictWord *)0)->data)

typedef struct meDictionary {
    meUByte     flags;
    meUByte    *fname;
    meInt       noWords;
    meInt       tableSize;
    meInt       dSize;
    meInt       dUsed;
    meDictAddr *table;
    struct meDictionary *next;
} meDictionary;

static meDictionary *dictHead;
static meDictionary *dictIgnr;
static meDictWord *wordCurr;
static meUByte suffixRmvLenMax;
static meUByte guessWordLenMin;
static meUByte guessWordLenMax;
/* The rule index used by the guess pass, meRuleEdge or meRuleEdgePart. When guessing a compound
 * part guessPartPre is not NULL, it and guessPartSuf are the known parts before and after it */
static meSpellRule ****guessRuleEdge;
static meUByte *guessPartPre, *guessPartSuf;
static int guessPartPreLen, guessPartSufLen;
static meUByte caseFlags;
static meUByte hyphenCheck;
static meUByte maxScore;

/* The compound options set by add-spell-rule "+", flags are dictionary bytes, 0 when not set */
#define SPELLCMP_BEGIN     0
#define SPELLCMP_MIDDLE    1
#define SPELLCMP_END       2
#define SPELLCMP_ONLY      3
#define SPELLCMP_PERMIT    4
#define SPELLCMP_NEEDAFFIX 5
#define SPELLCMP_MIN       6
/* The role a form is checked for: a word on its own or a compound part */
#define SPELLROLE_WORD   0
#define SPELLROLE_BEGIN  1
#define SPELLROLE_MIDDLE 2
#define SPELLROLE_END    3
static const char *spellCmpNames[SPELLCMP_MIN+1] = {
    "begin", "middle", "end", "only", "permit", "needaffix", "min" };
static meUByte spellCmpFlag[SPELLCMP_MIN];
#define spellCMPMIN_DEFAULT 3
static meUByte spellCmpMin=spellCMPMIN_DEFAULT;
/* guess score of a word split in two by a missing ' ' or '-', after the missing (22) and transposed
 * (23) letter fixes, which a split with its two forms would otherwise win ties against, but before
 * an extra (25) or wrong (27) letter; measured as the best balance in all the languages */
#define spellSPLIT_SCORE 24
/* added to the score of a compound built by guessing one of its parts, a valid compound is less
 * likely than a dictionary word, so it comes after one with the next score (a missing letter fix
 * after a transposition) and after a split with the same score; measured in German and Swedish */
#define spellPART_SCORE   2

/* find-words static variables */
static meUByte        sfwPlc;
static meUByte        sfwWfl;
static meInt          sfwDctI;
static meUByte       *sfwMsk;
static meDictionary  *sfwDct;
static meDictWord    *sfwWrd;
static meSpellRule   *sfwRp1;
static meSpellRule   *sfwRp2;
static meSpellRule   *sfwRp3;

#define SPELL_FLAG_LMASK      meWORD_FLAG_MAX
#define SPELL_ERROR           0x80
#define SPELL_NOSUGGEST       0x40

#define SPELL_CASE_FUPPER     0x01
#define SPELL_CASE_FLOWER     0x02
#define SPELL_CASE_CUPPER     0x04
#define SPELL_CASE_CLOWER     0x08

#if MEOPT_UNICODE
/* Dictionaries and rules hold bytes of the spelling code page set by set-char-mask "S" (a byte
 * it has no char for is Latin-1), words from the buffer and prompts are converted to and from
 * them. A char the code page lacks becomes spellBYTE_NONE, which no word holds */
#define spellBYTE_NONE  0x01
/* the most bytes a word's UTF-8 can take, its accents decomposed */
#define spellDISPWORD_MAX (meWORD_SIZE_MAX*meUNI_NORMAL_MAX*meUTF8_LEN_MAX)
static meUShort *spellCp=NULL;
static meUByte  spellLowerTbl[256];
static meUByte  spellToggleTbl[256];
static meUByte  spellUpperFlg[256];
static meUInt   spellCodePageSum=0xffffffff;
/* The checked word's forms, given back to dictionary words: its apostrophe and hyphen chars and
 * whether its accents were decomposed, the last one met in the word wins */
static meUInt   spellFormApos='\'';
static meUInt   spellFormHyph='-';
static meUByte  spellFormNfd=0;
/* Chars dropped from a checked word, hunspell's IGNORE (the Ukrainian stress mark U+0301 has no
 * precomposed letters so is otherwise a char the code page lacks), set by add-spell-rule "+" */
static meUInt   spellIgnoreChr[8];
static int      spellIgnoreCnt=0;

#define toLatinLower(c)       (spellLowerTbl[(meUByte) (c)])
#define toggleLatinCase(c)    (spellToggleTbl[(meUByte) (c)])

static meUInt
spellByteToUni(meUByte cc)
{
    meUInt uc;
    if((cc < 0x80) || ((uc = spellCp[cc-128]) == 0))
        return cc;
    return uc;
}

static int
spellUniToByte(meUInt uc)
{
    int ii;
    if(uc < 0x80)
        return (int) uc;
    for(ii=127 ; ii>=0 ; ii--)
        if(spellCp[ii] == uc)
            return ii+128;
    if((uc < 0x100) && (spellCp[uc-128] == 0))
        return (int) uc;
    return spellBYTE_NONE;
}

/* Rebuilds the byte case tables when the code page has changed, fails if none is set */
static int
spellCaseTblInit(void)
{
    meUInt sum=0, uc, lc;
    int ii, jj;
    if(codePageSpell == NULL)
        return mlwrite(MWABORT,(meUByte *)"[No spelling code page]");
    spellCp = codePageSpell->chrToUni;
    for(ii=0 ; ii<128 ; ii++)
        sum = (sum * 31) + spellCp[ii];
    if(sum == spellCodePageSum)
        return meTRUE;
    spellCodePageSum = sum;
    for(ii=0 ; ii<256 ; ii++)
    {
        uc = spellByteToUni((meUByte) ii);
        lc = (uc < 0x80) ? toLower(uc):meUniToLower(uc);
        spellUpperFlg[ii] = (meUByte) ((uc < 0x80) ? (isUpper(uc) != 0):(lc != uc));
        spellLowerTbl[ii] = spellToggleTbl[ii] = (meUByte) ii;
        if(spellUpperFlg[ii])
            jj = spellUniToByte(lc);
        else if((lc = ((uc < 0x80) ? toUpper(uc):meUniToUpper(uc))) != uc)
            jj = spellUniToByte(lc);
        else
            continue;
        if(jj != spellBYTE_NONE)
        {
            spellToggleTbl[ii] = (meUByte) jj;
            if(spellUpperFlg[ii])
                spellLowerTbl[ii] = (meUByte) jj;
        }
    }
    return meTRUE;
}

/* Writes dictionary bytes ss (len bytes) to dd as UTF-8, returns the length written */
static int
spellBytesToUtf8(meUByte *dd, const meUByte *ss, int len)
{
    meUByte *d0=dd;
    while(--len >= 0)
        dd += meUtf8Encode(dd,spellByteToUni(*ss++));
    *dd = '\0';
    return (int) (dd-d0);
}

/* Converts UTF-8 ss to dictionary bytes in dd, returns the length */
static int
spellUtf8ToBytes(meUByte *dd, const meUByte *ss, int max)
{
    meUByte *d0=dd;
    meUInt uc;
    while((*ss != '\0') && (--max >= 0))
    {
        ss += meUtf8Decode(ss,meUTF8_LEN_MAX,&uc);
        *dd++ = (meUByte) spellUniToByte(uc);
    }
    *dd = '\0';
    return (int) (dd-d0);
}

/* The dictionaries' ASCII ' or - for a char text uses in its place, 0 to drop it, else uc */
static meUInt
spellUniEquiv(meUInt uc)
{
    switch(uc)
    {
    case 0x2018:
    case 0x2019:
    case 0x02BC:
    case 0x2032:
    case 0xFF07:
        return '\'';
    case 0x2010:
    case 0x2011:
        return '-';
    case 0x017F:
        return 's';
    case 0x00AD:
        return 0;
    }
    return uc;
}

/* The letters of the ligatures U+FB00 to U+FB06 */
static const char *spellLigatures[7] = { "ff", "fi", "fl", "ffi", "ffl", "st", "st" };

#define spellFormsReset()                                                    \
do {                                                                         \
    spellFormApos = '\'';                                                    \
    spellFormHyph = '-';                                                     \
    spellFormNfd = 0;                                                        \
} while(0)

/* Converts UTF-8 word ss to dictionary bytes in dd (which may be ss), mapping the chars of
 * spellUniEquiv and composing to NFC, records the word's forms, returns the length. Only a word
 * with a mark is normalised (the cost of every word otherwise), which misses only singletons
 * such as U+212B and the composition exclusions, chars no spelling code page holds */
static int
spellWordToBytes(meUByte *dd, const meUByte *ss, int max)
{
    meUInt cs[meWORD_SIZE_MAX], ns[meWORD_SIZE_MAX*meUNI_NORMAL_MAX], *up=cs, uc, mc;
    int ii, nn=0, mark=0;

    spellFormsReset();
    while((*ss != '\0') && (nn < meWORD_SIZE_MAX))
    {
        ss += meUtf8Decode(ss,meUTF8_LEN_MAX,&uc);
        if(uc >= 0x80)
        {
            for(ii=spellIgnoreCnt ; --ii >= 0 ; )
                if(spellIgnoreChr[ii] == uc)
                    break;
            if(ii >= 0)
                continue;
            if((uc >= 0x300) && meUniPropIsMark(meUniProps(uc)))
                spellFormNfd = mark = 1;
            else if(spellFormNfd && (uc >= 0xc0) && (meUniNormalize(&uc,1,ns,0) > 1))
                spellFormNfd = 0;
            if((uc >= 0xFB00) && (uc <= 0xFB06))
            {
                const char *lp=spellLigatures[uc-0xFB00];
                while((*lp != '\0') && (nn < meWORD_SIZE_MAX))
                    cs[nn++] = *lp++;
                continue;
            }
            if((mc = spellUniEquiv(uc)) == 0)
                continue;
        }
        else
            mc = uc;
        if(mc == '\'')
            spellFormApos = uc;
        else if(mc == '-')
            spellFormHyph = uc;
        cs[nn++] = mc;
    }
    if(mark)
    {
        nn = meUniNormalize(cs,nn,ns,1);
        up = ns;
    }
    if(nn > max)
        nn = max;
    for(ii=0 ; ii<nn ; ii++)
        dd[ii] = (meUByte) spellUniToByte(up[ii]);
    dd[nn] = '\0';
    return nn;
}

/* Writes dictionary bytes ss (len bytes) to dd as UTF-8 in the checked word's forms, returns
 * the length written */
static int
spellBytesToForms(meUByte *dd, const meUByte *ss, int len)
{
    meUInt cs[meWORD_SIZE_MAX], ns[meWORD_SIZE_MAX*meUNI_NORMAL_MAX], *up=cs, uc;
    meUByte *d0=dd;
    int ii;

    if((spellFormApos == '\'') && (spellFormHyph == '-') && !spellFormNfd)
        return spellBytesToUtf8(dd,ss,len);
    if(len > meWORD_SIZE_MAX)
        len = meWORD_SIZE_MAX;
    for(ii=0 ; ii<len ; ii++)
    {
        if((uc = spellByteToUni(ss[ii])) == '\'')
            uc = spellFormApos;
        else if(uc == '-')
            uc = spellFormHyph;
        cs[ii] = uc;
    }
    if(spellFormNfd)
    {
        len = meUniNormalize(cs,len,ns,0);
        up = ns;
    }
    for(ii=0 ; ii<len ; ii++)
        dd += meUtf8Encode(dd,up[ii]);
    *dd = '\0';
    return (int) (dd-d0);
}

static void
spellInsertWord(int len, meUByte *wd)
{
    meUByte buff[meWORD_SIZE_MAX*meUTF8_LEN_MAX+1];
    lineInsertString(spellBytesToUtf8(buff,wd,len),buff);
}

static int
spellMaskCmp(meUByte *wd)
{
    meUByte buff[meWORD_SIZE_MAX*meUTF8_LEN_MAX+1];
    spellBytesToUtf8(buff,wd,(int) meStrlen(wd));
    return regexStrCmp(buff,sfwMsk,meRSTRCMP_ICASE|meRSTRCMP_WHOLE);
}
#else
#define toLatinLower(c)       (isUpper(toDisplayCharset(c)) ? toInternalCharset(toggleCase(toDisplayCharset(c))):(c))
#define toggleLatinCase(c)    toInternalCharset(toggleCase(toDisplayCharset(c)))
#define spellInsertWord(len,wd) lineInsertString((len),(wd))
#define spellMaskCmp(wd)      regexStrCmp((wd),sfwMsk,meRSTRCMP_ICASE|meRSTRCMP_WHOLE)
#define spellDISPWORD_MAX     meWORD_SIZE_MAX
#endif

#define meEntryGetAddr(ed)       (((ed)[0] << 16) | ((ed)[1] << 8) | (ed)[2])
#define meEntrySetAddr(ed,off)   (((ed)[0] = (meUByte) ((off)>>16)),((ed)[1] = (meUByte) ((off)>> 8)),((ed)[2] = (meUByte) (off)))
#define meWordGetErrorFlag(wd)   ((wd)->flagLen & SPELL_ERROR)
#define meWordSetErrorFlag(wd)   ((wd)->flagLen |= SPELL_ERROR)
#define meWordIsSuggestable(wd)  (((wd)->flagLen & (SPELL_ERROR|SPELL_NOSUGGEST))==0)
#define meWordGetNoSuggestFlag(wd) ((wd)->flagLen & SPELL_NOSUGGEST)
#define meWordSetNoSuggestFlag(wd) ((wd)->flagLen |= SPELL_NOSUGGEST)
#define meWordGetAddr(wd)        meEntryGetAddr((wd)->next)
#define meWordSetAddr(wd,off)    meEntrySetAddr((wd)->next,off)
#define meWordGetWordLen(wd)     ((wd)->wordLen)
#define meWordSetWordLen(wd,len) ((wd)->wordLen=len)
#define meWordGetWord(wd)        ((wd)->data)
#define meWordGetFlagLen(wd)     ((wd)->flagLen & SPELL_FLAG_LMASK)
#define meWordSetFlagLen(wd,len) ((wd)->flagLen = ((wd)->flagLen & ~SPELL_FLAG_LMASK) | len)
#define meWordGetFlag(wd)        ((wd)->data+meWordGetWordLen(wd))

#define meSpellHashFunc(tsz,str,len,hsh)                                     \
do {                                                                         \
    register meUInt hh=0;                                                    \
    register int ll=len;                                                     \
    while(--ll >= 0)                                                         \
        hh = (hh << 5) + hh + str[ll];                                       \
    hsh = (meInt) (hh & (tsz-1));                                            \
} while(0)

static meDictWord *
meDictionaryLookupWord(meDictionary *dict, meUByte *word, int len)
{
    meDictWord *ent;
    meInt n, off;
    int s, ll;

    meSpellHashFunc(dict->tableSize,word,len,n);
    off = meEntryGetAddr(dict->table[n]);

    while(off != 0)
    {
        ent = (meDictWord *) mePtrOffset(dict->table,off);
        ll = meWordGetWordLen(ent);
        if(ll >= len)
        {
            if(ll > len)
                break;
            s = meStrncmp(meWordGetWord(ent),word,ll);
            if(s > 0)
                break;
            if(s == 0)
                return ent;
        }
        off = meWordGetAddr(ent);
    }
    return NULL;
}

static void
meDictionaryDeleteWord(meDictionary *dict, meUByte *word, int len)
{
    meDictWord  *ent;
    if((ent = meDictionaryLookupWord(dict,word,len)) != NULL)
    {
        /* Remove the old entry */
        meWordGetWord(ent)[0] = '\0';
        (dict->noWords)--;
        dict->flags |= DTCHNGD;
    }
}

static int
meDictionaryAddWord(meDictionary *dict, meDictWord *wrd)
{
    meDictWord *ent, *lent, *nent;
    meInt n, len, off;
    meUByte wlen, flen, olen, *word;

    word = meWordGetWord(wrd);
    wlen = meWordGetWordLen(wrd);
    flen = meWordGetFlagLen(wrd);
    if((ent = meDictionaryLookupWord(dict,word,wlen)) != NULL)
    {
        olen = meWordGetFlagLen(ent);
        if(meWordGetErrorFlag(ent) || meWordGetErrorFlag(wrd))
        {
            if((flen == 0) && !meWordGetErrorFlag(wrd))
                return meTRUE;
        }
        else if((flen == 0) || (olen == 0))
        {
            /* a homonym with no flags is kept as an empty flag group, as with ONLYINCOMPOUND
             * or NEEDAFFIX the other homonyms may not be words on their own */
            meUByte *ff=meWordGetFlag((flen) ? wrd:ent), ll=(flen) ? flen:olen, ii;
            if((ll == 0) || (ff[0] == SPELLRULE_SEP) || (ff[ll-1] == SPELLRULE_SEP))
                return meTRUE;
            for(ii=1 ; ii<ll ; ii++)
                if((ff[ii] == SPELLRULE_SEP) && (ff[ii-1] == SPELLRULE_SEP))
                    return meTRUE;
            if((ll+1) > meWORD_FLAG_MAX)
                return meFALSE;
            if(flen)
                meWordGetFlag(wrd)[flen++] = SPELLRULE_SEP;
            else
            {
                meWordGetFlag(wrd)[0] = SPELLRULE_SEP;
                memcpy(meWordGetFlag(wrd)+1,meWordGetFlag(ent),olen);
                flen = olen+1;
            }
        }
        else
        {
            meUByte *ff, buff[meWORD_SIZE_MAX];
            memcpy(buff,meWordGetFlag(ent),olen);
            buff[olen] = '\0';
            ff = meWordGetFlag(wrd);
            ff[flen] = '\0';
            if(meStrstr(buff,ff) != NULL)
                return meTRUE;
            if(meStrstr(ff,buff) == NULL)
            {
                /* Combine the word flags with a separator char, this avoid inappropriate flag mixing, e.g. unzip okay and zipless okay but not unzipless */
                if((flen+olen+1) > meWORD_FLAG_MAX)
                    return meFALSE;
                ff[flen++] = SPELLRULE_SEP;
                memcpy(ff+flen,buff,olen);
                flen += olen;
            }
        }
        /* Remove the old entry */
        meWordGetWord(ent)[0] = '\0';
        (dict->noWords)--;
    }
    dict->flags |= DTCHNGD;
    len = meDICTWORD_SIZE + wlen + flen;

    if((dict->dUsed+len) > dict->dSize)
    {
        dict->dSize = dict->dUsed+len+TBLINCSIZE;
        if((dict->table = (meDictAddr *) meRealloc(dict->table,dict->dSize)) == NULL)
            return meFALSE;
    }
    nent = (meDictWord *) mePtrOffset(dict->table,dict->dUsed);
    nent->wordLen = wrd->wordLen;
    nent->flagLen = wrd->flagLen;
    meWordSetFlagLen(nent,flen);
    memcpy(meWordGetWord(nent),word,wlen);
    memcpy(meWordGetFlag(nent),meWordGetFlag(wrd),flen);

    lent = NULL;
    meSpellHashFunc(dict->tableSize,word,wlen,n);
    off = meEntryGetAddr(dict->table[n]);
    while(off != 0)
    {
        ent = (meDictWord *) mePtrOffset(dict->table,off);
        if(meWordGetWordLen(ent) >= wlen)
        {
            if((meWordGetWordLen(ent) > wlen) ||
               meStrncmp(meWordGetWord(ent),word,wlen) > 0)
                break;
        }
        off = meEntryGetAddr(ent->next);
        lent = ent;
    }
    if(lent == NULL)
        meEntrySetAddr(dict->table[n],dict->dUsed);
    else
        meWordSetAddr(lent,dict->dUsed);
    meWordSetAddr(nent,off);
    dict->dUsed += len;
    (dict->noWords)++;
    return meTRUE;
}


static void
meDictionaryRehash(meDictionary *dict)
{
    meDictWord *ent;
    meDictAddr *table, *tbl;
    meInt tableSize, oldtableSize, ii, dUsed, dSize, noWords, off;
    int repeat;

    oldtableSize = dict->tableSize;
    noWords = dict->noWords >> 3;
    tableSize = TBLMINSIZE;
    while(tableSize <= noWords)
        tableSize <<= 1;
    if(tableSize == oldtableSize)
        return;
    /* do rehash twice, the first time gets all words linked to the right hash value list, the 2nd time round
     * gets the words in the right order in the list which makes traversal more efficient due to reduced memory paging */
    repeat = 2;
    do {
        dUsed = sizeof(meDictAddr)*tableSize;
        dSize = dict->dUsed+dUsed;

        if((table = (meDictAddr *) meMalloc(dSize)) == NULL)
            return;
        memset(table,0,dUsed);
        tbl = dict->table;
        dict->dUsed = dUsed;
        dict->dSize = dSize;
        dict->table = table;
        dict->tableSize = tableSize;
        dict->noWords = 0;
        for(ii=0 ; ii<oldtableSize ; ii++)
        {
            off = meEntryGetAddr(tbl[ii]);
            while(off != 0)
            {
                ent = (meDictWord *) mePtrOffset(tbl,off);
                /* Check this word has not been erased, if not then add */
                if(meWordGetWord(ent)[0] != '\0')
                    meDictionaryAddWord(dict,ent);
                off = meWordGetAddr(ent);
            }
        }
        free(tbl);
        oldtableSize = tableSize;
    } while(--repeat);
}

#define meDICT_HDR_SZ (2+3+3)

static int
meDictionaryLoad(meDictionary *dict)
{
    unsigned char *td;
    meInt dSize, dUsed;
    meStat stats;
    int rr;

    /* use internal fileio functions to support loading TFS dictionaries */
    if((dict->fname == NULL) || (((rr = getFileStats(dict->fname,0,&stats,NULL)) & meIOTYPE_REGULAR) == 0) ||
       (stats.stsizeHigh != 0) || (stats.stsizeLow < meDICT_HDR_SZ) ||
       ((meior.type = (rr & 0x7f)),(ffReadFileOpen(&meior,dict->fname,meRWFLAG_READ|meRWFLAG_NODIRLIST|meRWFLAG_SILENT,NULL) <= 0)))
        return mlwrite(MWABORT,(meUByte *)"Failed to open dictionary [%s]",dict->fname);
    dUsed = stats.stsizeLow - meDICT_HDR_SZ;
    dSize = dUsed + TBLINCSIZE;

    if((ffgetBuf(&meior,0,meFIOBUFSIZ) < 0) || (ffremain < meDICT_HDR_SZ) ||
       (ffbuf[0] != 0xED) || (ffbuf[1] != 0xF1))
        rr = mlwrite(MWABORT,(meUByte *)"[%s does not have correct id string]",dict->fname);
    else if((td = (unsigned char *) meMalloc(dSize)) == NULL)
        rr = meFALSE;
    else
    {
        dict->dUsed = dUsed;
        dict->dSize = dSize;
        dict->noWords = meEntryGetAddr((ffbuf+2));
        dict->tableSize = meEntryGetAddr((ffbuf+5));
        dUsed = ffremain-meDICT_HDR_SZ;
        memcpy(td,ffbuf+meDICT_HDR_SZ,dUsed);
        while(((rr=ffgetBuf(&meior,0,meFIOBUFSIZ)) > 0) && (ffremain > 0))
        {
            memcpy(td+dUsed,ffbuf,ffremain);
            dUsed += ffremain;
        }
        if(rr < 0)
        {
            free(td);
            rr = mlwrite(MWABORT,(meUByte *)"failed to read dictionary %s",dict->fname);
        }
        else
        {
            dict->table = (meDictAddr *) td;
            dict->flags |= DTACTIVE;
            meDictionaryRehash(dict);
            rr = meTRUE;
        }
    }
    ffReadFileClose(&meior,meRWFLAG_READ|meRWFLAG_SILENT);

    return rr;
}


static int ruleElementFail(const meUByte *ec, meUByte wc);

/* The append of a suffix (prefix) rule is at the end (start) of the wl bytes at ww, the edge byte
 * tested before the call */
#define ruleSuffixAppendIs(rr,ww,wl)                                             \
    (((rr)->appendLen == 0) || (((ww)[(wl)-1] == (rr)->append[(rr)->appendLen-1]) && \
                                !memcmp((rr)->append,(ww)+(wl)-(rr)->appendLen,(rr)->appendLen)))
#define rulePrefixAppendIs(rr,ww)                                                \
    (((rr)->appendLen == 0) || (((ww)[0] == (rr)->append[0]) && !memcmp((rr)->append,(ww),(rr)->appendLen)))

/* Not used for guesses, so left out of meRuleEdge: a rule whose forms are only valid in a
 * compound, or that adds a hyphen at the word's edge (hunspell's -Tier and Arbeits- forms, which
 * score as well as the word). Only the latter are left out of meRuleEdgePart */
#define RULEGUESS_ONLY      1
#define RULEGUESS_HYPHEN    2
#define ruleGuessSkip(rr,pre)                                                    \
    (((spellCmpFlag[SPELLCMP_ONLY] && ruleContHas(rr,spellCmpFlag[SPELLCMP_ONLY])) ? RULEGUESS_ONLY:0) | \
     (((rr)->appendLen && ((rr)->append[(pre) ? 0:(rr)->appendLen-1] == '-')) ? RULEGUESS_HYPHEN:0))
#define ruleEdgeUse(rr,part) (((rr)->noGuess & ((part) ? RULEGUESS_HYPHEN:(RULEGUESS_ONLY|RULEGUESS_HYPHEN))) == 0)

#define RULETBL_EDGE        0
#define RULETBL_PART        1
#define RULETBL_APPEND      2

/* Returns non-zero if rule rr of rule flag ii is in the type table's list for byte cc */
static int
spellRuleTableHas(meSpellRule *rr, int ii, int type, meUByte cc)
{
    if(type == RULETBL_APPEND)
        return ((rr->appendLen == 0) || (rr->append[(meRuleFlags[ii] & RULE_PREFIX) ? 0:rr->appendLen-1] == cc));
    return (ruleEdgeUse(rr,type) && ((rr->endingLen == 0) || !ruleElementFail(rr->ending+rr->edge,cc)));
}

/* Builds the meRuleEdge, meRuleEdgePart or meRuleAppend table of rule flag ii */
static meSpellRule ***
spellRuleTableBuild(int ii, int type)
{
    meSpellRule *rr, ***tbl, **rp;
    int cc, cnt=0;

    for(cc=0 ; cc<256 ; cc++)
        for(rr=meRuleTable[ii] ; rr != NULL ; rr=rr->next)
            if(spellRuleTableHas(rr,ii,type,(meUByte) cc))
                cnt++;
    if((tbl = meMalloc((sizeof(meSpellRule **)*256)+(sizeof(meSpellRule *)*(cnt+256)))) == NULL)
        return NULL;
    rp = (meSpellRule **) (tbl+256);
    for(cc=0 ; cc<256 ; cc++)
    {
        tbl[cc] = rp;
        for(rr=meRuleTable[ii] ; rr != NULL ; rr=rr->next)
            if(spellRuleTableHas(rr,ii,type,(meUByte) cc))
                *rp++ = rr;
        *rp++ = NULL;
    }
    return tbl;
}

/* Sets meRuleRoles, a flag's continuation flags are followed until nothing changes */
static void
spellRuleRolesBuild(void)
{
    meSpellRule *rr;
    meUByte rf, bb;
    int ii, jj, role, chg;

    memset(meRuleRoles,0,sizeof(meRuleRoles));
    for(role=SPELLROLE_BEGIN ; role<=SPELLROLE_END ; role++)
        if((rf = spellCmpFlag[role-SPELLROLE_BEGIN+SPELLCMP_BEGIN]) != 0)
            for(ii=0 ; ii<SPELLRULE_COUNT ; ii++)
                for(rr=meRuleTable[ii] ; rr != NULL ; rr=rr->next)
                    if(ruleContHas(rr,rf))
                        meRuleRoles[ii] |= (meUByte) (1 << role);
    do {
        chg = 0;
        for(ii=0 ; ii<SPELLRULE_COUNT ; ii++)
            for(rr=meRuleTable[ii] ; rr != NULL ; rr=rr->next)
                for(jj=0 ; jj<rr->subRuleLen ; jj++)
                    if((rr->subRule[jj] >= SPELLRULE_FIRST) &&
                       ((bb = meRuleRoles[rr->subRule[jj]-SPELLRULE_OFFST]) & ~meRuleRoles[ii]))
                    {
                        meRuleRoles[ii] |= bb;
                        chg = 1;
                    }
    } while(chg);
}

static int
spellRuleEdgeBuild(void)
{
    meSpellRule *rr;
    int ii, pre;

    for(ii=1, meRulePfxMixCnt=0 ; ii<SPELLRULE_COUNT ; ii++)
        if((meRuleFlags[ii] & (RULE_PREFIX|RULE_MIXABLE)) == (RULE_PREFIX|RULE_MIXABLE))
            meRulePfxMix[meRulePfxMixCnt++] = (meUByte) ii;

    for(ii=0 ; ii<SPELLRULE_COUNT ; ii++)
    {
        if(meRuleEdge[ii] != NULL)
        {
            free(meRuleEdge[ii]);
            meRuleEdge[ii] = NULL;
        }
        if(meRuleEdgePart[ii] != NULL)
        {
            free(meRuleEdgePart[ii]);
            meRuleEdgePart[ii] = NULL;
        }
        if(meRuleAppend[ii] != NULL)
        {
            free(meRuleAppend[ii]);
            meRuleAppend[ii] = NULL;
        }
        if(((rr = meRuleTable[ii]) == NULL) || (ii == SPELLRULE_REGEX))
            continue;
        pre = (meRuleFlags[ii] & RULE_PREFIX);
        meRuleGuessable[ii] = 0;
        for(rr=meRuleTable[ii] ; rr != NULL ; rr=rr->next)
        {
            if(!(rr->noGuess = (meUByte) ruleGuessSkip(rr,pre)))
                meRuleGuessable[ii] |= 1;
            if(!(rr->noGuess & RULEGUESS_HYPHEN))
                meRuleGuessable[ii] |= 2;
            rr->cont = ((spellCmpFlag[SPELLCMP_ONLY] && ruleContHas(rr,spellCmpFlag[SPELLCMP_ONLY])) ? RULECONT_ONLY:0) |
                  ((spellCmpFlag[SPELLCMP_PERMIT] && ruleContHas(rr,spellCmpFlag[SPELLCMP_PERMIT])) ? RULECONT_PERMIT:0);
        }
        if(((meRuleEdge[ii] = spellRuleTableBuild(ii,RULETBL_EDGE)) == NULL) ||
           ((meRuleAppend[ii] = spellRuleTableBuild(ii,RULETBL_APPEND)) == NULL))
            return meFALSE;
        /* the part table is only needed with compound rules, else it would be the same */
        if(spellCmpFlag[SPELLCMP_BEGIN] && ((meRuleEdgePart[ii] = spellRuleTableBuild(ii,RULETBL_PART)) == NULL))
            return meFALSE;
    }
    spellRuleRolesBuild();
    return meTRUE;
}

static int
meSpellInitDictionaries(void)
{
    meDictionary   *dict, *ldict;
    meCodePage     *cp;

    ldict = NULL;
    dict = dictHead;
    if(dict == NULL)
        return mlwrite(MWABORT,(meUByte *)"[No dictionaries]");
#if MEOPT_UNICODE
    if(spellCaseTblInit() <= 0)
        return meFALSE;
#endif
    if(!meRuleMax)
    {
        meSpellRule *rr;
        int ii=SPELLRULE_COUNT-1, ll, rl;
        meUByte bb;
        while((meRuleTable[ii] == NULL) && (--ii > 1))
            ;
        meRuleMax = ii;
        do {
            if((rr=meRuleTable[ii]) != NULL)
            {
                bb = (meRuleFlags[ii] & RULE_SUFFIX) ? RULE_SUBR_REFS:RULE_SUBR_REFP;
                do {
                    if((ll=rr->subRuleLen) > 0)
                    {
                        while(--ll >= 0)
                        {
                            rl = rr->subRule[ll] - SPELLRULE_OFFST;
                            if(meRuleTable[rl] != NULL)
                            {
                                meRuleFlags[rl] |= bb;
                                meRuleFlags[ii] |= (meRuleFlags[rl] & RULE_SUFFIX) ? RULE_SUBR_USES:RULE_SUBR_USEP;
                            }
                        }
                    }
                } while((rr = rr->next) != NULL);
            }
        } while((--ii) > 0);
        if(spellRuleEdgeBuild() <= 0)
        {
            meRuleMax = 0;
            return meFALSE;
        }
    }
    while(dict != NULL)
    {
        if(!(dict->flags & DTACTIVE) &&
           (meDictionaryLoad(dict) <= 0))
        {
            if(ldict == NULL)
                dictHead = dict->next;
            else
                ldict->next = dict->next;
            meFree(dict->fname);
            meFree(dict);
            return meFALSE;
        }
        ldict = dict;
        dict = ldict->next;
    }
    /* each code page has its own ignore dictionary */
    cp = (codePageSpell != NULL) ? codePageSpell:&codePageDefault;
    if((dictIgnr = cp->spellIgnore) == NULL)
    {
        meDictAddr *table;
        meInt dSize, dUsed;

        dUsed = sizeof(meDictAddr)*TBLMINSIZE;
        dSize = dUsed + TBLINCSIZE;
        if(((dictIgnr = (meDictionary *) meMalloc(sizeof(meDictionary))) == NULL) ||
           ((table = (meDictAddr *) meMalloc(dSize)) == NULL))
            return meFALSE;
        memset(table,0,dUsed);
        dictIgnr->dSize = dSize;
        dictIgnr->dUsed = dUsed;
        dictIgnr->table = table;
        dictIgnr->noWords = 0;
        dictIgnr->tableSize = TBLMINSIZE;
        dictIgnr->flags = DTACTIVE;
        dictIgnr->fname = NULL;
        dictIgnr->next = NULL;
        cp->spellIgnore = dictIgnr;
    }
    return meTRUE;
}

static meDictionary *
meDictionaryFind(int flag)
{
    meDictionary *dict;
    meUByte fname[meBUF_SIZE_MAX], tmp[meBUF_SIZE_MAX];
    int found;

    if(meGetString((meUByte *)"Dictionary name",MLFILECASE,0,tmp,meBUF_SIZE_MAX) <= 0)
        return meFALSE;

    if(!fileLookup(tmp,extDictCnt,extDictLst,meFL_CHECKPATH|meFL_USESRCHPATH,fname))
    {
        meStrcpy(fname,tmp);
        found = 0;
    }
    else
        found = 1;
    dict = dictHead;
    while(dict != NULL)
    {
        if(!fnamecmp(dict->fname,fname))
            return dict;
        dict = dict->next;
    }
    if(!(flag & 1) ||
       (!found && !(flag & 2)))
    {
        mlwrite(MWABORT|MWCLEXEC,(meUByte *)"[Failed to find dictionary %s]",fname);
        return NULL;
    }
    if(((dict = (meDictionary *) meMalloc(sizeof(meDictionary))) == NULL) ||
       ((dict->fname = meStrdup(fname)) == NULL))
        return NULL;
    dict->table = NULL;
    dict->flags = 0;
    dict->next = dictHead;
    dictHead = dict;
    if(!found || (flag & 4))
    {
        meDictAddr *table;
        meInt tableSize, dSize, dUsed;
        tableSize = TBLMINSIZE;
        dUsed = sizeof(meDictAddr)*tableSize;
        dSize = dUsed + TBLINCSIZE;
        if((table = (meDictAddr *) meMalloc(dSize)) == NULL)
            return NULL;
        memset(table,0,dUsed);
        dict->dSize = dSize;
        dict->dUsed = dUsed;
        dict->table = table;
        dict->noWords = 0;
        dict->tableSize = tableSize;
        dict->flags = (DTACTIVE | DTCREATE);
    }
    return dict;
}

static void
meDictWordDump(meDictWord *ent, meUByte *buff)
{
    meUByte *ss=meWordGetWord(ent), *dd=buff;
#if !MEOPT_UNICODE
    meUByte cc;
#endif
    int len;

    len = meWordGetWordLen(ent);
#if MEOPT_UNICODE
    dd += spellBytesToUtf8(dd,ss,len);
#else
    do {
        cc = *ss++;
        *dd++ = toDisplayCharset(cc);
    } while(--len > 0);
#endif

    len = meWordGetFlagLen(ent);
    if(meWordGetErrorFlag(ent))
        *dd++ = '>';
    else if(meWordGetNoSuggestFlag(ent))
        *dd++ = '!';
    else if(len)
        *dd++ = '/';
    if(len)
    {
        ss = meWordGetFlag(ent);
#if MEOPT_UNICODE
        dd += spellBytesToUtf8(dd,ss,len);
#else
        do {
            cc = *ss++;
            *dd++ = toDisplayCharset(cc);
        } while(--len > 0);
#endif
    }
    *dd = '\0';
}

int
dictionaryAdd(int f, int n)
{
    meDictionary *dict;

    if(n == 0)
        f = 7;
    else if(n > 0)
        f = 3;
    else
        f = 1;
    if((dict = meDictionaryFind(f)) == NULL)
        return meFALSE;
    if(n < 0)
    {
        meDictAddr *tbl;
        meInt tableSize, ii, off;

        if(meModeTest(frameCur->windowCur->buffer->mode,MDVIEW))
            /* don't allow character insert if in read only */
            return rdonly();
        if((meSpellInitDictionaries() <= 0) ||
           (lineInsertString(0,(meUByte *)"Dictionary: ") <= 0) ||
           (lineInsertString(0,dict->fname) <= 0) ||
           (lineInsertNewline(0) <= 0) ||
           (lineInsertNewline(0) <= 0))
            return meABORT;

        tableSize = dict->tableSize;
        tbl = dict->table;
        frameCur->windowCur->dotOffset = 0;
        for(ii=0 ; ii<tableSize ; ii++)
        {
            off = meEntryGetAddr(tbl[ii]);
            while(off != 0)
            {
                meDictWord *ent;
                meUByte buff[meBUF_SIZE_MAX];

                ent = (meDictWord *) mePtrOffset(tbl,off);
                off = meWordGetAddr(ent);
                if(meWordGetWord(ent)[0] != '\0')
                {
                    meDictWordDump(ent,buff);
                    if((lineInsertString(0,buff) <= 0) ||
                       (lineInsertNewline(0) <= 0))
                        return meABORT;
                }
            }
        }
    }
    return meTRUE;
}


int
spellRuleAdd(int f, int n)
{
    meSpellRule  *rr;
    meRuleMax = 0;
    if(n == 0)
    {
        for(n=0 ; n<SPELLRULE_COUNT; n++)
        {
            while((rr=meRuleTable[n]) != NULL)
            {
                meRuleTable[n] = rr->next;
                free(rr);
            }
            meRuleFlags[n] = 0;
        }
        hyphenCheck = 1;
        maxScore = meSCORE_MAX;
        memset(spellCmpFlag,0,sizeof(spellCmpFlag));
        spellCmpMin = spellCMPMIN_DEFAULT;
#if MEOPT_UNICODE
        spellIgnoreCnt = 0;
#endif
        if(meRuleClassCnt)
        {
            free(meRuleClassLst);
            meRuleClassLst = NULL;
            meRuleClassCnt = 0;
        }
        /* reset the find-words */
        if(sfwMsk != NULL)
        {
            free(sfwMsk);
            sfwMsk = NULL;
        }
    }
    else
    {
        meSpellRule   *pr;
        meUByte *ss, cc, bb, rl, al;
        meUByte buff[meBUF_SIZE_MAX];
        int rule, ll;

        if((rule = mlCharReply((meUByte *)"Rule flag: ",0,NULL,NULL)) < 0)
            return meABORT;
        if(f == meFALSE)
        {
            if(rule == '-')
            {
                if((rule = mlyesno((meUByte *)"Enable hyphen")) == meABORT)
                    return meABORT;
                hyphenCheck = (meUByte) rule;
                return meTRUE;
            }
            if(rule == '@')
            {
                /* a rules file, read as single byte in the spelling code page */
                if(meGetString((meUByte *)"Rules file",MLFILECASE,0,buff,meBUF_SIZE_MAX) <= 0)
                    return meABORT;
                if(codePageSpell == NULL)
                    return mlwrite(MWABORT,(meUByte *)"[No spelling code page]");
#if MEOPT_UNICODE
                return execFileCodePage(buff,codePageSpell);
#else
                return execFile(buff,meFALSE,1);
#endif
            }
            if(rule == '#')
            {
                if(meGetString((meUByte *)"Guess score",MLNOSPACE,0,buff,meBUF_SIZE_MAX) <= 0)
                    return meABORT;
                maxScore = ((ll = meAtoi(buff)) > 255) ? 255:ll;
                return meTRUE;
            }
            if(rule == '+')
            {
                meUByte vv[meBUF_SIZE_MAX];
                if((meGetString((meUByte *)"Compound option",MLNOSPACE,0,buff,meBUF_SIZE_MAX) <= 0) ||
                   (meGetString((meUByte *)"Value",MLNOSPACE,0,vv,meBUF_SIZE_MAX) <= 0))
                    return meABORT;
                if(!meStrcmp(buff,"ignore"))
                {
                    /* 4 hex digit code points, a rules file is in the code page which lacks them.
                     * Only a Unicode build can have such a char in a word */
                    meUByte *ss=vv;
                    meUInt uc;
                    int cnt=0;
                    for( ; *ss != '\0' ; ss += 4)
                    {
                        for(uc=0,ll=0 ; (ll < 4) && isXDigit(ss[ll]) ; ll++)
                            uc = (uc << 4) | hexToNum(ss[ll]);
                        if((ll < 4) || (cnt >= 8))
                            return mlwrite(MWABORT,(meUByte *)"[Invalid ignore chars %s]",vv);
#if MEOPT_UNICODE
                        spellIgnoreChr[cnt] = uc;
#endif
                        cnt++;
                    }
#if MEOPT_UNICODE
                    spellIgnoreCnt = cnt;
#endif
                    return meTRUE;
                }
                for(ll=0 ; (ll <= SPELLCMP_MIN) && meStrcmp(buff,spellCmpNames[ll]) ; ll++)
                    ;
                if(ll > SPELLCMP_MIN)
                    return mlwrite(MWABORT,(meUByte *)"[Unknown compound option %s]",buff);
                if(ll == SPELLCMP_MIN)
                {
                    if((rule = meAtoi(vv)) < 1)
                        return mlwrite(MWABORT,(meUByte *)"[Invalid compound min %s]",vv);
                    spellCmpMin = (meUByte) ((rule > meWORD_SIZE_MAX) ? meWORD_SIZE_MAX:rule);
                    return meTRUE;
                }
#if MEOPT_UNICODE
                if((spellUtf8ToBytes(buff,vv,meBUF_SIZE_MAX) != 1) || (buff[0] == spellBYTE_NONE))
#else
                if(((buff[0] = vv[0]) == '\0') || (vv[1] != '\0'))
#endif
                    return mlwrite(MWABORT,(meUByte *)"[Invalid compound flag %s]",vv);
                spellCmpFlag[ll] = buff[0];
                return meTRUE;
            }
            if(rule == '*')
            {
                rule = SPELLRULE_REGEX;
                if((meGetString((meUByte *)"Rule",MLNOSPACE,0,buff,meBUF_SIZE_MAX) <= 0) ||
                   ((rr = meMalloc(sizeof(meSpellRule)+(ll=(int) meStrlen(buff)))) == NULL))
                    return meABORT;
                rr->ending = rr->subRule;
                memcpy(rr->ending,buff,ll+1);
                rr->remove = NULL;
                rr->append = NULL;
                rr->endingLen = 0;
                rr->edge = 0;
                rr->removeLen = 0;
                rr->appendLen = 0;
                rr->changeLen = 0;
                rr->subRuleLen = 0;
            }
            else
                return mlwrite(MWABORT,(meUByte *)"[Invalid spell special rule flag]");
        }
#if MEOPT_UNICODE
        /* a flag is a byte of the spelling code page */
        else if(spellCaseTblInit() <= 0)
            return meABORT;
        else if((rule >= 0x80) && ((rule = spellUniToByte(rule)) == spellBYTE_NONE))
            return mlwrite(MWABORT,(meUByte *)"[Invalid spell rule flag]");
#endif
        else if((rule < SPELLRULE_FIRST) || (rule > SPELLRULE_LAST))
            return mlwrite(MWABORT,(meUByte *)"[Invalid spell rule flag]");
        else
        {
            meUByte ee[255];
            int es=0;

            rule -= SPELLRULE_OFFST;
            if((meGetString((meUByte *)"Ending",MLNOSPACE,0,buff,255) <= 0) ||
               ((ll = (int) meStrlen(buff) + 1),
                (meGetString((meUByte *)"Remove",MLNOSPACE,0,buff+ll,meAFFIX_SIZE_MAX) <= 0)) ||
               ((rl = (meUByte) meStrlen(buff+ll)),
                (meGetString((meUByte *)"Append",MLNOSPACE,0,buff+ll+rl,meAFFIX_SIZE_MAX) <= 0)) ||
               ((al = (meUByte) meStrlen(buff+ll+rl)),
                (meGetString((meUByte *)"Sub-rules",MLNOSPACE,0,buff+ll+rl+al,meWORD_FLAG_MAX) <= 0)))
                return meABORT;
#if MEOPT_UNICODE
            {
                /* the strings to the dictionary's bytes */
                meUByte rs[meAFFIX_SIZE_MAX+1], as[meAFFIX_SIZE_MAX+1], sr[meWORD_FLAG_MAX+1];
                memcpy(rs,buff+ll,rl);
                rs[rl] = '\0';
                memcpy(as,buff+ll+rl,al);
                as[al] = '\0';
                meStrcpy(sr,buff+ll+rl+al);
                ll = spellUtf8ToBytes(buff,buff,255) + 1;
                rl = (meUByte) spellUtf8ToBytes(buff+ll,rs,meAFFIX_SIZE_MAX);
                al = (meUByte) spellUtf8ToBytes(buff+ll+rl,as,meAFFIX_SIZE_MAX);
                spellUtf8ToBytes(buff+ll+rl+al,sr,meWORD_FLAG_MAX);
            }
#endif

            ss = buff;
            bb = 0;
            f = 0;
            while((cc=*ss++) != '\0')
            {
                es = bb;
                if(cc == '[')
                {
                    meUByte c2, ff;
                    if((cc = *ss++) == '^')
                    {
                        ff = 0x01;
                        cc = *ss++;
                    }
                    else
                        ff = 0;
                    if((cc == '\0') || (cc == ']') || ((c2 = *ss++) == '\0'))
                        cc = '\0';
                    else if(c2 == ']')
                    {
                        if(ff)
                            ee[bb++] = ff;
                        ee[bb++] = cc;
                    }
                    else
                    {
                        meRegexClass rc;
                        int ci;
                        ee[bb++] = ff|0x02;
                        meRegexClassClearAll(rc);
                        meRegexClassSet(rc,cc);
                        meRegexClassSet(rc,c2);
                        while(((cc = *ss++) != '\0') && (cc != ']'))
                            meRegexClassSet(rc,cc);
                        if((ci = meRuleClassCnt))
                        {
                            while((--ci > 0) && meRegexClassCmp(rc,meRuleClassLst[ci]))
                                ;
                        }
                        if(!ci)
                        {
                            if((meRuleClassCnt & 0x1f) == 0)
                            {
                                /* the index is stored as one byte of the ending, so 1 to 255 */
                                if(meRuleClassCnt > 0xff)
                                    return mlwrite(MWABORT,(meUByte *)"[Spell rule - too many different char classes]");
                                if((meRuleClassLst = meRealloc(meRuleClassLst,sizeof(meRegexClass)*(meRuleClassCnt+0x20))) == NULL)
                                    return meABORT;
                            }
                            /* don't use idx 0 as this would create a \0 terminater */
                            if((ci = meRuleClassCnt++) == 0)
                            {
                                meRuleClassCnt = 2;
                                ci = 1;
                            }
                            meRegexClassCpy(meRuleClassLst[ci],rc);
                        }
                        ee[bb++] = (meUByte) ci;
                    }
                    if(cc == 0)
                        return mlwrite(MWABORT,(meUByte *)"[Spell rule - bad class in ending]");
                }
                else if(cc == '.')
                    ee[bb++] = 0x04;
                else
                    ee[bb++] = cc;
                f++;
            }
            ee[bb] = '\0';
            if(f < rl)
                return mlwrite(MWABORT,(meUByte *)"[Spell rule - cennot remove more chars than tested]");
            cc = (meUByte) meStrlen(buff+ll+rl+al);
            if((rr = meMalloc(sizeof(meSpellRule)+cc+rl+al+bb)) == NULL)
                return meABORT;
            rr->remove = rr->subRule+cc;
            rr->append = rr->remove+rl;
            rr->ending = rr->append+al;
            memcpy(rr->subRule,buff+ll+rl+al,cc);
            rr->subRuleLen = cc;
            memcpy(rr->remove,buff+ll,rl+al);
            rr->removeLen = rl;
            rr->appendLen = al;
            memcpy(rr->ending,ee,bb+1);
            rr->endingLen = f;
            rr->changeLen = al - rl;
            rr->edge = (meUByte) es;
            if(n < 0)
            {
                meRuleFlags[rule] |= RULE_PREFIX;
                rr->edge = 0;
                n = -n;
            }
            else
                meRuleFlags[rule] |= RULE_SUFFIX;
            if((meRuleFlags[rule] & (RULE_PREFIX|RULE_SUFFIX)) == (RULE_PREFIX|RULE_SUFFIX))
                return mlwrite(MWABORT,(meUByte *)"[Spell rule flag cannot be used as prefix and suffix]");
            if(n & 2)
                meRuleFlags[rule] |= RULE_MIXABLE;
        }
        if((pr = meRuleTable[rule]) == NULL)
        {
            rr->next = NULL;
            meRuleTable[rule] = rr;
        }
        else
        {
            for(;; pr = pr->next)
            {
                if(!meStrcmp(rr->ending,pr->ending))
                {
                    rr->ending = pr->ending;
                    break;
                }
                if(pr->next == NULL)
                    break;
            }
            rr->next = pr->next;
            pr->next = rr;
        }
    }
    return meTRUE;
}

/* Note the return value for this is:
 * meABORT - there was a major failure (i.e. couldn't open the file)
 * meFALSE - user quit
 * meTRUE  - succeded
 * this is used by the exit function which ignore the major failures
 */
static int
meDictionarySave(meDictionary *dict, int n)
{
    meRegNode *rNd;
    int ii;

    if(!(dict->flags & DTCHNGD))
        return meTRUE;

    /* Never auto-save created dictionaries */
    if((dict->flags & DTCREATE) ||
       ((n & 0x01) &&
        (((rNd=regFind(NULL,(meUByte *)SP_REG_ROOT "/" SP_REGI_SAVE))==NULL) || (regGetLong(rNd,0) == 0))))
    {
        meUByte prompt[meBUF_SIZE_MAX];
        int  ret;
        meStrcpy(prompt,dict->fname);
        meStrcat(prompt,": Save dictionary");
        if((ret = mlyesno(prompt)) < 0)
        {
            ctrlg(meFALSE,1);
            return meFALSE;
        }
        if(ret == meFALSE)
            return meTRUE;
        if(dict->flags & DTCREATE)
        {
            meUByte fname[meBUF_SIZE_MAX], *pp, *ss;
            /* if the ctreated dictionary does not have a complete path then
             * either use $user-path or get one */
            if(meStrrchr(dict->fname,DIR_CHAR) != NULL)
                meStrcpy(fname,dict->fname);
            else if(meUserPath != NULL)
            {
                meStrcpy(fname,meUserPath);
                meStrcat(fname,dict->fname);
            }
            else
            {
                ss = dict->fname;
                if(inputFileName((meUByte *)"Save to directory",fname,1) <= 0)
                    return meFALSE;
                pp = fname + meStrlen(fname);
                if(pp[-1] != DIR_CHAR)
                    *pp++ = DIR_CHAR;
                meStrcpy(pp,ss);
            }

            if(((ii=(int) meStrlen(fname)) < 4) ||
#ifdef _FILE_CASE_INSENSE
               meStricmp(fname+ii-4,(const meUByte *)".edf")
#else
               meStrcmp(fname+ii-4,".edf")
#endif
               )
                meStrcpy(fname+ii,".edf");
            free(dict->fname);
            dict->fname = meStrdup(fname);
        }
    }
    if(ffWriteFileOpen(&meiow,dict->fname,meRWFLAG_WRITE,NULL) > 0)
    {
        meUByte header[8];
#if MEOPT_UNICODE
        meiow.encoding = meENCODING_RAW;
#endif

        header[0] = 0xED;
        header[1] = 0xF1;
        meEntrySetAddr(header+2,dict->noWords);
        meEntrySetAddr(header+5,dict->tableSize);

        if(ffWriteFileWrite(&meiow,8,header,0) > 0)
            ffWriteFileWrite(&meiow,dict->dUsed,(meUByte *) dict->table,0);
        if(ffWriteFileClose(&meiow,meRWFLAG_WRITE,NULL) > 0)
        {
            dict->flags &= ~DTCHNGD;
            return meTRUE;
        }
    }
    return mlwrite(MWABORT|MWPAUSE,(meUByte *)"[Failed to write dictionary %s]",dict->fname);
}

/* Note the return value for this is:
 * meABORT - there was a major failure (i.e. couldn't open the file)
 * meFALSE - user quit
 * meTRUE  - succeded
 * this is used by the exit function which ignore the major failures
 */
int
dictionarySave(int f, int n)
{
    meDictionary   *dict;

    if(n & 0x02)
    {
        dict = dictHead;
        while(dict != NULL)
        {
            if((f=meDictionarySave(dict,n)) <= 0)
                return f;
            dict = dict->next;
        }
    }
    else
    {
        /* when saving a single disable the prompt */
        if(((dict = meDictionaryFind(0)) == NULL) ||
           ((f=meDictionarySave(dict,0)) <= 0))
            return f;
    }

    return meTRUE;
}

/* returns true if any dictionary needs saving */
int
anyChangedDictionary(void)
{
    meDictionary *dict;

    dict = dictHead;
    while(dict != NULL)
    {
        if(dict->flags & DTCHNGD)
            return meTRUE;
        dict = dict->next;
    }
    return meFALSE;
}

static void
meDictionaryFree(meDictionary *dict)
{
    meNullFree(dict->table);
    meNullFree(dict->fname);
    free(dict);
}

/* dictionaryDelete
 *
 * Argument is a bitmask where:
 *
 * 0x01 prompt before losing changes
 * 0x02 delete ignore dictionary
 * 0x04 delete all non-ignore dictionaries
 */
int
dictionaryDelete(int f, int n)
{
    /* reset the find-words */
    if(sfwMsk != NULL)
    {
        free(sfwMsk);
        sfwMsk = NULL;
    }
    if(n & 0x04)
    {
        /* the ignore dictionaries of all code pages */
        meCodePage *cp=&codePageDefault;
        do {
            if(cp->spellIgnore != NULL)
            {
                meDictionaryFree(cp->spellIgnore);
                cp->spellIgnore = NULL;
            }
        } while((cp = cp->next) != NULL);
        dictIgnr = NULL;
        if(!(n & 0x02))
            /* just remove the ignore */
            return meTRUE;
    }

    if(n & 0x02)
    {
        meDictionary *dd;

        while((dd=dictHead) != NULL)
        {
            if((n & 0x01) && (meDictionarySave(dd,0x01) <= 0))
                return meFALSE;
            dictHead = dd->next;
            meDictionaryFree(dd);
        }
    }
    else
    {
        meDictionary *dict, *dd;

        if((dict = meDictionaryFind(0)) == NULL)
            return meFALSE;

        if((n & 0x01) && (meDictionarySave(dict,0x01) <= 0))
            return meFALSE;
        if(dict == dictHead)
            dictHead = dict->next;
        else
        {
            dd = dictHead;
            while(dd->next != dict)
                dd = dd->next;
            dd->next = dict->next;
        }
        meDictionaryFree(dict);
    }
    return meTRUE;
}


#if MEOPT_UNICODE
/* The class of the char at off: 2 a letter, 1 a digit or other word char, 0 not a word char */
static int
spellLineCharClass(meLine *lp, int off)
{
    meUInt uc=meLineGetChar(lp,off);
    meUByte pp;
    if(uc < 0x80)
        return (isAlpha(uc)) ? 2:((isAlphaNum(uc)) ? 1:0);
    meUtf8Decode(lp->text+off,lp->length-off,&uc);
    if(meUniIsRaw(uc) || (uc == 0))
        return 0;
    if((uc == 0x200C) || (uc == 0x200D))
        return 1;
    pp = meUniProps(uc);
    return (meUniPropIsAlpha(pp)) ? 2:((meUniPropIsWord(pp)) ? 1:0);
}
#define spellLineIsAlphaNum(lp,off) (spellLineCharClass((lp),(off)) != 0)

/* Non-zero if the char at off can continue a word after a letter: in set s, or a char the
 * dictionaries hold as one in set s, or one they drop */
static int
spellLineIsSpllExt(meLine *lp, int off)
{
    meUInt uc=meLineGetChar(lp,off);
    if(uc >= 0x80)
    {
        meUtf8Decode(lp->text+off,lp->length-off,&uc);
        if((uc = spellUniEquiv(uc)) == 0)
            return 1;
        if(uc >= 0x80)
            return 0;
    }
    return isSpllExt(uc);
}
#define spellLineIsSpllWord(lp,off) (spellLineIsAlphaNum((lp),(off)) || spellLineIsSpllExt((lp),(off)))

static int
meSpellGetCurrentWord(meUByte *word)
{
    meWindow *cwp=frameCur->windowCur;
    meLine *lp=cwp->dotLine;
    meUByte *dp=word;
    int cl, ll, alnm, nalnm=1, alphaCnt=0;
    
    for(;;)
    {
        alnm = nalnm;
        cl = spellLineCharClass(lp,cwp->dotOffset);
        if(!cl && !(alnm && spellLineIsSpllExt(lp,cwp->dotOffset)))
            break;
        ll = meLineNextChar(lp,cwp->dotOffset) - cwp->dotOffset;
        if((ll == 0) || ((dp-word)+ll >= meWORD_SIZE_MAX))
            break;
        if(cl == 2)
            alphaCnt = 1;
        nalnm = cl;
        memcpy(dp,lp->text+cwp->dotOffset,ll);
        dp += ll;
        cwp->dotOffset += ll;
    }
    *dp = 0;
    if(!alphaCnt)
        return -1;
    return (int) (dp - word);
}
#else
#define spellLineIsAlphaNum(lp,off) isAlphaNum(meLineGetChar((lp),(off)))
#define spellLineIsSpllWord(lp,off) isSpllWord(meLineGetChar((lp),(off)))

static int
meSpellGetCurrentWord(meUByte *word)
{
    register meWindow *cwp=frameCur->windowCur;
    register meUByte *dp, c, alnm, nalnm=1;
    register int sz=0, alphaCnt=0;

    dp = (meUByte *) word;
    do
    {
        alnm = nalnm;
        c = meLineGetChar(cwp->dotLine,cwp->dotOffset);
        cwp->dotOffset++;
        *dp++ = c;
        if(isAlpha(c))
            alphaCnt = 1;
        nalnm = isAlphaNum(c);
    } while((++sz < meWORD_SIZE_MAX) && (nalnm || (alnm && isSpllExt(c))));

    dp[-1] = 0;
    cwp->dotOffset--;
    if(!alphaCnt)
        return -1;

    return sz - 1;
}
#endif

#define wordPrefixRuleAdd(bwd,rr)         memcpy((bwd),(rr)->append,(rr)->appendLen);
#define wordPrefixRuleRemove(bwd,rr)                                             \
do {                                                                             \
    if((rr)->removeLen)                                                          \
        memcpy((bwd),(rr)->remove,(rr)->removeLen);                              \
} while(0)

#define wordSuffixRuleGetEnd(wd,wlen,rr)  ((wd)+(wlen)-(rr)->removeLen)
#define wordSuffixRuleAdd(ewd,rr)                                                \
do {                                                                             \
    if((rr)->appendLen)                                                          \
        memcpy((ewd),(rr)->append,(rr)->appendLen);                              \
} while(0)
#define wordSuffixRuleRemove(ewd,rr)                                             \
do {                                                                             \
    if((rr)->removeLen)                                                          \
        memcpy((ewd),(rr)->remove,(rr)->removeLen);                              \
} while(0)

static int
ruleEndingCmp(meUByte *ww, meUByte *ending)
{
    meUByte wc, ec, rc;
    while((ec = *ending++) != 0)
    {
        if((wc = *ww++) == 0)
            return 1;
        if(ec & 0xf8)
        {
            if(wc != ec)
                return 1;
        }
        else if(ec & 0x02)
        {
            rc = *ending++;
            if(meRegexClassTest(meRuleClassLst[rc],wc))
            {
                if(ec & 0x01)
                    return 1;
            }
            else if((ec & 0x01) == 0)
                return 1;
        }
        else if((ec & 0x01) && (wc == *ending++))
            return 1;
    }
    return 0;
}

/* Returns non-zero if char wc fails the one ending element ec, as ruleEndingCmp tests it */
static int
ruleElementFail(const meUByte *ec, meUByte wc)
{
    meUByte cc=*ec;
    if(cc & 0xf8)
        return (wc != cc);
    if(cc & 0x02)
        return ((meRegexClassTest(meRuleClassLst[ec[1]],wc) != 0) == ((cc & 0x01) != 0));
    if(cc & 0x01)
        return (wc == ec[1]);
    return 0;
}
#define rulePrefixEdgeFail(rr,wd)      ruleElementFail((rr)->ending+(rr)->edge,(wd)[0])
#define ruleSuffixEdgeFail(rr,wd,wlen) ruleElementFail((rr)->ending+(rr)->edge,(wd)[(wlen)-1])

static meUByte *
wordApplyPrefixRule(meUByte *wd, int wlen, meSpellRule *rr)
{
    meUByte *nw;
    int len;

    if((rr->removeLen > wlen) || (((len=rr->endingLen) != 0) && ((len > wlen) || rulePrefixEdgeFail(rr,wd) || ((len > 1) && ruleEndingCmp(wd,rr->ending)))))
        return NULL;
    nw = wd - rr->changeLen;
    wordPrefixRuleAdd(nw,rr);
    return nw;
}

static meUByte *
wordApplySuffixRule(meUByte *wd, int wlen, meSpellRule *rr)
{
    meUByte *ew, len;

    ew = wd+wlen;
    if((rr->removeLen > wlen) || (((len=rr->endingLen) != 0) && ((len > wlen) || ruleSuffixEdgeFail(rr,wd,wlen) || ((len > 1) && ruleEndingCmp(ew-len,rr->ending)))))
        return NULL;
    ew -= rr->removeLen;
    wordSuffixRuleAdd(ew,rr);
    return ew;
}


#define wordCheck(word,len) wordCheckCmp((word),(len),1)


/* Returns non-zero if a form of the homonym with flag group gf (gl bytes), with prefix pr and
 * suffixes s1, s2 applied (NULL if not), can play role, as hunspell's compound_check and
 * affix checks decide it */
static int
wordFormRole(const meUByte *gf, int gl, int role, meSpellRule *pr, meSpellRule *s1, meSpellRule *s2)
{
    meUByte ff, cf;
    if(role == SPELLROLE_WORD)
    {
        if(((ff=spellCmpFlag[SPELLCMP_ONLY]) != 0) &&
           ((memchr(gf,ff,gl) != NULL) || ruleContHas(pr,ff) || ruleContHas(s1,ff) || ruleContHas(s2,ff)))
            return 0;
        if((pr == NULL) && (s1 == NULL) && ((ff=spellCmpFlag[SPELLCMP_NEEDAFFIX]) != 0) && (memchr(gf,ff,gl) != NULL))
            return 0;
        return 1;
    }
    if((pr == NULL) && (s1 == NULL) && ((ff=spellCmpFlag[SPELLCMP_NEEDAFFIX]) != 0) && (memchr(gf,ff,gl) != NULL))
        return 0;
    if(((ff=spellCmpFlag[role-SPELLROLE_BEGIN+SPELLCMP_BEGIN]) == 0) ||
       ((memchr(gf,ff,gl) == NULL) && !ruleContHas(pr,ff) && !ruleContHas(s1,ff) && !ruleContHas(s2,ff)))
        return 0;
    cf = spellCmpFlag[SPELLCMP_PERMIT];
    if(role == SPELLROLE_END)
    {
        if((pr != NULL) && !ruleContHas(pr,cf))
            return 0;
        if((pr == NULL) && ((ff=spellCmpFlag[SPELLCMP_ONLY]) != 0) && (ruleContHas(s1,ff) || ruleContHas(s2,ff)))
            return 0;
        return 1;
    }
    if(((s1 != NULL) && !ruleContHas(s1,cf)) || ((s2 != NULL) && !ruleContHas(s2,cf)))
        return 0;
    if(((ff=spellCmpFlag[SPELLCMP_END]) != 0) && (ruleContHas(pr,ff) || ruleContHas(s1,ff) || ruleContHas(s2,ff)))
        return 0;
    if((role == SPELLROLE_BEGIN) && ((ff=spellCmpFlag[SPELLCMP_MIDDLE]) != 0) &&
       (ruleContHas(pr,ff) || ruleContHas(s1,ff) || ruleContHas(s2,ff)))
        return 0;
    return 1;
}

/* Returns non-zero if a homonym of wd has rule flags f1 and f2 (0 for none) in the same flag
 * group and its form with the affixes applied can play role */
static int
wordAffixFound(meDictWord *wd, int role, meUByte f1, meUByte f2, meSpellRule *pr, meSpellRule *s1, meSpellRule *s2)
{
    meUByte *fp=meWordGetFlag(wd), *fe, *ge;
    for(fe=fp+meWordGetFlagLen(wd) ; fp<fe ; fp=ge+1)
    {
        if((ge = memchr(fp,SPELLRULE_SEP,fe-fp)) == NULL)
            ge = fe;
        if((memchr(fp,f1,ge-fp) != NULL) && (!f2 || (memchr(fp,f2,ge-fp) != NULL)) &&
           wordFormRole(fp,(int) (ge-fp),role,pr,s1,s2))
            return 1;
    }
    return 0;
}

/* Returns non-zero if a homonym of dictionary hit wd can play role without an affix */
static int
wordFound(meDictWord *wd, int role)
{
    meUByte *fp=meWordGetFlag(wd), *fe, *ge;
    if(meWordGetErrorFlag(wd))
        return (role == SPELLROLE_WORD);
    if(role == SPELLROLE_WORD)
    {
        meUByte of=spellCmpFlag[SPELLCMP_ONLY], hf=spellCmpFlag[SPELLCMP_NEEDAFFIX], bad=0, cc;
        if(!of && !hf)
            return 1;
        for(fe=fp+meWordGetFlagLen(wd) ; fp<fe ; fp++)
        {
            if((cc = *fp) == SPELLRULE_SEP)
            {
                if(!bad)
                    return 1;
                bad = 0;
            }
            else if((cc == of) || (cc == hf))
                bad = 1;
        }
        return !bad;
    }
    fe = fp+meWordGetFlagLen(wd);
    if(fp == fe)
        return (role == SPELLROLE_WORD);
    for( ; fp<=fe ; fp=ge+1)
    {
        if((ge = memchr(fp,SPELLRULE_SEP,fe-fp)) == NULL)
            ge = fe;
        if(wordFormRole(fp,(int) (ge-fp),role,NULL,NULL,NULL))
            return 1;
    }
    return 0;
}

static meDictWord *
wordTryAffixRules(meUByte *word, int wlen, int role)
{
    meDictionary *dict;
    meSpellRule *rr, **rp;
    meDictWord *wd;
    int ii, jj;
    meUByte sfxNot, sfxNeed, pfxNot, pfxNeed;

    /* rules wordFormRole would reject are not tried: for a word on its own one whose forms are only
     * valid in a compound, a suffix on a begin or middle part and a prefix on an end part without
     * the permit flag */
    sfxNot = pfxNot = (role == SPELLROLE_WORD) ? RULECONT_ONLY:0;
    sfxNeed = ((role == SPELLROLE_BEGIN) || (role == SPELLROLE_MIDDLE)) ? RULECONT_PERMIT:0;
    pfxNeed = (role == SPELLROLE_END) ? RULECONT_PERMIT:0;
    /* Try all the suffix rules to see if we can derive the word from another */
    ii = meRuleMax;
    do
    {
        if(meRuleAppend[ii] == NULL)
            continue;
        if(meRuleFlags[ii] & RULE_SUFFIX)
        {
            rp = meRuleAppend[ii][word[wlen-1]];
            while((rr = *rp++) != NULL)
            {
                int len, slen, clen, elen;
                clen = rr->changeLen;
                elen = rr->endingLen;
                if((wlen >= elen+clen) && !(rr->cont & sfxNot) && ((rr->cont & sfxNeed) == sfxNeed))
                {
                    int alen, nlen=wlen - clen;
                    alen = rr->appendLen;
                    if(ruleSuffixAppendIs(rr,word,wlen))
                    {
                        meUByte ff;
                        wordSuffixRuleRemove(word+wlen-alen,rr);
                        if((elen == 0) || !ruleEndingCmp(word+nlen-elen,rr->ending))
                        {
                            dict = dictHead;
                            while(dict != NULL)
                            {
                                if(((wd=meDictionaryLookupWord(dict,word,nlen)) != NULL) && wordAffixFound(wd,role,ii+SPELLRULE_OFFST,0,NULL,rr,NULL))
                                {
                                    /* got <base>S1(bs) - return */
                                    memcpy(word+wlen-alen,rr->append,alen);
                                    return wd;
                                }
                                dict = dict->next;
                            }
                            /* check for prefix subRules in the current suffix */
                            slen = rr->subRuleLen;
                            while(--slen >= 0)
                            {
                                ff = rr->subRule[slen]-SPELLRULE_OFFST;
                                if(meRuleFlags[ff] & RULE_PREFIX)
                                {
                                    meSpellRule *pr = meRuleTable[ff];
                                    while(pr != NULL)
                                    {
                                        meUByte *nw;
                                        int pnlen, pelen;

                                        if((nlen > pr->appendLen) && rulePrefixAppendIs(pr,word))
                                        {
                                            pnlen = nlen - pr->changeLen;
                                            nw = word + pr->changeLen;
                                            wordPrefixRuleRemove(nw,pr);
                                            if(((pelen=pr->endingLen) == 0) || !ruleEndingCmp(nw,pr->ending))
                                            {
                                                dict = dictHead;
                                                while(dict != NULL)
                                                {
                                                    /* note the prefix is a subRule of the suffix rule (ii) so the word must have the suffix flag not the preffix */
                                                    if(((wd=meDictionaryLookupWord(dict,nw,pnlen)) != NULL) && wordAffixFound(wd,role,ii+SPELLRULE_OFFST,0,pr,rr,NULL))
                                                    {
                                                        /* got P1(S1)<base>S1(bs) - return */
                                                        wordPrefixRuleAdd(word,pr);
                                                        memcpy(word+wlen-alen,rr->append,alen);
                                                        return wd;
                                                    }
                                                    dict = dict->next;
                                                }
                                            }
                                            wordPrefixRuleAdd(word,pr);
                                        }
                                        pr = pr->next;
                                    }
                                }
                            }
                            /* No suitable prefix in the suffix subRules, next check to see if another affix rule has this suffix rule as a sub-rule */
                            if((ff=meRuleFlags[ii] & (RULE_SUBR_REFS|RULE_SUBR_REFP)) != 0)
                            {
                                ff <<= 1;
                                jj = meRuleMax;
                                do
                                {
                                    if((meRuleFlags[jj] & ff) && (ii != jj))
                                    {
                                        if(meRuleFlags[jj] & RULE_SUFFIX)
                                        {
                                            meSpellRule *sr = meRuleTable[jj];
                                            while(sr != NULL)
                                            {
                                                if(((len = sr->subRuleLen) > 0) && (memchr(sr->subRule,ii+SPELLRULE_OFFST,len) != NULL))
                                                {
                                                    clen = sr->changeLen;
                                                    elen = sr->endingLen;
                                                    if(nlen >= elen+clen)
                                                    {
                                                        int salen, snlen=nlen - clen;
                                                        salen = sr->appendLen;
                                                        if(ruleSuffixAppendIs(sr,word,nlen))
                                                        {
                                                            wordSuffixRuleRemove(word+nlen-salen,sr);
                                                            if((elen == 0) || !ruleEndingCmp(word+snlen-elen,sr->ending))
                                                            {
                                                                /* Note: Initial S1(?) has now become S2(S1) as we have just found a new S1(?) */
                                                                dict = dictHead;
                                                                while(dict != NULL)
                                                                {
                                                                    if(((wd=meDictionaryLookupWord(dict,word,snlen)) != NULL) && wordAffixFound(wd,role,jj+SPELLRULE_OFFST,0,NULL,sr,rr))
                                                                    {
                                                                        /* got <base>S1(bs)S2(S1) - return */
                                                                        memcpy(word+nlen-salen,sr->append,salen);
                                                                        memcpy(word+wlen-alen,rr->append,alen);
                                                                        return wd;
                                                                    }
                                                                    dict = dict->next;
                                                                }
                                                                /* check S1(bs) for prefix subRules in the current suffix */
                                                                slen = sr->subRuleLen;
                                                                while(--slen >= 0)
                                                                {
                                                                    len = sr->subRule[slen]-SPELLRULE_OFFST;
                                                                    if(meRuleFlags[len] & RULE_PREFIX)
                                                                    {
                                                                        meSpellRule *pr = meRuleTable[len];
                                                                        while(pr != NULL)
                                                                        {
                                                                            meUByte *nw;
                                                                            int pnlen, pelen;

                                                                            if((snlen > pr->appendLen) && rulePrefixAppendIs(pr,word))
                                                                            {
                                                                                pnlen = snlen - pr->changeLen;
                                                                                nw = word + pr->changeLen;
                                                                                wordPrefixRuleRemove(nw,pr);
                                                                                if(((pelen=pr->endingLen) == 0) || !ruleEndingCmp(nw,pr->ending))
                                                                                {
                                                                                    dict = dictHead;
                                                                                    while(dict != NULL)
                                                                                    {
                                                                                        if(((wd=meDictionaryLookupWord(dict,nw,pnlen)) != NULL) && wordAffixFound(wd,role,jj+SPELLRULE_OFFST,0,pr,sr,rr))
                                                                                        {
                                                                                            /* got P1(S1)<base>S1(bs)S2(S1) - return */
                                                                                            wordPrefixRuleAdd(word,pr);
                                                                                            memcpy(word+nlen-salen,sr->append,salen);
                                                                                            memcpy(word+wlen-alen,rr->append,alen);
                                                                                            return wd;
                                                                                        }
                                                                                        dict = dict->next;
                                                                                    }
                                                                                }
                                                                                wordPrefixRuleAdd(word,pr);
                                                                            }
                                                                            pr = pr->next;
                                                                        }
                                                                    }
                                                                }
                                                                /* check S2(S1) for prefix subRules in the current suffix */
                                                                slen = rr->subRuleLen;
                                                                while(--slen >= 0)
                                                                {
                                                                    ff = rr->subRule[slen]-SPELLRULE_OFFST;
                                                                    if(meRuleFlags[ff] & RULE_PREFIX)
                                                                    {
                                                                        meSpellRule *pr = meRuleTable[ff];
                                                                        while(pr != NULL)
                                                                        {
                                                                            meUByte *nw;
                                                                            int pnlen, pelen;

                                                                            if((snlen > pr->appendLen) && rulePrefixAppendIs(pr,word))
                                                                            {
                                                                                pnlen = snlen - pr->changeLen;
                                                                                nw = word + pr->changeLen;
                                                                                wordPrefixRuleRemove(nw,pr);
                                                                                if(((pelen=pr->endingLen) == 0) || !ruleEndingCmp(nw,pr->ending))
                                                                                {
                                                                                    dict = dictHead;
                                                                                    while(dict != NULL)
                                                                                    {
                                                                                        /* note the prefix is a subRule of the suffix rule (ii) so the word must have the suffix flag not the preffix */
                                                                                        if(((wd=meDictionaryLookupWord(dict,nw,pnlen)) != NULL) && wordAffixFound(wd,role,jj+SPELLRULE_OFFST,0,pr,sr,rr))
                                                                                        {
                                                                                            /* got P1(S2)<base>S1(bs)S2(S1) - return */
                                                                                            wordPrefixRuleAdd(word,pr);
                                                                                            memcpy(word+nlen-salen,sr->append,salen);
                                                                                            memcpy(word+wlen-alen,rr->append,alen);
                                                                                            return wd;
                                                                                        }
                                                                                        dict = dict->next;
                                                                                    }
                                                                                }
                                                                                wordPrefixRuleAdd(word,pr);
                                                                            }
                                                                            pr = pr->next;
                                                                        }
                                                                    }
                                                                }
                                                                if(meRuleFlags[jj] & RULE_MIXABLE)
                                                                {
                                                                    int kk, mi;
                                                                    for(mi=meRulePfxMixCnt ; --mi >= 0 ; )
                                                                    {
                                                                        kk = meRulePfxMix[mi];
                                                                        {
                                                                            meSpellRule *pr, **pp = meRuleAppend[kk][word[0]];
                                                                            while((pr = *pp++) != NULL)
                                                                            {
                                                                                meUByte *nw;
                                                                                int pnlen, pelen;

                                                                                if((snlen > pr->appendLen) && rulePrefixAppendIs(pr,word))
                                                                                {
                                                                                    pnlen = snlen - pr->changeLen;
                                                                                    nw = word + pr->changeLen;
                                                                                    wordPrefixRuleRemove(nw,pr);
                                                                                    if(((pelen=pr->endingLen) == 0) || !ruleEndingCmp(nw,pr->ending))
                                                                                    {
                                                                                        dict = dictHead;
                                                                                        while(dict != NULL)
                                                                                        {
                                                                                            if(((wd=meDictionaryLookupWord(dict,nw,pnlen)) != NULL) && wordAffixFound(wd,role,jj+SPELLRULE_OFFST,kk+SPELLRULE_OFFST,pr,sr,rr))
                                                                                            {
                                                                                                /* got P1(bs)<base>S1(bs)S2(S1) - return */
                                                                                                wordPrefixRuleAdd(word,pr);
                                                                                                memcpy(word+nlen-salen,sr->append,salen);
                                                                                                memcpy(word+wlen-alen,rr->append,alen);
                                                                                                return wd;
                                                                                            }
                                                                                            dict = dict->next;
                                                                                        }
                                                                                    }
                                                                                    wordPrefixRuleAdd(word,pr);
                                                                                }
                                                                            }
                                                                        }
                                                                    }
                                                                }
                                                            }
                                                            memcpy(word+nlen-salen,sr->append,salen);
                                                        }
                                                    }
                                                }
                                                sr = sr->next;
                                            }
                                        }
                                        else
                                        {
                                            meSpellRule *sr = meRuleTable[jj];
                                            while(sr != NULL)
                                            {
                                                if(((len = sr->subRuleLen) > 0) && (memchr(sr->subRule,ii+SPELLRULE_OFFST,len) != NULL))
                                                {
                                                    meUByte *nw;
                                                    int pnlen, pelen;

                                                    if((nlen > sr->appendLen) && rulePrefixAppendIs(sr,word))
                                                    {
                                                        pnlen = nlen - sr->changeLen;
                                                        nw = word + sr->changeLen;
                                                        wordPrefixRuleRemove(nw,sr);
                                                        if(((pelen=sr->endingLen) == 0) || !ruleEndingCmp(nw,sr->ending))
                                                        {
                                                            dict = dictHead;
                                                            while(dict != NULL)
                                                            {
                                                                if(((wd=meDictionaryLookupWord(dict,nw,pnlen)) != NULL) && wordAffixFound(wd,role,jj+SPELLRULE_OFFST,0,sr,rr,NULL))
                                                                {
                                                                    /* got P1(bs)<base>S1(P1) - return */
                                                                    wordPrefixRuleAdd(word,sr);
                                                                    memcpy(word+wlen-alen,rr->append,alen);
                                                                    return wd;
                                                                }
                                                                dict = dict->next;
                                                            }
                                                        }
                                                        wordPrefixRuleAdd(word,sr);
                                                    }
                                                }
                                                sr = sr->next;
                                            }
                                        }
                                    }
                                } while(--jj > 0);
                            }
                            if(meRuleFlags[ii] & RULE_MIXABLE)
                            {
                                int mi;
                                for(mi=meRulePfxMixCnt ; --mi >= 0 ; )
                                {
                                    jj = meRulePfxMix[mi];
                                    {
                                        meSpellRule *sr, **sp = meRuleAppend[jj][word[0]];
                                        while((sr = *sp++) != NULL)
                                        {
                                            meUByte *nw;
                                            int pnlen, pelen;

                                            if((nlen > sr->appendLen) && rulePrefixAppendIs(sr,word))
                                            {
                                                pnlen = nlen - sr->changeLen;
                                                nw = word + sr->changeLen;
                                                wordPrefixRuleRemove(nw,sr);
                                                if(((pelen=sr->endingLen) == 0) || !ruleEndingCmp(nw,sr->ending))
                                                {
                                                    dict = dictHead;
                                                    while(dict != NULL)
                                                    {
                                                        if(((wd=meDictionaryLookupWord(dict,nw,pnlen)) != NULL) && wordAffixFound(wd,role,ii+SPELLRULE_OFFST,jj+SPELLRULE_OFFST,sr,rr,NULL))
                                                        {
                                                            /* got P1(bs)<base>S1(bs) - return */
                                                            wordPrefixRuleAdd(word,sr);
                                                            memcpy(word+wlen-alen,rr->append,alen);
                                                            return wd;
                                                        }
                                                        dict = dict->next;
                                                    }
                                                }
                                                wordPrefixRuleAdd(word,sr);
                                            }
                                        }
                                    }
                                }
                            }
                        }
                        memcpy(word+wlen-alen,rr->append,alen);
                    }
                }
            }
        }
        else
        {
            rp = meRuleAppend[ii][word[0]];
            while((rr = *rp++) != NULL)
            {
                meUByte *nw;
                int si, nlen, elen;

                if((wlen > rr->appendLen) && !(rr->cont & pfxNot) && ((rr->cont & pfxNeed) == pfxNeed) &&
                   rulePrefixAppendIs(rr,word))
                {
                    nlen = wlen - rr->changeLen;
                    nw = word + rr->changeLen;
                    wordPrefixRuleRemove(nw,rr);
                    if(((elen=rr->endingLen) == 0) || ((elen <= nlen) && !ruleEndingCmp(nw,rr->ending)))
                    {
                        /* Try the word on its own first */
                        dict = dictHead;
                        while(dict != NULL)
                        {
                            if(((wd=meDictionaryLookupWord(dict,nw,nlen)) != NULL) && wordAffixFound(wd,role,ii+SPELLRULE_OFFST,0,rr,NULL,NULL))
                            {
                                /* got P1(bs)<base> */
                                wordPrefixRuleAdd(word,rr);
                                return wd;
                            }
                            dict = dict->next;
                        }
                        /* Try removing any subRule suffices */
                        si = rr->subRuleLen;
                        while(--si >= 0)
                        {
                            if(meRuleFlags[rr->subRule[si]-SPELLRULE_OFFST] & RULE_SUFFIX)
                            {
                                meSpellRule *sr = meRuleTable[rr->subRule[si]-SPELLRULE_OFFST];
                                while(sr != NULL)
                                {
                                    int si, alen, slen;
                                    slen = nlen-sr->changeLen;
                                    elen = sr->endingLen;
                                    if(slen >= elen)
                                    {
                                        alen = sr->appendLen;
                                        if(ruleSuffixAppendIs(sr,nw,nlen))
                                        {
                                            wordSuffixRuleRemove(nw+nlen-alen,sr);
                                            if((elen == 0) || !ruleEndingCmp(nw+slen-elen,sr->ending))
                                            {
                                                dict = dictHead;
                                                while(dict != NULL)
                                                {
                                                    if(((wd=meDictionaryLookupWord(dict,nw,slen)) != NULL) && wordAffixFound(wd,role,ii+SPELLRULE_OFFST,0,rr,sr,NULL))
                                                    {
                                                        /* got P1(bs)<base>S1(P1) */
                                                        memcpy(nw+nlen-alen,sr->append,alen);
                                                        wordPrefixRuleAdd(word,rr);
                                                        return wd;
                                                    }
                                                    dict = dict->next;
                                                }
                                            }
                                            memcpy(nw+nlen-alen,sr->append,alen);
                                        }
                                        /* in the case of P1(bs)<base>S1(P1)S2(S1) we must find and remove S2(S1) before S1(P1) */

                                        si = sr->subRuleLen;
                                        while(--si >= 0)
                                        {
                                            if(meRuleFlags[sr->subRule[si]-SPELLRULE_OFFST] & RULE_SUFFIX)
                                            {
                                                meSpellRule *ssr = meRuleTable[sr->subRule[si]-SPELLRULE_OFFST];
                                                while(ssr != NULL)
                                                {
                                                    int salen, sslen, selen;
                                                    sslen = nlen-ssr->changeLen;
                                                    selen = ssr->endingLen;
                                                    if(sslen >= selen)
                                                    {
                                                        salen = ssr->appendLen;
                                                        if(ruleSuffixAppendIs(ssr,nw,nlen))
                                                        {
                                                            wordSuffixRuleRemove(nw+nlen-salen,ssr);
                                                            if((selen == 0) || !ruleEndingCmp(nw+sslen-selen,ssr->ending))
                                                            {
                                                                slen = sslen-sr->changeLen;
                                                                if((slen >= elen) && ruleSuffixAppendIs(sr,nw,sslen))
                                                                {
                                                                    wordSuffixRuleRemove(nw+sslen-alen,sr);
                                                                    if((elen == 0) || !ruleEndingCmp(nw+slen-elen,sr->ending))
                                                                    {
                                                                        dict = dictHead;
                                                                        while(dict != NULL)
                                                                        {
                                                                            if(((wd=meDictionaryLookupWord(dict,nw,slen)) != NULL) && wordAffixFound(wd,role,ii+SPELLRULE_OFFST,0,rr,sr,ssr))
                                                                            {
                                                                                /* got P1(bs)<base>S1(P1)S2(S1) */
                                                                                memcpy(nw+sslen-alen,sr->append,alen);
                                                                                memcpy(nw+nlen-salen,ssr->append,salen);
                                                                                wordPrefixRuleAdd(word,rr);
                                                                                return wd;
                                                                            }
                                                                            dict = dict->next;
                                                                        }
                                                                    }
                                                                    memcpy(nw+sslen-alen,sr->append,alen);
                                                                }
                                                            }
                                                            memcpy(nw+nlen-salen,ssr->append,salen);
                                                        }
                                                    }
                                                    ssr = ssr->next;
                                                }
                                            }
                                        }
                                    }
                                    sr = sr->next;
                                }
                            }
                        }
                    }
                    wordPrefixRuleAdd(word,rr);
                }
            }
        }
    } while(--ii > 0);
    return NULL;
}

static int
wordTrySpecialRules(meUByte *word, int wlen)
{
    meUByte cc;
    meSpellRule  *rr;

    if((rr = meRuleTable[SPELLRULE_REGEX]) != NULL)
    {
        /* Now try all the special rules - e.g. [0-9]*1st for 1st, 21st etc */
#if MEOPT_UNICODE
        /* the rule is a regex of chars, compare the word's chars */
        meUByte buff[meWORD_SIZE_MAX*meUTF8_LEN_MAX+1], *ww=buff;
        spellBytesToUtf8(buff,word,wlen);
#else
        meUByte *ww=word;
#endif
        cc = word[wlen];
        word[wlen] = '\0';
        while(rr != NULL)
        {
            if(regexStrCmp(ww,rr->ending,meRSTRCMP_WHOLE) > 0)
            {
                word[wlen] = cc;
                return meTRUE;
            }
            rr = rr->next;
        }
        word[wlen] = cc;
    }
    return meFALSE;
}

/* Returns non-zero if the len bytes at ww, as written, can be a compound part with role */
static int
wordCompoundPart(const meUByte *ww, int len, int role)
{
    meWordBuf pb;
    meUByte *pw=pb+meAFFIXBUF_SIZE_MAX;
    meDictionary *dict;
    meDictWord *wd;

    memcpy(pw,ww,len);
    pw[len] = '\0';
    for(dict=dictHead ; dict != NULL ; dict=dict->next)
        if(((wd=meDictionaryLookupWord(dict,pw,len)) != NULL) && wordFound(wd,role))
            return 1;
    return (wordTryAffixRules(pw,len,role) != NULL);
}

/* Returns non-zero if word[off..len] is middle parts then an end part, or with open middle parts
 * only. failed[off] records the offsets found to fail, so a word costs at most n^2 part checks
 * however many parts it could have (hunspell sets no limit) */
/* failed[] bits: the rest from the offset fails closed or open, and whether the end part from
 * the offset has been checked and is one */
#define SPELLCMP_FAILREST   1
#define SPELLCMP_FAILOPEN   2
#define SPELLCMP_ENDDONE    4
#define SPELLCMP_ENDOK      8

/* Returns non-zero if word[off..len) is an end part, remembered in failed[off] */
static int
wordCompoundEnd(const meUByte *word, int off, int len, meUByte *failed)
{
    if(!(failed[off] & SPELLCMP_ENDDONE))
        failed[off] |= (wordCompoundPart(word+off,len-off,SPELLROLE_END)) ? (SPELLCMP_ENDDONE|SPELLCMP_ENDOK):SPELLCMP_ENDDONE;
    return (failed[off] & SPELLCMP_ENDOK);
}

static int
wordCompoundRest(const meUByte *word, int off, int len, int open, meUByte *failed)
{
    int ii, mm=spellCmpMin;
    meUByte bit=(open) ? SPELLCMP_FAILOPEN:SPELLCMP_FAILREST;

    if(failed[off] & bit)
        return 0;
    if(open && ((len-off) >= mm) && wordCompoundPart(word+off,len-off,SPELLROLE_MIDDLE))
        return 1;
    for(ii=off+mm ; ii<=len-mm ; ii++)
        if(wordCompoundPart(word+off,ii-off,SPELLROLE_MIDDLE) &&
           ((!open && wordCompoundEnd(word,ii,len,failed)) || wordCompoundRest(word,ii,len,open,failed)))
            return 1;
    failed[off] |= bit;
    return 0;
}

/* Returns non-zero if word is a compound: a begin part, middle parts and an end part, or with
 * open (a part before a hyphen) a begin part then middle parts */
static int
wordCompoundCheck(const meUByte *word, int len, int open)
{
    meUByte failed[meWORD_SIZE_MAX+1];
    int ii, mm=spellCmpMin;

    if(!spellCmpFlag[SPELLCMP_BEGIN] || (!open && !spellCmpFlag[SPELLCMP_END]))
        return 0;
    if(open && (len >= mm) && wordCompoundPart(word,len,SPELLROLE_BEGIN))
        return 1;
    memset(failed,0,len+1);
    for(ii=mm ; ii<=len-mm ; ii++)
        if(wordCompoundPart(word,ii,SPELLROLE_BEGIN) &&
           ((!open && wordCompoundEnd(word,ii,len,failed)) || wordCompoundRest(word,ii,len,open,failed)))
            return 1;
    return 0;
}

/* Returns non-zero if word can end a compound: an end part, or middle parts then an end part,
 * for a word after a suspension hyphen (-laken in "Bettbezuege und -laken") */
static int
wordCompoundTail(const meUByte *word, int len)
{
    meUByte failed[meWORD_SIZE_MAX+1];
    if(!spellCmpFlag[SPELLCMP_END] || (len < spellCmpMin) || (memchr(word,'-',len) != NULL))
        return 0;
    memset(failed,0,len+1);
    if(wordCompoundEnd(word,0,len,failed))
        return 1;
    return wordCompoundRest(word,0,len,0,failed);
}

/* wordCompoundCheck with open for a part before a hyphen, also capitalised if the word is all
 * upper case (ARBEITS-ZIMMER) */
static int
wordCompoundOpen(const meUByte *word, int len)
{
    meUByte buff[meWORD_SIZE_MAX];
    int ii;
    if(wordCompoundCheck(word,len,1))
        return 1;
    if((caseFlags != (SPELL_CASE_FUPPER|SPELL_CASE_CUPPER)) || (len < 2))
        return 0;
    buff[0] = word[0];
    for(ii=1 ; ii<len ; ii++)
        buff[ii] = toggleLatinCase(word[ii]);
    return wordCompoundCheck(buff,len,1);
}

/* wordCheckSearch
 *
 * Looks in all dictionaries for the given word, then tries all
 * the rules. Returns:
 *   meFALSE  Word not found
 *   meTRUE   found and word is good
 *   meABORT  found and word is erroneous
 */
static int
wordCheckSearch(meUByte *word, int wlen, int cmp)
{
    meDictionary *dict;
    meDictWord   *wd;
    int ii;

    if((wd=meDictionaryLookupWord(dictIgnr,word,wlen)) == NULL)
    {
        dict = dictHead;
        while(dict != NULL)
        {
            if(((wd=meDictionaryLookupWord(dict,word,wlen)) != NULL) && wordFound(wd,SPELLROLE_WORD))
                break;
            wd = NULL;
            dict = dict->next;
        }
        if(wd == NULL)
        {
            /* Now try all the suffixes on the original word */
            wd = wordTryAffixRules(word,wlen,SPELLROLE_WORD);

            if(wd == NULL)
            {
                if((ii = wordTrySpecialRules(word,wlen)) != meFALSE)
                    return ii;
                /* a word with a hyphen is checked by parts, with a trailing extended char without it */
                if(cmp && (wlen >= (spellCmpMin << 1)) && !isSpllExt(word[wlen-1]) &&
                   (memchr(word,'-',wlen) == NULL) && wordCompoundCheck(word,wlen,0))
                {
                    wordCurr = NULL;
                    return meTRUE;
                }
                return meFALSE;
            }
        }
    }
    wordCurr = wd;
    if(meWordGetErrorFlag(wd))
        return meABORT;
    return meTRUE;
}

/* Returns the SPELL_CASE flags of the len dictionary bytes at ww */
static meUByte
spellBytesCaseFlags(const meUByte *ww, int len)
{
    meUByte ff=0, cc;
    int ii;
    for(ii=0 ; ii<len ; ii++)
    {
        cc = ww[ii];
#if MEOPT_UNICODE
        if(spellUpperFlg[cc])
            ff |= (ii) ? SPELL_CASE_CUPPER:SPELL_CASE_FUPPER;
        else if(spellToggleTbl[cc] != cc)
            ff |= (ii) ? SPELL_CASE_CLOWER:SPELL_CASE_FLOWER;
#else
        cc = toDisplayCharset(cc);
        if(isUpper(cc))
            ff |= (ii) ? SPELL_CASE_CUPPER:SPELL_CASE_FUPPER;
        else if(isLower(cc))
            ff |= (ii) ? SPELL_CASE_CLOWER:SPELL_CASE_FLOWER;
#endif
    }
    return ff;
}

/* wordCheckBase
 *
 * Checks
 * 1) The word is a word
 * 2) Tries wordCheckSearch
 * 3) If upper case then capitalises and tries wordCheckSearch
 * 4) If capitalised the makes lower case and tries wordCheckSearch
 *
 * If all the above fail then it fails. Returns:
 *   meFALSE  Word is okay
 *   meTRUE   found and word is good
 *   meABORT  found and word is erroneous
 */
static int
wordCheckBase(meUByte *word, int wlen, int cmp)
{
    meUByte *ss, cc;
    int ii;

    if(caseFlags == 0)
        /* No letters in the word -> not a word -> word okay */
        return meTRUE;

    if((ii=wordCheckSearch(word,wlen,cmp)) != meFALSE)
        return ii;

    /* If all upper then capitalise */
    if(caseFlags == (SPELL_CASE_FUPPER|SPELL_CASE_CUPPER))
    {
        ii = wlen;
        ss = word+1;
        while(--ii > 0)
        {
            cc = *ss;
            *ss++ = toggleLatinCase(cc);
        }
        if(wordCheckSearch(word,wlen,cmp) > 0)
            return meTRUE;
    }
    if(caseFlags & SPELL_CASE_FUPPER)
    {
        cc = *word;
        *word = toggleLatinCase(cc);
        if(wordCheckSearch(word,wlen,cmp) > 0)
            return meTRUE;
        *word = cc;
    }
    /* We failed to find it, restore the case if we changed it */
    if(caseFlags == (SPELL_CASE_FUPPER|SPELL_CASE_CUPPER))
    {
        ii = wlen;
        ss = word+1;
        while(--ii > 0)
        {
            cc = *ss;
            *ss++ = toggleLatinCase(cc);
        }
    }
    return meFALSE;
}

/* wordCheck
 *
 * Check for the given word in all dictionaries, returns:
 *   meFALSE  Word not found
 *   meTRUE   found and word is good
 *   meABORT  found and word is erroneous
 *
 * WARNING:
 *   The word buffer should have padding before and after the word (theoretical max is meAFFIXBUF_SIZE_MAX).
 *   The function only preserves word[0..len-1] chars, chars before & after (including terminator) may be trashed!
 */
static int
wordCheckCmp(meUByte *word, int len, int cmp)
{
    meUByte *ss, cc;
    int ii, hyphen;

    if((ii=wordCheckBase(word,len,cmp)) != meFALSE)
        return ii;
    if(isSpllExt(cc=word[len-1]))
    {
        len--;
        if(wordCheckBase(word,len,cmp) > 0)
            return meTRUE;
        /* a suspension hyphen, Arbeits- in Arbeits- und Sozialminister */
        if(cmp && (cc == '-') && wordCompoundOpen(word,len))
        {
            wordCurr = NULL;
            return meTRUE;
        }
    }
    if(cmp && (word[0] == '-') && wordCompoundTail(word+1,len-1))
    {
        wordCurr = NULL;
        return meTRUE;
    }
    if(hyphenCheck)
    {
        /* check for hyphenated words such as wise-cracks, a part before a hyphen can also be a
         * compound ending in a begin or middle part (Arbeits-Zimmer). Each part is checked in
         * its own buffer, as a check can trash the chars around the word, i.e. the next part */
        meWordBuf pb;
        meUByte *pw=pb+meAFFIXBUF_SIZE_MAX, wcf=caseFlags;
        for(ss=word,hyphen=0 ; len ; len--,ss++)
        {
            if(*ss == '-')
            {
                if(ss != word)
                {
                    /* a part's own case, so NATO in NATO-Staaten is also tried as Nato */
                    caseFlags = spellBytesCaseFlags(word,(int) (ss-word));
                    memcpy(pw,word,ss-word);
                    if((wordCheckBase(pw,(meUByte)(ss-word),cmp) <= 0) &&
                       (memcpy(pw,word,ss-word),(!cmp || !wordCompoundOpen(pw,(int) (ss-word)))))
                    {
                        caseFlags = wcf;
                        return meFALSE;
                    }
                }
                word = ss+1;
                hyphen = 1;
            }
        }
        if(hyphen && ((len=(int) (ss-word)) > 0))
        {
            caseFlags = spellBytesCaseFlags(word,len);
            memcpy(pw,word,len);
        }
        ii = (hyphen && ((len == 0) || (wordCheckBase(pw,(meUByte)len,cmp) > 0)));
        caseFlags = wcf;
        if(ii)
        {
            wordCurr = NULL;
            return meTRUE;
        }
    }
    return meFALSE;
}


#if 0
#define __LOG_FILE 1
#endif

#ifdef __LOG_FILE
FILE *fp;
#endif

/* wordGuessCalcScore
 *
 * Given the user source word (swd) and a dictionary word (dwd) the
 *
 * Stops once the score reaches limit (the list's worst score, or maxScore), as the score only
 * grows and every caller only tests whether it is below that worst score, or adds rule scores
 * to it and tests that.
 */
static int
wordGuessCalcScore(const meUByte *swd, int slen, const meUByte *dwd, int dlen, int testFlag, int limit)
{
#ifdef __LOG_FILE
    meUByte *swp=(meUByte *) swd, *dwp=(meUByte *) dwd;
#endif
    int  scr=0;
    meUByte cc, lcc='\0', dd, ldd='\0';

    for(;;)
    {
        if(slen == 0)
        {
            while(--dlen >= 0)
            {
                dd = *dwd++;
                if(!isSpllExt(dd))
                    /* ignore missed ' s etc */
                    scr += 22;
            }
            break;
        }
        if(dlen == 0)
        {
            while(--slen >= 0)
            {
                cc = *swd++;
                if(!isSpllExt(cc))
                    /* ignore missed ' s etc */
                    scr += 25;
            }
            break;
        }
        cc = *swd;
        dd = *dwd;
        dd = toLatinLower(dd);
        if(dd == cc)
        {
            swd++;
            slen--;
            lcc = cc;
            dwd++;
            dlen--;
            ldd = dd;
            continue;
        }
        if((dlen > 1) && (dwd[1] == cc))
        {
            if((slen > 1) && (swd[1] == dd) &&
               ((dlen <= slen) || (dwd[2] != dd)))
            {
                /* transposed chars */
                scr += 23;
                swd += 2;
                slen -= 2;
                lcc = dd;
            }
            else
            {
                if(ldd == dd)
                    /* missing double letter i.e. leter -> letter */
                    scr += 21;
                else if(!isSpllExt(dd))
                    /* missed letter i.e. ltter -> letter, ignore missed ' s etc */
                    scr += 22;
                swd++;
                lcc = cc;
                if(testFlag && (slen > 1))
                    /* if this is only a test on part of the word the adjust the
                     * other words length as well to keep the end point aligned
                     * this is because of base word tests. when testing the base
                     * of anomaly with anommoly the comparison is between [anommol]
                     * with [anomaly] the realignment caused by the double m means
                     * that it should be between [anommol] and [anomal]
                     */
                    slen -= 2;
                else
                    slen--;
            }
            dwd += 2;
            dlen -= 2;
            ldd = cc;
        }
        else if((slen > 1) && (swd[1] == dd))
        {
            if(lcc == cc)
                /* extra double letter i.e. vowwel -> vowel */
                scr += 24;
            else if(!isSpllExt(cc))
                /* extra letter i.e. lertter -> letter, ignore an extra ' etc. */
                scr += 25;
            swd += 2;
            slen -= 2;
            lcc = dd;
            dwd++;
            ldd = dd;
            if(testFlag && (dlen > 1))
                /* if this is only a test on part of the word the adjust the
                 * other words length as well to keep the end point aligned
                 * this is because of base word tests. when testing the base
                 * of anomaly with anommoly the comparison is between [anommol]
                 * with [anomaly] the realignment caused by the double m means
                 * that it should be between [anommol] and [anomal]
                 */
                dlen -= 2;
            else
                dlen--;
        }
        else
        {
            scr += 27;
            swd++;
            slen--;
            lcc = cc;
            dwd++;
            dlen--;
            ldd = dd;
        }
        if(scr >= limit)
            break;
    }
#ifdef __LOG_FILE
#if __LOG_FILE == 1
    if(!testFlag && (scr < maxScore))
#endif
    {
        slen += (int) (swd - swp);
        dlen += (int) (dwd - dwp);
        cc = swp[slen];
        swp[slen] = '\0';
        dd = dwp[dlen];
        dwp[dlen] = '\0';
        fprintf(fp,"WordScore [%s] with [%s] scr = %d, len %d (%d)\n",swp,dwp,scr,dlen-slen,testFlag);
        swp[slen] = cc;
        dwp[dlen] = dd;
    }
#endif
    return (scr >= maxScore) ? maxScore:scr;
}

#if MEOPT_UNICODE
#define spellGuessUpper(c)    (spellUpperFlg[(c)] ? (c):spellToggleTbl[(c)])
#else
#define spellGuessUpper(c)    toUpper(toDisplayCharset(c))
#endif
/* Returns non-zero if guess word (wlen chars) shows the same as list entry ent once given the
 * misspelt word's case by spellWordToDisplayCharset, e.g. Bank & bank for "Bnak" */
static int
wordGuessSame(meUByte *word, int wlen, meUByte *ent)
{
    int ii, up;
    if(caseFlags == (SPELL_CASE_FUPPER|SPELL_CASE_CUPPER))
        up = wlen;
    else
        up = ((caseFlags & SPELL_CASE_FUPPER) || (caseFlags == (SPELL_CASE_FLOWER|SPELL_CASE_CUPPER))) ? 1:0;
    /* a shorter ent fails at its terminator, so ent[wlen] is only read when set */
    for(ii=0 ; ii<wlen ; ii++)
        if((word[ii] != ent[ii]) && ((ii >= up) || (spellGuessUpper(word[ii]) != spellGuessUpper(ent[ii]))))
            return 0;
    return (ent[wlen] == '\0');
}

static void
wordGuessAddToList(meUByte *word, int wlen, int curScr, meWordBuf *words, int *scores)
{
    int ii, jj;

    /* the same word can be reached in several ways with different scores (e.g. a homonym's flag
     * groups or an affix rule adding nothing), or two words show the same, only the best is kept */
    for(ii=0 ; ii<meGUESS_MAX ; ii++)
    {
        if(curScr < scores[ii])
            break;
        if(wordGuessSame(word,wlen,words[ii]))
            return;
    }
    if(ii == meGUESS_MAX)
        return;
    /* drop the word's worse entry if there is one, otherwise the last */
    for(jj=ii ; jj<meGUESS_MAX-1 ; jj++)
        if((scores[jj] < maxScore) && wordGuessSame(word,wlen,words[jj]))
            break;
    for( ; jj>ii ; jj--)
    {
        scores[jj] = scores[jj-1];
        meStrcpy(words[jj],words[jj-1]);
    }
    scores[ii] = curScr;
    memcpy(words[ii],word,wlen);
    words[ii][wlen] = '\0';
#ifdef __LOG_FILE
    {
        fprintf(fp,"Added %d [%s]:\n",ii,words[ii]);
    }
#endif
}

#if MEOPT_UNICODE
#define spellLatinUpper(c)    (spellUpperFlg[(c)] ? (c):toggleLatinCase(c))
#else
#define spellLatinUpper(c)    (isLower(toDisplayCharset(c)) ? toggleLatinCase(c):(c))
#endif

/* Builds in pw the word of guessed compound part word (wlen bytes) and the known parts, with a
 * capital if cap, returns its length */
static int
wordGuessPartBuild(meUByte *pw, const meUByte *word, int wlen, int cap)
{
    memcpy(pw,guessPartPre,guessPartPreLen);
    memcpy(pw+guessPartPreLen,word,wlen);
    memcpy(pw+guessPartPreLen+wlen,guessPartSuf,guessPartSufLen);
    if(cap)
        pw[0] = spellLatinUpper(pw[0]);
    return guessPartPreLen+wlen+guessPartSufLen;
}

/* Adds guessed compound part word as the whole word if the checker takes it, as written or with a
 * capital (a German noun from lower case parts), with the part's score plus spellPART_SCORE */
static void
wordGuessAddPart(meUByte *word, int wlen, int curScr, meWordBuf *words, int *scores)
{
    meWordBuf pb;
    meUByte *pw=pb+meAFFIXBUF_SIZE_MAX, cf=caseFlags;
    int len, ii, cap;

    /* a part with a hyphen (dictionary words like KPML-) would be a hyphenated word */
    if(((len = guessPartPreLen+wlen+guessPartSufLen) >= meWORD_SIZE_MAX) || (memchr(word,'-',wlen) != NULL))
        return;
    if((curScr += spellPART_SCORE) >= scores[meGUESS_MAX-1])
        return;
    wordGuessPartBuild(pw,word,wlen,0);
    /* the check is slow, so not for a word already in the list */
    for(ii=0 ; (ii<meGUESS_MAX) && (scores[ii] <= curScr) ; ii++)
        if(wordGuessSame(pw,len,words[ii]))
            return;
    for(cap=0 ; cap<2 ; cap++)
    {
        /* a check can change the word and the bytes around it, so it is built each time */
        wordGuessPartBuild(pw,word,wlen,cap);
        if(cap && (pw[0] == ((guessPartPreLen) ? guessPartPre[0]:word[0])))
            return;
        caseFlags = spellBytesCaseFlags(pw,len);
        ii = wordCheck(pw,len);
        caseFlags = cf;
        if(ii > 0)
        {
            wordGuessPartBuild(pw,word,wlen,cap);
            wordGuessAddToList(pw,len,curScr,words,scores);
            return;
        }
    }
}

static void
wordGuessAdd(meUByte *word, int wlen, int curScr, meWordBuf *words, int *scores)
{
    if(guessPartPre == NULL)
        wordGuessAddToList(word,wlen,curScr,words,scores);
    else
        wordGuessAddPart(word,wlen,curScr,words,scores);
}

static void
wordGuessScoreSuffixRules(meUByte *word, int olen)
{
    meSpellRule *rr, *sr;
    int ii, jj, sl, scr, use;

    suffixRmvLenMax = 0;
    if(isSpllExt(word[olen-1]))
        /* if the last letter is a '.' then ignore it, i.e. "anommolies."
         * should compare suffixes with the "ies", not "es." */
        olen--;
    ii = meRuleMax;
    do
    {
        if(meRuleFlags[ii] & RULE_SUFFIX)
        {
            use = 0;
            guessMinScore[ii] = guessMinRule[ii] = maxScore;
            rr = meRuleTable[ii];
            while(rr != NULL)
            {
                rr->rule = maxScore;
                rr->score = maxScore;
                if((jj = rr->appendLen) < olen)
                {
                    if((scr = wordGuessCalcScore(word+olen-jj,jj,rr->append,jj,1,maxScore)) < maxScore)
                    {
                        use = 1;
                        rr->score = scr;
                        if(rr->removeLen > suffixRmvLenMax)
                            suffixRmvLenMax = rr->removeLen;
                    }
                    if((meRuleFlags[ii] & RULE_SUBR_USES) && ((sl = rr->subRuleLen) > 0))
                    {
                        meUByte *sbf, buf[meAFFIXBUF_SIZE_MAX];
                        int si, sj, sscr;
                        memcpy(buf,rr->append,jj);
                        sscr = maxScore;
                        do {
                            si = rr->subRule[--sl]-SPELLRULE_OFFST;
                            if(meRuleFlags[si] & RULE_SUFFIX)
                            {
                                /* this makes the assumption that the primary suffix appends enough
                                 * to test all relevant secondary suffixes correctly */
                                sr = meRuleTable[si];
                                while(sr != NULL)
                                {
                                    if((sbf = wordApplySuffixRule(buf,jj,sr)) != NULL)
                                    {
                                        sj = jj + sr->changeLen;
                                        if(sj <= olen)
                                            scr = wordGuessCalcScore(word+olen-sj,sj,buf,sj,1,maxScore);
                                        else
                                        {
                                            /* the suffixes are longer than the word: score the word against their
                                             * end, each char before it as the cheapest missing letter (21), so
                                             * the score stays a lower bound */
                                            int ci;
                                            for(ci=scr=0 ; ci<sj-olen ; ci++)
                                                if(!isSpllExt(buf[ci]))
                                                    scr += 21;
                                            if(scr < maxScore)
                                                scr += wordGuessCalcScore(word,olen,buf+sj-olen,olen,1,maxScore-scr);
                                        }
                                        if(scr < maxScore)
                                        {
                                            use = 1;
                                            if(scr < sscr)
                                                sscr = scr;
                                            /* wrt. the base word only the primary suffix remove len counts */
                                            if(rr->removeLen > suffixRmvLenMax)
                                                suffixRmvLenMax = rr->removeLen;
                                        }
                                        wordSuffixRuleRemove(sbf,sr);
                                    }
                                    sr = sr->next;
                                }
                            }
                        } while(sl > 0);
                        rr->rule = sscr;
                    }
                }
                if(rr->score < guessMinScore[ii])
                    guessMinScore[ii] = rr->score;
                if(rr->rule < guessMinRule[ii])
                    guessMinRule[ii] = rr->rule;
                rr = rr->next;
            }
            if(use)
                meRuleFlags[ii] |= RULE_CAN_GUESS;
            else
                meRuleFlags[ii] &= ~RULE_CAN_GUESS;
        }
    } while(--ii > 0);
}

static void
wordGuessAddAffixRulesToList(meUByte *sword, int slen, meUByte *bword, int blen,
                             meUByte *wfp, meUByte wfc, meUByte *flags, meUByte noflags, meWordBuf *words,
                             int *scores, int bScr, meUByte prf, meUByte srf)
{
    meSpellRule *rr, **rp;
    meUByte el, *rws;
    int rwl, rScr, ii, fi;

    fi = noflags;
    while(--fi >= 0)
    {
        if((ii = flags[fi] - SPELLRULE_OFFST) < 0)
            noflags = fi;
        else if(meRuleFlags[ii] & RULE_PREFIX)
        {
            if((prf == 0) && ((srf == 0) || (meRuleFlags[ii] & RULE_MIXABLE)))
            {
                rp = guessRuleEdge[ii][bword[0]];
                while((rr = *rp++) != NULL)
                {
                    if(((rwl = blen+rr->changeLen) <= guessWordLenMax) &&
                       ((rws = wordApplyPrefixRule(bword,blen,rr)) != NULL))
                    {
                        if(srf || (rr->subRuleLen == 0))
                        {
                            if((rwl >= guessWordLenMin) &&
                               ((rScr = wordGuessCalcScore(sword,slen,rws,rwl,0,scores[meGUESS_MAX-1])) < scores[meGUESS_MAX-1]))
                                wordGuessAdd(rws,rwl,rScr,words,scores);
                        }
                        else if(((rScr = rwl - suffixRmvLenMax) < 1) ||
                                ((rScr = wordGuessCalcScore(sword,(rScr < slen) ? rScr:slen,rws,rScr,1,scores[meGUESS_MAX-1])) < scores[meGUESS_MAX-1]))
                        {
                            wordGuessAddAffixRulesToList(sword,slen,rws,rwl,wfp,wfc,rr->subRule,rr->subRuleLen,words,scores,rScr,1,0);
                            if((rwl >= guessWordLenMin) &&
                               ((rScr = wordGuessCalcScore(sword,slen,rws,rwl,0,scores[meGUESS_MAX-1])) < scores[meGUESS_MAX-1]))
                                wordGuessAdd(rws,rwl,rScr,words,scores);
                        }
                        wordPrefixRuleRemove(bword,rr);
                    }
                }
            }
        }
        else if((meRuleFlags[ii] & RULE_CAN_GUESS) && ((srf & 2) == 0) &&
                /* the rule test below for the best rule of the flag */
                ((bScr+guessMinScore[ii] < scores[meGUESS_MAX-1]) || ((srf == 0) && (bScr+guessMinRule[ii] < scores[meGUESS_MAX-1])) ||
                 ((prf == 0) && ((wfc && (meRuleFlags[ii] & RULE_MIXABLE)) || (meRuleFlags[ii] & RULE_SUBR_USEP)))))
        {
            /* if prf is not 0 then this is a prefix subRule so doesn't matter if not mixable */
            rp = guessRuleEdge[ii][(blen > 0) ? bword[blen-1]:0];
            while((rr = *rp++) != NULL)
            {
                /* TODO? this does not support P1(S1)<base>S1(bs)S2(S1) */
                if(((rwl = blen+rr->changeLen) <= guessWordLenMax) &&
                   (((el=rr->endingLen) == 0) || (el <= blen)) &&
                   ((bScr+rr->score < scores[meGUESS_MAX-1]) || ((srf == 0) && (bScr+rr->rule < scores[meGUESS_MAX-1])) ||
                    ((prf == 0) && ((wfc && (meRuleFlags[ii] & RULE_MIXABLE)) || ((meRuleFlags[ii] & RULE_SUBR_USEP) && rr->subRuleLen)))) &&
                   ((el <= 1) || !ruleEndingCmp(bword+blen-el,rr->ending)))
                {
                    rws = wordSuffixRuleGetEnd(bword,blen,rr);
                    wordSuffixRuleAdd(rws,rr);
                    if((rwl >= guessWordLenMin) && (bScr+rr->score < scores[meGUESS_MAX-1]) &&
                       ((rScr = wordGuessCalcScore(sword,slen,bword,rwl,0,scores[meGUESS_MAX-1])) < scores[meGUESS_MAX-1]))
                        wordGuessAdd(bword,rwl,rScr,words,scores);
                    if(((srf == 0) && (bScr+rr->rule < scores[meGUESS_MAX-1]) &&
                        (((rScr = rwl - suffixRmvLenMax) < 1) ||
                         ((rScr = wordGuessCalcScore(sword,(rScr < slen) ? rScr:slen,bword,rScr,1,scores[meGUESS_MAX-1])) < scores[meGUESS_MAX-1]))) ||
                       ((prf == 0) && (meRuleFlags[ii] & RULE_SUBR_USEP) && rr->subRuleLen))
                        wordGuessAddAffixRulesToList(sword,slen,bword,rwl,wfp,wfc,rr->subRule,rr->subRuleLen,words,scores,rScr,prf,
                                                     ((srf == 0) ? 1:3)|(meRuleFlags[ii] & RULE_MIXABLE));
                    if((prf == 0) && wfc && (meRuleFlags[ii] & RULE_MIXABLE))
                        /* don't allow any suffix rule to be added, prefix only */
                        wordGuessAddAffixRulesToList(sword,slen,bword,rwl,wfp,wfc,wfp,wfc,words,scores,0,0,(1|RULE_SUFFIX|RULE_MIXABLE));
                    wordSuffixRuleRemove(rws,rr);
                }
            }
        }
    }
}

/* Returns non-zero if a form of dictionary word wd could play compound part role, its flags or
 * the roles of its rule flags have it. Only a test to skip most words when guessing a part */
static int
wordCanPlayRole(meDictWord *wd, int role)
{
    meUByte *fp=meWordGetFlag(wd), *fe=fp+meWordGetFlagLen(wd), rf=spellCmpFlag[role-SPELLROLE_BEGIN+SPELLCMP_BEGIN], rb=(meUByte) (1 << role), cc;
    for( ; fp<fe ; fp++)
        if(((cc = *fp) == rf) || ((cc >= SPELLRULE_FIRST) && (meRuleRoles[cc-SPELLRULE_OFFST] & rb)))
            return 1;
    return 0;
}

/* Scores every dictionary word and its affix forms against word, adding the best to the list.
 * With a role other than SPELLROLE_WORD, word is a compound part with that role (see
 * wordGuessParts) so only the words that can play it are scored, with their compound only forms.
 * Returns -1 if interrupted */
static int
wordGuessScan(meUByte *word, int olen, int role, meWordBuf *words, int *scores)
{
    meDictionary *dict;
    meDictWord *ent;
    meUByte *wb, *ww, wbuff[meWORDBUF_SIZE_MAX], gm=(role) ? 2:1;
    meInt ii, off;
    int wlen, part=(role != SPELLROLE_WORD);

    guessRuleEdge = (part) ? meRuleEdgePart:meRuleEdge;
    wb = wbuff+meAFFIXBUF_SIZE_MAX;
    guessWordLenMin = maxScore/22;
    guessWordLenMax = olen + guessWordLenMin;
    guessWordLenMin = (guessWordLenMin >= olen) ? 1:olen-guessWordLenMin;
    wordGuessScoreSuffixRules(word,olen);
    dict = dictHead;
    while(dict != NULL)
    {
        for(ii=0 ; ii<dict->tableSize ; ii++)
        {
            off = meEntryGetAddr(dict->table[ii]);
            while(off != 0)
            {
                ent = (meDictWord *) mePtrOffset(dict->table,off);
                /* Check this is not an error or no-suggest word and has not been erased */
                if(meWordIsSuggestable(ent) && ((ww=meWordGetWord(ent))[0] != '\0') &&
                   ((wlen = meWordGetWordLen(ent)) <= guessWordLenMax) && (!part || wordCanPlayRole(ent,role)))
                {
                    int wfl, wScr;
#ifdef __LOG_FILE
                    {
                        meUByte ccc=ww[wlen];
                        ww[wlen]='\0';
                        fprintf(fp,"Word [%s]:\n",ww);
                        ww[wlen]=ccc;
                    }
#endif
                    /* a part's forms are checked as the whole word by wordGuessAddPart */
                    if((wlen >= guessWordLenMin) &&
                       (part || (!spellCmpFlag[SPELLCMP_ONLY] && !spellCmpFlag[SPELLCMP_NEEDAFFIX]) || wordFound(ent,SPELLROLE_WORD)) &&
                       ((wScr = wordGuessCalcScore(word,olen,ww,wlen,0,scores[meGUESS_MAX-1])) < scores[meGUESS_MAX-1]))
                        wordGuessAdd(ww,wlen,wScr,words,scores);
                    if((wfl=meWordGetFlagLen(ent)) > 0)
                    {
                        meUByte *wf=meWordGetFlag(ent), of=(part) ? 0:spellCmpFlag[SPELLCMP_ONLY], cc;
                        int mfl, gs, ge;
                        /* the affix rules applied are removed again, so wb is the word for every group */
                        memcpy(wb,ww,wlen);
                        if((wScr = wlen - suffixRmvLenMax) >= 1)
                            wScr = wordGuessCalcScore(word,(wScr < olen) ? wScr:olen,wb,wScr,1,scores[meGUESS_MAX-1]);
                        /* each homonym's flag group on its own, as the checker takes them, the last
                         * first (the order flags were taken in before). A mixable suffix is only of
                         * use with a mixable prefix, so pass no prefix flags when a group has none */
                        for(ge=wfl ; ge >= 0 ; ge=gs-1)
                        {
                            for(gs=ge, mfl=0 ; (gs > 0) && ((cc=wf[gs-1]) != SPELLRULE_SEP) ; gs--)
                            {
                                if(cc == of)
                                    mfl = -1;
                                else if((mfl == 0) && (cc >= SPELLRULE_FIRST) && (meRuleGuessable[cc-SPELLRULE_OFFST] & gm) &&
                                        ((meRuleFlags[cc-SPELLRULE_OFFST] & (RULE_PREFIX|RULE_MIXABLE)) == (RULE_PREFIX|RULE_MIXABLE)))
                                    mfl = 1;
                            }
                            if((ge > gs) && (mfl >= 0))
                                wordGuessAddAffixRulesToList(word,olen,wb,wlen,wf+gs,(mfl) ? ge-gs:0,wf+gs,(meUByte) (ge-gs),words,scores,wScr,0,0);
                        }
                    }
                    if(TTbreakTest(0))
                        return -1;
                }
                off = meWordGetAddr(ent);
            }
        }
        dict = dict->next;
    }
    return 0;
}

/* Returns non-zero if the len bytes at word can start a compound (a begin part then middle
 * parts), also with the first letter's case changed (a capital at the start of a sentence, or a
 * German noun typed in lower case) */
static int
wordGuessPartOpen(const meUByte *word, int len)
{
    meUByte buff[meWORD_SIZE_MAX], cc;
    if(wordCompoundCheck(word,len,1))
        return 1;
    if((cc = toggleLatinCase(word[0])) == word[0])
        return 0;
    buff[0] = cc;
    memcpy(buff+1,word+1,len-1);
    return wordCompoundCheck(buff,len,1);
}

/* Guesses a compound with its mistakes in one part: with a known start (a begin part and middle
 * parts) the rest is guessed as its end, with a known end (middle parts and an end part) the
 * start is guessed, and with both the middle. The known parts cost nothing, so a guess has its
 * part's score. orig is the word as typed, word in lower case. Returns -1 if interrupted */
static int
wordGuessParts(const meUByte *orig, meUByte *word, int olen, meWordBuf *words, int *scores)
{
    meUByte pre[meWORD_SIZE_MAX], suf[meWORD_SIZE_MAX];
    const meUByte *kw;
    int ii, jj, mm=spellCmpMin, rr=0;

    /* the known parts are found as typed, unless all upper case */
    kw = (caseFlags == (SPELL_CASE_FUPPER|SPELL_CASE_CUPPER)) ? word:orig;
    for(ii=mm ; ii<=olen-mm ; ii++)
    {
        pre[ii] = (meUByte) wordGuessPartOpen(kw,ii);
        suf[ii] = (meUByte) wordCompoundTail(kw+ii,olen-ii);
    }
    guessPartPre = word;
    for(ii=mm ; (rr >= 0) && (ii<=olen-mm) ; ii++)
    {
        if(pre[ii])
        {
            guessPartPreLen = ii;
            guessPartSufLen = 0;
            rr = wordGuessScan(word+ii,olen-ii,SPELLROLE_END,words,scores);
            for(jj=ii+mm ; (rr >= 0) && (jj<=olen-mm) ; jj++)
            {
                if(suf[jj])
                {
                    guessPartSuf = word+jj;
                    guessPartSufLen = olen-jj;
                    rr = wordGuessScan(word+ii,jj-ii,SPELLROLE_MIDDLE,words,scores);
                }
            }
        }
        if((rr >= 0) && suf[ii])
        {
            guessPartPreLen = 0;
            guessPartSuf = word+ii;
            guessPartSufLen = olen-ii;
            rr = wordGuessScan(word,ii,SPELLROLE_BEGIN,words,scores);
        }
    }
    guessPartPre = NULL;
    return rr;
}

static int
wordGuessGetList(meUByte *word, int olen, meWordBuf *words)
{
    meUByte cc, *wb, *ww, wbuff[meWORDBUF_SIZE_MAX], orig[meWORD_SIZE_MAX];
    meInt ii, off;
    int scores[meGUESS_MAX];
    int wlen, part;

#ifdef __LOG_FILE
    fp = fopen("log","w+");
    cc = word[olen];
    word[olen] = '\0';
    fprintf(fp,"Spell suggest - Word [%s] maxScore: %d\n",word,maxScore);
    word[olen] = cc;
#endif
    ii = meGUESS_MAX-1;
    do
    {
        scores[ii] = maxScore;
        words[ii][0] = '\0';
    } while(--ii >= 0);
    wb = wbuff+meAFFIXBUF_SIZE_MAX;
    /* check for two words with a missing ' ' or '-' */
    if(((wlen=olen-1) > 0) && (spellSPLIT_SCORE < maxScore))
    {
        /* wordCheck only preserves wlen chars, chars before & after (including terminator) can be trashed!
         * so we must use two different buffers to do this */
        meUByte *sw, swb[meWORDBUF_SIZE_MAX];
        sw = swb+meAFFIXBUF_SIZE_MAX+meWORD_SIZE_MAX;
        memcpy(wb,word,wlen);
        *sw = word[wlen];
        for(;;)
        {
            if((wordCheckCmp(wb,wlen,0) > 0) && (wordCheckCmp(sw,olen-wlen,0) > 0))
            {
                wb[wlen] = ' ';
                memcpy(wb+wlen+1,sw,olen-wlen);
                wordGuessAddToList(wb,olen+1,spellSPLIT_SCORE,words,scores);
                wb[wlen] = '-';
                wordGuessAddToList(wb,olen+1,spellSPLIT_SCORE,words,scores);
                if(scores[meGUESS_MAX-1] <= spellSPLIT_SCORE)
                    break;
            }
            if(--wlen <= 0)
                break;
            --sw;
            *sw = wb[wlen];
        }
    }
    /* a compound with a wrong part, only for a word without a hyphen or trailing '.' etc */
    if((part = (spellCmpFlag[SPELLCMP_BEGIN] && spellCmpFlag[SPELLCMP_END] && (olen >= (spellCmpMin << 1)) &&
                !isSpllExt(word[olen-1]) && (memchr(word,'-',olen) == NULL))) != 0)
        memcpy(orig,word,olen);
    /* Implement COMPLEXPREFIXES support - see main comment in header */
    if(caseFlags & (SPELL_CASE_FUPPER|SPELL_CASE_CUPPER))
    {
        meUByte cc;
        ww = word;
        while((cc = *ww) != '\0')
            *ww++ = toLatinLower(cc);
    }
    if((wordGuessScan(word,olen,SPELLROLE_WORD,words,scores) < 0) ||
       (part && (wordGuessParts(orig,word,olen,words,scores) < 0)))
        return -1;
    off=0;
    while((off<meGUESS_MAX) && (scores[off] < maxScore))
        off++;

    cc = word[olen-1];
    if(isSpllExt(cc))
    {
        /* if the last letter is a '.' etc then loop through the guesses adding one */
        for(ii=0 ; ii<off ; ii++)
        {
            wlen = (int) meStrlen(words[ii]);
            /* must check that its not there already */
            if(words[ii][wlen-1] != cc)
            {
                words[ii][wlen]   = cc;
                words[ii][wlen+1] = '\0';
            }
        }
    }
#ifdef __LOG_FILE
    {
        fclose(fp);
    }
#endif
    return off;
}


#define SPELLWORD_GET     0x01       /* Get the word from the user */
#define SPELLWORD_GETNEXT 0x02       /* Keep going till we come to a problem */
#define SPELLWORD_ADD     0x04       /* Add the given word */
#define SPELLWORD_IGNORE  0x08       /* Add word to the ignore dictionary */
#define SPELLWORD_ERROR   0x10       /* The given word is an erroneous word */
#define SPELLWORD_GUESS   0x20       /* Return the words guest list */
#define SPELLWORD_DERIV   0x40       /* Return the words derivatives */
#define SPELLWORD_DOUBLE  0x80       /* Check for double word */
#define SPELLWORD_INFO    0x100      /* Get info on word */
#define SPELLWORD_DELETE  0x200      /* Delete the given word */
#define SPELLWORD_NOSGGST 0x400      /* Accept word as correct but don't use in suggest list */

/* Returns non-zero if the word at off follows a suspension hyphen: a - after a space or at the
 * start of the line ("Bettbezuege und -laken") */
static int
spellLineSuspended(meLine *lp, int off)
{
    return ((off > 0) && (lp->text[off-1] == '-') && ((off == 1) || isSpace(lp->text[off-2])));
}

#if MEOPT_UNICODE
static int
spellWordToInternalCharset(meUByte *db, meUByte *ss)
{
    meUByte *dd;
    int len, ii;
    len = spellWordToBytes(db,ss,meWORD_SIZE_MAX);
    caseFlags = 0;
    for(dd=db, ii=0 ; ii<len ; ii++, dd++)
    {
        if(spellUpperFlg[*dd])
            caseFlags |= (ii) ? SPELL_CASE_CUPPER:SPELL_CASE_FUPPER;
        else if(spellToggleTbl[*dd] != *dd)
            caseFlags |= (ii) ? SPELL_CASE_CLOWER:SPELL_CASE_FLOWER;
    }
    return len;
}

/* Converts dictionary word ss to UTF-8 in dd (which may be ss) with the case and forms of the
 * checked word, returns the length */
static int
spellWordToDisplayCharset(meUByte *dd, meUByte *ss)
{
    meUByte buff[meWORD_SIZE_MAX+1], cc;
    int ii, len;
    for(ii=0 ; ((cc = ss[ii]) != '\0') && (ii < meWORD_SIZE_MAX) ; ii++)
    {
        if((caseFlags == (SPELL_CASE_FUPPER|SPELL_CASE_CUPPER)) ||
           ((ii == 0) && ((caseFlags & SPELL_CASE_FUPPER) || (caseFlags == (SPELL_CASE_FLOWER|SPELL_CASE_CUPPER)))))
        {
            if(!spellUpperFlg[cc])
                cc = spellToggleTbl[cc];
        }
        buff[ii] = cc;
    }
    len = spellBytesToForms(dd,buff,ii);
    return len;
}
#else
static int
spellWordToInternalCharset(meUByte *db, meUByte *ss)
{
    meUByte cc, *dd=db;
    cc = *ss++;
    if(isUpper(cc))
        caseFlags = SPELL_CASE_FUPPER;
    else if(isLower(cc))
        caseFlags = SPELL_CASE_FLOWER;
    else
        caseFlags = 0;
    *dd++ = toInternalCharset(cc);
    while((cc=*ss++) != '\0')
    {
        if(isUpper(cc))
            caseFlags |= SPELL_CASE_CUPPER;
        else if(isLower(cc))
            caseFlags |= SPELL_CASE_CLOWER;
        *dd++ = toInternalCharset(cc);
    }
    *dd = '\0';
    return (int) (dd-db);
}


static int
spellWordToDisplayCharset(meUByte *dd, meUByte *ss)
{
    meUByte cc, *d0=dd;

    cc = *ss++;
    cc = toDisplayCharset(cc);
    if((caseFlags & SPELL_CASE_FUPPER) || (caseFlags == (SPELL_CASE_FLOWER|SPELL_CASE_CUPPER)))
        cc = toUpper(cc);
    *dd++ = cc;
    while((cc=*ss++) != '\0')
    {
        cc = toDisplayCharset(cc);
        if(caseFlags == (SPELL_CASE_FUPPER|SPELL_CASE_CUPPER))
            cc = toUpper(cc);
        *dd++ = cc;
    }
    *dd = '\0';
    return (int) (dd-d0);
}
#endif

int
spellWord(int f, int n)
{
    meWordBuf wb;
    meUByte *wd=wb+meAFFIXBUF_SIZE_MAX;
    int len, susp=0;

    if(meSpellInitDictionaries() <= 0)
        return meABORT;

    if(n & SPELLWORD_GET)
    {
        if(meGetString((meUByte *)"Enter word", MLNOSPACE,0,resultStr+1,meWORD_SIZE_MAX) <= 0)
            return meABORT;
        len = spellWordToInternalCharset(wd,resultStr+1);
    }
    else if(n & SPELLWORD_GETNEXT)
    {
        meWindow *cwp=frameCur->windowCur;
        meUByte  cc, chkDbl, curDbl;
        meUShort soff, eoff;
        meWordBuf lword;

        chkDbl = (n & SPELLWORD_DOUBLE);
        curDbl = 0;
        while((cwp->dotOffset > 0) && spellLineIsAlphaNum(cwp->dotLine,cwp->dotOffset))
            cwp->dotOffset = meLinePrevChar(cwp->dotLine,cwp->dotOffset);
        for(;;)
        {
            while(((cc = meLineGetChar(cwp->dotLine,cwp->dotOffset)) != '.') &&
                  !spellLineIsAlphaNum(cwp->dotLine,cwp->dotOffset))
            {
                if(!isSpace(cc))
                    curDbl = 0;
                if(meWindowForwardChar(cwp, 1) == meFALSE)
                {
                    resultStr[0] = 'F';
                    resultStr[1] = '\0';
                    return meTRUE;
                }
            }
            soff = cwp->dotOffset;
            if(meSpellGetCurrentWord((meUByte *) resultStr+1) < 0)
                continue;
            eoff = cwp->dotOffset;
            if(curDbl && !meStricmp(lword,resultStr+1))
            {
                resultStr[0] = 'D';
                setShowRegion(cwp->buffer,cwp->dotLineNo,soff,cwp->dotLineNo,eoff);
                cwp->updateFlags |= WFMOVEL|WFSELHIL;
                return meTRUE;
            }
            len = spellWordToInternalCharset(wd,(meUByte *) resultStr+1);
            if((wordCheck(wd,len) <= 0) &&
               (!spellLineSuspended(cwp->dotLine,soff) || !wordCompoundTail(wd,len)))
                break;
            if(chkDbl)
            {
                /* store the last word for double word check */
                meStrcpy(lword,resultStr+1);
                curDbl = 1;
            }
        }
        setShowRegion(cwp->buffer,cwp->dotLineNo,soff,cwp->dotLineNo,eoff);
        cwp->updateFlags |= WFMOVEL|WFSELHIL;
    }
    else
    {
        meWindow *cwp=frameCur->windowCur;
        meUShort off, soff, eoff;

        soff = off = cwp->dotOffset;
        for(;;soff=meLinePrevChar(cwp->dotLine,soff))
        {
            if((soff==0) || spellLineIsSpllWord(cwp->dotLine,soff))
                break;
        }
        if(!spellLineIsSpllWord(cwp->dotLine,soff))
            return meFALSE;
        while(soff > 0)
        {
            meUShort poff=soff;
            soff = meLinePrevChar(cwp->dotLine,soff);
            if(!spellLineIsSpllWord(cwp->dotLine,soff))
            {
                soff = poff;
                break;
            }
            if(!spellLineIsAlphaNum(cwp->dotLine,soff) &&
               ((soff == 0) || !spellLineIsAlphaNum(cwp->dotLine,meLinePrevChar(cwp->dotLine,soff))))
                break;
        }
        /* if the first character is not alphanumeric or a '.' then move
         * on one, this stops misspellings of 'quoted words'
         */
        if((meLineGetChar(cwp->dotLine,soff) != '.') && !spellLineIsAlphaNum(cwp->dotLine,soff))
            soff = meLineNextChar(cwp->dotLine,soff);
        cwp->dotOffset = soff;
        len = meSpellGetCurrentWord((meUByte *) resultStr+1);
        susp = spellLineSuspended(cwp->dotLine,soff);
        eoff = cwp->dotOffset;
        cwp->dotOffset = off;
        setShowRegion(cwp->buffer,cwp->dotLineNo,soff,cwp->dotLineNo,eoff);
        cwp->updateFlags |= WFMOVEL|WFSELHIL;
        if(len < 0)
        {
            resultStr[0] = 'N';
            return meTRUE;
        }
        len = spellWordToInternalCharset(wd,(meUByte *) resultStr+1);
    }
    if(n & SPELLWORD_ADD)
    {
        meDictAddWord  dwb;
        meDictionary  *dict;
        meDictWord    *dw=(meDictWord *) &dwb;

        memcpy(meWordGetWord(dw),wd,len);
        meWordSetWordLen(dw,len);

        if(meGetString((meUByte *)"Enter flags", MLNOSPACE,0,wd,meWORD_FLAG_MAX) <= 0)
            return meABORT;
#if MEOPT_UNICODE
        /* an erroneous word's flags are its auto-replacement */
        if(n & SPELLWORD_ERROR)
            len = spellWordToBytes(wd,wd,meWORD_FLAG_MAX);
        else
            len = spellUtf8ToBytes(wd,wd,meWORD_FLAG_MAX);
#else
        len = (int) meStrlen(wd);
#endif
        memcpy(meWordGetFlag(dw),wd,len);
        /* set flag len directly to clear the ERROR flag */
        dw->flagLen = len;
        if(n & SPELLWORD_ERROR)
            meWordSetErrorFlag(dw);
        else if(n & SPELLWORD_NOSGGST)
            meWordSetNoSuggestFlag(dw);
        if(n & SPELLWORD_IGNORE)
            dict = dictIgnr;
        else
            dict = dictHead;
        return meDictionaryAddWord(dict,dw);
    }
    if(n & SPELLWORD_DELETE)
    {
        meDictionary  *dict;

        if(n & SPELLWORD_IGNORE)
            meDictionaryDeleteWord(dictIgnr,wd,len);
        else
        {
            dict = dictHead;
            while(dict != NULL)
            {
                meDictionaryDeleteWord(dict,wd,len);
                dict = dict->next;
            }
        }
        return meTRUE;
    }
    if(n & SPELLWORD_DERIV)
    {
        meSpellRule  *rr;
        meUByte *nwd, *swd;

        if(n & SPELLWORD_INFO)
        {
            /* dump all derivatives into the current buffer */
            int ii;

            if(meModeTest(frameCur->windowCur->buffer->mode,MDVIEW))
                /* don't allow character insert if in read only */
                return (rdonly());

            if(wordCheckCmp(wd,len,0) > 0)
            {
                spellInsertWord(len,wd);
                lineInsertNewline(0);
            }
            ii = meRuleMax;
            do
            {
                rr = meRuleTable[ii];
                if(meRuleFlags[ii] & RULE_SUFFIX)
                {
                    while(rr != NULL)
                    {
                        if((swd = wordApplySuffixRule(wd,len,rr)) != NULL)
                        {
                            /* got <base>S1(bs) */
                            int slen = len + rr->changeLen;
                            meSpellRule  *ssr, *psr;
                            meUByte *sswd, *pwd;
                            int ssi, psi, sslen, jj;
                            
                            if(wordCheckCmp(wd,slen,0) > 0)
                            {
                                spellInsertWord(slen,wd);
                                lineInsertNewline(0);
                            }

                            if((ssi=rr->subRuleLen) > 0)
                            {
                                ssi--;
                                do {
                                    ssr = meRuleTable[rr->subRule[ssi]-SPELLRULE_OFFST];
                                    if(meRuleFlags[rr->subRule[ssi]-SPELLRULE_OFFST] & RULE_SUFFIX)
                                    {
                                        while(ssr != NULL)
                                        {
                                            if((sswd = wordApplySuffixRule(wd,slen,ssr)) != NULL)
                                            {
                                                /* got <base>S1(bs)S2(S1) */
                                                sslen = slen + ssr->changeLen;
                                                if(wordCheckCmp(wd,sslen,0) > 0)
                                                {
                                                    spellInsertWord(sslen,wd);
                                                    lineInsertNewline(0);
                                                }
                                                psi = rr->subRuleLen-1;
                                                do {
                                                    if(meRuleFlags[rr->subRule[psi]-SPELLRULE_OFFST] & RULE_PREFIX)
                                                    {
                                                        psr = meRuleTable[rr->subRule[psi]-SPELLRULE_OFFST];
                                                        while(psr != NULL)
                                                        {
                                                            if((pwd = wordApplyPrefixRule(wd,sslen,psr)) != NULL)
                                                            {
                                                                /* got P1(S1)<base>S1(bs)S2(S1) */
                                                                if(wordCheckCmp(pwd,sslen+psr->changeLen,0) > 0)
                                                                {
                                                                    spellInsertWord(sslen+psr->changeLen,pwd);
                                                                    lineInsertNewline(0);
                                                                }
                                                                wordPrefixRuleRemove(wd,psr);
                                                            }
                                                            psr = psr->next;
                                                        }
                                                    }
                                                } while(--psi >= 0);
                                                if((psi = ssr->subRuleLen) > 0)
                                                {
                                                    psi--;
                                                    do {
                                                        if(meRuleFlags[ssr->subRule[psi]-SPELLRULE_OFFST] & RULE_PREFIX)
                                                        {
                                                            psr = meRuleTable[ssr->subRule[psi]-SPELLRULE_OFFST];
                                                            while(psr != NULL)
                                                            {
                                                                if((pwd = wordApplyPrefixRule(wd,sslen,psr)) != NULL)
                                                                {
                                                                    /* got P1(S2)<base>S1(bs)S2(S1) */
                                                                    if(wordCheckCmp(pwd,sslen+psr->changeLen,0) > 0)
                                                                    {
                                                                        spellInsertWord(sslen+psr->changeLen,pwd);
                                                                        lineInsertNewline(0);
                                                                    }
                                                                    wordPrefixRuleRemove(wd,psr);
                                                                }
                                                                psr = psr->next;
                                                            }
                                                        }
                                                    } while(--psi >= 0);
                                                }
                                                if((meRuleFlags[ii] & RULE_MIXABLE) == RULE_MIXABLE)
                                                {
                                                    jj = meRuleMax;
                                                    do
                                                    {
                                                        if((meRuleFlags[jj] & (RULE_PREFIX|RULE_MIXABLE)) == (RULE_PREFIX|RULE_MIXABLE))
                                                        {
                                                            psr = meRuleTable[jj];
                                                            while(psr != NULL)
                                                            {
                                                                if((pwd = wordApplyPrefixRule(wd,sslen,psr)) != NULL)
                                                                {
                                                                    /* got P1(bs)<base>S1(bs)S2(S1) */
                                                                    if(wordCheckCmp(pwd,sslen+psr->changeLen,0) > 0)
                                                                    {
                                                                        spellInsertWord(sslen+psr->changeLen,pwd);
                                                                        lineInsertNewline(0);
                                                                    }
                                                                    wordPrefixRuleRemove(wd,psr);
                                                                }
                                                                psr = psr->next;
                                                            }
                                                        }
                                                    } while(--jj > 0);
                                                }
                                                wordSuffixRuleRemove(sswd,ssr);
                                            }
                                            ssr = ssr->next;
                                        }
                                    }
                                    else
                                    {
                                        while(ssr != NULL)
                                        {
                                            if((pwd = wordApplyPrefixRule(wd,slen,ssr)) != NULL)
                                            {
                                                /* got P1(S1)<base>S1(bs) */
                                                if(wordCheckCmp(pwd,slen+ssr->changeLen,0) > 0)
                                                {
                                                    spellInsertWord(slen+ssr->changeLen,pwd);
                                                    lineInsertNewline(0);
                                                }
                                                wordPrefixRuleRemove(wd,ssr);
                                            }
                                            ssr = ssr->next;
                                        }
                                    }
                                } while(--ssi >= 0);
                            }
                            if((meRuleFlags[ii] & RULE_MIXABLE) == RULE_MIXABLE)
                            {
                                jj = meRuleMax;
                                do
                                {
                                    if((meRuleFlags[jj] & (RULE_PREFIX|RULE_MIXABLE)) == (RULE_PREFIX|RULE_MIXABLE))
                                    {
                                        psr = meRuleTable[jj];
                                        while(psr != NULL)
                                        {
                                            if((pwd = wordApplyPrefixRule(wd,slen,psr)) != NULL)
                                            {
                                                /* got P1(bs)<base>S1(bs) */
                                                if(wordCheckCmp(pwd,slen+psr->changeLen,0) > 0)
                                                {
                                                    spellInsertWord(slen+psr->changeLen,pwd);
                                                    lineInsertNewline(0);
                                                }
                                                wordPrefixRuleRemove(wd,psr);
                                            }
                                            psr = psr->next;
                                        }
                                    }
                                } while(--jj > 0);
                            }
                            wordSuffixRuleRemove(swd,rr);
                        }
                        rr = rr->next;
                    }
                }
                else if(meRuleFlags[ii] & RULE_PREFIX)
                {
                    while(rr != NULL)
                    {
                        if((nwd = wordApplyPrefixRule(wd,len,rr)) != NULL)
                        {
                            /* got P1(bs)<base> */
                            int psi, plen=len+rr->changeLen;
                            if(wordCheckCmp(nwd,plen,0) > 0)
                            {
                                spellInsertWord(plen,nwd);
                                lineInsertNewline(0);
                            }
                            if((psi=rr->subRuleLen) > 0)
                            {
                                meSpellRule  *psr, *ssr;
                                meUByte *sswd;
                                int ssi, pslen;
                                psi--;
                                do {
                                    if(meRuleFlags[rr->subRule[psi]-SPELLRULE_OFFST] & RULE_SUFFIX)
                                    {
                                        psr = meRuleTable[rr->subRule[psi]-SPELLRULE_OFFST];
                                        while(psr != NULL)
                                        {
                                            if((swd = wordApplySuffixRule(nwd,plen,psr)) != NULL)
                                            {
                                                /* got P1(bs)<base>S1(P1) */
                                                pslen = plen + psr->changeLen;
                                                if(wordCheckCmp(nwd,pslen,0) > 0)
                                                {
                                                    spellInsertWord(pslen,nwd);
                                                    lineInsertNewline(0);
                                                }
                                                if((ssi=psr->subRuleLen) > 0)
                                                {
                                                    ssi--;
                                                    do {
                                                        if(meRuleFlags[psr->subRule[ssi]-SPELLRULE_OFFST] & RULE_SUFFIX)
                                                        {
                                                            ssr = meRuleTable[psr->subRule[ssi]-SPELLRULE_OFFST];
                                                            while(ssr != NULL)
                                                            {
                                                                if((sswd = wordApplySuffixRule(nwd,pslen,ssr)) != NULL)
                                                                {
                                                                    /* got P1(bs)<base>S1(P1)S2(S1) */
                                                                    if(wordCheckCmp(nwd,pslen+ssr->changeLen,0) > 0)
                                                                    {
                                                                        spellInsertWord(pslen+ssr->changeLen,nwd);
                                                                        lineInsertNewline(0);
                                                                    }
                                                                    wordSuffixRuleRemove(sswd,ssr);
                                                                }
                                                                ssr = ssr->next;
                                                            }
                                                        }
                                                    } while(--ssi >= 0);
                                                }
                                                wordSuffixRuleRemove(swd,psr);
                                            }
                                            psr = psr->next;
                                        }
                                    }
                                } while(--psi >= 0);
                            }
                            wordPrefixRuleRemove(wd,rr);
                        }
                        rr = rr->next;
                    }
                }
            } while(--ii > 0);
            return meTRUE;
        }
        if(((f = mlCharReply((meUByte *)"Rule flag: ",0,NULL,NULL)) < SPELLRULE_FIRST) || (f > SPELLRULE_LAST))
            return meABORT;
        f -= SPELLRULE_OFFST;
        rr = meRuleTable[f];
        if(meRuleFlags[f] & RULE_PREFIX)
        {
            while(rr != NULL)
            {
                if((nwd = wordApplyPrefixRule(wd,len,rr)) != NULL)
                {
                    spellWordToDisplayCharset((meUByte *) resultStr,nwd);
                    return meTRUE;
                }
                rr = rr->next;
            }
        }
        else
        {
            while(rr != NULL)
            {
                if(wordApplySuffixRule(wd,len,rr) != NULL)
                {
                    wd[len+rr->changeLen] = '\0';
                    spellWordToDisplayCharset((meUByte *) resultStr,wd);
                    return meTRUE;
                }
                rr = rr->next;
            }
        }
        resultStr[0] = '\0';
        return meTRUE;
    }
    if(n & SPELLWORD_GUESS)
    {
        meWordBuf words[meGUESS_MAX];
        meUByte buff[spellDISPWORD_MAX+1], *dd;
        int nw, cw, ll, ii;

        if((nw = wordGuessGetList(wd,len,words)) < 0)
            return meABORT;
        dd = (meUByte *) resultStr;
        *dd++ = '|';
        cw = 0;
        ll = meBUF_SIZE_MAX-3;
        while((cw < nw) && ((ii = spellWordToDisplayCharset(buff,words[cw++])) < ll))
        {
            memcpy(dd,buff,ii);
            dd += ii;
            *dd++ = '|';
            ll -= ii+1;
        }
        *dd = '\0';
        return meTRUE;
    }
    wordCurr = NULL;
    if(((f=wordCheck(wd,len)) == meFALSE) && susp && wordCompoundTail(wd,len))
        f = meTRUE;
    /* an erroneous word with no correction, e.g. a hunspell FORBIDDENWORD, is not auto-replaced */
    if((f == meABORT) && (wordCurr != NULL) && (meWordGetFlagLen(wordCurr) > 0))
    {
        resultStr[0] = 'A';
        f = meWordGetFlagLen(wordCurr);
#if MEOPT_UNICODE
        spellBytesToForms(resultStr+1,meWordGetFlag(wordCurr),f);
#else
        memcpy(resultStr+1,meWordGetFlag(wordCurr),f);
        resultStr[f+1] = '\0';
#endif
    }
    else if(f == meTRUE)
        resultStr[0] = 'O';
    else
        resultStr[0] = 'E';
    if((n & SPELLWORD_INFO) && (wordCurr != NULL))
        meDictWordDump(wordCurr,(meUByte *) resultStr+1);
    return meTRUE;
}


int
findWordsInit(meUByte *mask)
{
    int rr;
    if(sfwMsk != NULL)
    {
        free(sfwMsk);
        sfwMsk = NULL;
    }
    if((rr=meSpellInitDictionaries()) <= 0)
        return rr;

    sfwWrd = NULL;
    sfwDct = dictHead;
    sfwRp1 = NULL;
    sfwRp2 = NULL;
    sfwRp3 = NULL;
    sfwPlc = 0;
    sfwWfl = 0;
    if((sfwMsk = meMalloc(meStrlen(mask)+1)) != NULL)
    {
#if MEOPT_UNICODE
        /* words are compared as UTF-8, see spellMaskCmp */
        meStrcpy(sfwMsk,mask);
#else
        meUByte *ww, cc;
        ww = sfwMsk;
        while((cc = *mask++) != '\0')
            *ww++ = toInternalCharset(cc);
        *ww = '\0';
#endif
    }
    return meTRUE;
}

/* the number of the word's chars that rule rr tests or removes */
#define ruleSpan(rr) (((rr) == NULL) ? 0:(((rr)->endingLen > (rr)->removeLen) ? (rr)->endingLen:(rr)->removeLen))

/* Returns non-zero if find-words should give word ww, with compound options only a form the
 * checker accepts on its own (some homonyms are only valid in a compound or with an affix), and
 * not a derived form that is the base word again (the compound affixes add nothing). The form is
 * sfwWrd with prefix pr and suffixes s1 & s2 applied (NULL if not) from its flag sfwRp1->rule */
static int
findWordsCheck(meUByte *ww, meSpellRule *pr, meSpellRule *s1, meSpellRule *s2)
{
    meDictionary *dict;
    meDictWord *wd;
    meWordBuf cb;
    int wl;
    if(!spellCmpFlag[SPELLCMP_ONLY] && !spellCmpFlag[SPELLCMP_NEEDAFFIX])
        return 1;
    wl = (int) meStrlen(ww);
    if((pr != NULL) || (s1 != NULL))
    {
        meUByte *fp, *fs, *fe;
        if((wl == meWordGetWordLen(sfwWrd)) && !memcmp(ww,meWordGetWord(sfwWrd),wl))
            return 0;
        /* a dictionary entry for the form is found first by the checker, it may be an error word */
        if((wd=meDictionaryLookupWord(dictIgnr,ww,wl)) != NULL)
            return !meWordGetErrorFlag(wd);
        for(dict=dictHead ; dict != NULL ; dict=dict->next)
            if(((wd=meDictionaryLookupWord(dict,ww,wl)) != NULL) && wordFound(wd,SPELLROLE_WORD))
                return !meWordGetErrorFlag(wd);
        /* the derivation is known so test it, much faster than the checker looking for one, unless the
         * prefix and suffix rules overlap in the word, as the checker may not be able to undo them */
        fp = meWordGetFlag(sfwWrd);
        fe = fp + meWordGetFlagLen(sfwWrd);
        fs = fp + sfwRp1->rule;
        while((fs > fp) && (fs[-1] != SPELLRULE_SEP))
            fs--;
        if((fp = memchr(fs,SPELLRULE_SEP,fe-fs)) != NULL)
            fe = fp;
        if(((pr == NULL) || (meWordGetWordLen(sfwWrd) > ruleSpan(pr)+ruleSpan(s1)+ruleSpan(s2))) &&
           wordFormRole(fs,(int) (fe-fs),SPELLROLE_WORD,pr,s1,s2))
            return 1;
    }
    memcpy(cb+meAFFIXBUF_SIZE_MAX,ww,wl);
    return (wordCheck(cb+meAFFIXBUF_SIZE_MAX,wl) > 0);
}

meUByte *
findWordsNext(void)
{
    meUByte *ww, *wp, *wFp, *wRs1, *wRs2, *wRs3;
    meInt off, wl, wRl1, wRl2, wRf1, wRf2, wRf3;
    meUByte wFl0, wFl1, wFl2;

    if(sfwMsk == NULL)
        return abortm;
    caseFlags = SPELL_CASE_FLOWER|SPELL_CASE_CLOWER;
#if MEOPT_UNICODE
    spellFormsReset();
#endif
    wp = evalResult+meAFFIXBUF_SIZE_MAX;
    if(sfwWrd != NULL)
    {
        wl = meWordGetWordLen(sfwWrd);
        memcpy(wp,meWordGetWord(sfwWrd),wl);
        wp[wl] = '\0';
        if(sfwRp1 == NULL)
            goto sfwJumpBase;
        wFp = meWordGetFlag(sfwWrd);
        wFl0 = sfwRp1->rule;
        wRf1 = wFp[wFl0]-SPELLRULE_OFFST;
        wRl1 = wl + sfwRp1->changeLen;
        if(meRuleFlags[wRf1] & RULE_PREFIX)
        {
            wRs1 = wordApplyPrefixRule(wp,wl,sfwRp1);
            if(sfwRp2 == NULL)
                goto sfwJumpP1bsBase;
            wFl1 = sfwRp2->rule;
            wRf2 = sfwRp1->subRule[wFl1]-SPELLRULE_OFFST;
            wRl2 = wRl1 + sfwRp2->changeLen;
            wRs2 = wordApplySuffixRule(wRs1,wRl1,sfwRp2);
            if(sfwRp3 == NULL)
                goto sfwJumpP1bsBaseS1p1;
            wFl2 = sfwRp3->rule;
            wRf3 = sfwRp2->subRule[wFl2]-SPELLRULE_OFFST;
            goto sfwJumpP1bsBaseS1p1S2s1;
        }
        wRs1 = wordApplySuffixRule(wp,wl,sfwRp1);
        if(sfwRp2 == NULL)
        {
            if(sfwRp3 == NULL)
                goto sfwJumpBaseS1bs;
            wFl2 = sfwRp3->rule;
            wRf3 = wFp[wFl2]-SPELLRULE_OFFST;
            goto sfwJumpP1bsBaseS1bs;
        }
        wFl1 = sfwRp2->rule;
        wRf2 = sfwRp1->subRule[wFl1]-SPELLRULE_OFFST;
        if(meRuleFlags[wRf2] & RULE_PREFIX)
            goto sfwJumpP1s1BaseS1bs;
        wRl2 = wRl1 + sfwRp2->changeLen;
        wRs2 = wordApplySuffixRule(wp,wRl1,sfwRp2);
        if(sfwRp3 == NULL)
            goto sfwJumpBaseS1bsS2s1;
        wFl2 = sfwRp3->rule;
        if(!sfwPlc)
        {
            wRf3 = wFp[wFl2]-SPELLRULE_OFFST;
            goto sfwJumpP1bsBaseS1bsS2s1;
        }
        if(sfwPlc == 1)
        {
            wRf3 = sfwRp1->subRule[wFl2]-SPELLRULE_OFFST;
            goto sfwJumpP1s1BaseS1bsS2s1;
        }
        wRf3 = sfwRp2->subRule[wFl2]-SPELLRULE_OFFST;
        goto sfwJumpP1s2BaseS1bsS2s1;
    }
    while(sfwDct != NULL)
    {
        for(sfwDctI=0 ; sfwDctI<sfwDct->tableSize ; sfwDctI++)
        {
            off = meEntryGetAddr(sfwDct->table[sfwDctI]);
            while(off != 0)
            {
                sfwWrd = (meDictWord *) mePtrOffset(sfwDct->table,off);
                if(!meWordGetErrorFlag(sfwWrd) && ((ww=meWordGetWord(sfwWrd))[0] != '\0'))
                {
                    /* got <base> */
                    wl = meWordGetWordLen(sfwWrd);
                    memcpy(wp,ww,wl);
                    wp[wl] = '\0';
                    if((spellMaskCmp(wp) > 0) && findWordsCheck(wp,NULL,NULL,NULL))
                    {
                        spellWordToDisplayCharset(wp,wp);
                        return wp;
                    }
sfwJumpBase:
                    if((sfwWfl = meWordGetFlagLen(sfwWrd)) > 0)
                    {
                        wFl0 = sfwWfl;
                        wFp = meWordGetFlag(sfwWrd);
                        do {
                            if((wRf1 = wFp[--wFl0]-SPELLRULE_OFFST) <= 0)
                                sfwWfl = wFl0;
                            else if((sfwRp1 = meRuleTable[wRf1]) != NULL)
                            {
                                if(meRuleFlags[wRf1] & RULE_PREFIX)
                                {
                                    do
                                    {
                                        if((wRs1 = wordApplyPrefixRule(wp,wl,sfwRp1)) != NULL)
                                        {
                                            /* got P1(bs)<base> */
                                            sfwRp1->rule = wFl0;
                                            wRl1 = wl + sfwRp1->changeLen;
                                            wRs1[wRl1] = '\0';
                                            if((spellMaskCmp(wRs1) > 0) && findWordsCheck(wRs1,sfwRp1,NULL,NULL))
                                            {
                                                spellWordToDisplayCharset(wRs1,wRs1);
                                                return wRs1;
                                            }
sfwJumpP1bsBase:
                                            if((wFl1 = sfwRp1->subRuleLen) > 0)
                                            {
                                                do {
                                                    wRf2 = sfwRp1->subRule[--wFl1]-SPELLRULE_OFFST;
                                                    if(meRuleFlags[wRf2] & RULE_SUFFIX)
                                                    {
                                                        sfwRp2 = meRuleTable[wRf2];
                                                        while(sfwRp2 != NULL)
                                                        {
                                                            if((wRs2 = wordApplySuffixRule(wRs1,wRl1,sfwRp2)) != NULL)
                                                            {
                                                                sfwRp2->rule = wFl1;
                                                                wRl2 = wRl1 + sfwRp2->changeLen;
                                                                wRs1[wRl2] = '\0';
                                                                if((spellMaskCmp(wRs1) > 0) && findWordsCheck(wRs1,sfwRp1,sfwRp2,NULL))
                                                                {
                                                                    /* got P1(bs)<base>S1(P1) */
                                                                    spellWordToDisplayCharset(wRs1,wRs1);
                                                                    return wRs1;
                                                                }
sfwJumpP1bsBaseS1p1:
                                                                if((wFl2 = sfwRp2->subRuleLen) > 0)
                                                                {
                                                                    do {
                                                                        wRf3 = sfwRp2->subRule[--wFl2]-SPELLRULE_OFFST;
                                                                        if((wRf3 != wRf2) && (meRuleFlags[wRf3] & RULE_SUFFIX))
                                                                        {
                                                                            sfwRp3 = meRuleTable[wRf3];
                                                                            while(sfwRp3 != NULL)
                                                                            {
                                                                                if((wRs3 = wordApplySuffixRule(wRs1,wRl2,sfwRp3)) != NULL)
                                                                                {
                                                                                    wRs1[wRl2+sfwRp3->changeLen] = '\0';
                                                                                    if((spellMaskCmp(wRs1) > 0) && findWordsCheck(wRs1,sfwRp1,sfwRp2,sfwRp3))
                                                                                    {
                                                                                        /* got P1(bs)<base>S1(P1)S2(S1) */
                                                                                        sfwRp3->rule = wFl2;
                                                                                        spellWordToDisplayCharset(wRs1,wRs1);
                                                                                        return wRs1;
                                                                                    }
                                                                                    wordSuffixRuleRemove(wRs3,sfwRp3);
                                                                                }
sfwJumpP1bsBaseS1p1S2s1:
                                                                                sfwRp3 = sfwRp3->next;
                                                                            }
                                                                        }
                                                                    } while(wFl1 > 0);
                                                                }
                                                                wordSuffixRuleRemove(wRs2,sfwRp2);
                                                            }
                                                            sfwRp2 = sfwRp2->next;
                                                        }
                                                    }
                                                } while(wFl1 > 0);
                                            }
                                            wordPrefixRuleRemove(wp,sfwRp1);
                                        }
                                    } while((sfwRp1 = sfwRp1->next) != NULL);

                                }
                                else
                                {
                                    do
                                    {
                                        if((wRs1 = wordApplySuffixRule(wp,wl,sfwRp1)) != NULL)
                                        {
                                            sfwRp1->rule = wFl0;
                                            wRl1 = wl + sfwRp1->changeLen;
                                            wp[wRl1] = '\0';
                                            if((spellMaskCmp(wp) > 0) && findWordsCheck(wp,NULL,sfwRp1,NULL))
                                            {
                                                /* got <base>S1(bs) */
                                                spellWordToDisplayCharset(wp,wp);
                                                return wp;
                                            }
sfwJumpBaseS1bs:
                                            if(meRuleFlags[wRf1] & RULE_MIXABLE)
                                            {
                                                wFl2 = sfwWfl;
                                                do {
                                                    if((wRf3 = wFp[--wFl2]-SPELLRULE_OFFST) <= 0)
                                                        break;
                                                    if((meRuleFlags[wRf3] & (RULE_PREFIX|RULE_MIXABLE)) == (RULE_PREFIX|RULE_MIXABLE))
                                                    {
                                                        sfwRp3 = meRuleTable[wRf3];
                                                        while(sfwRp3 != NULL)
                                                        {
                                                            if((wRs3 = wordApplyPrefixRule(wp,wRl1,sfwRp3)) != NULL)
                                                            {
                                                                wRs3[wRl1+sfwRp3->changeLen] = '\0';
                                                                if((spellMaskCmp(wRs3) > 0) && findWordsCheck(wRs3,sfwRp3,sfwRp1,NULL))
                                                                {
                                                                    /* got P1(bs)<base>S1(bs) */
                                                                    sfwRp3->rule = wFl2;
                                                                    spellWordToDisplayCharset(wRs3,wRs3);
                                                                    return wRs3;
                                                                }
                                                                wordPrefixRuleRemove(wp,sfwRp3);
                                                            }
sfwJumpP1bsBaseS1bs:
                                                            sfwRp3 = sfwRp3->next;
                                                        }
                                                    }
                                                } while(wFl2 > 0);
                                            }
                                            if((wFl1 = sfwRp1->subRuleLen) > 0)
                                            {
                                                do {
                                                    wRf2 = sfwRp1->subRule[--wFl1]-SPELLRULE_OFFST;
                                                    sfwRp2 = meRuleTable[wRf2];
                                                    if(meRuleFlags[wRf2] & RULE_PREFIX)
                                                    {
                                                        while(sfwRp2 != NULL)
                                                        {
                                                            if((wRs2 = wordApplyPrefixRule(wp,wRl1,sfwRp2)) != NULL)
                                                            {
                                                                wRs2[wRl1+sfwRp2->changeLen] = '\0';
                                                                if((spellMaskCmp(wRs2) > 0) && findWordsCheck(wRs2,sfwRp2,sfwRp1,NULL))
                                                                {
                                                                    /* got P1(S1)<base>S1(bs) */
                                                                    sfwRp2->rule = wFl1;
                                                                    spellWordToDisplayCharset(wRs2,wRs2);
                                                                    return wRs2;
                                                                }
                                                                wordPrefixRuleRemove(wp,sfwRp2);
                                                            }
sfwJumpP1s1BaseS1bs:
                                                            sfwRp2 = sfwRp2->next;
                                                        }
                                                    }
                                                    else if(wRf2 != wRf1)
                                                    {
                                                        while(sfwRp2 != NULL)
                                                        {
                                                            if((wRs2 = wordApplySuffixRule(wp,wRl1,sfwRp2)) != NULL)
                                                            {
                                                                sfwRp2->rule = wFl1;
                                                                wRl2 = wRl1 + sfwRp2->changeLen;
                                                                wp[wRl2] = '\0';
                                                                if((spellMaskCmp(wp) > 0) && findWordsCheck(wp,NULL,sfwRp1,sfwRp2))
                                                                {
                                                                    /* got <base>S1(bs)S2(S1) */
                                                                    spellWordToDisplayCharset(wp,wp);
                                                                    return wp;
                                                                }
sfwJumpBaseS1bsS2s1:
                                                                if(meRuleFlags[wRf1] & RULE_MIXABLE)
                                                                {
                                                                    wFl2 = sfwWfl;
                                                                    do {
                                                                        if((wRf3 = wFp[--wFl2]-SPELLRULE_OFFST) <= 0)
                                                                            break;
                                                                        if((meRuleFlags[wRf3] & (RULE_PREFIX|RULE_MIXABLE)) == (RULE_PREFIX|RULE_MIXABLE))
                                                                        {
                                                                            sfwRp3 = meRuleTable[wRf3];
                                                                            while(sfwRp3 != NULL)
                                                                            {
                                                                                if((wRs3 = wordApplyPrefixRule(wp,wRl2,sfwRp3)) != NULL)
                                                                                {
                                                                                    wRs3[wRl2+sfwRp3->changeLen] = '\0';
                                                                                    if((spellMaskCmp(wRs3) > 0) && findWordsCheck(wRs3,sfwRp3,sfwRp1,sfwRp2))
                                                                                    {
                                                                                        /* got P1(bs)<base>S1(bs)S2(S1) */
                                                                                        sfwPlc = 0;
                                                                                        sfwRp3->rule = wFl2;
                                                                                        spellWordToDisplayCharset(wRs3,wRs3);
                                                                                        return wRs3;
                                                                                    }
                                                                                    wordPrefixRuleRemove(wp,sfwRp3);
                                                                                }
sfwJumpP1bsBaseS1bsS2s1:
                                                                                sfwRp3 = sfwRp3->next;
                                                                            }
                                                                        }
                                                                    } while(wFl2 > 0);
                                                                }
                                                                wFl2 = sfwRp1->subRuleLen;
                                                                do {
                                                                    wRf3 = sfwRp1->subRule[--wFl2]-SPELLRULE_OFFST;
                                                                    if(meRuleFlags[wRf3] & RULE_PREFIX)
                                                                    {
                                                                        sfwRp3 = meRuleTable[wRf3];
                                                                        while(sfwRp3 != NULL)
                                                                        {
                                                                            if((wRs3 = wordApplyPrefixRule(wp,wRl2,sfwRp3)) != NULL)
                                                                            {
                                                                                wRs3[wRl2+sfwRp3->changeLen] = '\0';
                                                                                if((spellMaskCmp(wRs3) > 0) && findWordsCheck(wRs3,sfwRp3,sfwRp1,sfwRp2))
                                                                                {
                                                                                    /* got P1(S1)<base>S1(bs)S2(S1) */
                                                                                    sfwPlc = 1;
                                                                                    sfwRp3->rule = wFl2;
                                                                                    spellWordToDisplayCharset(wRs3,wRs3);
                                                                                    return wRs3;
                                                                                }
                                                                                wordPrefixRuleRemove(wp,sfwRp3);
                                                                            }
sfwJumpP1s1BaseS1bsS2s1:
                                                                            sfwRp3 = sfwRp3->next;
                                                                        }
                                                                    }
                                                                } while(wFl2 > 0);
                                                                if((wFl2 = sfwRp2->subRuleLen) > 0)
                                                                {
                                                                    do {
                                                                        wRf3 = sfwRp2->subRule[--wFl2]-SPELLRULE_OFFST;
                                                                        if(meRuleFlags[wRf3] & RULE_PREFIX)
                                                                        {
                                                                            sfwRp3 = meRuleTable[wRf3];
                                                                            while(sfwRp3 != NULL)
                                                                            {
                                                                                if((wRs3 = wordApplyPrefixRule(wp,wRl2,sfwRp3)) != NULL)
                                                                                {
                                                                                    wRs3[wRl2+sfwRp3->changeLen] = '\0';
                                                                                    if((spellMaskCmp(wRs3) > 0) && findWordsCheck(wRs3,sfwRp3,sfwRp1,sfwRp2))
                                                                                    {
                                                                                        /* got P1(S2)<base>S1(bs)S2(S1) */
                                                                                        sfwPlc = 2;
                                                                                        sfwRp3->rule = wFl2;
                                                                                        spellWordToDisplayCharset(wRs3,wRs3);
                                                                                        return wRs3;
                                                                                    }
                                                                                    wordPrefixRuleRemove(wp,sfwRp3);
                                                                                }
sfwJumpP1s2BaseS1bsS2s1:
                                                                                sfwRp3 = sfwRp3->next;
                                                                            }
                                                                        }
                                                                    } while(wFl2 > 0);
                                                                }
                                                                wordSuffixRuleRemove(wRs2,sfwRp2);
                                                            }
                                                            sfwRp2 = sfwRp2->next;
                                                        }
                                                    }
                                                } while(wFl1 > 0);
                                            }
                                            wordSuffixRuleRemove(wRs1,sfwRp1);
                                        }
                                    } while((sfwRp1 = sfwRp1->next) != NULL);
                                }
                            }
                        } while(wFl0 > 0);
                    }
                }
                off = meWordGetAddr(sfwWrd);
            }
        }
        sfwDct = sfwDct->next;
    }
    sfwWrd = NULL;
    return emptym;
}

#endif
