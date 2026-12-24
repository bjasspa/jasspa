% hktest_comment header
% hktest_comment_cont hktest_indent
variable hktest_code_a = 1; % hktest_comment one
variable hktest_code_b = "% hktest_string_a \" b", hktest_code_c = '%', hktest_code_d;
#ifdef hktest_code_e % hktest_comment two
#endif

define hktest_func_one(a, b)
{
    variable hktest_body_one = a;
    if (a > 1)
    {
        a++;
    }
    foreach (b)
    {
        a = ();
    }
    return hktest_body_one + a;
}

static define hktest_func_two ()
{
    message("hktest_body_two");
}
