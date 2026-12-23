// hktest_comment header, hktest_indent
package main

import "fmt"

const hktest_code_e = 0

/* hktest_comment two
 * hktest_comment_cont three */
const hktest_code_a = 1 // hktest_comment one
const hktest_code_b = "/* hktest_string_a"
const hktest_code_c = "// hktest_string_b"

type hktest_item_struct struct {
	hktest_code_member int
}

func hktest_func_one(a int) int {
	hktest_body_one := a
	if a > 1 {
		hktest_body_one++
	}
	return hktest_body_one
}

func hktest_func_two() {
	hktest_body_two := hktest_code_a
	fmt.Println(hktest_code_b, hktest_code_c, hktest_body_two)
}

func main() {
	hktest_func_two()
	hktest_func_one(2)
}
