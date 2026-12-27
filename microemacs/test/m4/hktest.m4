# hktest_comment header
hktest_code_0
dnl hktest_comment one don't
define(`hktest_func_one', `$1 and $#')
define(`hktest_item_a', 1) # hktest_comment two
define(`hktest_func_two', `ifelse($1, `a', hktest_code_b, hktest_code_c)')dnl hktest_comment three
hktest_func_one(1) hktest_code_d
define(`x', `a # hktest_code_e') hktest_code_f # hktest_comment quote
define(`y', `# hktest_code_h') hktest_code_g
# hktest_comment four
hktest_func_two(`a')
