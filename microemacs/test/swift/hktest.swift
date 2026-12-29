/* hktest_comment header
 * hktest_comment_cont hktest_indent */
import Foundation

let hktest_code_num_a = 1 /* hktest_comment one */; let hktest_code_b = 1
let hktest_code_c = 1 // hktest_comment two
let hktest_code_d = "/* hktest_string_a"; let hktest_code_e = 1
let hktest_code_f = "// hktest_string_b \" hktest_string_c"; let hktest_code_g = 1
let hktest_code_h = """
hktest_string_d "quoted" // hktest_string_e
"""; let hktest_code_i = 1

protocol hktest_item_protocol {
    var hktest_body_protocol: Int { get }
}

enum hktest_item_enum { case hktest_code_j }

struct hktest_item_struct {
    var hktest_body_struct = 1
}

final class hktest_item_class {
    var hktest_body_class = 1

    init(a: Int) {
        hktest_body_class = a
    }

    private func hktest_func_private(_ a: Int) -> Int {
        return a
    }

    private func hktest_func_private2(_ a: Int) -> Int
    {
        if (a == 1) {
            return 0
        }
        if (a == 2)
        {
            return 0
        }
        return a
    }
}

extension String {
    func hktest_func_hil_extension() -> Int {
        return 1
    }
}

func hktest_func_one(a: Int, b: [String]) -> Int {
    var hktest_body_one = a
    if a > 1 {
        hktest_body_one += 1
    } else {
        hktest_body_one -= 1
    }
    for s in b {
        hktest_body_one += s.count
    }
    switch a {
    case 1:
        hktest_body_one = 1
    default:
        break
    @unknown default:
        break
    }
    return hktest_body_one
}

func hktest_func_hil_generic<T>(_ a: T) -> T {
    let hktest_body_generic = a
    return hktest_body_generic
}
