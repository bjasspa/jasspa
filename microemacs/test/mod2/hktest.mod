(* hktest_comment header
 * hktest_comment_cont *)
MODULE hktest_item_module;

FROM InOut IMPORT hktest_code_a, WriteString;

CONST
  hktest_code_b = "(* hktest_string_a"; hktest_code_c = 1;
  hktest_code_d = 'it"s hktest_string_b'; (* hktest_comment one *) hktest_code_e = "C:\"; hktest_code_f = 2;

TYPE
  hktest_code_g = RECORD
    a : INTEGER; (* a (* b (* c *) *)
      hktest_comment two *)
  END;

VAR
  hktest_code_h : INTEGER;

PROCEDURE hktest_func_one(a : INTEGER) : INTEGER;
VAR
  hktest_body_one : INTEGER;
BEGIN
  IF a > 1 THEN
    a := a + 1;
  END;
  RETURN hktest_body_one;
END hktest_func_one;

PROCEDURE hktest_func_two;
BEGIN
  WriteString("hktest_body_two");
END hktest_func_two;

BEGIN
  hktest_func_two;
END hktest_item_module.
