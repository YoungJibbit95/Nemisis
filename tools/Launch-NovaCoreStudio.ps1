#Requires -Version 5.1
[CmdletBinding()]
param(
    [string]$EngineRepository = "../Novacore-Engine",
    [string]$Map = "",
    [string]$SaveAs = "",
    [string]$Keymap = "",
    [string]$StudioLayout = "",
    [ValidateSet("world","diagnostics","character","animation","content")][string]$Workspace = "world",
    [string]$GameRef = "main",
    [string]$CandidateRef = "",
    [switch]$NoUpdate,
    [switch]$ValidateOnly,
    [switch]$BuildOnly,
    [switch]$TestOnly,
    [switch]$FullValidation
)
$ErrorActionPreference = "Stop"
Set-StrictMode -Version Latest
function Read-Git {
    param([string]$Root,[string[]]$Arguments)
    $result = & git -C $Root @Arguments
    if ($LASTEXITCODE -ne 0) { throw "git failed: $($Arguments -join ' ') in $Root" }
    return (($result | Out-String).Trim())
}
function Absolute {
    param([string]$Root,[string]$Value)
    if (-not $Value) { return "" }
    if ([IO.Path]::IsPathRooted($Value)) { return [IO.Path]::GetFullPath($Value) }
    return [IO.Path]::GetFullPath((Join-Path $Root $Value))
}
if (@($ValidateOnly,$BuildOnly,$TestOnly | Where-Object { $_ }).Count -gt 1) {
    throw "Choose only one of ValidateOnly, BuildOnly or TestOnly."
}
$root = (Resolve-Path -LiteralPath (Join-Path $PSScriptRoot "..")).Path
$null = Get-Command git -ErrorAction Stop
if ($GameRef -cne "main" -and $GameRef -cnotmatch '^editor/[A-Za-z0-9][A-Za-z0-9/_-]*$') {
    throw "GameRef must be main or an explicit editor/ branch."
}
if ($GameRef -cne "main" -or $CandidateRef) { Write-Warning "Explicit candidate evaluation; not a production release." }
$ref = "refs/remotes/origin/$GameRef"
if (-not $NoUpdate) {
    $null = Read-Git $root @("fetch","--no-tags","origin","refs/heads/${GameRef}:${ref}")
}
$sha = Read-Git $root @("rev-parse","--verify",$ref)
if ($sha -cnotmatch '^[0-9a-f]{40}$') { throw "Invalid cached game revision." }
if ($NoUpdate) { Write-Warning "Offline source mode: cached Nemisis $sha; freshness not checked." }
$cache = Join-Path $root "build/studio-source"
$checkout = Join-Path $cache ("g" + $sha.Substring(0,12))
if (-not (Test-Path -LiteralPath $checkout)) {
    $null = New-Item -ItemType Directory -Path $cache -Force
    $null = Read-Git $root @("worktree","add","--detach",$checkout,$sha)
}
if ((Resolve-Path -LiteralPath (Read-Git $checkout @("rev-parse","--show-toplevel"))).Path -ne (Resolve-Path -LiteralPath $checkout).Path -or
    (Read-Git $checkout @("rev-parse","HEAD")) -cne $sha -or
    (Read-Git $checkout @("status","--porcelain","--untracked-files=normal"))) {
    throw "Isolated Nemisis worktree identity/cleanliness failed. No checkout was changed."
}
$launcher = Join-Path $PSScriptRoot "Launch-WorldEditor.ps1"
$personal = Join-Path $root "build/studio-personal"
if (-not $StudioLayout) {
    if (-not (Test-Path -LiteralPath $personal)) { $null = New-Item -ItemType Directory -Path $personal -Force }
    $StudioLayout = Join-Path $personal "studio.ini"
}
$settings = @{
    EngineRepository=(Absolute $root $EngineRepository); GameCheckout=$checkout; ExpectedGameRevision=$sha
    StudioUi=$true; StudioLayout=(Absolute $root $StudioLayout); Workspace=$Workspace
    CandidateRef=$CandidateRef; NoUpdate=[bool]$NoUpdate; ValidateOnly=[bool]$ValidateOnly
    BuildOnly=[bool]$BuildOnly; TestOnly=[bool]$TestOnly
    ValidationTier=$(if ($FullValidation) { "Full" } else { "Smoke" })
}
if ($Map) {
    $settings.Map = Absolute $root $Map
} else {
    $sample = Join-Path $checkout "configs/maps/nysa-sample-bay.world.json"
    if (Test-Path -LiteralPath $sample -PathType Leaf) { $settings.Map = $sample }
}
if ($SaveAs) { $settings.SaveAs = Absolute $root $SaveAs }
if ($Keymap) { $settings.Keymap = Absolute $root $Keymap }
& $launcher @settings
