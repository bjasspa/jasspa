#!/usr/bin/env lua
-- hktest_comment header
-- hktest_comment_cont hktest_indent
local hktest_code_a = 1 -- hktest_comment one
local hktest_code_b = "-- hktest_string_a"; local hktest_code_c = 1
local hktest_code_d = '-- hktest_string_b \' hktest_string_c'; local hktest_code_e = 1
--[[ hktest_comment two
don't hktest_comment_cont ]] local hktest_code_f = 1
--[==[ hktest_comment three ]==] local hktest_code_g = 1
local hktest_code_h = [[hktest_string_d
-- hktest_string_e]]; local hktest_code_i = 1

function hktest_func_hil_one(a)
    local hktest_body_one = a
    if a > 1 then
        a = a + 1
    elseif a == 1 then
        a = 2
    else
        a = a - 1
    end
    return hktest_body_one + a
end

local function hktest_func_hil_local(a)
    local hktest_body_local = a
    for i = 1, 10 do
        hktest_body_local = hktest_body_local + i
    end
    while a > 0 do
        a = a - 1
    end
    repeat
        a = a + 1
    until a > 3
    return hktest_body_local
end

local hktest_func_hil_var = function(a)
    local hktest_body_var = a
    return hktest_body_var
end

local M = {
    hktest_code_j = 1,
    hktest_code_num_a = 0x1F,
    hktest_code_num_b = 1.5e3,
}

function M.hktest_func_hil_dot(a)
    local hktest_body_dot = a
    return hktest_body_dot
end

function M:hktest_func_hil_colon(a)
    local hktest_body_colon = a
    return hktest_body_colon
end

-- TODO hktest_todo_a
local hktest_code_todo = 1 -- todo hktest_todo_b

return M
