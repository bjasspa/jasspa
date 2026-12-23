/* hktest_comment header
 * hktest_comment_cont hktest_indent */
let hktest_code_a = 1; /* hktest_comment one */ let hktest_code_b = 2;
/* hktest_comment two
 * hktest_comment_cont three */
let hktest_code_c = 3;
// hktest_comment four
let hktest_code_d = 4; // hktest_comment five
let hktest_code_e = "/* hktest_string_a"; let hktest_code_f = 5;
let hktest_code_g = '// hktest_string_b'; let hktest_code_h = 6;

enum hktest_item_enum {
  hktest_body_enum,
  Other
}

interface hktest_item_interface {
  hktest_body_interface: number;
}

function hktest_func_one(a: number): number {
  let hktest_body_one = a;
  if (a > 1) {
    hktest_body_one++;
  }
  return hktest_body_one;
}

function hktest_func_two(): void {
  let hktest_body_two = hktest_code_a + hktest_code_b + hktest_code_c;
  console.log(hktest_code_e, hktest_code_g, hktest_body_two);
}

hktest_func_two();
hktest_func_one(hktest_code_d + hktest_code_f + hktest_code_h);
