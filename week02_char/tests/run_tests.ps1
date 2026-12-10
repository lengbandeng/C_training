# week02_char 边界测试驱动脚本
#
# 作用：把 week02_char 下的 7 个 .c 和 tests\test_boundary.c 一起编译，
#       然后**每个用例单独开一个进程**运行。
#       这样某个用例触发空指针崩溃时，只会记录成 CRASH，不会打断整轮测试。
#
# 用法（在仓库根目录 E:\C Trainning 下）：
#   powershell -NoProfile -ExecutionPolicy Bypass -File .\week02_char\tests\run_tests.ps1
#   powershell -NoProfile -ExecutionPolicy Bypass -File .\week02_char\tests\run_tests.ps1 -SaveReport .\week02_char\BOUNDARY_REPORT.md
#
# 注意：本机只有 Windows PowerShell 5.1，没有 pwsh 7，所以上面写的是 powershell。
#
# 编译产物全部放在 %TEMP%\week02_boundary_build，不污染仓库。

[CmdletBinding()]
param(
    # 可选：把结果表写成 markdown 报告
    [string]$SaveReport = ''
)

$ErrorActionPreference = 'Continue'

$testsDir = $PSScriptRoot
$projDir  = Split-Path -Parent $testsDir
$buildDir = Join-Path $env:TEMP 'week02_boundary_build'

# ---------- 0. 环境检查 ----------
$gccCmd = Get-Command gcc -ErrorAction SilentlyContinue
if (-not $gccCmd) {
    Write-Host 'ERROR: 找不到 gcc，请确认 MinGW 已加入 PATH' -ForegroundColor Red
    exit 3
}

# ---------- 1. 准备构建目录 ----------
if (Test-Path $buildDir) { Remove-Item $buildDir -Recurse -Force }
New-Item -ItemType Directory -Path $buildDir | Out-Null

$cflags = @('-std=c11', '-Wall', '-Wextra', '-Wpedantic', '-O0', '-g')
$impls  = @('my_strlen', 'my_strcpy', 'my_strcmp', 'my_memcpy', 'my_atoi', 'case_conv', 'my_split')

# ---------- 2. 编译被测实现（把各自 main 改名，避免冲突） ----------
$allWarnings = @()
foreach ($f in $impls) {
    $src = Join-Path $projDir "$f.c"
    $obj = Join-Path $buildDir "$f.o"
    $out = & gcc @cflags "-Dmain=zz_main_$f" -c $src -o $obj 2>&1 | Out-String
    if ($LASTEXITCODE -ne 0) {
        Write-Host "BUILD FAILED: $f.c" -ForegroundColor Red
        Write-Host $out
        exit 4
    }
    $w = ($out -split "`r?`n") | Where-Object { $_ -match 'warning:' }
    if ($w) { $allWarnings += $w }
}

# ---------- 3. 编译测试文件并链接 ----------
$tobj = Join-Path $buildDir 'test_boundary.o'
$tout = & gcc @cflags -c (Join-Path $testsDir 'test_boundary.c') -o $tobj 2>&1 | Out-String
if ($LASTEXITCODE -ne 0) {
    Write-Host 'BUILD FAILED: test_boundary.c' -ForegroundColor Red
    Write-Host $tout
    exit 4
}

$exe = Join-Path $buildDir 'boundary.exe'
$objs = @($tobj) + @($impls | ForEach-Object { Join-Path $buildDir "$_.o" })
$lout = & gcc @cflags @objs -o $exe 2>&1 | Out-String
if ($LASTEXITCODE -ne 0) {
    Write-Host 'LINK FAILED' -ForegroundColor Red
    Write-Host $lout
    exit 4
}

# ---------- 4. 逐用例运行 ----------
$cases = @(& $exe --list) | Where-Object { $_ -and "$_".Trim() }
$results = [System.Collections.Generic.List[object]]::new()

foreach ($raw in $cases) {
    $case = "$raw".Trim()

    # 用 .NET 的 Process 而不是 Start-Process：
    # Windows PowerShell 5.1 里 Start-Process + 重定向拿不到真实的退出码（崩溃也报 0），
    # 必须走 ProcessStartInfo 才能读到 0xC0000005。
    $psi = New-Object System.Diagnostics.ProcessStartInfo
    $psi.FileName = $exe
    $psi.Arguments = $case
    $psi.UseShellExecute = $false
    $psi.RedirectStandardOutput = $true
    $psi.RedirectStandardError = $true
    $psi.CreateNoWindow = $true

    $p = [System.Diagnostics.Process]::Start($psi)
    $exited = $p.WaitForExit(10000)
    if (-not $exited) {
        try { $p.Kill(); $p.WaitForExit(2000) } catch { }
    }

    $text = ''
    $errText = ''
    try { $text = $p.StandardOutput.ReadToEnd() } catch { }
    try { $errText = $p.StandardError.ReadToEnd() } catch { }
    $code = 0
    try { $code = $p.ExitCode } catch { $code = -1 }
    $p.Dispose()

    if (-not $exited) {
        $results.Add([pscustomobject]@{ Case = $case; Status = 'TIMEOUT'; Detail = '运行超过 10 秒被强杀' })
        continue
    }

    $m = [regex]::Match($text, 'RESULT\s+(\S+)\s+(PASS|FAIL|XFAIL|XPASS)\s*\|\s*(.*)')
    if ($m.Success) {
        $status = $m.Groups[2].Value
        $detail = $m.Groups[3].Value.Trim()
        $results.Add([pscustomobject]@{ Case = $case; Status = $status; Detail = $detail })
    }
    else {
        # 退出码是有符号 Int32（0xC0000005 会显示成 -1073741819），转成无符号再打十六进制
        $u = if ($code -lt 0) { [uint32]($code + 4294967296) } else { [uint32]$code }
        $hex = '0x{0:X8}' -f $u
        $detail = "退出码 $hex，未打印结果行（进程崩溃）"
        if ($errText) { $detail += ' | ' + (($errText.Trim()) -split "`r?`n")[0] }
        $results.Add([pscustomobject]@{ Case = $case; Status = "CRASH($hex)"; Detail = $detail })
    }
}

# ---------- 5. 输出报告 ----------
$pass  = @($results | Where-Object { $_.Status -eq 'PASS' })
$fail  = @($results | Where-Object { $_.Status -eq 'FAIL' })
$xfail = @($results | Where-Object { $_.Status -eq 'XFAIL' })
$xpass = @($results | Where-Object { $_.Status -eq 'XPASS' })
$crash = @($results | Where-Object { $_.Status -notin @('PASS', 'FAIL', 'XFAIL', 'XPASS') })

Write-Host ''
Write-Host '================ week02_char 边界测试结果 ================' -ForegroundColor Cyan
foreach ($r in $results) {
    switch ($r.Status) {
        'PASS' { Write-Host ("[PASS ] {0}" -f $r.Case) -ForegroundColor DarkGray }
        'FAIL' { Write-Host ("[FAIL ] {0} | {1}" -f $r.Case, $r.Detail) -ForegroundColor Yellow }
        'XFAIL' { Write-Host ("[XFAIL] {0} | {1}（已知差异，不算回归）" -f $r.Case, $r.Detail) -ForegroundColor DarkCyan }
        'XPASS' { Write-Host ("[XPASS] {0} | 已知差异用例这次通过了，请从 g_known_deviations 里删掉它" -f $r.Case) -ForegroundColor Magenta }
        default { Write-Host ("[{0}] {1} | {2}" -f $r.Status, $r.Case, $r.Detail) -ForegroundColor Red }
    }
}

Write-Host ''
Write-Host ("合计 {0} 个用例：PASS {1} / FAIL {2} / XFAIL {3}(已知差异) / CRASH {4}" -f $results.Count, $pass.Count, $fail.Count, $xfail.Count, $crash.Count) -ForegroundColor Cyan

if ($allWarnings.Count -gt 0) {
    Write-Host ''
    Write-Host '编译告警（-Wall -Wextra -Wpedantic）：' -ForegroundColor Yellow
    $allWarnings | Select-Object -Unique | ForEach-Object { Write-Host "  $_" }
}

# 按函数分组统计，方便一眼看出哪个函数有问题
Write-Host ''
Write-Host '按函数汇总：' -ForegroundColor Cyan
$results | Group-Object { ($_.Case -split '_')[0] } | ForEach-Object {
    $bad = @($_.Group | Where-Object { $_.Status -notin @('PASS', 'XFAIL', 'XPASS') }).Count
    $flag = if ($bad -eq 0) { 'ok  ' } else { "bad($bad)" }
    Write-Host ("  {0,-10} {1,2} 个用例  {2}" -f $_.Name, $_.Count, $flag)
}

# 落一份纯文本日志，方便贴给别人看
$logPath = Join-Path $buildDir 'results.txt'
$results | ForEach-Object { "{0}`t{1}`t{2}" -f $_.Status, $_.Case, $_.Detail } | Set-Content -Path $logPath -Encoding utf8
Write-Host ''
Write-Host "日志: $logPath"

# 可选：markdown 报告
if ($SaveReport) {
    $lines = [System.Collections.Generic.List[string]]::new()
    $lines.Add('| 用例 | 结果 | 说明 |')
    $lines.Add('| --- | --- | --- |')
    foreach ($r in $results) {
        $lines.Add(('| {0} | {1} | {2} |' -f $r.Case, $r.Status, ($r.Detail -replace '\|', '\|')))
    }
    $lines | Set-Content -Path $SaveReport -Encoding utf8
    Write-Host "报告: $SaveReport"
}

if (($fail.Count + $crash.Count) -gt 0) { exit 1 }
exit 0
