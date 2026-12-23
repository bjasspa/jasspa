// hktest_comment header, hktest_indent
const std = @import("std");

const hktest_item_struct = struct {
    hktest_body_struct: i32,
};

const hktest_item_enum = enum {
    hktest_body_enum,
    other,
};

const hktest_code_a = 1; // hktest_comment one
const hktest_code_b = 2;
// hktest_comment two
const hktest_code_c = "// hktest_string_a"; const hktest_code_d = 3;
const hktest_code_e = "/* hktest_string_b"; const hktest_code_f = 4;

fn hktest_func_one(a: i32) i32 {
    var hktest_body_one: i32 = a;
    if (a > 1) {
        hktest_body_one += 1;
    }
    return hktest_body_one;
}

pub fn hktest_func_two() void {
    const hktest_body_two = hktest_code_a + hktest_code_b + hktest_code_d + hktest_code_f;
    std.debug.print("{s} {s} {d}\n", .{ hktest_code_c, hktest_code_e, hktest_body_two });
}

pub fn main() void {
    hktest_func_two();
    _ = hktest_func_one(2);
}
