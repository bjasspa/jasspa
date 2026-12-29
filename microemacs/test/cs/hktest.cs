/* hktest_comment header
 * hktest_comment_cont hktest_indent */
using System;
using System.Collections.Generic;

namespace HkTest;

public interface hktest_item_interface
{
    int hktest_code_z { get; } /// hktest_comment one
}

enum hktest_item_enum
{
    hktest_code_one, hktest_code_two
}

public struct hktest_item_struct
{
    public int hktest_code_y;
}

public static class hktest_item_class
{
    private static int hktest_code_a; /* hktest_comment two */ static int hktest_code_b;
    static int hktest_code_c; // hktest_comment three
    static string hktest_code_d = "/* hktest_string_a"; static int hktest_code_e;
    static string hktest_code_f = "// hktest_string_b \" hktest_string_c"; static int hktest_code_g;
    static char hktest_code_h = '"'; static int hktest_code_i;
    static string hktest_code_j = @"C:\hktest_string_d\"; static int hktest_code_k;
    static string hktest_code_l = $"hktest_string_e {1}"; static int hktest_code_m;

    public static int hktest_func_one(int a, List<string> b)
    {
        int c = a;
        if (a > 1)
        {
            a++;
        }
        else
            a--;

        foreach (string s in b)
        {
            c += s.Length;
        }
        return c + a;
    }

    internal static async void hktest_func_two(string[] args) {
        while (args == null) {
            break;
        }
        switch (args.Length)
        {
        case 0:
            break;
        default:
            break;
        }
    }
}

class hktest_item_outer
{
    int hktest_body_outer;
}

class hktest_item_second {
    string query = @"This foo, ""bar""
STRING goes across 
MULTIPLE 'lines' ";
    int hktest_body_second;
}

class hktest_item_raw
{
    string hktest_body_raw()
    {
        var hktest_code_raw = $"""
              it's "hktest_string_raw { // hktest_string_raw2
            """; int hktest_code_raw2;
        return """hktest_string_raw3 "x" { """;
    }
}

class hktest_item_verbatim
{
    string hktest_code_v1 = @"x="""""; int hktest_code_v2;
    string hktest_code_v3 = @"C:\"; int hktest_code_v4;
    int hktest_body_verbatim(int a)
    {
        foo(@"hktest_string_v1 ""a"" (
  hktest_string_v2 // it's {
hktest_string_v3 ""\""", 2); int hktest_code_v5;
        foo("""
            hktest_string_v4 @"b
            """, 2);
        var hktest_code_v6 = $@"
          ""hktest_string_v5"" }
     "; var hktest_code_v7 = @$"hktest_string_v6 {
  "; // hktest_comment v7
        return hktest_code_v7;
    }
}

class hktest_item_functions
{
    public static async Task<List<string>> hktest_func_hil_one(int x) {
        return x >> hktest_code_call_a(2) > 1 && MAX_A > hktest_code_call_b (2);
    }

    Dictionary<string, List<int[]>> hktest_func_hil_two (int x) {
        Hktest.hktest_code_call_c(new Foo(x));
        return (List<Foo>) hktest_code_call_d(x[1] >> hktest_code_call_e(2));
    }

    public string? hktest_func_hil_three<TKey, TVal>(TKey x) {
#if HKTEST_FLAG
        hktest_code_call_h(3);
#endif
        hktest_code_call_i(x[1]);
        return x is Foo or (1, 2) ? hktest_code_call_f<int>(1) : (string) hktest_code_call_g(2);
    }
}

class hktest_item_functions_more
{
    public static (int a, List<string> b) hktest_func_hil_tuple(int x) {
        using (var y = hktest_code_call_j(@"
          hktest_string_v7 "))
        {
            int hktest_code_v8;
            decimal hktest_code_num_a = 1.5m;
            var hktest_code_num_b = 0xffUL;
        }
        return hktest_code_call_k(static (x) => x);
    }

    public dynamic hktest_func_hil_dynamic(int x) {
        using var y = hktest_code_call_l(@"
          hktest_string_v9 "); int hktest_code_v10;
        return y;
    }

    public void hktest_func_hil_interpolated(int x) {
        var s = $"hktest_string_i1 {hktest_code_i1["hktest_string_i2"]} // hktest_string_i3 {{ \" {x}"; int hktest_code_i2;
        hktest_code_list.ForEach(y => {
            hktest_code_lambda($"{(x ? "hktest_string_i4" : 'a')}hktest_string_i5");
        });
    }
}
