param(
    [Parameter(Mandatory = $true)][ValidateLength(12, 120)][string]$Description,
    [switch]$Push
)

$ErrorActionPreference = 'Stop'
$ProjectRoot = Resolve-Path (Join-Path $PSScriptRoot '..')
$Git = Get-Command git.exe, git -ErrorAction SilentlyContinue | Select-Object -First 1
if (-not $Git) { throw 'git executable not found' }
$Gcc = Get-Command gcc.exe, gcc -ErrorAction SilentlyContinue | Select-Object -First 1
$Gxx = Get-Command g++.exe, g++ -ErrorAction SilentlyContinue | Select-Object -First 1

function Get-CiNativeResult {
    param([Parameter(Mandatory = $true)][string]$CommitSha)

    $Gh = Get-Command gh.exe, gh -ErrorAction SilentlyContinue | Select-Object -First 1
    if (-not $Gh) { throw 'GitHub CLI is required to verify CI native tests for the exact commit' }

    $RunOutput = & $Gh.Source run list --commit $CommitSha --workflow ci.yml --limit 100 --json databaseId,headSha,status,conclusion
    if ($LASTEXITCODE -ne 0) { throw 'Could not query GitHub Actions; authenticate gh and retry' }
    if (-not $RunOutput) { return [pscustomobject]@{ State = 'missing'; RunId = $null } }

    $Runs = @(($RunOutput -join "`n") | ConvertFrom-Json)
    $SawPending = $false
    $SawFailure = $false
    foreach ($Run in $Runs) {
        if ($Run.headSha -cne $CommitSha) { continue }
        $JobOutput = & $Gh.Source run view $Run.databaseId --json jobs
        if ($LASTEXITCODE -ne 0) { throw "Could not read jobs for GitHub Actions run $($Run.databaseId)" }
        $RunDetails = ($JobOutput -join "`n") | ConvertFrom-Json
        $NativeJob = @($RunDetails.jobs | Where-Object { $_.name -eq 'Native unit tests' }) | Select-Object -First 1
        if ($NativeJob -and $NativeJob.conclusion -eq 'success') {
            return [pscustomobject]@{ State = 'success'; RunId = $Run.databaseId }
        }
        if (($NativeJob -and $NativeJob.status -ne 'completed') -or $Run.status -ne 'completed') {
            $SawPending = $true
            continue
        }
        if ($NativeJob) { $SawFailure = $true }
    }
    if ($SawPending) { return [pscustomobject]@{ State = 'pending'; RunId = $null } }
    if ($SawFailure) { return [pscustomobject]@{ State = 'failed'; RunId = $null } }
    return [pscustomobject]@{ State = 'missing'; RunId = $null }
}

Push-Location $ProjectRoot
try {
    $Branch = (& $Git.Source rev-parse --abbrev-ref HEAD).Trim()
    if ($LASTEXITCODE -ne 0 -or -not $Branch.StartsWith('feature/') -or $Branch -eq 'master') {
        throw "Checkpoint requires a feature branch; current branch is '$Branch'"
    }

    $CurrentState = Get-Content 'docs/project/CURRENT_STATE.md' -Raw
    if ($CurrentState -notmatch 'Current iteration: `HARDWARE_ACCEPTED`' -or
        $CurrentState -notmatch 'ACCEPTED ON HARDWARE') {
        throw 'Checkpoint requires a recorded HARDWARE_ACCEPTED state and acceptance phrase'
    }

    $PowerShellExe = (Get-Process -Id $PID).Path
    $ProjectCheckPath = Join-Path $PSScriptRoot 'project-check.ps1'
    & $PowerShellExe -NoProfile -File $ProjectCheckPath
    if ($LASTEXITCODE -ne 0) { throw 'project-check failed; checkpoint refused' }

    $NativeTestsSkipped = -not $Gcc -or -not $Gxx
    $HeadSubject = (& $Git.Source log -1 --format=%s).Trim()
    if ($LASTEXITCODE -ne 0) { throw 'Could not read current commit subject' }

    if ($HeadSubject.StartsWith('PROVISIONAL:')) {
        $WorkingStatus = @(& $Git.Source status --porcelain)
        if ($LASTEXITCODE -ne 0) { throw 'Could not verify the working tree for CI fallback' }
        if ($WorkingStatus.Count -gt 0) {
            throw 'SKIPPED_NATIVE_TESTS: provisional commit has pending changes; CI cannot validate a different tree. No checkpoint state changed.'
        }

        $HeadSha = (& $Git.Source rev-parse HEAD).Trim()
        if ($LASTEXITCODE -ne 0) { throw 'Could not read provisional commit SHA' }
        $CiResult = Get-CiNativeResult -CommitSha $HeadSha
        if ($CiResult.State -eq 'pending') {
            Write-Host "PROVISIONAL_CI_PENDING: commit $HeadSha; rerun after GitHub Actions completes." -ForegroundColor Yellow
            exit 2
        }
        if ($CiResult.State -ne 'success') {
            throw "PROVISIONAL_CI_FAILED: no successful Native unit tests job for exact commit $HeadSha. Keep it provisional; correct or revert with a new commit."
        }

        $CheckpointLine = "- CHECKPOINTED: ``$HeadSha``; GitHub Actions run ``$($CiResult.RunId)``; Native unit tests succeeded."
        $CurrentStatePath = Join-Path $ProjectRoot 'docs/project/CURRENT_STATE.md'
        $CurrentState = Get-Content $CurrentStatePath -Raw
        if ($CurrentState -notmatch "(?m)^- CHECKPOINTED: ``$([regex]::Escape($HeadSha))``;") {
            $Utf8NoBom = New-Object System.Text.UTF8Encoding($false)
            [System.IO.File]::AppendAllText($CurrentStatePath, "`r`n$CheckpointLine`r`n", $Utf8NoBom)
            & $Git.Source add -- docs/project/CURRENT_STATE.md
            if ($LASTEXITCODE -ne 0) { throw 'Could not stage checkpoint memory record' }
            & $Git.Source commit -m "Mark provisional checkpoint $($HeadSha.Substring(0, 7)) verified"
            if ($LASTEXITCODE -ne 0) { throw 'Could not commit checkpoint memory record' }
            & $Git.Source push origin $Branch
            if ($LASTEXITCODE -ne 0) { throw 'Could not push checkpoint memory record' }
        }
        Write-Host "CHECKPOINTED: provisional commit $HeadSha passed native CI run $($CiResult.RunId)."
        return
    }

    & $Git.Source diff --quiet
    if ($LASTEXITCODE -ne 0) { throw 'Unstaged tracked changes exist; stage the intended checkpoint first' }
    $Untracked = @(& $Git.Source ls-files --others --exclude-standard)
    if ($LASTEXITCODE -ne 0) { throw 'Could not inspect untracked files' }
    if ($Untracked.Count -gt 0) { throw 'Untracked files exist; stage or remove them before checkpointing' }

    $StagedFiles = @(& $Git.Source diff --cached --name-only)
    if ($LASTEXITCODE -ne 0 -or $StagedFiles.Count -eq 0) { throw 'No staged changes to checkpoint' }
    if ($StagedFiles -match '(?i)(^|/)(\.env|.*\.(pem|key|p12|pfx)|credentials?[^/]*)$') {
        throw 'A staged secret/credential filename was detected'
    }

    & $Git.Source diff --cached --check
    if ($LASTEXITCODE -ne 0) { throw 'Staged diff whitespace validation failed' }
    $StagedPatch = (& $Git.Source diff --cached -- | Out-String)
    if ($StagedPatch -match '(?im)^\+.*(-----BEGIN (RSA |EC |OPENSSH )?PRIVATE KEY-----|AKIA[0-9A-Z]{16}|gh[pousr]_[A-Za-z0-9_]{20,}|api[_-]?key\s*[:=]\s*["''][^"'']{12,})') {
        throw 'A staged secret-like value was detected'
    }

    if ($NativeTestsSkipped) {
        $CommitMessage = "PROVISIONAL: $($Description.Trim())"
    }
    else {
        $CommitMessage = "Hardware accepted: $($Description.Trim())"
    }
    & $Git.Source commit -m $CommitMessage
    if ($LASTEXITCODE -ne 0) { throw 'git commit failed' }

    if ($NativeTestsSkipped) {
        $ProvisionalSha = (& $Git.Source rev-parse HEAD).Trim()
        if ($LASTEXITCODE -ne 0) { throw 'Could not read provisional commit SHA' }
        & $Git.Source push origin $Branch
        if ($LASTEXITCODE -ne 0) { throw 'Provisional commit remains local; push failed, no checkpoint was recorded' }
        Write-Host "PROVISIONAL_CI_PENDING: pushed $ProvisionalSha to $Branch; checkpointing waits for successful native CI."
        exit 2
    }

    if ($Push) {
        & $Git.Source push origin $Branch
        if ($LASTEXITCODE -ne 0) { throw 'git push failed' }
    }
    Write-Host "Checkpoint created on $Branch. No merge was performed."
}
finally {
    Pop-Location
}