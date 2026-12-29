% hktest_comment header
% hktest_comment_cont
string hktest_code_a; hktest_code_a = "% hktest_string_a"; % hktest_comment one
hktest_code_b = "\"; hktest_code_c = 1;
hktest_code_d = "it's hktest_string_b"; hktest_code_e = 2;
def hktest_code_f(expr a) =
  draw a; % hktest_comment two
enddef;
beginfig(1);
  z1' = hktest_code_g; z2' = hktest_code_h;
endfig;
end
