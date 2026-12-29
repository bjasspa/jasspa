-- hktest_comment header hktest_indent
include std/io.e
constant hktest_item_cons = 1 -- hktest_comment one
sequence hktest_code_a = "-- hktest_string_a" integer hktest_code_b = 1
integer hktest_code_c = '"' integer hktest_code_d = '\'' -- hktest_comment two
sequence hktest_code_e = `hktest_string_b \` integer hktest_code_f = 1
/* hktest_comment three
 hktest_comment_cont if */
integer hktest_code_g = 1

type hktest_item_type(integer x)
   integer hktest_body_type = x
   return hktest_body_type > 0
end type

global function hktest_func_one(integer a, integer b)
   integer hktest_body_one = a -- hktest_comment if
   if a > 1 then
      hktest_body_one = 2
   elsif a > 0 then
      hktest_body_one = 3
   else
      hktest_body_one = 4
   end if
   for i = 1 to 10 do
      hktest_body_one += i
   end for
   while a > 0 do
      a -= 1
   end while
   ifdef WINDOWS then
      a = 1
   elsedef
      a = 2
   end ifdef
   puts(1, "hktest_string_c if")
   return hktest_body_one + b
end function

procedure hktest_func_two()
   integer hktest_body_two = 1
   sequence hktest_code_m = """
Return x if y for z

  begin "quoted" while

  if it's a \x
   """
   sequence hktest_code_n = `
      if hktest_string_d
""" for
   `
   hktest_code_o = 1
   ? hktest_body_two
end procedure

hktest_func_two()
