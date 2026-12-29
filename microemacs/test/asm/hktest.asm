; hktest_comment header
        ideal
        model   small
        dataseg
hktest_code_a   db "; hktest_string_a", 0
hktest_code_b   db 1            ; hktest_comment one
hktest_code_c   db "/* hktest_string_b", 0

        codeseg
proc hktest_func_one
        mov     al, [hktest_code_b]
; hktest_comment two
hktest_body_one:
        ret
endp

proc hktest_func_two
        call    hktest_func_one
hktest_body_two:
        ret
endp
        end
