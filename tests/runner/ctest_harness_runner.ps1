param(
    [Parameter(Mandatory = $true)][string] $Executable,
    [string] $ArgumentsJson = '[]',
    [switch] $IsolatedStartupFault,
    [switch] $CompareDiagnostics,
    [ValidateRange(100, 600000)][int] $TimeoutMilliseconds = 300000
)

$ErrorActionPreference = 'Stop'
Import-Module (Join-Path $PSScriptRoot 'process_tree_supervisor.psm1') -Force
$arguments = [string[]](ConvertFrom-Json -InputObject $ArgumentsJson)
$root = [IO.Path]::GetFullPath((Join-Path $PSScriptRoot '../..'))
if ($CompareDiagnostics) {
    $outputs = foreach ($mode in @('off', 'on')) {
        $run = Invoke-TestProcessTree -FileName $Executable -ArgumentList ($arguments + $mode) `
            -WorkingDirectory $root -TimeoutMilliseconds $TimeoutMilliseconds -NoWindow
        if ($run.OutputTruncated) {
            throw "Production check incomplete with Diagnostics ${mode}: output exceeded capture limit."
        }
        if ($run.ExitCode -ne 0 -or $run.TimedOut) {
            throw "Production check failed with Diagnostics ${mode}: $($run.Output)"
        }
        $run.Output.Trim()
    }
    if ($outputs.Count -ne 2 -or $outputs[0] -cne $outputs[1]) {
        throw "Production outputs differ: OFF=$($outputs[0]); ON=$($outputs[1])"
    }
    Write-Output "Production OFF/ON equivalent: $($outputs[0])"
    exit 0
}
$scratch = $null
$launched = $false
try {
    if ($IsolatedStartupFault) {
        $parent = Join-Path (Split-Path -Parent $Executable) 'temp'
        $scratch = Join-Path $parent ('startup-fault-' + [guid]::NewGuid().ToString('N'))
        New-Item -ItemType Directory -Path $scratch | Out-Null
        $copy = Join-Path $scratch 'cutover.exe'
        Copy-Item -LiteralPath $Executable -Destination $copy
        $Executable = $copy
        $diagnostics = if ($arguments[0] -eq 'fault-optional-writer-hook') { 'true' } else { 'false' }
        @('[Overlay]', 'Enabled=false', '[Diagnostics]', "Enabled=$diagnostics") |
            Set-Content -LiteralPath (Join-Path $scratch 'STALKER2CameraTweaks.ini') -Encoding Ascii
        if ($arguments[0] -eq 'fault-log-open') {
            New-Item -ItemType Directory -Path (Join-Path $scratch 'STALKER2CameraTweaks.log') | Out-Null
        }
    }
    $launched = $true
    $result = Invoke-TestProcessTree -FileName $Executable -ArgumentList $arguments `
        -WorkingDirectory $root -TimeoutMilliseconds $TimeoutMilliseconds -StreamOutput
} finally {
    if ($scratch -and (Test-Path -LiteralPath $scratch) -and (!$launched -or $result.CleanupVerified)) {
        $resolved = (Resolve-Path -LiteralPath $scratch).ProviderPath
        $expectedParent = (Resolve-Path -LiteralPath $parent).ProviderPath
        if ((Split-Path -Parent $resolved) -eq $expectedParent -and
            (Split-Path -Leaf $resolved) -match '^startup-fault-[0-9a-f]{32}$') {
            Remove-Item -LiteralPath $resolved -Recurse -Force
        }
    }
}
if (-not $result.CleanupVerified) { throw 'CTest harness cleanup is unverified.' }
if ($result.OutputTruncated) { Write-Output 'CTest harness output capped at 1 MiB.' }
Write-Output ("CTest containment: exit={0} timeout={1} cleanup=verified" -f `
    $result.ExitCode, $result.TimedOut)
if ($result.TimedOut) { exit 124 }
if ($result.ExitCode -ne 0) { exit $result.ExitCode }
if ($result.OutputTruncated) { exit 1 }
exit 0
