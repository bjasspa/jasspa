// hktest_comment header, hktest_indent
#ifndef __HKTEST_H
#define __HKTEST_H

#define hktest_item_define 1
class hktest_item_class
{
    int hktest_body_member; // hktest_comment one
};

extern int hktest_code_a;

/* hktest_comment two
 * hktest_comment_cont */
static int hktest_func_hil_one(void)
{
    const char *hktest_code_b = "// hktest_string_a"; int hktest_body_one = 1;
    return hktest_body_one + *hktest_code_b;
}
#endif
