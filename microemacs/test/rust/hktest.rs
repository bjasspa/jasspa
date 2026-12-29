// hktest_comment header, hktest_indent
use std::fmt::Write as hktest_code_w;

/* hktest_comment two
 * hktest_comment_cont three */
struct hktest_item_struct {
    hktest_body_struct: i32,
}

static hktest_code_a: i32 = 1; // hktest_comment one
static hktest_code_b: &str = "/* hktest_string_a"; static hktest_code_c: i32 = 2;
static hktest_code_d: &str = "// hktest_string_b"; static hktest_code_e: char = '"';
static hktest_code_f: char = '\''; static hktest_code_g: i32 = 3;

fn hktest_func_hil_one<'a>(hktest_code_h: &'a str) -> &'a str {
    let hktest_body_one = hktest_code_h;
    if hktest_code_a > 1 {
        println!("{}", hktest_body_one);
    }
    hktest_body_one
}

pub fn hktest_func_hil_two() {
    let hktest_body_two = hktest_code_a + hktest_code_c + hktest_code_g;
    println!("{} {} {}", hktest_code_b, hktest_code_d, hktest_body_two);
}

fn main() {
    hktest_code_call_two();
    let hktest_code_num_a = 10u8;
    let hktest_code_num_b = 1_000.5;
    let a: fn(i32) -> i32 = hktest_code_call_a(1);
    hktest_code_call_one("x");
}
