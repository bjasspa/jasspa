// hktest_comment header
// hktest_comment_cont hktest_indent
module hktest;

import std.stdio;

int hktest_code_a; /* hktest_comment one */ int hktest_code_b;
/* hktest_comment two
 * hktest_comment_cont three */
int hktest_code_c; // hktest_comment four
string hktest_code_z; /// hktest_comment five
string hktest_code_d = "/* hktest_string_a"; int hktest_code_e;
string hktest_code_f = "// hktest_string_b \" hktest_string_c"; int hktest_code_g;
string hktest_code_h = `hktest_string_d\`; int hktest_code_i;
string hktest_code_j = r"hktest_string_e\"; int hktest_code_k;
char hktest_code_l = '"'; int hktest_code_m;
/+ hktest_comment six don't +/ int hktest_code_n;
/** hktest_comment seven
 * hktest_comment_cont eight */ int hktest_code_o;

interface hktest_item_interface
{
    int hktest_body_interface();
}

enum hktest_item_enum
{
    hktest_body_enum
}

struct hktest_item_struct {
    int hktest_body_struct;
}

class hktest_item_class
{
    int hktest_body_class;

    this(int a)
    {
        hktest_body_class = a;
    }

    @property int hktest_func_property()
    {
        return hktest_body_class;
    }
}

int hktest_func_one(int a, string[] b)
{
    int hktest_body_one = a;
    if (a > 1)
    {
        a++;
    }
    else
        a--;

    foreach (s; b)
    {
        hktest_body_one += s.length;
    }
    return hktest_body_one + a;
}

string[] hktest_func_array(int a) {
    string[] hktest_body_array;
    return hktest_body_array;
}

T hktest_func_template(T)(T a)
{
    T hktest_body_template = a;
    return hktest_body_template;
}

void main()
{
    writeln(hktest_func_one(1, null));
}
