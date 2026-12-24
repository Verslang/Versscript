# doctest.ps1 - run every example in the docs and compare its output.
#
#   powershell -File tools\doctest.ps1 -Docs docs -Lang vlang -Tool build\verslang.exe
#   powershell -File tools\doctest.ps1 -Docs docs -Lang verss -Tool build\verss.exe
#   powershell -File tools\doctest.ps1 -Docs docs -Lang vtile -Tool path\to\verss.exe
#
# A fenced block is an example when its info string is the language
# (vlang / verslang, versscript / vs, vtile) and it is a whole program:
#   vlang : contains "function main"     verss : every block     vtile : contains "versscript {"
# Add "norun" after the language (```vlang norun) to skip a block.
# The ```text block that directly follows an example is its expected output
# (compared line by line, trailing spaces ignored). Without one, the example
# only has to compile and exit with code 0. "```text exit=3" expects code 3.
# "```text error" expects the example to FAIL (compile or run), and every line
# of the block must appear in its error output.
# The same file is used by the Verslang, Versscript and versatile repositories.
param(
    [Parameter(Mandatory)] [string]$Docs,
    [Parameter(Mandatory)] [ValidateSet("vlang", "verss", "vtile")] [string]$Lang,
    [Parameter(Mandatory)] [string]$Tool,
    [string]$Only = "",
    [int]$Seconds = 20
)

$Tool = (Resolve-Path $Tool).Path
$work = Join-Path ([IO.Path]::GetTempPath()) ("doctest_" + $Lang + "_" + [Guid]::NewGuid().ToString("N").Substring(0, 8))
New-Item -ItemType Directory -Path $work | Out-Null
$names = @{ vlang = @("vlang", "verslang"); verss = @("versscript", "vs", "verss"); vtile = @("vtile") }[$Lang]

function Invoke-Example([string]$exe, [string]$argLine, [string]$cwd) {
    $psi = New-Object System.Diagnostics.ProcessStartInfo
    $psi.FileName = $exe; $psi.Arguments = $argLine; $psi.WorkingDirectory = $cwd
    $psi.UseShellExecute = $false; $psi.RedirectStandardOutput = $true; $psi.RedirectStandardError = $true
    $psi.EnvironmentVariables["VERS_ARGS"] = ""
    $p = [Diagnostics.Process]::Start($psi)
    $o = $p.StandardOutput.ReadToEndAsync(); $e = $p.StandardError.ReadToEndAsync()
    if (-not $p.WaitForExit($Seconds * 1000)) { $p.Kill(); return @{ code = -999; out = $o.Result; err = "timed out after $Seconds s" } }
    return @{ code = $p.ExitCode; out = $o.Result; err = $e.Result }
}

function Clean([string]$s) {
    $s = $s -replace ([string][char]27 + "\[[0-9;]*m"), ""
    (($s -replace "`r", "") -split "`n" | ForEach-Object { $_.TrimEnd() }) -join "`n" | ForEach-Object { $_.Trim("`n") }
}

$pass = 0; $fail = 0; $n = 0
foreach ($md in Get-ChildItem $Docs -Filter *.md | Sort-Object Name) {
    if ($Only -and $md.BaseName -ne $Only) { continue }
    $lines = (Get-Content $md.FullName -Raw -Encoding utf8) -replace "`r", "" -split "`n"
    $i = 0
    while ($i -lt $lines.Count) {
        $line = $lines[$i]
        if ($line -match '^```(\S+)(.*)$' -and $names -contains $Matches[1].ToLower() -and $Matches[2] -notmatch 'norun') {
            $startLine = $i + 1
            $code = New-Object System.Collections.Generic.List[string]
            $i++
            while ($i -lt $lines.Count -and $lines[$i] -notmatch '^```\s*$') { $code.Add($lines[$i]); $i++ }
            $i++
            # expected output: next non-blank line opens a ```text block
            $j = $i
            while ($j -lt $lines.Count -and $lines[$j].Trim() -eq "") { $j++ }
            $expected = $null; $expectCode = 0; $expectError = $false
            if ($j -lt $lines.Count -and $lines[$j] -match '^```text(.*)$') {
                if ($Matches[1] -match 'exit=(-?\d+)') { $expectCode = [int]$Matches[1] }
                if ($Matches[1] -match '\berror\b') { $expectError = $true }
                $j++; $exp = New-Object System.Collections.Generic.List[string]
                while ($j -lt $lines.Count -and $lines[$j] -notmatch '^```\s*$') { $exp.Add($lines[$j]); $j++ }
                $expected = ($exp -join "`n"); $i = $j + 1
            }
            $src = $code -join "`n"
            $isProgram = switch ($Lang) { "vlang" { $src -match 'function\s+main\s*\(' } "verss" { $true } "vtile" { $src -match 'versscript\s*\{' } }
            if (-not $isProgram) { continue }
            $n++
            $id = "{0}:{1}" -f $md.Name, $startLine
            $dir = Join-Path $work ("ex" + $n); New-Item -ItemType Directory -Path $dir | Out-Null
            switch ($Lang) {
                "vlang" {
                    [IO.File]::WriteAllText((Join-Path $dir "ex.vlang"), $src, (New-Object Text.UTF8Encoding $false))
                    $c = Invoke-Example $Tool "ex.vlang -o ex.exe" $dir
                    if ($c.code -ne 0) { $r = $c } else { $r = Invoke-Example (Join-Path $dir "ex.exe") "" $dir }
                }
                "verss" { [IO.File]::WriteAllText((Join-Path $dir "ex.vs"), $src, (New-Object Text.UTF8Encoding $false)); $r = Invoke-Example $Tool "ex.vs -nowarn" $dir }
                "vtile" { [IO.File]::WriteAllText((Join-Path $dir "ex.vtile"), $src, (New-Object Text.UTF8Encoding $false)); $r = Invoke-Example $Tool "ex.vtile -nowarn" $dir }
            }
            $got = Clean $r.out
            if ($expectError) {
                $all = (Clean $r.err) + "`n" + $got
                $ok = $r.code -ne 0
                foreach ($want in ((Clean $expected) -split "`n")) { if ($want -and -not $all.Contains($want)) { $ok = $false } }
                $got = $all
            } else {
                $ok = $r.code -eq $expectCode
                if ($ok -and $null -ne $expected) { $ok = (Clean $expected) -eq $got }
            }
            if ($ok) { $pass++; Write-Host "  PASS  $id" -ForegroundColor Green }
            else {
                $fail++
                Write-Host "  FAIL  $id   (exit $($r.code), expected $expectCode)" -ForegroundColor Red
                if ($null -ne $expected) { Write-Host "    expected:`n$((Clean $expected) -replace '(?m)^', '      ')" }
                Write-Host "    got:`n$($got -replace '(?m)^', '      ')"
                $err = Clean $r.err
                if ($err) { Write-Host "    stderr:`n$($err -replace '(?m)^', '      ')" -ForegroundColor DarkYellow }
            }
            continue
        }
        $i++
    }
}
Remove-Item $work -Recurse -Force -ErrorAction SilentlyContinue
Write-Host ""
Write-Host ("doctest {0}: {1} passed, {2} failed ({3} examples)" -f $Lang, $pass, $fail, $n)
if ($fail -gt 0) { exit 1 } else { exit 0 }
