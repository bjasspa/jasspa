-- hktest_comment header
with Ada.Text_IO;
procedure hktest_func_one is
   hktest_code_a : Integer := 1; -- hktest_comment one
   hktest_code_b : Integer := 2;
   -- hktest_comment two
   hktest_code_c : constant String := "-- hktest_string_a"; hktest_code_d : Integer := 3;
   type hktest_code_e is (Red, Green);
begin
   Ada.Text_IO.Put_Line (hktest_code_c & "{ hktest_string_b");
   hktest_code_a := hktest_code_b + hktest_code_d;
   if hktest_code_a > 4 then
      Ada.Text_IO.Put_Line ("hktest_string_c // hktest_string_d");
      Ada.Text_IO.Put_Line (Integer'Image (hktest_code_a) & hktest_code_e'Image (Red));
   end if;
   declare
      hktest_body_one : Integer := 0;
   begin
      hktest_body_one := hktest_body_one + 1;
   end;
end hktest_func_one;

function hktest_func_two (A : Integer) return Integer is
   hktest_body_two : Integer := A;
begin
   return hktest_body_two;
end hktest_func_two;
