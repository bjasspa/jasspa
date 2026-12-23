@echo off
rem Runs the file type hook tests, see README.md. From anywhere:
rem   test\hooks\run.bat [-v] [mode ...]
rem With no modes all are run, -v also lists the checks which pass. MEC must name the mec.exe to use.
setlocal
if not defined MEC echo set MEC to the mec.exe to test>&2& exit /b 2
if not exist "%MEC%" echo no mec binary: %MEC%>&2& exit /b 2
set HKT_FILE=
set HKT_ONLY=
set HKT_VERBOSE=
if "%~1"=="-v" set HKT_VERBOSE=1& shift
:modes
if "%~1"=="" goto run
if defined HKT_ONLY (set HKT_ONLY=%HKT_ONLY% %~1) else set HKT_ONLY=%~1
shift
goto modes

:run
rem ME uses / in file names on all platforms
for %%i in ("%~dp0..\..") do set HKT_REPO=%%~fi
set HKT_REPO=%HKT_REPO:\=/%
set HKT_TMP=%TEMP%\hkt%RANDOM%%RANDOM%
mkdir "%HKT_TMP%\user"
mkdir "%HKT_TMP%\new"
>"%HKT_TMP%\user\hktest.erf" echo "user-name" = "HK Test"
set HKT_WORK=%HKT_TMP:\=/%/
set HKT_ROOT=%HKT_REPO%/test/
set MENAME=hktest
set MEUSERPATH=%HKT_WORK%user
set MEPATH=%HKT_REPO%/macros
set HKT_CMD="%MEC%" -p "@%HKT_REPO%/test/hooks/hooks"
"%MEC%" -p "@%HKT_REPO%/test/hooks/hooks" <nul
set HKT_STATUS=%ERRORLEVEL%
rmdir /s /q "%HKT_TMP%"
exit /b %HKT_STATUS%
