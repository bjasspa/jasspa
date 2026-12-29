; hktest_comment header
; hktest_comment_cont hktest_indent
#include <hktest_code_a.au3>
#cs
If hktest_comment block
hktest_comment_cont block
#ce
Global $x = hktest_code_b() ; hktest_comment one
Global $x = "C:\hktest_string_a\", $a = hktest_code_c() & "; hktest_string_b"
Global $y = 'a ; hktest_string_c', $a = hktest_code_d() & "a "" ; hktest_string_d"
Global $z = "it's hktest_string_e", $a = hktest_code_e()

Func hktest_func_one($a)
    Local $b = hktest_body_one($a)
    If $a > 1 Then
        $a = $a + 1
    ElseIf $a > 2 Then
        $a = $a + 2
    Else
        $a = 0
    EndIf
    If $a = 1 Then Return 0
    While $a < 10
        $a = $a + 1
    WEnd
    For $i = 1 To 10
        $a = $a + $i
    Next
    Do
        $a = $a - 1
    Until $a = 0
    Return $b
EndFunc

Func hktest_func_two10()
    ; hktest_comment two
    MsgBox(0, "hktest_string_f", hktest_body_two())
EndFunc
