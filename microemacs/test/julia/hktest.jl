#!/usr/bin/env julia
# hktest_comment header hktest_indent
hktest_code_0 = 1
#= hktest_comment one
 # hktest_comment_cont
 if while
 =#
hktest_code_a = 1 # hktest_comment two don't
hktest_code_b = "# hktest_string_a \" b"; hktest_code_c = '"'; hktest_code_d = 1
hktest_code_e = """hktest_string_b "quoted" """; hktest_code_f = 1
hktest_code_g = hktest_code_a'; hktest_code_h = 2 # hktest_comment three
hktest_code_i = [1, 2][end]
#= hktest_comment four =# hktest_code_j = 1

# hktest_comment not a string """
"""
    hktest_string_d(a)

Return x if y for z

  begin "quoted" while

  if it's a `x
"""
hktest_code_k = """
  if hktest_string_c
    end
"""
hktest_code_l = 1

mutable struct hktest_item_struct
    hktest_body_struct::Int
    b::Float64
end

function hktest_func_one(a, b = 1)
    hktest_body_one = a # hktest_comment if
    if a > 1
        a = 1
    elseif a > 0
        a = 2
    else
        a = 3
    end
    for i in 1:10
        a += i
    end
    while a > 5
        a -= 1
    end
    try
        a = 4
    catch
        a = 5
    finally
        a = 6
    end
    s = """
  if hktest_string_g
"""
    println("hktest_string_c if")
    return hktest_body_one + a
end

macro hktest_item_macro(x)
    hktest_body_macro = x
    return hktest_body_macro
end

hktest_func_short(a) = a + 1
hktest_func_one(1)
