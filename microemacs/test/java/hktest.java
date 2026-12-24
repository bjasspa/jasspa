/* hktest_comment header
 * hktest_comment_cont hktest_indent */
import java.util.List;

interface hktest_item_interface {
    int hktest_code_z = 0;
}

public class hktest_item_class implements hktest_item_interface {
    private int hktest_code_a; /* hktest_comment one */ int hktest_code_b;
    /** hktest_comment two
     * hktest_comment_cont three */
    int hktest_code_c; // hktest_comment four
    String hktest_code_d = "/* hktest_string_a"; int hktest_code_e;
    String hktest_code_f = "// hktest_string_b \" hktest_string_c"; int hktest_code_g;
    char hktest_code_h = '"'; int hktest_code_i;

    public hktest_item_class(int a) {
        hktest_code_a = a;
    }

    public int hktest_func_one(int a, List<String> b) {
        int hktest_body_one = a;
        if (a > 1) {
            a++;
        } else {
            a--;
        }
        for (String s : b) {
            hktest_body_one += s.length();
        }
        while (a > 9) {
            a--;
        }
        return hktest_body_one + a;
    }

    @Override
    public String toString() {
        return hktest_code_d;
    }

    static String[] hktest_func_two(int[] a) throws Exception {
        switch (a.length) {
        case 0:
            throw new Exception("hktest_string_d");
        default:
            break;
        }
        return new String[a.length];
    }
}

enum hktest_item_enum {
    hktest_code_one, hktest_code_two
}
