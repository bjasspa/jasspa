/* hktest_comment header
 * hktest_comment_cont hktest_indent */
module main

const hktest_code_a = 1 // hktest_comment one
const hktest_code_b = 2
/* hktest_comment two
 * hktest_comment_cont three */
const hktest_code_c = '// hktest_string_a'
// hktest_comment four
const hktest_code_d = "/* hktest_string_b"

struct Example {
	member int
}

fn hktest_func_one(a int) int {
	mut hktest_body_one := a
	if a > 1 {
		hktest_body_one++
	}
	return hktest_body_one
}

pub fn hktest_func_two() {
	hktest_body_two := hktest_code_a + hktest_code_b
	println(hktest_code_c)
	println(hktest_code_d)
	println(hktest_body_two)
}

fn main() {
	hktest_func_two()
	hktest_func_one(2)
}
