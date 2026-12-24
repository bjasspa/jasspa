<%
' hktest_comment header
' hktest_comment_cont hktest_indent
Option Explicit
Dim hktest_code_a ' hktest_comment one
hktest_code_b = "' hktest_string_a" & hktest_code_c

Function hktest_code_d(a)
  If a > 1 Then
    a = a + 1
  End If
  hktest_code_e = a
End Function
%>
<html>
<!-- hktest_comment two
-- hktest_comment_cont -->
<body class="hktest_string_b">
  <h1>hktest_item_head</h1>
  <p>hktest_code_f <%= hktest_code_g %> hktest_code_h</p>
</body>
</html>
