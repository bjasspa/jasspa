# hktest_comment header
# hktest_comment_cont
hktest_code_a = 1 # hktest_comment one
hktest_code_b := $(hktest_code_a) # hktest_comment two
hktest_code_c = it's
hktest_code_d = \# hktest_code_e

ifeq ($(hktest_code_a),1)
hktest_code_f += -DX="hktest_string_a"
endif

.PHONY: hktest_code_all
hktest_code_all: hktest_code_g.o
	@echo "# hktest_string_b" $(hktest_code_a)
	@echo '# hktest_string_c' $(hktest_code_b)

hktest_code_g.o:
	touch $@
