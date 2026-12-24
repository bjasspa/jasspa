#!/usr/bin/env nim
# hktest_comment header
import os
var hktest_code_0 = 1
#[ hktest_comment one
hktest_comment_cont ]#
var hktest_code_a = 1 # hktest_comment two don't
let hktest_code_b = "# hktest_string_a \" b"; let hktest_code_c = '"'; let hktest_code_d = 1
let hktest_code_e = """hktest_string_b "quoted" """; let hktest_code_f = 1
let hktest_code_g = r"hktest_string_c \"; let hktest_code_h = 1 # hktest_comment three
let hktest_code_i = 1'i32 + 1'i32 # hktest_comment four

type hktest_item_point* = object
  hktest_body_point*: int

type
  hktest_item_other = ref object of RootObj
    b: int

proc hktest_func_one*(a: int, b = 1): int =
  var hktest_body_one = a
  if a > 1:
    hktest_body_one = 2
  return hktest_body_one + b

func hktest_func_two(a: int): int =
  let hktest_body_two = a
  hktest_body_two + 1

iterator hktest_func_three(a: int): int =
  let hktest_body_three = a
  yield hktest_body_three

template hktest_func_four(a: untyped) =
  let hktest_body_four = a
  echo hktest_body_four

echo hktest_func_one(1)
