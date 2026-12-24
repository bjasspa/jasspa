/* hktest_comment header
 * hktest_comment_cont hktest_indent
 */
using GLib;
int hktest_code_a = 1; // hktest_comment one don't
string hktest_code_b = "/* hktest_string_a \" {"; char hktest_code_c = '"'; int hktest_code_d;
string hktest_code_e = """hktest_string_b "quoted" \"""; int hktest_code_f; /* hktest_comment two */

public struct hktest_item_struct {
  public int hktest_body_struct;
}

enum hktest_item_enum {
  hktest_body_enum,
  B
}

interface hktest_item_face : Object {
  public abstract int hktest_body_face();
}

public class hktest_item_class : Object {
  private int hktest_body_class;
  public int count { get; set; }
  public signal void changed(int a);

  public static int hktest_func_one(string[] args) {
    // hktest_comment three {
    int a = 1;
    if (a > 1) {
      a = 2;
    } else {
      a = 3;
    }
    foreach (var i in args) {
      a++;
    }
    while (a > 9) {
      a--;
    }
    return a;
  }
  protected override void hktest_func_two() {
    stdout.printf("hktest_string_c");
  }
}

int hktest_func_three(int a) {
  int hktest_body_three = a;
  return hktest_body_three;
}
