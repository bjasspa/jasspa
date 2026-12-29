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

func hktest_func_hil_one(a int) int {
	hktest_body_one := a
	if a > 1 {
		hktest_body_one++
	}
	return hktest_body_one
}

func hktest_func_hil_two() {
	hktest_body_two := hktest_code_a
	fmt.Println(hktest_code_b, hktest_code_c, hktest_body_two)
}

func main() {
	hktest_code_call_two()
	hktest_code_num_a := 0xff
	hktest_code_num_b := 1_000.5e-3
	hktest_code_call_one(2)
}

func (h *hktest_item_struct) hktest_func_hil_method(a int) (int, error) {
	hktest_body_method := func(b int) int { return hktest_code_call_a(b) }
	return hktest_body_method(a), nil
}
