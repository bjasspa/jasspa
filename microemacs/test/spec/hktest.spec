# hktest_comment header
# hktest_comment_cont
%define hktest_code_a 1
Name: hktest_code_b
Version: %{hktest_code_c}#hktest_code_d
Requires: hktest_code_e >= 1.0

%description
it's a hktest_code_f

%build
# hktest_comment one
if [ $# -gt 0 ]; then hktest_code_g; fi # hktest_comment two
make ${CFLAGS#-g} hktest_code_h

%changelog
* Thu Jan 01 2026 hktest_code_i
