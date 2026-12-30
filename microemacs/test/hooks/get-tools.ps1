# Downloads the tools used to test the file-* commands to ..\..\..\..\hooktools, or the directory HOOKTOOLS is set to, see README.md
#   powershell -ExecutionPolicy Bypass -File test\hooks\get-tools.ps1 [tool ...]
# With no tools all are fetched. Any which are already there at the right version are left alone.
# Nothing is installed on the system. For Windows 10 or later on x64, which has the curl and tar needed.
#
# To update one change its version and checksum, which are those published with the release. Keep in step with get-tools.sh.
param([Parameter(ValueFromRemainingArguments=$true)][string[]]$tools)

$ErrorActionPreference = 'Stop'
$versions = [ordered]@{
    go = '1.27.5';       dotnet = '10.0.405';  rust = '1.101.0'
    node = '24.24.0';    less = '4.9.1';       kotlin = '2.5.0'
    pwsh = '7.7.1';      sass = '2.3.0';       typst = '0.15.1'
    hadolint = '2.18.0'; python = '3.14.11';   yamllint = '1.38.0'
    ruby = '3.3.14-1'
}
$github = 'https://github.com'
# not those of the PATH, a Unix tar does not know zip or drive letters
$curl = "$env:SystemRoot\System32\curl.exe"
$tar = "$env:SystemRoot\System32\tar.exe"

function Get-File($file, $url, $sum) {
    & $curl -fL --retry 2 -sS -o $file $url
    if ($LASTEXITCODE) { throw "could not download $url" }
    $type = if ($sum.Length -eq 128) { 'SHA512' } else { 'SHA256' }
    if ((Get-FileHash -LiteralPath $file -Algorithm $type).Hash -ne $sum) { throw "wrong checksum for $url" }
}
function Expand-File {
    & $tar -xf @args
    if ($LASTEXITCODE) { throw "could not unpack $($args[0])" }
}
# run commands with the settings of env.bat, from a file as there are fewer problems with quotes
function Invoke-Bat([string[]]$lines) {
    Set-Content run.bat (@('@echo off', "call `"$top\env.bat`"") + $lines) -Encoding Default
    cmd /c '.\run.bat > log 2>&1'
    if ($LASTEXITCODE) { throw ((Get-Content log -Tail 3) -join "`n") }
}
# create bin\<name>.bat, %~dp0.. in the command is the top directory
function New-Program($name, [string[]]$lines) {
    Set-Content "$top\bin\$name.bat" (@('@echo off', 'setlocal') + $lines) -Encoding Ascii
}

# Each of these is run in an empty directory and leaves the tool in new\
$get = @{
    go = {
        Get-File t.zip "https://go.dev/dl/go$version.windows-amd64.zip" d32fac0b088b92c35df5c230fd5e8a71f3b68c5196c5c53dd349cbcb989e1847
        Expand-File t.zip
        Move-Item go new
    }
    dotnet = {
        Get-File t.zip "https://builds.dotnet.microsoft.com/dotnet/Sdk/$version/dotnet-sdk-$version-win-x64.zip" `
            0f6f74b00a3a610520f722ae54ef00fdd5039df797eae23f42ed705a0d7d156759ca4aedbf888f5039d60d75e9a547e330e03e3f73a567a06c519fb09237c282
        $null = mkdir new, first
        Expand-File t.zip -C new
        # the first build downloads some packages, get them now so that the tests do not have to
        Set-Content first\first.cs 'System.Console.WriteLine("ok");' -Encoding Ascii
        Invoke-Bat 'set "DOTNET_ROOT=%CD%\new"', 'cd first', '"%DOTNET_ROOT%\dotnet.exe" build -v q first.cs'
    }
    rust = {
        # the gnu one has a linker, that of msvc needs Visual Studio
        $target = 'x86_64-pc-windows-gnu'
        $name = "rust-$version-$target"
        Get-File t.tgz "https://static.rust-lang.org/dist/$name.tar.gz" 3d7b29d004f2e78bdfabe6592e432464b1122b10c4634abadbc910868f560b2e
        $parts = 'rustc', 'cargo', "rust-std-$target", 'rust-mingw'
        Expand-File t.tgz @($parts | ForEach-Object { "$name/$_" })
        # its install.sh needs a Unix shell, but only merges these
        foreach ($part in $parts) {
            $null = robocopy "$name\$part" new /E /MOVE /XF manifest.in
            if ($LASTEXITCODE -ge 8) { throw "could not merge $part" }
        }
    }
    node = {
        Get-File t.zip "https://nodejs.org/dist/v$version/node-v$version-win-x64.zip" 97cde0e6f2bfc44422cdb37ea507ca06f257b8bd70852ee532d44684e46561fc
        Expand-File t.zip
        Move-Item "node-v$version-win-x64" new
    }
    less = {
        if (-not (Test-Path "$top\node\node.exe")) { throw 'needs node' }
        $null = mkdir new
        # npm checks the packages against the checksums of its registry
        Invoke-Bat "call npm install --prefix new --ignore-scripts --no-audit --no-fund less@$version"
        New-Program lessc '"%~dp0..\node\node.exe" "%~dp0..\less\node_modules\less\bin\lessc" %*'
    }
    kotlin = {
        Get-File t.zip "$github/JetBrains/kotlin/releases/download/v$version/kotlin-compiler-$version.zip" `
            eed3e0c994d7588d27f74e80c5623a97118006d78ed2c5bb756af97903815a27
        Expand-File t.zip
        Move-Item kotlinc new
        if (-not (Get-Command java -ErrorAction SilentlyContinue)) { Write-Host '   NOTE kotlin needs Java, which was not found' }
    }
    pwsh = {
        Get-File t.zip "$github/PowerShell/PowerShell/releases/download/v$version/PowerShell-$version-win-x64.zip" `
            8f4c3878c8da9a5a599c23294fd585ab3c4269a4ec140cf18b7904cdca132a48
        $null = mkdir new
        Expand-File t.zip -C new
    }
    sass = {
        Get-File t.zip "$github/sass/dart-sass/releases/download/$version/dart-sass-$version-windows-x64.zip" `
            9cebb985025c8aa9c8403d33573680fda6cd9c19e4de3457dea7d3bff0b6a7f2
        Expand-File t.zip
        Move-Item dart-sass new
    }
    typst = {
        $name = 'typst-x86_64-pc-windows-msvc'
        Get-File t.zip "$github/typst/typst/releases/download/v$version/$name.zip" 19ce3551153c2fe7ee9fa2f95208310c8f4d3209fedb699e0333faf8913f6736
        Expand-File t.zip
        Move-Item $name new
    }
    hadolint = {
        $null = mkdir new
        Get-File new\hadolint.exe "$github/hadolint/hadolint/releases/download/v$version/hadolint-windows-x86_64.exe" `
            c169a2c76124487714ccb27c52eef47399b88440cb2b4953053df7ebb114bff1
    }
    python = {
        # the package for NuGet, a zip of all of it. The embeddable one on python.org does not use PYTHONPATH
        Get-File t.zip "https://api.nuget.org/v3-flatcontainer/python/$version/python.$version.nupkg" `
            c2e960c7b0befb50d5b10687731d870ecdd690959fd0ae23613876312fe59a03d7d1c87fa6de15152e585760a732ae732d0fd15236e9c2f654794a2805a4b739
        Expand-File t.zip tools
        Move-Item tools new
        # the name used on other systems
        New-Program python3 '"%~dp0..\python\python.exe" %*'
    }
    yamllint = {
        if (-not (Test-Path "$top\python\python.exe")) { throw 'needs python' }
        $pypi = 'https://files.pythonhosted.org/packages'
        Get-File a.whl "$pypi/05/92/aed08e68de6e6a3d7c2328ce7388072cd6affc26e2917197430b646aed02/yamllint-$version-py3-none-any.whl" `
            fc394a5b3be980a4062607b8fdddc0843f4fa394152b6da21722f5d59013c220
        Get-File b.whl "$pypi/f1/d9/7fb5aa316bc299258e68c73ba3bddbc499654a07f151cba08f6153988714/pathspec-1.1.1-py3-none-any.whl" `
            a00ce642f577bf7f473932318056212bc4f8bfdf53128c78bbd5af0b9b20b189
        # the source, as it also works without the part in C which depends on the version of Python
        Get-File c.tgz "$pypi/e8/84/61687654a726c5a28b92f74c70745ee9bf769167e0222135399fe183abbe/pyyaml-6.0.5.tar.gz" `
            0a4ff1cc504d5eb9d6b29df2b701379809d9a98a6d30c09a0ae135feb9b3b5f4
        $null = mkdir new
        Expand-File a.whl -C new
        Expand-File b.whl -C new
        Expand-File c.tgz
        Move-Item pyyaml-6.0.5\lib\yaml new
        New-Program yamllint 'set "PYTHONPATH=%~dp0..\yamllint"', '"%~dp0..\python\python.exe" -m yamllint %*'
    }
    ruby = {
        $name = "rubyinstaller-$version-x64"
        Get-File t.7z "$github/oneclick/rubyinstaller2/releases/download/RubyInstaller-$version/$name.7z" `
            03b6ed68fba9e632f0f6e93af99c1bc55315e1bfad0296a105268296cbcdb8ba
        Expand-File t.7z
        Move-Item $name new
    }
}

if (-not $tools) { $tools = @($versions.Keys) }
foreach ($tool in $tools) {
    if (-not $versions.Contains($tool)) { Write-Host "unknown tool: $tool, there are: $($versions.Keys)"; exit 2 }
}
$top = if ($env:HOOKTOOLS) { $env:HOOKTOOLS } else { "$PSScriptRoot\..\..\..\..\hooktools" }
$top = $ExecutionContext.SessionState.Path.GetUnresolvedProviderPathFromPSPath($top)
# the tools are replaced, so never use a directory which was made for something else
if ((Test-Path $top) -and (Get-ChildItem $top -Force) -and -not (Test-Path "$top\env.bat")) {
    Write-Host "$top is not a hooktools directory"
    exit 2
}
$null = mkdir "$top\bin", "$top\home", "$top\versions" -Force
Set-Content "$top\env.bat" -Encoding Ascii @'
@echo off
rem Created by test\hooks\get-tools.ps1
rem Puts the tools in this directory first in the PATH, with their settings and caches in home\
rem so that nothing of the user's is used or changed. Call it from cmd, the directory can be moved.
for %%i in ("%~dp0.") do set "HOOKTOOLS=%%~fi"
set "DOTNET_ROOT=%HOOKTOOLS%\dotnet"
set "DOTNET_CLI_HOME=%HOOKTOOLS%\home"
set DOTNET_CLI_TELEMETRY_OPTOUT=1
set DOTNET_NOLOGO=1
set DOTNET_SKIP_FIRST_TIME_EXPERIENCE=1
set DOTNET_GENERATE_ASPNET_CERTIFICATE=false
set DOTNET_ADD_GLOBAL_TOOLS_TO_PATH=false
set MSBUILDDISABLENODEREUSE=1
rem the compiler server stays running, which stops dotnet being replaced
set UseSharedCompilation=false
set "NUGET_PACKAGES=%HOOKTOOLS%\home\nuget"
set "GOPATH=%HOOKTOOLS%\home\go"
set "GOCACHE=%HOOKTOOLS%\home\gocache"
set "GOENV=%HOOKTOOLS%\home\goenv"
set GOTOOLCHAIN=local
set GOPROXY=off
set "CARGO_HOME=%HOOKTOOLS%\home\cargo"
set "npm_config_cache=%HOOKTOOLS%\home\npm"
set "npm_config_userconfig=%HOOKTOOLS%\home\npmrc"
set POWERSHELL_TELEMETRY_OPTOUT=1
set POWERSHELL_UPDATECHECK=Off
set PYTHONNOUSERSITE=1
set "PIP_CACHE_DIR=%HOOKTOOLS%\home\pip"
set "PATH=%HOOKTOOLS%\python;%HOOKTOOLS%\kotlin\bin;%HOOKTOOLS%\ruby\bin;%PATH%"
set "PATH=%HOOKTOOLS%\pwsh;%HOOKTOOLS%\sass;%HOOKTOOLS%\typst;%HOOKTOOLS%\hadolint;%PATH%"
set "PATH=%HOOKTOOLS%\bin;%HOOKTOOLS%\dotnet;%HOOKTOOLS%\go\bin;%HOOKTOOLS%\rust\bin;%HOOKTOOLS%\node;%PATH%"
rem for the tools which are already installed but not in the PATH, get-tools.ps1 leaves this alone
if exist "%HOOKTOOLS%\local.bat" call "%HOOKTOOLS%\local.bat"
'@

$work = "$top\dl.$PID"
$null = mkdir $work
$failed = 0
Push-Location $work
try {
    foreach ($tool in $tools) {
        $version = $versions[$tool]
        if ((Test-Path "$top\$tool") -and (Test-Path "$top\versions\$tool") -and (Get-Content "$top\versions\$tool") -eq $version) {
            Write-Host "   $tool $version is already there"
            continue
        }
        Write-Host "   $tool $version"
        # one which fails does not stop the others, and the old one is only replaced when all is well
        try {
            $null = mkdir "$work\$tool"
            Set-Location "$work\$tool"
            & $get[$tool]
            Set-Location $work
            if (Test-Path "$top\$tool") { Remove-Item "$top\$tool" -Recurse -Force }
            # unlike Move-Item this never leaves half of it there
            [IO.Directory]::Move("$work\$tool\new", "$top\$tool")
            Set-Content "$top\versions\$tool" $version -Encoding Ascii
        } catch {
            Write-Host "   FAIL ${tool}: $_"
            $failed = 1
        }
        Set-Location $work
        Remove-Item "$work\$tool" -Recurse -Force -ErrorAction SilentlyContinue
    }
} finally {
    Pop-Location
    Remove-Item $work -Recurse -Force -ErrorAction SilentlyContinue
}
if ($failed) { Write-Host '== some tools could not be fetched' } else { Write-Host "== done, in $top" }
exit $failed
