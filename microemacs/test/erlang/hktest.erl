%% hktest_comment header
-module(hktest).
-export([start/0]).

-define(hktest_code_a, 1). % hktest_comment one
-define(hktest_code_b, 2).
% hktest_comment two
-define(hktest_code_c, "% hktest_string_a"). -define(hktest_code_d, 3).

hktest_func_one(A) ->
    hktest_body_one,
    if
        A > 1 -> ?hktest_code_a;
        true -> ?hktest_code_b
    end.

hktest_func_two() ->
    hktest_body_two,
    io:format("~s ~w~n", [?hktest_code_c, ?hktest_code_d]).

start() ->
    hktest_func_two(),
    hktest_func_one(1).
