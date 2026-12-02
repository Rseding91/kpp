# C++ input the converter reads (kpp --convert), one case per file in tests\cppinput\: NAME.cpp is converted
# alone, with no parse error; its kpp is NAME.expected.kpp, and it builds and runs, returning 0 (one whose kpp has
# tests, Catch2's converted, runs them: `kpp --test`, each passing). The C++
# forms are the ones code bases beside Factorio's use (Unreal Engine's, 2026-11-20), written here by hand.
# A case of several files has the others in NAME.files\ (its headers too, a .h converted as well), which convert
# beside it and run with it. A case's NAME.options holds options of its conversion (`--convert-define UNICODE`: a wide
# build's Windows names), a file or directory of cppinput\ given by its name (`--convert-predefines NAME.predefines`,
# a second root NAME.roots\in). A case the conversion refuses has NAME.errors instead of NAME.expected.kpp: the
# conversion returns 1, and each line of NAME.errors ends a line it wrote (an error, after its file's directory).
# run_tests.cmd runs it.
param([string]$KppExe = "$PSScriptRoot\..\build\kpp.exe")
$ErrorActionPreference = 'Stop'
$work = Join-Path $PSScriptRoot '..\build\tests\cppinput'
if (Test-Path $work) { cmd /c rd /s /q "$work" }
New-Item -ItemType Directory -Force $work | Out-Null
$work = (Resolve-Path $work).Path
$KppExe = (Resolve-Path $KppExe).Path
$failed = @()
$cases = @(Get-ChildItem "$PSScriptRoot\cppinput\*.cpp" | Sort-Object Name)
foreach ($case in $cases)
{
  $name = $case.BaseName
  $in = Join-Path $work "$name\in"
  New-Item -ItemType Directory -Force $in | Out-Null
  Copy-Item $case.FullName $in
  $out = Join-Path $work "$name\out"
  $others = Join-Path $PSScriptRoot "cppinput\$name.files"
  $extensions = '.cpp'
  if (Test-Path $others) { Copy-Item -Recurse "$others\*" $in; $extensions = '.cpp,.h' }
  $options = @()
  $optionsFile = Join-Path $PSScriptRoot "cppinput\$name.options"
  if (Test-Path $optionsFile) { $options = @((Get-Content -Raw $optionsFile).Trim() -split '\s+') }
  $options = @($options | ForEach-Object {
    $file = Join-Path "$PSScriptRoot\cppinput" $_
    if ($_ -notmatch '^-' -and (Test-Path -LiteralPath $file)) { $file } else { $_ }
  })
  $errors = Join-Path $PSScriptRoot "cppinput\$name.errors"
  if (Test-Path $errors)
  {
    # (through cmd: PowerShell's own redirection of a native command's stderr wraps long lines; an option's backslashes at its
    # end doubled in its quotes, which the C runtime reads as one each, where one before the quote would be the quote itself:
    # a directory given with its separator, a_root_without_a_name_below_the_base_is_an_error's `NAME.roots\in\`)
    $ErrorActionPreference = 'Continue'
    $quoted = @($options | ForEach-Object { "`"$($_ -replace '(\\+)$', '$1$1')`"" }) -join ' '
    cmd /c "`"$KppExe`" --no-std --quiet --convert `"$out`" --ext $extensions $quoted `"$in`" > `"$work\$name\log.txt`" 2>&1"
    $code = $LASTEXITCODE
    $ErrorActionPreference = 'Stop'
    $lines = @([IO.File]::ReadAllText("$work\$name\log.txt") -split "`r?`n")
    $missing = @(Get-Content $errors | Where-Object { $_ -ne '' } | Where-Object { $want = $_; -not @($lines | Where-Object { $_.EndsWith($want, [StringComparison]::Ordinal) }).Count })
    if ($code -ne 1 -or $missing.Count) { $failed += "${name}: the conversion returned $code (1 expected), no line it wrote ends with: $($missing -join ' | ') (it wrote: $($lines -join ' | '))" }
    continue
  }
  $ErrorActionPreference = 'Continue' # (kpp writes its errors to stderr)
  $log = & $KppExe --no-std --quiet --convert $out --ext $extensions @options $in 2>&1 | Out-String
  $ErrorActionPreference = 'Stop'
  if ($LASTEXITCODE -ne 0 -or $log -match 'error:') { $failed += "${name}: the conversion failed (exit $LASTEXITCODE): $($log.Trim())"; continue }
  $converted = Join-Path $out "in\$name.kpp"
  if (-not (Test-Path $converted)) { $failed += "${name}: no $name.kpp written"; continue }
  $expected = Join-Path $PSScriptRoot "cppinput\$name.expected.kpp"
  $got = (Get-Content -Raw $converted) -replace "`r`n", "`n"
  if (-not (Test-Path $expected)) { $failed += "${name}: no cppinput\$name.expected.kpp (the conversion wrote $converted)"; continue }
  if ($got -ne ((Get-Content -Raw $expected) -replace "`r`n", "`n")) { $failed += "${name}: the conversion differs from $name.expected.kpp (written to $converted)"; continue }
  $ErrorActionPreference = 'Continue'
  # (--no-server: a compile server per case stayed idle for an hour after each gate, 41 of them, 2026-11-23)
  $program = $converted
  if (Test-Path $others) { $program = Join-Path $out 'in' } # (the case's files together)
  $mode = '--run'
  if ($got -match '(?m)^test ') { $mode = '--test' }
  $run = & $KppExe --this-pointer --quiet --no-server $mode $program 2>&1 | Out-String
  $ErrorActionPreference = 'Stop'
  if ($LASTEXITCODE -ne 0) { $failed += "${name}: the converted program returned $LASTEXITCODE`: $($run.Trim())" }
}
if ($failed.Count) { $failed | ForEach-Object { "FAIL cppinput: $_" }; "cppinput: FAILED ($($failed.Count) of $($cases.Count))"; exit 1 }
"cppinput: ALL PASSED ($($cases.Count) cases)"
