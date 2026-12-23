/* hktest_comment header
 * hktest_comment_cont hktest_indent */
var hktest_code_a = 1; /* hktest_comment one */ var hktest_code_b = 2;
/* hktest_comment two
 * don't lose the hktest_comment_cont three */ var hktest_code_c = 3; // hktest_comment five
var hktest_code_d = "/* hktest_string_a"; var hktest_code_e = 5;
var hktest_code_f = '// hktest_string_b'; var hktest_code_g = 6;

function hktest_func_one(a) {
    var hktest_body_one = 'http://hktest_string_c';
    if (a > 1) {
        hktest_body_one += '"'; // hktest_comment (
        hktest_code_a++;
    }
    return hktest_body_one;
}

function hktest_func_two() {
    var hktest_body_two = hktest_code_a;
    console.log(hktest_code_d, hktest_code_f, hktest_body_two);
}

hktest_func_two();
hktest_func_one(hktest_code_b);
