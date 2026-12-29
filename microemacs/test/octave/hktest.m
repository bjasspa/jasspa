% hktest_comment header hktest_indent
hktest_code_0 = 1;
# hktest_comment one
%{
hktest_comment_cont
hktest_comment_cont if
%}
hktest_code_a = 1; # hktest_comment three don't
hktest_code_b = "# hktest_string_a \" b"; hktest_code_c = 1;
hktest_code_d = '% hktest_string_b'; hktest_code_e = 1; % hktest_comment four
hktest_code_f = hktest_code_a'; hktest_code_g = [1 2]'; % hktest_comment five
hktest_code_h = @(x) x + 1;
hktest_code_i = '\'; hktest_code_j = 1;
#{
hktest_comment six
#}

function r = hktest_func_one(a, b)
    hktest_body_one = a; # hktest_comment if
    if (a > 1)
        a = 1;
    elseif (a > 0)
        a = 2;
    else
        a = 3;
    endif
    for i = 1:10
        a += i;
    endfor
    while (a > 5)
        a -= 1;
    end
    printf("hktest_string_c if\n");
endfunction

function [hktest_code_x, y] = hktest_func_two(a)
    hktest_body_two = a;
    y = hktest_body_two;
endfunction

function hktest_func_three
    hktest_body_three = 1;
endfunction

hktest_func_one(1, 2);
