# Tests the file-* commands with the real tools on Windows, see README.md. Run by run.bat tools [-v] [mode ...]
#
# There is no terminal to type into as tools.py does, so the commands are run by toolsw.emf in pipe mode.
$ErrorActionPreference = 'Stop'
$verbose = $args -contains '-v'
$modes = @($args | Where-Object { $_ -ne '-v' -and $_ -ne 'tools' })
$limit = if ($env:HKT_LIMIT) { [int]$env:HKT_LIMIT } else { 120 }
$root = (Resolve-Path "$PSScriptRoot\..\..").Path -replace '\\', '/'

$cases = @(Get-Content "$PSScriptRoot\tools\cases.txt" | Where-Object { $_ -match '^[^#\s]' } | ForEach-Object {
    $f = -split $_
    [pscustomobject]@{ mode = $f[0]; key = $f[1]; file = $f[2]; programs = $f[3] -split ','; want = @($f | Select-Object -Skip 4) }
})
foreach ($mode in $modes) {
    if ($cases.mode -notcontains $mode) { Write-Host "no tools test for: $mode"; exit 2 }
}
if ($modes) { $cases = @($cases | Where-Object { $modes -contains $_.mode }) }

function Read-Text($file) {
    if (Test-Path -LiteralPath $file) { [IO.File]::ReadAllText($file) -replace "`r", '' } else { '' }
}
function Find-Missing($programs) {
    foreach ($program in $programs) {
        $com = Get-Command $program -CommandType Application -ErrorAction SilentlyContinue | Select-Object -First 1
        # an empty one only opens the store
        if (-not $com -or ($com.Source -like '*\WindowsApps\*' -and (Get-Item $com.Source).Length -eq 0)) { return $program }
    }
}

$top = Join-Path ([IO.Path]::GetTempPath()) "hkt$PID"
$null = mkdir "$top\user"
# the long name, as the tools can print that when TEMP has a short one
$top = (Get-Item $top).FullName
Set-Content "$top\user\hktest.erf" '"user-name" = "HK Test"' -Encoding Ascii
$env:MENAME = 'hktest'
$env:MEUSERPATH = "$top/user" -replace '\\', '/'
$env:MEPATH = "$root/macros"
# the codes for colors are only removed from the output of an ipipe, which is not used
$env:NO_COLOR = '1'

function Start-Case($case, $id) {
    $work = "$top\$id"
    Copy-Item "$PSScriptRoot\tools\$($case.mode)" "$work\$($case.mode)" -Recurse
    # git can check it out with CRLF, which is an error to yamllint
    if ($case.mode -eq 'yaml') {
        $file = "$work\yaml\$($case.file)"
        [IO.File]::WriteAllText($file, (Read-Text $file))
    }
    $case | Add-Member work ("$work/" -replace '\\', '/')
    $case | Add-Member base "$($case.work)$($case.mode)/"
    $env:HKT_FILE = $case.base + $case.file
    $env:HKT_KEY = $case.key
    $env:HKT_TOOL = $case.programs[0]
    $env:HKT_OUT = $case.work
    $env:HKT_NEXT = @($case.want -like '*:*').Count
    # the arguments of these come before the file name
    $env:HKT_ARGS = if ('less', 'scss', 'typst' -contains $case.mode) { $null } else { 'a' }
    $info = New-Object Diagnostics.ProcessStartInfo $env:MEC, "-p `"@$root/test/hooks/toolsw`""
    $info.UseShellExecute = $false
    $info.CreateNoWindow = $true
    $info.RedirectStandardInput = $true
    $info.WorkingDirectory = $work
    $process = [Diagnostics.Process]::Start($info)
    $process.StandardInput.Close()
    $case | Add-Member process $process
    $case | Add-Member end (Get-Date).AddSeconds($limit)
}

# returns what is wrong, nothing when all is well
function Test-Case($case) {
    $case | Add-Member out (Read-Text "$($case.work)out")
    if ($case.late) { return 'the command did not finish' }
    if ($case.process.ExitCode) { return "me failed with exit code $($case.process.ExitCode)" }
    if ($case.key -eq 'f') {
        $want = $case.base + $case.file + '.want'
        $changed = Test-Path $want
        if (-not $changed) { $want = $case.base + $case.file }
        if ((Read-Text "$($case.work)buf") -cne (Read-Text $want)) {
            if ($changed) { return 'the buffer is not as expected' } else { return 'the buffer has changed' }
        }
    } elseif (-not $case.out) { return 'the command was not run' }
    # not the directory and the command
    $text = ($case.out -split "`n", 3)[2]
    $pos = @((Read-Text "$($case.work)pos") -split "`n")
    $next = 0
    foreach ($want in $case.want) {
        if ($want -eq '-') { continue }
        if ($want -like '*:*') {
            $got = $pos[$next++]
            if ($got -ne $case.base + $want) { return "next-error went to $("$got".Replace($case.base, '')), not $want" }
        } else {
            $not = $want[0] -eq '!'
            $look = $want.TrimStart('!').Replace('_', ' ')
            if ("$text".Contains($look) -eq $not) { return "`"$look`" is $(if (-not $not) { 'not ' })in the output" }
        }
    }
}

$count = @{ PASS = 0; FAIL = 0; SKIP = 0 }
Write-Host '== tools'
try {
    $running = @()
    $id = 0
    $queue = New-Object Collections.Queue (,$cases)
    while ($queue.Count -or $running) {
        while ($queue.Count -and $running.Count -lt 4) {
            $case = $queue.Dequeue()
            $missing = Find-Missing $case.programs
            if ($missing) {
                $count.SKIP++
                Write-Host "   SKIP $($case.mode) C-c $($case.key) $($case.file): $missing not found"
            } else {
                Start-Case $case (++$id)
                $running += $case
            }
        }
        Start-Sleep -Milliseconds 50
        foreach ($case in $running) {
            $late = -not $case.process.HasExited -and (Get-Date) -gt $case.end
            $case | Add-Member late $late -Force
            # and what it started
            if ($late) { cmd /c "taskkill /t /f /pid $($case.process.Id) > nul 2>&1"; $case.process.WaitForExit() }
            if (-not $case.process.HasExited) { continue }
            $wrong = Test-Case $case
            $state = if ($wrong) { 'FAIL' } else { 'PASS' }
            $count[$state]++
            if ($wrong -or $verbose) {
                Write-Host "   $state $($case.mode) C-c $($case.key) $($case.file) ($($case.programs[0])): $(if ($wrong) { $wrong } else { $case.want -like '*:*' })"
            }
            if ($wrong -and $verbose) { $case.out.TrimEnd() -split "`n" | ForEach-Object { Write-Host "        | $_" } }
            $case | Add-Member done $true
        }
        $running = @($running | Where-Object { -not $_.done })
    }
} finally {
    Remove-Item $top -Recurse -Force -ErrorAction SilentlyContinue
}
Write-Host "== $($count.PASS) passed, $($count.FAIL) failed, $($count.SKIP) skipped"
exit $(if ($count.FAIL) { 1 } elseif ($count.PASS) { 0 } else { 2 })
