/* hktest_comment header
 * hktest_comment_cont hktest_indent */
import java.util.regex.Pattern

def hktest_code_a = 1 /* hktest_comment one */; def hktest_code_b = 1
def hktest_code_c = 1 // hktest_comment two
def hktest_code_d = "/* hktest_string_a"; def hktest_code_e = 1
def hktest_code_f = '// hktest_string_b \' hktest_string_c'; def hktest_code_g = 1
def hktest_code_h = """hktest_string_d "quoted"
// hktest_string_e"""; def hktest_code_i = 1
def hktest_code_j = '''hktest_string_f don't
// hktest_string_g'''; def hktest_code_k = 1

interface hktest_item_interface {
    int hktest_body_interface(int a)
}

trait hktest_item_trait {
    int hktest_body_trait = 1
}

enum hktest_item_enum {
    hktest_body_enum
}

abstract class hktest_item_abstract {
    int hktest_body_abstract = 1
}

class hktest_item_class extends hktest_item_abstract {
    int hktest_body_class = 1

    int hktest_func_method(int a, String b) {
        return a
    }

    private static String hktest_func_static(int a) {
        while (a > 9) {
            a--
        }
        if (a > 1) {
            a++
        } else {
            a--
        }
        return "a"
    }
}

def hktest_func_one(a, b = 1) {
    def hktest_body_one = a
    [1, 2].each { x ->
        println x
    }
    // hktest_comment three {
    return hktest_body_one
}

int hktest_func_typed(int a) {
    int hktest_body_typed = a
    switch (a) {
    case 1..3:
        a++
        break
    case "x: y":
    case 4 -> 5
    default:
        a = 1
    }
    return hktest_body_typed
}
