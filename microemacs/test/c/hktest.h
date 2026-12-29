/* hktest_comment header
 * hktest_comment_cont hktest_indent */
#ifndef __HKTEST_H
#define __HKTEST_H

#ifdef __cplusplus
extern "C" {
#endif

#define hktest_item_define 1
extern int hktest_code_a; /* hktest_comment one */

extern int hktest_code_b;

/* class hktest_comment two
 * hktest_comment_cont */
#if defined(__cplusplus)
}
#endif

static int hktest_func_hil_one(void)
{
    int hktest_body_one = hktest_code_a;
    return hktest_body_one;
}
#endif
