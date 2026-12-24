' hktest_comment header
' hktest_comment_cont hktest_indent
Option Explicit

Dim hktest_code_a As Integer ' hktest_comment one
Const hktest_code_b = "' hktest_string_a": Const hktest_code_c = 1
Const hktest_code_d = "hktest_string_b "" ' hktest_string_c": Const hktest_code_e = 1
Const hktest_code_f = "C:\hktest_string_d\": Const hktest_code_g = 1
Rem hktest_comment two
Dim hktest_code_h As Integer

Private Type hktest_item_type
  hktest_code_i As Integer
End Type

Public Sub hktest_func_one(a As Integer, b As String)
  Dim hktest_body_one As Integer
  If a > 1 Then
    a = a + 1
  ElseIf a = 1 Then
    a = 2
  Else
    a = a - 1
  End If
  For hktest_body_one = 1 To 10
    Debug.Print b
  Next hktest_body_one
  Do While a > 0
    a = a - 1
  Loop
End Sub

Function hktest_func_two(a As Integer) As Integer
  Dim hktest_body_two As Integer
  Select Case a
    Case 1
      hktest_body_two = 1
    Case Else
      hktest_body_two = 2
  End Select
  hktest_func_two = hktest_body_two
End Function

Private Static Sub hktest_func_static()
  Dim hktest_body_static As Integer
  If hktest_code_a = 1 Then Exit Sub
  hktest_body_static = 1
End Sub

Friend Property Get hktest_func_property() As Integer
  Dim hktest_body_property As Integer
  hktest_func_property = 1
End Property
