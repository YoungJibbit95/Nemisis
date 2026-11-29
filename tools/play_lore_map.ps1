[CmdletBinding()]
param(
    [ValidateSet('helion','kairon','orison','nysa','khepra','boreas','umbra')]
    [string]$Map = 'helion',
    [ValidateSet('day','night')]
    [string]$Time = 'day',
    [string]$GameExecutable,
    [switch]$A1FieldKit
)
$ErrorActionPreference = 'Stop'
$project = (Resolve-Path (Join-Path $PSScriptRoot '..')).Path
if ($GameExecutable) {
    $exe = (Resolve-Path -LiteralPath $GameExecutable).Path
} else {
    $candidates = @(
        'build/playtest-vulkan/nemisis_game.exe',
        'cmake-build-dev-vulkan/nemisis_game.exe',
        'build/windows-msvc-debug/Debug/nemisis_game.exe'
    )
    $exe = $candidates | ForEach-Object { Join-Path $project $_ } |
        Where-Object { Test-Path -LiteralPath $_ -PathType Leaf } | Select-Object -First 1
    if (-not $exe) { throw 'Spiel zuerst mit Vulkan-Unterstützung bauen oder -GameExecutable angeben.' }
}
$gameArgs = @("--map=$Map", "--time=$Time")
$workingDirectory = $project
if ($A1FieldKit) {
    $gameArgs += '--a1-field-kit'
    $stagedDirectory = Split-Path -Parent $exe
    if (Test-Path -LiteralPath (Join-Path $stagedDirectory 'configs/assets/nemisis_assets.json')) {
        $workingDirectory = $stagedDirectory
    }
}
Push-Location $workingDirectory
try {
    & $exe @gameArgs
    $result = $LASTEXITCODE
} finally {
    Pop-Location
}
exit $result

