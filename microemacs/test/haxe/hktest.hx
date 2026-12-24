/* hktest_comment header
 * hktest_comment_cont hktest_indent */
package;

import haxe.ds.StringMap;

interface hktest_item_interface {
    var hktest_body_interface:Int;
}

enum hktest_item_enum {
    hktest_body_enum;
}

typedef hktest_item_typedef = {
    var hktest_body_typedef:Int;
}

abstract hktest_item_abstract(Int) {
    static var hktest_body_abstract = 1;
}

class hktest_item_class {
    static var hktest_code_a = 1; /* hktest_comment one */ static var hktest_code_b = 1;
    static var hktest_code_c = 1; // hktest_comment two
    static var hktest_code_d = "/* hktest_string_a"; static var hktest_code_e = 1;
    static var hktest_code_f = "// hktest_string_b \" hktest_string_c"; static var hktest_code_g = 1;
    static var hktest_code_h = '// hktest_string_d "'; static var hktest_code_i = 1;
    static var hktest_code_j = ~/a"b"/; static var hktest_code_k = 1;
    static var hktest_body_class = 1;

    public function new() {
    }

    public static function hktest_func_one(a:Int, b:Array<String>):Int {
        var c = a;
        if (a > 1) {
            c++;
        } else {
            c--;
        }
        for (s in b) {
            c += s.length;
        }
        return c;
    }

    function hktest_func_plain(a:Int) {
        return a;
    }

    static function main() {
        trace(hktest_func_one(1, []));
    }
}
