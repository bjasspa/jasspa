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
hktest_func_hil_all: hktest_code_g.o
	@echo "# hktest_string_b" $(hktest_code_a)
	@echo '# hktest_string_c' $(hktest_code_b)

hktest_func_hil_g.o:
	touch $@

include hktest_code_h.mk
hktest_code_i ::= a:b
$(O)/hktest_func_hil_obj: $(hktest_code_b:.c=.o) | $(O)
	$(CC) -o $@ hktest_code_call_a: $<

hktest_func_hil_double:: a # hktest_comment three
hktest_func_hil_two b : a
hktest_code_k: CFLAGS += -g
$(info hktest_code_l: a)
define hktest_item_define
	@echo hktest_code_m: $(1)
endef
