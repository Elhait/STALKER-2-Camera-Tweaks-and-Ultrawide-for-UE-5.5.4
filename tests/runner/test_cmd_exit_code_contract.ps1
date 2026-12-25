param(
    [Parameter(Mandatory = $true)]
    [string] $ProbePath,
    [string] $OutputDirectory
)

$ErrorActionPreference = 'Stop'
$supervisorModule = Join-Path $PSScriptRoot 'process_tree_supervisor.psm1'
Import-Module -Name $supervisorModule -Force
$ProbePath = [IO.Path]::GetFullPath($ProbePath)
if (-not (Test-Path -LiteralPath $ProbePath -PathType Leaf)) {
    throw "Exit-status probe executable is missing: $ProbePath"
}

$tempRoot = $env:TEMP
if ([string]::IsNullOrWhiteSpace($tempRoot)) {
    throw 'TEMP must be set by test.cmd before running the status-contract fixtures.'
}
$fixtureRoot = Join-Path $tempRoot ('test-cmd-status-' + [Guid]::NewGuid().ToString('N'))
New-Item -ItemType Directory -Path $fixtureRoot | Out-Null
$utf8NoBom = [System.Text.UTF8Encoding]::new($false)

function Assert-ProcessMarkersStopped {
    param([Parameter(Mandatory = $true)][string[]] $MarkerPaths)
    $ownedPids = @()
    foreach ($markerPath in $MarkerPaths) {
        if (-not (Test-Path -LiteralPath $markerPath -PathType Leaf)) {
            throw "Descendant PID marker was not created: $markerPath"
        }
        $ownedPids += [uint32](Get-Content -LiteralPath $markerPath -Raw)
    }
    $remaining = @($ownedPids | Where-Object { [CameraTweaks.Testing.ProcessTreeSupervisor]::IsProcessRunning($_) })
    if ($remaining.Count -eq 0) { return }

    foreach ($processId in $remaining) {
        Stop-Process -Id $processId -Force -ErrorAction SilentlyContinue
    }
    $watch = [Diagnostics.Stopwatch]::StartNew()
    while ($watch.ElapsedMilliseconds -lt 5000 -and
        @($remaining | Where-Object { [CameraTweaks.Testing.ProcessTreeSupervisor]::IsProcessRunning($_) }).Count -ne 0) {
        Start-Sleep -Milliseconds 50
    }
    $stillRunning = @($remaining | Where-Object { [CameraTweaks.Testing.ProcessTreeSupervisor]::IsProcessRunning($_) })
    if ($stillRunning.Count -ne 0) {
        throw "Test-owned process cleanup remains unverified for PIDs: $($stillRunning -join ', ')."
    }
    throw "Supervisor leaked test-owned descendants; emergency cleanup verified for PIDs: $($remaining -join ', ')."
}

function Invoke-BatchFixture {
    param(
        [Parameter(Mandatory = $true)][string] $Name,
        [Parameter(Mandatory = $true)][string[]] $Lines
    )

    $batchPath = Join-Path $fixtureRoot ($Name + '.cmd')
    [System.IO.File]::WriteAllLines($batchPath, $Lines, $utf8NoBom)
    $result = Invoke-TestCommandProcess -FileName $env:ComSpec `
        -RawArguments ('/d /c "' + $batchPath + '"') -WorkingDirectory $fixtureRoot `
        -TimeoutMilliseconds 30000 -NoWindow
    if ($result.TimedOut) { throw "Batch fixture timed out: $Name; process-tree cleanup verified." }
    [pscustomobject]@{
        ExitCode = $result.ExitCode
        Output = $result.Output
    }
}

try {
    $statuses = @(
        [pscustomobject]@{ Name = 'success'; Code = 0 },
        [pscustomobject]@{ Name = 'positive'; Code = 7 },
        [pscustomobject]@{ Name = 'negative_ntstatus'; Code = -1073741819 }
    )
    foreach ($status in $statuses) {
        $lines = @(
            '@echo off',
            ('"' + $ProbePath + '" ' + $status.Code),
            'if not "%errorlevel%"=="0" goto :fail',
            'echo CONTINUED_AFTER_CHILD',
            'exit /b 0',
            ':fail',
            'set "CODE=%errorlevel%"',
            'echo CAPTURED_FAILURE=%CODE%',
            'exit /b %CODE%'
        )
        $result = Invoke-BatchFixture -Name $status.Name -Lines $lines
        if ($result.ExitCode -ne $status.Code) {
            throw "$($status.Name): expected exit $($status.Code), got $($result.ExitCode). Output: $($result.Output)"
        }
        if ($status.Code -eq 0) {
            if ($result.Output -notmatch 'CONTINUED_AFTER_CHILD') {
                throw 'Successful child did not continue through the success branch.'
            }
        } elseif ($result.Output -match 'CONTINUED_AFTER_CHILD') {
            throw "$($status.Name): failure continued to the next step."
        }
        Write-Output ("status_fixture={0} exit={1} PASS" -f $status.Name, $result.ExitCode)
    }

    $staleOutput = Join-Path $fixtureRoot 'stale-output.cmd'
    [System.IO.File]::WriteAllLines($staleOutput, @('@echo off', 'echo STALE_OUTPUT_EXECUTED'), $utf8NoBom)
    $compileFailureLines = @(
        '@echo off',
        ('"' + $ProbePath + '" 19'),
        'if not "%errorlevel%"=="0" goto :fail',
        ('call "' + $staleOutput + '"'),
        'echo CONTINUED_AFTER_FAILED_COMPILE',
        'exit /b 0',
        ':fail',
        'set "CODE=%errorlevel%"',
        'echo CAPTURED_COMPILE_FAILURE=%CODE%',
        'exit /b %CODE%'
    )
    $compileFailure = Invoke-BatchFixture -Name 'compile_failure_with_stale_output' -Lines $compileFailureLines
    if ($compileFailure.ExitCode -ne 19 -or
        $compileFailure.Output -match 'STALE_OUTPUT_EXECUTED|CONTINUED_AFTER_FAILED_COMPILE') {
        throw "Failed compile did not stop before stale output execution. Exit=$($compileFailure.ExitCode) Output: $($compileFailure.Output)"
    }
    Write-Output 'status_fixture=compile_failure_with_stale_output exit=19 stale_output_not_run PASS'

    $projectRoot = [IO.Path]::GetFullPath((Join-Path $PSScriptRoot '../..'))
    $runnerScript = Join-Path $PSScriptRoot 'test_harness_runner.ps1'
    $runnerCases = @(
        [pscustomobject]@{ Name = 'registry_runner_negative_ntstatus'; Arguments = @('-1073741819'); Timeout = $null; ExpectedExit = 1; ExpectedOutput = 'FAIL test_cmd_exit_status_probe exit=-1073741819' },
        [pscustomobject]@{ Name = 'registry_runner_crash'; Arguments = @('--crash'); Timeout = $null; ExpectedExit = 1; ExpectedOutput = 'FAIL test_cmd_exit_status_probe exit=-1073741819' },
        [pscustomobject]@{ Name = 'registry_runner_timeout'; Arguments = @('--sleep', '30000'); Timeout = 250; ExpectedExit = 124; ExpectedOutput = 'TIMEOUT test_cmd_exit_status_probe after 250ms; process tree cleanup verified' }
    )
    foreach ($runnerCase in $runnerCases) {
        $registryRelativePath = $fixtureRoot.Substring($projectRoot.Length + 1).Replace('\', '/') + '/' + $runnerCase.Name + '.json'
        $registryAbsolutePath = Join-Path $projectRoot $registryRelativePath
        $runnerRegistry = [ordered]@{
            schema_version = 1
            compiler_contract = @{ output_directory = 'build-artifacts/tests' }
            runner = @(@{ harness = 'test_cmd_exit_status_probe'; arguments = $runnerCase.Arguments })
        }
        [System.IO.File]::WriteAllText($registryAbsolutePath,
            (($runnerRegistry | ConvertTo-Json -Depth 5) + "`n"), $utf8NoBom)
        $previousTimeout = $env:CAMERA_TWEAKS_TEST_TIMEOUT_MS
        if ($null -ne $runnerCase.Timeout) {
            $env:CAMERA_TWEAKS_TEST_TIMEOUT_MS = [string]$runnerCase.Timeout
        } else {
            Remove-Item Env:CAMERA_TWEAKS_TEST_TIMEOUT_MS -ErrorAction SilentlyContinue
        }
        try {
            $runnerResult = Invoke-TestProcessTree -FileName (Get-Command powershell.exe -ErrorAction Stop).Source `
                -ArgumentList @('-NoProfile', '-ExecutionPolicy', 'Bypass', '-File', $runnerScript,
                    '-RegistryPath', $registryRelativePath, '-OutputDirectory', $OutputDirectory) -WorkingDirectory $projectRoot `
                -TimeoutMilliseconds 30000 -NoWindow
        } finally {
            if ($null -eq $previousTimeout) { Remove-Item Env:CAMERA_TWEAKS_TEST_TIMEOUT_MS -ErrorAction SilentlyContinue }
            else { $env:CAMERA_TWEAKS_TEST_TIMEOUT_MS = $previousTimeout }
        }
        $runnerOutput = $runnerResult.Output
        if ($runnerResult.TimedOut -or $runnerResult.ExitCode -ne $runnerCase.ExpectedExit -or
            $runnerOutput -notmatch [regex]::Escape($runnerCase.ExpectedOutput)) {
            throw "$($runnerCase.Name): expected exit $($runnerCase.ExpectedExit), got $($runnerResult.ExitCode); timeout=$($runnerResult.TimedOut); cleanup=$($runnerResult.CleanupVerified). Output: $runnerOutput"
        }
        Write-Output ("status_fixture={0} exit={1} cleanup=verified PASS" -f $runnerCase.Name, $runnerResult.ExitCode)
    }

    $aggregateRegistryRelativePath = $fixtureRoot.Substring($projectRoot.Length + 1).Replace('\', '/') + '/aggregate-fail-then-pass.json'
    $aggregateRegistryAbsolutePath = Join-Path $projectRoot $aggregateRegistryRelativePath
    $aggregateRegistry = [ordered]@{
        schema_version = 1
        compiler_contract = @{ output_directory = 'build-artifacts/tests' }
        runner = @(
            @{ harness = 'test_cmd_exit_status_probe'; arguments = @('7') },
            @{ harness = 'test_cmd_exit_status_probe'; arguments = @('0') }
        )
    }
    [System.IO.File]::WriteAllText($aggregateRegistryAbsolutePath,
        (($aggregateRegistry | ConvertTo-Json -Depth 5) + "`n"), $utf8NoBom)
    $aggregateResult = Invoke-TestProcessTree -FileName (Get-Command powershell.exe -ErrorAction Stop).Source `
        -ArgumentList @('-NoProfile', '-ExecutionPolicy', 'Bypass', '-File', $runnerScript,
            '-RegistryPath', $aggregateRegistryRelativePath, '-OutputDirectory', $OutputDirectory) `
        -WorkingDirectory $projectRoot -TimeoutMilliseconds 30000 -NoWindow
    if ($aggregateResult.TimedOut -or $aggregateResult.ExitCode -ne 1 -or
        $aggregateResult.Output -notmatch '\[1/2\] test_cmd_exit_status_probe 7' -or
        $aggregateResult.Output -notmatch 'FAIL test_cmd_exit_status_probe exit=7' -or
        $aggregateResult.Output -notmatch '\[2/2\] test_cmd_exit_status_probe 0' -or
        $aggregateResult.Output -notmatch 'runner_invocations=2 passed=1 failed=1 skipped_subcases=0') {
        throw "Aggregate runner did not continue after an independent failure while preserving nonzero status. exit=$($aggregateResult.ExitCode) timeout=$($aggregateResult.TimedOut) output=$($aggregateResult.Output)"
    }
    Write-Output 'status_fixture=aggregate_runner_continues_and_reports_nonzero cleanup=verified PASS'

    $skipRegistryRelativePath = $fixtureRoot.Substring($projectRoot.Length + 1).Replace('\', '/') + '/visible-skip.json'
    $skipRegistryAbsolutePath = Join-Path $projectRoot $skipRegistryRelativePath
    $skipRegistry = [ordered]@{
        schema_version = 1
        compiler_contract = @{ output_directory = 'build-artifacts/tests' }
        runner = @(@{ harness = 'test_cmd_exit_status_probe'; arguments = @('--emit-skip') })
    }
    [System.IO.File]::WriteAllText($skipRegistryAbsolutePath,
        (($skipRegistry | ConvertTo-Json -Depth 5) + "`n"), $utf8NoBom)
    $skipResult = Invoke-TestProcessTree -FileName (Get-Command powershell.exe -ErrorAction Stop).Source `
        -ArgumentList @('-NoProfile', '-ExecutionPolicy', 'Bypass', '-File', $runnerScript,
            '-RegistryPath', $skipRegistryRelativePath, '-OutputDirectory', $OutputDirectory) `
        -WorkingDirectory $projectRoot -TimeoutMilliseconds 30000 -NoWindow
    if ($skipResult.TimedOut -or $skipResult.ExitCode -ne 0 -or
        $skipResult.Output -notmatch 'HARNESS_SUBCASE_SKIP: contract_fixture unavailable' -or
        $skipResult.Output -notmatch 'SKIP test_cmd_exit_status_probe: contract_fixture unavailable' -or
        $skipResult.Output -notmatch 'runner_invocations=1 passed=1 failed=0 skipped_subcases=1') {
        throw "Runner hid or miscounted an explicit skipped subcase. exit=$($skipResult.ExitCode) timeout=$($skipResult.TimedOut) cleanup=$($skipResult.CleanupVerified) output=$($skipResult.Output)"
    }
    Write-Output 'status_fixture=runner_reports_named_skips_in_aggregate cleanup=verified PASS'

    # A marker beyond the capture boundary must never be certified as a PASS.
    $powershellForOutput = (Get-Command powershell.exe -ErrorAction Stop).Source
    $ctestOutputRunner = Join-Path $PSScriptRoot 'ctest_harness_runner.ps1'
    foreach ($case in @(
        @{ Name = 'pass'; Arguments = @('0'); Exit = 0 },
        @{ Name = 'skip'; Arguments = @('--emit-skip'); Exit = 0 },
        @{ Name = 'truncated'; Arguments = @('--emit-truncated-skip'); Exit = 1 }
    )) {
        $caseRegistry = [ordered]@{
            schema_version = 1
            compiler_contract = @{ output_directory = 'build-artifacts/tests' }
            runner = @(@{ harness = 'test_cmd_exit_status_probe'; arguments = $case.Arguments })
        }
        $casePath = Join-Path $fixtureRoot ($case.Name + '-output.json')
        [IO.File]::WriteAllText($casePath, ($caseRegistry | ConvertTo-Json -Depth 5), $utf8NoBom)
        $relativeCasePath = $casePath.Substring($projectRoot.Length + 1).Replace('\', '/')
        $canonical = Invoke-TestProcessTree -FileName $powershellForOutput -ArgumentList @(
            '-NoProfile', '-ExecutionPolicy', 'Bypass', '-File', $runnerScript,
            '-RegistryPath', $relativeCasePath, '-OutputDirectory', $OutputDirectory
        ) -WorkingDirectory $projectRoot -TimeoutMilliseconds 15000 -NoWindow
        if ($canonical.TimedOut -or $canonical.ExitCode -ne $case.Exit -or
            ($case.Name -eq 'skip' -and $canonical.Output -notmatch 'skipped_subcases=1') -or
            ($case.Name -eq 'truncated' -and -not $canonical.OutputTruncated -and
                $canonical.Output -notmatch 'INCOMPLETE test_cmd_exit_status_probe')) {
            throw "Canonical output contract failed for $($case.Name): exit=$($canonical.ExitCode) timeout=$($canonical.TimedOut)"
        }
        foreach ($compare in @($false, $true)) {
            $argsJson = ConvertTo-Json -InputObject @($case.Arguments) -Compress
            $ctestArgs = @('-NoProfile', '-ExecutionPolicy', 'Bypass', '-File', $ctestOutputRunner,
                '-Executable', $ProbePath, '-ArgumentsJson', $argsJson, '-TimeoutMilliseconds', '15000')
            if ($compare) { $ctestArgs += '-CompareDiagnostics' }
            $wrapped = Invoke-TestProcessTree -FileName $powershellForOutput -ArgumentList $ctestArgs `
                -WorkingDirectory $projectRoot -TimeoutMilliseconds 15000 -NoWindow
            if ($wrapped.TimedOut -or (($wrapped.ExitCode -eq 0) -ne ($case.Exit -eq 0))) {
                throw "CTest output contract failed for $($case.Name) compare=$compare exit=$($wrapped.ExitCode)"
            }
            Write-Output "status_fixture=ctest_output_$($case.Name)_compare_$compare cleanup=verified PASS"
        }
        Write-Output "status_fixture=canonical_output_$($case.Name) cleanup=verified PASS"
    }

    # Exercise the actual outer containment function with the real canonical runner.
    # Redirect the outer stream to a bounded report so its tail remains inspectable.
    $orchestratorPath = Join-Path $PSScriptRoot 'test_cmd_orchestrator.ps1'
    $tokens = $null
    $parseErrors = $null
    $ast = [Management.Automation.Language.Parser]::ParseFile($orchestratorPath, [ref]$tokens, [ref]$parseErrors)
    $functions = @($ast.FindAll({
        param($node)
        $node -is [Management.Automation.Language.FunctionDefinitionAst] -and $node.Name -eq 'Invoke-ContainedStep'
    }, $true))
    if ($parseErrors.Count -ne 0 -or $functions.Count -ne 1) {
        throw 'Cannot identify the production containment function.'
    }
    $wrapperPath = Join-Path $fixtureRoot 'contained-step.ps1'
    $wrapperHeader = @'
param([string] $FixturePath)
$ErrorActionPreference = 'Stop'
$fixture = Get-Content -LiteralPath $FixturePath -Raw | ConvertFrom-Json
$projectRoot = $fixture.Root
Import-Module (Join-Path $projectRoot 'tests/runner/process_tree_supervisor.psm1') -Force
'@
    $wrapperFooter = @'
Invoke-ContainedStep -Name $fixture.Name -Executable $fixture.Executable -Arguments @($fixture.Arguments) -TimeoutMilliseconds $fixture.Timeout
Write-Output 'FULL_COMPLETION'
'@
    [IO.File]::WriteAllText($wrapperPath, $wrapperHeader + [Environment]::NewLine +
        $functions[0].Extent.Text + [Environment]::NewLine + $wrapperFooter, $utf8NoBom)

    $marker = Join-Path $fixtureRoot 'after-skip.pid'
    $outerCases = @(
        @{ Name = 'short-pass'; Entries = @(@{ harness = 'test_cmd_exit_status_probe'; arguments = @('0') }); Exit = 0 },
        @{ Name = 'short-skip'; Entries = @(@{ harness = 'test_cmd_exit_status_probe'; arguments = @('--emit-skip') }); Exit = 0 },
        @{ Name = 'aggregate'; Entries = @(
            @{ harness = 'test_cmd_exit_status_probe'; arguments = @('--emit-bulk') },
            @{ harness = 'test_cmd_exit_status_probe'; arguments = @('--emit-bulk') },
            @{ harness = 'test_cmd_exit_status_probe'; arguments = @('--emit-skip') },
            @{ harness = 'test_cmd_exit_status_probe'; arguments = @('--mark-file', $marker) }
        ); Exit = 1 },
        @{ Name = 'nonzero'; Direct = '--emit-oversized-fail'; Exit = 7 },
        @{ Name = 'timeout'; Direct = '--emit-oversized-sleep'; Exit = 124 }
    )
    foreach ($outerCase in $outerCases) {
        $configPath = Join-Path $fixtureRoot ($outerCase.Name + '-step.json')
        $reportPath = Join-Path $fixtureRoot ($outerCase.Name + '-report.txt')
        if ($outerCase.Direct) {
            $stepExecutable = $ProbePath
            $stepArguments = @($outerCase.Direct)
            $stepTimeout = 5000
        } else {
            $registryPath = Join-Path $fixtureRoot ($outerCase.Name + '-registry.json')
            $fixtureRegistry = @{
                schema_version = 1
                compiler_contract = @{ output_directory = 'build-artifacts/tests' }
                runner = $outerCase.Entries
            }
            [IO.File]::WriteAllText($registryPath, ($fixtureRegistry | ConvertTo-Json -Depth 8), $utf8NoBom)
            $relativeRegistry = $registryPath.Substring($projectRoot.Length + 1).Replace('\', '/')
            $stepExecutable = $powershellForOutput
            $stepArguments = @('-NoProfile', '-ExecutionPolicy', 'Bypass', '-File', $runnerScript,
                '-RegistryPath', $relativeRegistry, '-OutputDirectory', $OutputDirectory)
            $stepTimeout = 15000
        }
        $fixture = @{
            Root = $projectRoot; Name = $outerCase.Name; Executable = $stepExecutable
            Arguments = $stepArguments; Timeout = $stepTimeout
        }
        [IO.File]::WriteAllText($configPath, ($fixture | ConvertTo-Json -Depth 8), $utf8NoBom)
        $command = '/d /s /c ""{0}" -NoProfile -ExecutionPolicy Bypass -File "{1}" -FixturePath "{2}" > "{3}" 2>&1"' -f $powershellForOutput, $wrapperPath, $configPath, $reportPath
        $outer = Invoke-TestCommandProcess -FileName $env:ComSpec -RawArguments $command -WorkingDirectory $projectRoot -TimeoutMilliseconds 25000 -NoWindow
        if ($outer.TimedOut -or $outer.ExitCode -ne $outerCase.Exit -or -not $outer.CleanupVerified) {
            throw "Outer containment $($outerCase.Name): exit=$($outer.ExitCode) timeout=$($outer.TimedOut) cleanup=$($outer.CleanupVerified)"
        }
        $report = [IO.File]::ReadAllText($reportPath)
        if ($outerCase.Name -in @('aggregate', 'nonzero', 'timeout')) {
            if ($report -notmatch 'INCOMPLETE: output capped' -or
                $report -match '\] PASS; process-tree cleanup verified|FULL_COMPLETION') {
                throw "Outer containment $($outerCase.Name) reported an incomplete step as PASS."
            }
        } elseif ($report -notmatch '\] PASS; process-tree cleanup verified' -or
            $report -notmatch 'FULL_COMPLETION') {
            throw "Outer containment $($outerCase.Name) did not report completion."
        }
        if ($outerCase.Name -eq 'short-skip' -and $report -notmatch 'skipped_subcases=1') {
            throw 'Outer containment lost the short named SKIP.'
        }
        if ($outerCase.Name -eq 'aggregate' -and -not (Test-Path -LiteralPath $marker -PathType Leaf)) {
            throw 'The independent entry after the late SKIP did not execute.'
        }
        if ($outerCase.Name -eq 'nonzero' -and $report -notmatch 'FAIL: exit code 7') {
            throw 'Outer containment lost the actual nonzero exit.'
        }
        if ($outerCase.Name -eq 'timeout' -and $report -notmatch 'FAIL: timed out') {
            throw 'Outer containment lost the timeout.'
        }
        Write-Output "status_fixture=outer_$($outerCase.Name) exit=$($outer.ExitCode) cleanup=verified PASS"
    }

    $treeMarkers = 1..3 | ForEach-Object { Join-Path $fixtureRoot ("descendant-$_.pid") }
    $treeTimeout = Invoke-TestProcessTree -FileName $ProbePath `
        -ArgumentList (@('--spawn-descendants') + $treeMarkers) -WorkingDirectory $fixtureRoot `
        -TimeoutMilliseconds 1500 -CleanupTimeoutMilliseconds 5000 -NoWindow
    if (-not $treeTimeout.TimedOut -or -not $treeTimeout.CleanupVerified) {
        throw "Parent/child/grandchild timeout was not reported with verified cleanup. timeout=$($treeTimeout.TimedOut) cleanup=$($treeTimeout.CleanupVerified)"
    }
    Assert-ProcessMarkersStopped -MarkerPaths $treeMarkers
    Write-Output 'status_fixture=parent_child_grandchild_timeout cleanup=verified PASS'

    $orphanMarkers = 4..6 | ForEach-Object { Join-Path $fixtureRoot ("orphan-descendant-$_.pid") }
    $orphanResult = Invoke-TestProcessTree -FileName $ProbePath `
        -ArgumentList (@('--spawn-orphans') + $orphanMarkers) -WorkingDirectory $fixtureRoot `
        -TimeoutMilliseconds 10000 -CleanupTimeoutMilliseconds 5000 -NoWindow
    if (-not $orphanResult.TimedOut -or -not $orphanResult.DescendantsOutlivedRoot -or
        -not $orphanResult.CleanupVerified) {
        throw "Root-exit descendant containment was not reported correctly. timeout=$($orphanResult.TimedOut) orphan=$($orphanResult.DescendantsOutlivedRoot) cleanup=$($orphanResult.CleanupVerified)"
    }
    Assert-ProcessMarkersStopped -MarkerPaths $orphanMarkers
    Write-Output 'status_fixture=root_exit_with_descendants cleanup=verified PASS'

    $expectedHelperMarkers = 7..9 | ForEach-Object { Join-Path $fixtureRoot ("expected-helper-$_.pid") }
    $expectedHelperResult = Invoke-TestProcessTree -FileName $ProbePath `
        -ArgumentList (@('--spawn-orphans') + $expectedHelperMarkers) -WorkingDirectory $fixtureRoot `
        -TimeoutMilliseconds 10000 -CleanupTimeoutMilliseconds 5000 -NoWindow `
        -ExpectedResidualProcessNames @([IO.Path]::GetFileName($ProbePath), 'conhost.exe')
    if ($expectedHelperResult.TimedOut -or $expectedHelperResult.ExitCode -ne 0 -or
        -not $expectedHelperResult.ExpectedDescendantsCleaned -or
        -not $expectedHelperResult.CleanupVerified) {
        throw "Explicit expected-helper cleanup was not distinguished from a test leak. exit=$($expectedHelperResult.ExitCode) timeout=$($expectedHelperResult.TimedOut) expectedCleanup=$($expectedHelperResult.ExpectedDescendantsCleaned) cleanup=$($expectedHelperResult.CleanupVerified) processes=$($expectedHelperResult.RemainingProcesses)"
    }
    Assert-ProcessMarkersStopped -MarkerPaths $expectedHelperMarkers
    Write-Output 'status_fixture=explicit_expected_helper_cleanup cleanup=verified PASS'

    $cancelMarker = Join-Path $fixtureRoot 'owner-cancel-descendant.pid'
    $cancelResult = Invoke-TestProcessTree -FileName $ProbePath `
        -ArgumentList @('--job-close-descendant', $cancelMarker) -WorkingDirectory $fixtureRoot `
        -TimeoutMilliseconds 10000 -CleanupTimeoutMilliseconds 5000 -NoWindow
    if ($cancelResult.TimedOut -or $cancelResult.ExitCode -ne 0 -or -not $cancelResult.CleanupVerified) {
        throw "Owner cancellation did not terminate its owned descendant. exit=$($cancelResult.ExitCode) timeout=$($cancelResult.TimedOut) cleanup=$($cancelResult.CleanupVerified) output=$($cancelResult.Output)"
    }
    Assert-ProcessMarkersStopped -MarkerPaths @($cancelMarker)
    Write-Output 'status_fixture=owner_job_close_cancellation cleanup=verified PASS'

    $ctestRunner = Join-Path $PSScriptRoot 'ctest_harness_runner.ps1'
    $powershell = (Get-Process -Id $PID).Path
    foreach ($status in @(0, 37, -1073741819)) {
        $wrapped = Invoke-TestProcessTree -FileName $powershell -ArgumentList @(
            '-NoProfile', '-ExecutionPolicy', 'Bypass', '-File', $ctestRunner,
            '-Executable', $ProbePath, '-ArgumentsJson', ('["' + $status + '"]')) `
            -WorkingDirectory $fixtureRoot -TimeoutMilliseconds 15000 -NoWindow
        if ($wrapped.TimedOut -or -not $wrapped.CleanupVerified -or
            $wrapped.ExitCode -ne $status) {
            throw "CTest wrapper status propagation failed: expected=$status actual=$($wrapped.ExitCode) $($wrapped.Output)"
        }
    }
    $ctestMarkers = 10..12 | ForEach-Object { Join-Path $fixtureRoot ("ctest-$_.pid") }
    $ctestArguments = ConvertTo-Json -InputObject (@('--spawn-descendants') + $ctestMarkers) -Compress
    $wrappedTimeout = Invoke-TestProcessTree -FileName $powershell -ArgumentList @(
        '-NoProfile', '-ExecutionPolicy', 'Bypass', '-File', $ctestRunner,
        '-Executable', $ProbePath, '-ArgumentsJson', $ctestArguments,
        '-TimeoutMilliseconds', '1500') -WorkingDirectory $fixtureRoot `
        -TimeoutMilliseconds 15000 -NoWindow
    if ($wrappedTimeout.TimedOut -or -not $wrappedTimeout.CleanupVerified -or
        $wrappedTimeout.ExitCode -ne 124) {
        throw "CTest wrapper timeout/cleanup failed: $($wrappedTimeout.Output)"
    }
    Assert-ProcessMarkersStopped -MarkerPaths $ctestMarkers
    Write-Output 'status_fixture=ctest_wrapper_nonzero_and_descendant_timeout cleanup=verified PASS'
}
finally {
    Remove-Item -LiteralPath $fixtureRoot -Recurse -Force -ErrorAction SilentlyContinue
}

exit 0
