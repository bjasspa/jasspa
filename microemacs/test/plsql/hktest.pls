/* hktest_comment header
 * hktest_comment_cont
 */
CREATE OR REPLACE FUNCTION hktest_func_one(a NUMBER) RETURN NUMBER IS
   hktest_code_a NUMBER := 1; -- hktest_comment one don't
   hktest_code_b VARCHAR2(40) := '-- hktest_string_a'; hktest_code_c NUMBER;
   hktest_code_d VARCHAR2(40) := 'it''s hktest_string_b \'; hktest_code_e NUMBER;
BEGIN
   hktest_body_one := a * 2; /* hktest_comment two */
   IF a < hktest_code_a AND a > 0 THEN
      hktest_code_e := 3;
   END IF;
   RETURN hktest_code_e;
END hktest_func_one;
/

create or replace procedure hktest_func_two is
begin
   hktest_body_two := 1; -- hktest_comment three
end;
/

CREATE OR REPLACE PACKAGE hktest_item_pack AS
   PROCEDURE hktest_item_f;
END hktest_item_pack;
/
