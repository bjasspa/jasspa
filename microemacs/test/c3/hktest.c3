/* hktest_comment header
 * hktest_comment_cont hktest_indent */
module hktest_code_a;
import std::io;

struct Foo
{
  int hktest_code_b; // hktest_comment one
  char* hktest_code_c;
}

/* a /* b /* c */ */ hktest_comment four */ int hktest_code_k;
int hktest_code_d = 'a'; /* hktest_comment two */ int hktest_code_e = 1;
String hktest_code_f = "// hktest_string_a \" b"; int hktest_code_g;
String hktest_code_h = `C:\hktest_string_b\`; int hktest_code_i;

<*
 hktest_comment three
 @require a > 0
*>
fn int hktest_func_one(int a)
{
  int hktest_body_one = a;
  if (a > 1)
  {
    a++;
  }
  return hktest_body_one;
}

fn void Foo.hktest_func_method(&self) {
  self.hktest_body_method = 1;
  for (int i = 0; i < 10; i++) {
    io::printn("hktest_string_c");
  }
}

fn char*! hktest_func_ptr(int a) @inline
{
  return hktest_body_ptr;
}

fn void main() => hktest_code_j();
