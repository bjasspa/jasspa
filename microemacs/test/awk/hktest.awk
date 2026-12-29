#!/usr/bin/awk -f
# hktest_comment header
# hktest_comment_cont hktest_indent
BEGIN {
    hktest_code_a = 1 # hktest_comment one
    hktest_code_b = "# hktest_string_a"; hktest_code_c = 1
    hktest_code_d = "hktest_string_b \" # hktest_string_c"; hktest_code_e = 1
    hktest_code_f = "it's"; hktest_code_g = 1
    hktest_code_num_a = 1.5
    hktest_body_begin = 1
}

# TODO hktest_todo
function hktest_func_one(a, b) {
    hktest_body_one = a
    if (a > 1) {
        a++
    }
    return hktest_body_one + a
}

function hktest_func_two(a)
{
    hktest_body_two = a
    if (a > 1)
        a = 2
    else
        a = 3
    while (length(a) > 1)
        a = substr(a, 2)
    a = 4
    return hktest_body_two
}

/^#/ { hktest_code_h = 1 }
/["]/ { hktest_code_i = 1 }

$1 == "a" {
    print hktest_func_one($2), hktest_code_h
}

function hktest_func_hil_three(a) { return a }

END {
    hktest_body_end = 1
    print hktest_func_two(hktest_code_a)
}
