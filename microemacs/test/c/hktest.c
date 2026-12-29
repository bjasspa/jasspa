/* hktest_comment header
 * hktest_comment_cont hktest_indent */
#include <stdio.h>

#define hktest_item_define 1
#define hktest_item_define2 "http://hktest_code_z" // hktest_comment /* define

typedef struct hktest_item_struct {
    int hktest_code_member;
} hktest_item_type;

int hktest_code_a; /* hktest_comment one */ int hktest_code_b;
/* hktest_comment two
 * hktest_comment_cont three */
int hktest_code_c;// hktest_comment nospace
int hktest_code_y;
// hktest_comment four
int hktest_code_d; // hktest_comment five
const char *hktest_code_e = "/* hktest_string_a"; int hktest_code_f;
const char *hktest_code_g = "// hktest_string_b \" hktest_string_c"; int hktest_code_h;

int hktest_func_hil_one(int a)
{
    int hktest_body_one = a;
    if(a > 1)
    {
        a++;
    }
    else
        a--;

    return hktest_body_one + a;
}

static void
hktest_func_hil_two(void)
{
    int hktest_body_two;
    /* A bright background colour (i.e. \E[10xm) is taken as a request to simply highlight
     * the text, whereas a standard or rgb background is more likely. */
    for(hktest_body_two=0 ; hktest_body_two<2 ; hktest_body_two++)
        printf("%d\n",hktest_body_two);
}

int main(int argc, char *argv[])
{
    hktest_code_call_two();
    return hktest_code_call_one(argc);
}

static inline unsigned int hktest_func_hil_inline(int a)
{
    int hktest_body_inline = 1'000;
    if(a > 0xff'ff)
        a = 2;
    a = max(1'000'000,
            '(', u8'"', '\'');
    return a;
}

int hktest_func_hil_digit(int a)
{
    int hktest_body_digit = 1'000;
    if(a > 0xff'ff)
        a = 2;
    a = max(1'000'000,
            '(', u8'"', '\'');
    return a;
}

enum hktest_item_enum {
    hktest_code_red,
    hktest_code_blue
};

const char *const hktest_func_hil_const(int a)
{
    const char *hktest_body_const = nullptr;
    typeof(a) hktest_code_t = 0b1010u + 10ull; /* hktest_comment todo */
    return hktest_body_const;
}

[[nodiscard]] constexpr int hktest_func_hil_attr(int a)
{
    int hktest_body_attr = a;
    return hktest_body_attr;
}

int hktest_func_proto(int a);
struct hktest_code_s *hktest_func_hil_struct(int a, struct hktest_code_s *b)
{
    int hktest_body_struct2 = hktest_code_call_b(a)
          + hktest_code_call_c(a);
    return b;
}
