/* hktest_comment header
 * hktest_comment_cont hktest_indent */
import 'dart:math';

int hktest_code_a = 1; /* hktest_comment one */ int hktest_code_b = 1;
int hktest_code_c = 1; // hktest_comment two
int hktest_code_z = 1; /// hktest_comment three
String hktest_code_d = "/* hktest_string_a"; int hktest_code_e = 1;
String hktest_code_f = '// hktest_string_b \' hktest_string_c'; int hktest_code_g = 1;
String hktest_code_h = """hktest_string_d "quoted"
// hktest_string_e"""; int hktest_code_i = 1;
String hktest_code_j = '''hktest_string_f don't
// hktest_string_g'''; int hktest_code_k = 1;
String hktest_code_l = r'hktest_string_h\'; int hktest_code_m = 1;

abstract class hktest_item_abstract {
  int hktest_body_abstract = 1;
}

mixin hktest_item_mixin {
  int hktest_body_mixin = 1;
}

enum hktest_item_enum {
  hktest_body_enum
}

class hktest_item_class extends hktest_item_abstract with hktest_item_mixin {
  int hktest_body_class = 1;

  int hktest_func_method(int a, String b) {
    while (a > 9) {
      a--;
    }
    if (a > 1) {
      a++;
    } else {
      a--;
    }
    return a;
  }

  static List<int> hktest_func_static(int a) {
    return [a];
  }
}

int hktest_func_one(int a) {
  int hktest_body_one = a;
  switch (a) {
  case 1:
    a++;
    break;
  case 2:
    a--;
  default:
    a = 1;
  }
  return hktest_body_one;
}

Future<void> hktest_func_async(int a) async {
  int hktest_body_async = a;
  print(max(hktest_body_async, 1));
}

int hktest_func_short(int a) => a + 1;

void main() {
  print(hktest_func_one(1));
}
