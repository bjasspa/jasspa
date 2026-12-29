@echo off
goto main

:hktest_func_one
echo %1 hktest_code_f
exit /b 0

:main
rem hktest_comment header
rem hktest_comment_cont
set hktest_code_a=1
:: hktest_comment one
set hktest_code_b=it's
@REM hktest_comment two
set "hktest_code_c=remark"
if "%hktest_code_a%" == "1" (
    call :hktest_func_one a
) else (
    echo %~dp0 "rem" hktest_code_d
)
for %%f in (*.txt) do echo %%f hktest_code_e
rem TODO hktest_todo_a
@rem todo hktest_todo_b
:: todo hktest_todo_c
echo hktest_code_f
