param()

$ErrorActionPreference = 'Continue'
$ProjectRoot = Resolve-Path (Join-Path $PSScriptRoot '..')
$Failures = 0
$NativeTestsSkipped = $false

function Invoke-Check {
    param(
        [Parameter(Mandatory = $true)][string]$Name,
        [Parameter(Mandatory = $true)][scriptblock]$Action
    )

    Write-Host "`n== $Name =="
    try {
        & $Action
        if ($null -ne $LASTEXITCODE -and $LASTEXITCODE -ne 0) {
            throw "Command exited with code $LASTEXITCODE"
        }
        Write-Host "PASS: $Name"
    }
    catch {
        $script:Failures++
        Write-Host "FAIL: $Name - $($_.Exception.Message)" -ForegroundColor Red
    }
}

function Get-ToolPath {
    param([string[]]$Names)
    foreach ($Name in $Names) {
        $Command = Get-Command $Name -ErrorAction SilentlyContinue | Select-Object -First 1
        if ($Command) { return $Command.Source }
    }
    return $null
}

$Git = Get-ToolPath @('git.exe', 'git')
$Python = Get-ToolPath @('python.exe', 'python3', 'python')
$PlatformIO = $env:PLATFORMIO_EXE
if (-not $PlatformIO) { $PlatformIO = Get-ToolPath @('pio.exe', 'pio', 'platformio.exe', 'platformio') }
if (-not $PlatformIO) {
    $PlatformIOCandidate = Join-Path $env:USERPROFILE '.platformio/penv/Scripts/platformio.exe'
    if (Test-Path $PlatformIOCandidate) { $PlatformIO = $PlatformIOCandidate }
}

Push-Location $ProjectRoot
try {
    Invoke-Check 'Git branch and status' {
        if (-not $Git) { throw 'git executable not found' }
        $Branch = (& $Git rev-parse --abbrev-ref HEAD).Trim()
        if ($LASTEXITCODE -ne 0 -or -not $Branch) { throw 'could not determine current branch' }
        if ($Branch -eq 'master' -or -not $Branch.StartsWith('feature/')) {
            throw "checks must run on a feature branch, current branch is '$Branch'"
        }
        Write-Host "Branch: $Branch"
        & $Git status --short --branch
        if ($LASTEXITCODE -ne 0) { throw 'git status failed' }
    }

    Invoke-Check 'PlatformIO firmware build' {
        if (-not $PlatformIO) { throw 'PlatformIO CLI not found; set PLATFORMIO_EXE or install PlatformIO' }
        & $PlatformIO run -e waveshare_7b
        if ($LASTEXITCODE -ne 0) { throw "PlatformIO build failed with exit code $LASTEXITCODE" }
    }

    $Gcc = Get-ToolPath @('gcc.exe', 'gcc')
    $Gxx = Get-ToolPath @('g++.exe', 'g++')
    if (-not $Gcc -or -not $Gxx) {
        $NativeTestsSkipped = $true
        Write-Host 'SKIPPED_NATIVE_TESTS: local gcc and/or g++ is unavailable; native tests must run in CI.' -ForegroundColor Yellow
    }
    else {
        Invoke-Check 'PlatformIO native tests' {
            if (-not $PlatformIO) { throw 'PlatformIO CLI not found; native tests were not run' }
            & $PlatformIO test -e native
            if ($LASTEXITCODE -ne 0) { throw "Native tests failed with exit code $LASTEXITCODE" }
        }
    }

    Invoke-Check 'Project-memory validation' {
        if (-not $Python) { throw 'Python 3 was not found' }
        & $Python scripts/check-decisions.py
        if ($LASTEXITCODE -ne 0) { throw 'decision validation failed' }
        & $Python scripts/check-regressions.py
        if ($LASTEXITCODE -ne 0) { throw 'regression validation failed' }
    }

    Write-Host "`n== Changed modules =="
    if ($Git) {
        $ChangedPaths = @(& $Git diff --name-only) + @(& $Git ls-files --others --exclude-standard)
        $Modules = @($ChangedPaths | Where-Object { $_ } | ForEach-Object { ($_ -replace '\\', '/').Split('/')[0] } | Sort-Object -Unique)
        if ($Modules.Count -eq 0) { Write-Host 'No changed modules detected.' }
        else { $Modules | ForEach-Object { Write-Host "- $_" } }
    }
}
finally {
    Pop-Location
}

if ($Failures -gt 0) {
    Write-Host "PROJECT-CHECK: FAIL ($Failures check(s) failed)" -ForegroundColor Red
    exit 1
}

if ($NativeTestsSkipped) {
    Write-Host 'PROJECT-CHECK: PASS (SKIPPED_NATIVE_TESTS; CI validation required)' -ForegroundColor Yellow
    exit 0
}

Write-Host 'PROJECT-CHECK: PASS'
exit 0