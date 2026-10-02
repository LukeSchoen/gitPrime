#requires -version 5
<#
.SYNOPSIS
    Benchmark harness for the gitPrime commit-status and show-log data paths.

.DESCRIPTION
    Creates synthetic repositories covering the cases gitPrime cares about
    (mass deletions, mass index removals, mixed changes, untracked first
    commits, binary files and large log commits), then runs the same command
    against a baseline build and a candidate build.

    For every scenario the harness records wall-clock time and the number of
    git child processes each build spawned, and it requires the printed rows
    (path, status code, added, removed, binary) to be identical.
#>
param(
    [string]$BaselineExe = "",
    [string]$CandidateExe = "",
    [string]$WorkRoot = "",
    [string]$OutDir = "",
    [switch]$BuildBaseline,
    [switch]$SkipLarge,
    [switch]$KeepRepos
)

$ErrorActionPreference = 'Stop'

$root = Split-Path -Parent $PSScriptRoot
if (-not $BaselineExe) { $BaselineExe = Join-Path $PSScriptRoot 'gitPrime_baseline.exe' }
if (-not $CandidateExe) { $CandidateExe = Join-Path $root 'gitPrime.exe' }
if (-not $WorkRoot) { $WorkRoot = Join-Path $env:TEMP 'gitPrime_bench' }
if (-not $OutDir) { $OutDir = Join-Path $PSScriptRoot 'bench_results' }

$BaselineExe = [IO.Path]::GetFullPath($BaselineExe)
$CandidateExe = [IO.Path]::GetFullPath($CandidateExe)
$WorkRoot = [IO.Path]::GetFullPath($WorkRoot)
$OutDir = [IO.Path]::GetFullPath($OutDir)

function Write-Step([string]$message) {
    Write-Host $message
}

function Invoke-Git {
    param([string]$Repo, [string[]]$Arguments)
    $gitArgs = @('-c', 'core.autocrlf=false', '-c', 'core.quotepath=true', '-C', $Repo) + $Arguments
    $result = & git @gitArgs 2>&1
    if ($LASTEXITCODE -ne 0) {
        throw "git $($Arguments -join ' ') failed in $Repo`n$result"
    }
    return $result
}

function New-BaseRepo {
    param(
        [string]$Repo,
        [int]$FileCount,
        [int]$LineCount = 4,
        [int]$FolderCount = 40,
        [switch]$NoCommit
    )

    New-Item -ItemType Directory -Force -Path $Repo | Out-Null
    for ($f = 0; $f -lt $FolderCount; $f++) {
        New-Item -ItemType Directory -Force -Path (Join-Path $Repo ("dir{0:D3}" -f $f)) | Out-Null
    }

    for ($i = 0; $i -lt $FileCount; $i++) {
        $folder = "dir{0:D3}" -f ($i % $FolderCount)
        $path = Join-Path (Join-Path $Repo $folder) ("file{0:D5}.txt" -f $i)
        $builder = New-Object System.Text.StringBuilder
        for ($l = 0; $l -lt $LineCount; $l++) {
            [void]$builder.AppendLine(("content {0} line {1}" -f $i, $l))
        }
        [IO.File]::WriteAllText($path, $builder.ToString())
    }

    Invoke-Git $Repo @('init', '--quiet') | Out-Null
    Invoke-Git $Repo @('config', 'user.email', 'bench@example.com') | Out-Null
    Invoke-Git $Repo @('config', 'user.name', 'gitPrime bench') | Out-Null
    if ($NoCommit) {
        return
    }
    Invoke-Git $Repo @('add', '-A') | Out-Null
    Invoke-Git $Repo @('commit', '--quiet', '-m', 'initial import') | Out-Null
}

function New-BinaryFile {
    param([string]$Path, [int]$Size)
    $bytes = New-Object byte[] $Size
    $random = [System.Random]::new(1234 + $Size)
    $random.NextBytes($bytes)
    [IO.File]::WriteAllBytes($Path, $bytes)
}

function Remove-RepoTree {
    param([string]$Path)
    if (Test-Path -LiteralPath $Path) {
        Remove-Item -LiteralPath $Path -Recurse -Force
    }
}

function Invoke-BenchExe {
    param(
        [string]$Exe,
        [string[]]$Arguments,
        [string]$OutputFile
    )

    $timer = [Diagnostics.Stopwatch]::StartNew()
    $process = Start-Process -FilePath $Exe -ArgumentList $Arguments -Wait -PassThru -NoNewWindow -RedirectStandardOutput $OutputFile
    $timer.Stop()

    return [pscustomobject]@{
        ExitCode  = $process.ExitCode
        WallMs    = [int]$timer.Elapsed.TotalMilliseconds
        Output    = $OutputFile
    }
}

function Get-Metric {
    param([string[]]$Lines, [string]$Name)
    foreach ($line in $Lines) {
        if ($line -like "$Name`t*") {
            return [int](($line -split "`t")[1])
        }
    }
    return 0
}

function Get-Utf8Lines {
    param([string]$Path)
    $text = [IO.File]::ReadAllText($Path, [Text.Encoding]::UTF8)
    return ($text -split "`r?`n")
}

function Get-RowSignature {
    param([string[]]$Lines)
    # Rows only: timings, process counts and the header are excluded so the
    # comparison is about user-visible data.
    return ($Lines | Where-Object { $_ -like 'ROW*' -or $_ -like 'COMMIT*' -or $_ -like 'ERROR*' })
}

$sizes = @(
    @{ Name = 'small'; Files = 150 },
    @{ Name = 'medium'; Files = 600 }
)
if (-not $SkipLarge) {
    $sizes += @{ Name = 'large'; Files = 2000 }
}

function New-Scenarios {
    $list = New-Object System.Collections.Generic.List[object]

    foreach ($size in $sizes) {
        $list.Add([pscustomobject]@{
            Name        = "worktree-removals-$($size.Name)"
            Command     = 'benchstatus'
            Description = "delete 50% of $($size.Files) tracked files from the working tree"
            Prepare     = {
                param($repo, $files)
                for ($i = 0; $i -lt $files; $i++) {
                    if ($i % 2 -eq 0) {
                        $folder = "dir{0:D3}" -f ($i % 40)
                        Remove-Item -LiteralPath (Join-Path (Join-Path $repo $folder) ("file{0:D5}.txt" -f $i)) -Force
                    }
                }
            }
            Build       = { param($repo, $files) New-BaseRepo -Repo $repo -FileCount $files }
            Files       = $size.Files
        })

        $list.Add([pscustomobject]@{
            Name        = "staged-removals-$($size.Name)"
            Command     = 'benchstatus'
            Description = "git rm 50% of $($size.Files) tracked files"
            Prepare     = {
                param($repo, $files)
                $targets = @()
                for ($i = 0; $i -lt $files; $i++) {
                    if ($i % 2 -eq 0) {
                        $folder = "dir{0:D3}" -f ($i % 40)
                        $targets += ("$folder/file{0:D5}.txt" -f $i)
                    }
                }
                for ($offset = 0; $offset -lt $targets.Count; $offset += 200) {
                    $chunk = $targets[$offset..([Math]::Min($offset + 199, $targets.Count - 1))]
                    Invoke-Git $repo (@('rm', '-f', '--quiet', '--') + $chunk) | Out-Null
                }
            }
            Build       = { param($repo, $files) New-BaseRepo -Repo $repo -FileCount $files }
            Files       = $size.Files
        })
    }

    $list.Add([pscustomobject]@{
        Name        = 'mixed-changes-medium'
        Command     = 'benchstatus'
        Description = 'staged edits, worktree edits, untracked files and deletions together'
        Files       = 600
        Prepare     = {
            param($repo, $files)
            for ($i = 0; $i -lt $files; $i++) {
                $folder = "dir{0:D3}" -f ($i % 40)
                $path = Join-Path (Join-Path $repo $folder) ("file{0:D5}.txt" -f $i)
                $relative = "{0}/file{1:D5}.txt" -f $folder, $i
                switch ($i % 6) {
                    0 { [IO.File]::AppendAllText($path, "worktree edit $i`r`n") }
                    1 {
                        [IO.File]::AppendAllText($path, "staged edit $i`r`n")
                        Invoke-Git $repo @('add', '--', $relative) | Out-Null
                    }
                    2 { Remove-Item -LiteralPath $path -Force }
                    3 { [IO.File]::WriteAllText((Join-Path (Join-Path $repo $folder) ("untracked{0:D5}.txt" -f $i)), "untracked $i`r`n") }
                }
            }
        }
    })

    $list.Add([pscustomobject]@{
        Name        = 'untracked-first-commit-medium'
        Command     = 'benchstatus'
        Description = 'no HEAD: every file is untracked'
        Files       = 600
        Prepare     = { param($repo, $files) }
        Build       = { param($repo, $files) New-BaseRepo -Repo $repo -FileCount $files -NoCommit }
    })

    $list.Add([pscustomobject]@{
        Name        = 'renames-and-quoted-paths-medium'
        Command     = 'benchstatus'
        Description = 'staged renames plus space and unicode quoted paths'
        Files       = 600
        Build       = {
            param($repo, $files)
            New-BaseRepo -Repo $repo -FileCount $files
            [IO.File]::WriteAllText((Join-Path (Join-Path $repo 'dir000') 'space name.txt'), "spaces`r`n")
            $unicodeName = 'Adori ' + [char]0x201C + 'Dec' + [char]0x201D + '.txt'
            [IO.File]::WriteAllText((Join-Path (Join-Path $repo 'dir001') $unicodeName), "unicode`r`n")
            Invoke-Git $repo @('add', '-A') | Out-Null
            Invoke-Git $repo @('commit', '--quiet', '-m', 'special names') | Out-Null
        }
        Prepare     = {
            param($repo, $files)
            for ($i = 0; $i -lt $files; $i++) {
                if ($i % 3 -eq 0) {
                    $folder = "dir{0:D3}" -f ($i % 40)
                    $from = Join-Path (Join-Path $repo $folder) ("file{0:D5}.txt" -f $i)
                    $to = Join-Path (Join-Path $repo $folder) ("renamed{0:D5}.txt" -f $i)
                    Move-Item -LiteralPath $from -Destination $to -Force
                }
            }
            Invoke-Git $repo @('add', '-A') | Out-Null

            $unicodeName = 'Adori ' + [char]0x201C + 'Dec' + [char]0x201D + '.txt'
            [IO.File]::AppendAllText((Join-Path (Join-Path $repo 'dir000') 'space name.txt'), "edited`r`n")
            [IO.File]::AppendAllText((Join-Path (Join-Path $repo 'dir001') $unicodeName), "edited`r`n")
            $stagedRename = Join-Path (Join-Path $repo 'dir003') ("renamed{0:D5}.txt" -f 3)
            [IO.File]::AppendAllText($stagedRename, "worktree edit`r`n")
        }
    })

    $list.Add([pscustomobject]@{
        Name        = 'binary-changes-medium'
        Command     = 'benchstatus'
        Description = 'modified, deleted and added binary files'
        Files       = 200
        Prepare     = {
            param($repo, $files)
            for ($i = 0; $i -lt $files; $i++) {
                $path = Join-Path $repo ("blob{0:D5}.bin" -f $i)
                if ($i % 3 -eq 0) {
                    New-BinaryFile $path (2048 + $i)
                } elseif ($i % 3 -eq 1) {
                    Remove-Item -LiteralPath $path -Force
                } else {
                    New-BinaryFile (Join-Path $repo ("added{0:D5}.bin" -f $i)) 1024
                }
            }
        }
        Build       = {
            param($repo, $files)
            New-BaseRepo -Repo $repo -FileCount 40
            for ($i = 0; $i -lt $files; $i++) {
                New-BinaryFile (Join-Path $repo ("blob{0:D5}.bin" -f $i)) (4096 + $i)
            }
            Invoke-Git $repo @('add', '-A') | Out-Null
            Invoke-Git $repo @('commit', '--quiet', '-m', 'binaries') | Out-Null
        }
    })

    $list.Add([pscustomobject]@{
        Name        = 'large-log-commits'
        Command     = 'benchlog'
        Description = 'three commits that each touch 1500 files'
        Files       = 1500
        Prepare     = {
            param($repo, $files)
            for ($round = 1; $round -le 3; $round++) {
                for ($i = 0; $i -lt $files; $i++) {
                    $folder = "dir{0:D3}" -f ($i % 40)
                    $path = Join-Path (Join-Path $repo $folder) ("file{0:D5}.txt" -f $i)
                    [IO.File]::AppendAllText($path, "round $round change $i`r`n")
                    if ($i % 7 -eq 0) {
                        Remove-Item -LiteralPath $path -Force
                    }
                }
                Invoke-Git $repo @('add', '-A') | Out-Null
                Invoke-Git $repo @('commit', '--quiet', '-m', "large change $round") | Out-Null
            }
        }
        Build       = { param($repo, $files) New-BaseRepo -Repo $repo -FileCount $files }
    })

    return $list
}

function New-ScenarioRepo {
    param($Scenario, [string]$Repo)

    Remove-RepoTree $Repo
    if ($Scenario.PSObject.Properties.Name -contains 'Build' -and $Scenario.Build) {
        & $Scenario.Build $Repo $Scenario.Files
    } else {
        New-BaseRepo $Repo $Scenario.Files
    }
    if ($Scenario.Prepare) {
        & $Scenario.Prepare $Repo $Scenario.Files
    }
}

if (-not (Test-Path -LiteralPath $CandidateExe)) {
    throw "Candidate executable not found: $CandidateExe"
}

if ($BuildBaseline) {
    Write-Step "Building baseline (pre-batching) binary..."
    $cpc = Join-Path $root 'cpc.exe'
    $shim = Join-Path $root 'cpc_shims'
    & $cpc -std=c11 -O2 -DUNICODE -D_UNICODE -DGITPRIME_BASELINE_DIFFSTATS `
        -I"$root" -I"$shim" -I"$shim\winapi" -L"$shim\lib" `
        -x c (Join-Path $root 'src\main.c') `
        -ladvapi32 -lcomctl32 -lshell32 -lshlwapi -luser32 -lgdi32 -lole32 -loleaut32 -lwindowscodecs -ldwmapi `
        -o $BaselineExe
    if ($LASTEXITCODE -ne 0 -or -not (Test-Path -LiteralPath $BaselineExe)) {
        throw 'Baseline build failed.'
    }
}

if (-not (Test-Path -LiteralPath $BaselineExe)) {
    throw "Baseline executable not found: $BaselineExe (pass -BuildBaseline to create it)"
}

Remove-RepoTree $WorkRoot
New-Item -ItemType Directory -Force -Path $WorkRoot | Out-Null
New-Item -ItemType Directory -Force -Path $OutDir | Out-Null

$results = New-Object System.Collections.Generic.List[object]
$failures = 0

foreach ($scenario in New-Scenarios) {
    Write-Step ("== {0}: {1}" -f $scenario.Name, $scenario.Description)

    $repo = Join-Path $WorkRoot $scenario.Name
    New-ScenarioRepo $scenario $repo

    $extraArgs = @()
    if ($scenario.Command -eq 'benchlog') { $extraArgs += '3' }

    $baselineOut = Join-Path $OutDir "$($scenario.Name).baseline.txt"
    $candidateOut = Join-Path $OutDir "$($scenario.Name).candidate.txt"

    $baselineRun = Invoke-BenchExe $BaselineExe (@($scenario.Command, $repo) + $extraArgs) $baselineOut
    $candidateRun = Invoke-BenchExe $CandidateExe (@($scenario.Command, $repo) + $extraArgs) $candidateOut

    $baselineLines = Get-Utf8Lines $baselineOut
    $candidateLines = Get-Utf8Lines $candidateOut

    $baselineRows = Get-RowSignature $baselineLines
    $candidateRows = Get-RowSignature $candidateLines
    $rowsMatch = (($baselineRows -join "`n") -ceq ($candidateRows -join "`n"))

    if (-not $rowsMatch) {
        $failures++
        $diffFile = Join-Path $OutDir "$($scenario.Name).diff.txt"
        Compare-Object $baselineRows $candidateRows | Out-File -FilePath $diffFile -Encoding utf8
        Write-Step "   MISMATCH: rows differ (see $diffFile)"
    }

    $result = [pscustomobject]@{
        Scenario          = $scenario.Name
        Rows              = $baselineRows.Count
        RowsMatch         = $rowsMatch
        BaselineMs        = $baselineRun.WallMs
        CandidateMs       = $candidateRun.WallMs
        BaselineProcesses = Get-Metric $baselineLines 'git_processes'
        CandidateProcesses = Get-Metric $candidateLines 'git_processes'
        Command           = $scenario.Command
    }
    $results.Add($result)

    Write-Step ("   rows={0} match={1} baseline={2}ms/{3} procs candidate={4}ms/{5} procs" -f `
        $result.Rows, $rowsMatch, $result.BaselineMs, $result.BaselineProcesses, $result.CandidateMs, $result.CandidateProcesses)
}

$jsonPath = Join-Path $OutDir 'bench_results.json'
$results | ConvertTo-Json -Depth 4 | Set-Content -LiteralPath $jsonPath -Encoding utf8

$totalBaselineMs = ($results | Measure-Object -Property BaselineMs -Sum).Sum
$totalCandidateMs = ($results | Measure-Object -Property CandidateMs -Sum).Sum
$totalBaselineProcs = ($results | Measure-Object -Property BaselineProcesses -Sum).Sum
$totalCandidateProcs = ($results | Measure-Object -Property CandidateProcesses -Sum).Sum

Write-Host ''
Write-Host 'Scenario                                Rows  Match  Baseline ms  Candidate ms  Baseline procs  Candidate procs'
foreach ($result in $results) {
    Write-Host ("{0,-38} {1,5} {2,6} {3,12} {4,13} {5,15} {6,15}" -f `
        $result.Scenario, $result.Rows, $result.RowsMatch, $result.BaselineMs, $result.CandidateMs, $result.BaselineProcesses, $result.CandidateProcesses)
}
Write-Host ("{0,-38} {1,5} {2,6} {3,12} {4,13} {5,15} {6,15}" -f 'TOTAL', '', '', $totalBaselineMs, $totalCandidateMs, $totalBaselineProcs, $totalCandidateProcs)

if ($totalBaselineMs -gt 0) {
    $speedup = [math]::Round($totalBaselineMs / [math]::Max($totalCandidateMs, 1), 2)
    Write-Host ("Elapsed speedup: {0}x  Git process reduction: {1} -> {2}" -f $speedup, $totalBaselineProcs, $totalCandidateProcs)
}

if (-not $KeepRepos) {
    Remove-RepoTree $WorkRoot
}

if ($failures -gt 0) {
    Write-Host "FAILED: $failures scenario(s) produced different rows."
    exit 1
}

Write-Host 'All scenarios produced identical visible rows.'
exit 0
