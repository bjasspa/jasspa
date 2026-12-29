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
    public void hktest_func_three(int request, int response,
                                  int next) throws Exception {
        int hktest_body_one = a;
        if (a > 1) {
            a++;
        } else {
            a--;
        }
    }

    static String hktest_func_block(int a) {
        String hktest_code_block = """
            <a href="hktest_string_e"> it's {
              # hktest_string_f ( // hktest_string_g
            """; // hktest_comment five
        var hktest_code_j = a > 0x1F ? 1_000L : 1.5e3;
        foo("""
            hktest_string_h \""" }
            """, 2); /* hktest_comment six */ int hktest_code_k;
        return switch (a) {
        case 1 -> {
            yield """
                hktest_string_i""".trim();
        }
        default -> hktest_code_block;
        };
    }

    public synchronized int hktest_func_sync() {
        synchronized (this) {
            return 1;
        }
    }

    static Runnable hktest_func_anon() {
        return new Runnable() {
            public void run() {
                hktest_code_anon();
            }
        };
    }

    Map<String, List<int[]>> hktest_func_hil_map(int x) {
        return MAX_A > hktest_code_call_a(x) && x > hktest_code_call_b (2);
    }

    int[][] hktest_func_hil_array (int... x) {
        return (int[][]) hktest_code_call_c(new Foo(x));
    }

    <T extends Foo> List<T> hktest_func_hil_generic(T x) {
        return (List<T>) hktest_code_call_d(x[1] + hktest_code_call_e(2) >> hktest_code_call_h(3));
    }

    private  static URL   hktest_func_hil_spaces(T x) {
        return hktest_code_call_f(Foo.hktest_code_call_g(2));
    }

    void hktest_func_hil_lambda() {
        hktest_code_list.forEach(x -> {
            if (x) {
                hktest_code_lambda1();
            }
        });
        String s = hktest_code_list.stream().map((a, b) -> { // hktest_comment lambda
            return a;
        }).collect(toList());
        foo(new Runnable() {
            public void hktest_func_run() {
                hktest_code_list.forEach(x -> {
                    hktest_code_lambda2();
                });
            }
        });
    }
}

record hktest_item_record(int a) {
}

non-sealed class hktest_item_nonsealed {
}

enum hktest_item_enum {
    hktest_code_one, hktest_code_two
}
