{ hktest_comment header
 * hktest_comment_cont }
program hktest;

uses sysutils;

type
  hktest_code_a = integer; { hktest_comment one } hktest_code_b = integer;

const
  hktest_code_c = 1; // hktest_comment two
  hktest_code_d = '{ hktest_string_a'; hktest_code_e = 1;
  hktest_code_f = 'it''s hktest_string_b'; hktest_code_g = 1;
  hktest_code_h = 'C:\hktest_string_c\'; hktest_code_i = 1;
  hktest_code_j = '"'; hktest_code_k = 1;
  (* hktest_comment three don't *) hktest_code_l = 1;

procedure hktest_func_one(a: integer; b: string);
var
  hktest_body_one: integer;
begin
  hktest_body_one := a;
  if a > 1 then
  begin
    writeln(b);
  end
  else
    writeln(hktest_body_one);
end;

function hktest_func_two(a: integer): integer;
var
  hktest_body_two: integer;
begin
  hktest_body_two := a;
  hktest_func_two := hktest_body_two;
end;

begin
  hktest_func_one(1, 'a');
  writeln(hktest_func_two(hktest_code_c));
end.
