#Requires -Version 5.1
[CmdletBinding()]
param(
    [string]$EngineRepository = "",
    [string]$EngineCheckout = "",
    [string]$Map = "configs/maps/editor-room.world.json",
    [string]$SaveAs = "",
    [string]$Keymap = "",
    [switch]$StudioUi,
    [string]$StudioLayout = "",
    [string]$CandidateRef = "",
    [switch]$ValidateOnly,
    [switch]$BuildOnly,
    [string]$GameCheckout = "",
    [string]$ExpectedGameRevision = "",
    [switch]$NoUpdate,
    [switch]$TestOnly,
    [ValidateSet("None","Smoke","Full")][string]$ValidationTier = "None",
    [ValidateSet("world","diagnostics","character","animation","content")][string]$Workspace = "world"
)

$ErrorActionPreference = "Stop"
Set-StrictMode -Version Latest

function Invoke-Checked {
    param([string]$Program, [string[]]$Arguments)
    & $Program @Arguments
    if ($LASTEXITCODE -ne 0) {
        throw "$Program failed with exit code $LASTEXITCODE"
    }
}
function Read-Git {
    param([string]$Root, [string[]]$Arguments)
    $result = & git -C $Root @Arguments
    if ($LASTEXITCODE -ne 0) {
        throw "git failed in $Root (exit $LASTEXITCODE)"
    }
    return (($result | Out-String).Trim())
}
function Resolve-ProjectPath {
    param([string]$Root, [string]$Value)
    if ([IO.Path]::IsPathRooted($Value)) {
        return [IO.Path]::GetFullPath($Value)
    }
    return [IO.Path]::GetFullPath((Join-Path $Root $Value))
}
function Assert-PinnedCheckout {
    param([string]$Root, [string]$Revision)
    $actualRoot = Read-Git $Root @("rev-parse", "--show-toplevel")
    if ((Resolve-Path -LiteralPath $actualRoot).Path -ne (Resolve-Path -LiteralPath $Root).Path) {
        throw "EngineCheckout must be the root of a real NovaCore Git checkout."
    }
    if ((Read-Git $Root @("rev-parse", "HEAD")) -cne $Revision) {
        throw "Engine checkout does not match the exact game pin $Revision. No checkout was changed."
    }
    if (Read-Git $Root @("status", "--porcelain", "--untracked-files=normal")) {
        throw "Engine checkout has local changes. Use the isolated pinned worktree instead."
    }
    if (-not (Test-Path -LiteralPath (Join-Path $Root "tools/world_editor/main.cpp") -PathType Leaf)) {
        throw "Pinned engine does not contain the native World Editor."
    }
}

$null = Get-Command git -ErrorAction Stop
$gameRoot = (Resolve-Path -LiteralPath (Join-Path $PSScriptRoot "..")).Path
if ($GameCheckout) {
    $gameRoot = (Resolve-Path -LiteralPath $GameCheckout).Path
    if ((Resolve-Path -LiteralPath (Read-Git $gameRoot @("rev-parse","--show-toplevel"))).Path -ne $gameRoot) {
        throw "GameCheckout must be the root of a Git worktree."
    }
    if (Read-Git $gameRoot @("status","--porcelain","--untracked-files=normal")) {
        throw "Isolated Nemisis worktree has local changes. Refusing to modify or build it."
    }
}
$gameRevision = Read-Git $gameRoot @("rev-parse", "HEAD")
if ($ExpectedGameRevision -and $gameRevision -cne $ExpectedGameRevision) {
    throw "Nemisis worktree revision changed; refusing stale build identity."
}
if ($TestOnly -and ($BuildOnly -or $ValidateOnly -or $ValidationTier -eq "None")) {
    throw "TestOnly requires a validation tier and cannot be combined with BuildOnly or ValidateOnly."
}
if ($Workspace -ne "world" -and -not $StudioUi) { throw "Workspace requires StudioUi." }
$pin = (Get-Content -LiteralPath (Join-Path $gameRoot "cmake/novacore-revision.txt") -Raw).Trim()
$uiPin = (Get-Content -LiteralPath (Join-Path $gameRoot "cmake/novacore-ui-revision.txt") -Raw).Trim()
if ($pin -cnotmatch '^[0-9a-f]{40}$' -or $pin -cne $uiPin) {
    throw "Both NovaCore engine pins must be the same full lowercase commit SHA."
}
if ($gameRevision -cnotmatch '^[0-9a-f]{40}$') {
    throw "Could not resolve the exact Nemisis checkout."
}
$mapPath = Resolve-ProjectPath $gameRoot $Map
if (-not (Test-Path -LiteralPath $mapPath -PathType Leaf)) {
    throw "Map does not exist: $mapPath"
}
$catalog = Join-Path $gameRoot "configs/assets/nemisis_assets.json"
if (-not (Test-Path -LiteralPath $catalog -PathType Leaf)) {
    throw "Nemisis asset catalog is missing: $catalog"
}
$savePath = ""
if ($SaveAs) {
    $savePath = Resolve-ProjectPath $gameRoot $SaveAs
    if (-not (Test-Path -LiteralPath (Split-Path -Parent $savePath) -PathType Container)) {
        throw "Save As parent directory does not exist."
    }
}

$keymapPath = ""
if ($Keymap) {
    $keymapPath = Resolve-ProjectPath $gameRoot $Keymap
    if (-not (Test-Path -LiteralPath $keymapPath -PathType Leaf)) {
        throw "Editor keymap does not exist: $keymapPath"
    }
}

$studioLayoutPath = ""
if ($StudioLayout) {
    if (-not $StudioUi) { throw "StudioLayout requires StudioUi." }
    $studioLayoutPath = Resolve-ProjectPath $gameRoot $StudioLayout
    if ([IO.Path]::GetExtension($studioLayoutPath) -cne ".ini" -or
        -not (Test-Path -LiteralPath (Split-Path -Parent $studioLayoutPath) -PathType Container)) {
        throw "StudioLayout requires an explicit .ini file in an existing directory."
    }
}
$localRoot = Join-Path $gameRoot "build/world-editor-local"
$engineRoot = ""
if ($EngineCheckout) {
    $engineRoot = Resolve-ProjectPath $gameRoot $EngineCheckout
    Assert-PinnedCheckout $engineRoot $pin
    $engineRepo = $engineRoot
} else {
    if (-not $EngineRepository) { $EngineRepository = "../Novacore-Engine" }
    $engineRepo = (Resolve-Path -LiteralPath (Resolve-ProjectPath $gameRoot $EngineRepository)).Path
    $engineRoot = Join-Path $localRoot ("e" + $pin.Substring(0,12))
}

# The release path accepts only a pin reachable from the actual remote main.
# A separate explicit developer opt-in permits a named validation branch.
# Fetch writes Git metadata only; never check out, reset or stash user files.
$remoteRef = "refs/heads/main"
if ($CandidateRef) {
    if ($CandidateRef -cnotmatch '^editor/[A-Za-z0-9][A-Za-z0-9/_-]*$') {
        throw "CandidateRef must be an explicit editor/ branch name."
    }
    $remoteRef = "refs/heads/$CandidateRef"
    Write-Warning "Using an UNMERGED development candidate, not an integrated release."
}
$cachedRef = "refs/remotes/origin/" + $remoteRef.Substring("refs/heads/".Length)
if ($NoUpdate) {
    $reachable = Read-Git $engineRepo @("rev-parse", "--verify", $cachedRef)
    Write-Warning "Offline source mode: cached engine $reachable; freshness not checked."
} else {
    Invoke-Checked git @("-C", $engineRepo, "fetch", "--no-tags", "origin", "${remoteRef}:${cachedRef}")
    $reachable = Read-Git $engineRepo @("rev-parse", "--verify", $cachedRef)
}
& git -C $engineRepo merge-base --is-ancestor $pin $reachable
if ($LASTEXITCODE -ne 0) {
    throw "Game pin $pin is not reachable from the requested remote revision $remoteRef. No local files were overwritten."
}
if (-not $EngineCheckout) {
    if (-not (Test-Path -LiteralPath $engineRoot)) {
        $null = New-Item -ItemType Directory -Path $localRoot -Force
        Invoke-Checked git @("-C", $engineRepo, "worktree", "add", "--detach", $engineRoot, $pin)
    }
    Assert-PinnedCheckout $engineRoot $pin
}

if (Read-Git $gameRoot @("status", "--porcelain", "--untracked-files=no")) {
    Write-Warning "Nemisis has tracked local changes. This local build includes those changes; its HEAD alone is not a clean-release identity."
}
Write-Host "Nemisis: $gameRevision"
Write-Host "NovaCore: $pin (reachable from $remoteRef)"
Write-Host "Selected engine ref: $reachable"
if ($pin -cne $reachable) {
    Write-Host "Newer engine ref exists; using the exact game pin. Newer compatibility is not inferred."
}
Write-Host "Engine checkout: $engineRoot"
Write-Host "Map: $mapPath"
if ($keymapPath) { Write-Host "Editor keymap: $keymapPath" }
if ($StudioUi) { Write-Host "Studio UI: opt-in docking candidate" }
if ($studioLayoutPath) { Write-Host "Studio layout: $studioLayoutPath" }
if ($ValidateOnly) { return }

$null = Get-Command cmake -ErrorAction Stop
# Short directory keys avoid unnecessary Windows path-length pressure;
# the identity file prevents accidental reuse even if short keys collide.
$managed = [bool]($GameCheckout -or $ValidationTier -ne "None")
$buildKey = "g" + $gameRevision.Substring(0,12) + "-e" + $pin.Substring(0,12)
if ($managed) {
    # MSBuild and dependency builds append their own tracking directories.
    # Keep writable build outputs outside the nested immutable source trees.
    $buildBase = Join-Path (Split-Path -Parent $PSScriptRoot) "build/s"
    $variant = if ($StudioUi) { "ui" } else { "base" }
    $buildRoot = Join-Path $buildBase ("$buildKey-$variant-vs17d")
} else {
    $buildRoot = Join-Path $localRoot $buildKey
    if ($StudioUi) { $buildRoot += "-studio" }
}
$identityPath = Join-Path $buildRoot "world-editor-revisions.txt"
if (Test-Path -LiteralPath $buildRoot) {
    if (-not (Test-Path -LiteralPath $identityPath -PathType Leaf)) {
        throw "Existing isolated build directory has no verified revision identity; refusing reuse."
    }
    $identity = @(Get-Content -LiteralPath $identityPath)
    if ($identity.Count -ne 2 -or $identity[0] -cne $gameRevision -or $identity[1] -cne $pin) {
        throw "Existing isolated build directory belongs to different revisions."
    }
} else {
    $null = New-Item -ItemType Directory -Path $buildRoot -Force
    Set-Content -LiteralPath $identityPath -Value @($gameRevision,$pin) -Encoding ascii
}
# Never launch an old executable after a failed configure/build.
$imgui = if ($StudioUi) { "ON" } else { "OFF" }
$gameExe = Join-Path $buildRoot "Debug/nemisis_game.exe"
$editorExe = Join-Path $buildRoot "Novacore-Engine/Debug/novacore_world_editor.exe"
$authoredTest = Join-Path $buildRoot "Debug/nemisis_authored_world_tests.exe"
$stamp = Join-Path $buildRoot "studio-build-success.json"
$targets = @("nemisis_game","novacore_world_editor")
$required = @($gameExe,$editorExe)
if ($ValidationTier -eq "Full") { $targets += "nemisis_authored_world_tests"; $required += $authoredTest }
if ($TestOnly) {
    if (Read-Git $gameRoot @("status","--porcelain","--untracked-files=normal")) {
        throw "TestOnly requires a clean source checkout."
    }
    if (-not (Test-Path -LiteralPath $stamp -PathType Leaf)) { throw "No successful build stamp; run BuildOnly first." }
    $identity = Get-Content -LiteralPath $stamp -Raw | ConvertFrom-Json
    if ($identity.game -cne $gameRevision -or $identity.engine -cne $pin -or $identity.configuration -cne "MSVC2022-x64-Debug") {
        throw "Build stamp revision/configuration mismatch."
    }
    foreach ($exe in $required) {
        $record = @($identity.executables | Where-Object { $_.path -ceq $exe })
        if ($record.Count -ne 1 -or -not (Test-Path -LiteralPath $exe -PathType Leaf) -or
            $record[0].sha256 -cne (Get-FileHash -LiteralPath $exe -Algorithm SHA256).Hash) {
            throw "Build stamp executable missing or changed: $exe"
        }
    }
} else {
    if (Test-Path -LiteralPath $stamp) { Remove-Item -LiteralPath $stamp -Force }
    $configure = @("-S", $gameRoot, "-B", $buildRoot, "-G", "Visual Studio 17 2022", "-A", "x64",
        "-DNOVACORE_ENGINE_ROOT=$engineRoot", "-DNOVACORE_ENABLE_SDL3=ON", "-DNOVACORE_ENABLE_VULKAN=ON",
        "-DNOVACORE_BUILD_WORLD_EDITOR=ON", "-DNOVACORE_REQUIRE_EDITOR_NATIVE=ON", "-DNEMISIS_COPY_RUNTIME_DATA=OFF", "-DNOVACORE_EDITOR_IMGUI=$imgui")
    if ($managed) {
        if ($NoUpdate -and -not (Test-Path -LiteralPath (Join-Path $buildRoot "CMakeCache.txt"))) {
            throw "Offline build requires an existing configured dependency cache."
        }
        $disconnected = if ($NoUpdate) { "ON" } else { "OFF" }
        $configure += "-DFETCHCONTENT_FULLY_DISCONNECTED=$disconnected"
        # With CMake 3.30+, fetch directly. Nested MSBuild strips empty Git
        # configuration values from the inherited environment on Windows.
        $configure += "-DCMAKE_POLICY_DEFAULT_CMP0168=NEW"
    }
    Invoke-Checked cmake $configure
    Invoke-Checked cmake (@("--build",$buildRoot,"--config","Debug","--target") + $targets)
    foreach ($exe in $required) {
        if (-not (Test-Path -LiteralPath $exe -PathType Leaf)) { throw "Expected executable missing: $exe" }
    }
    if ($managed) {
        $records = @(foreach ($exe in $required) { @{ path=$exe; sha256=(Get-FileHash -LiteralPath $exe -Algorithm SHA256).Hash } })
        @{ game=$gameRevision; engine=$pin; configuration="MSVC2022-x64-Debug"; executables=$records } |
            ConvertTo-Json -Depth 4 | Set-Content -LiteralPath $stamp -Encoding UTF8
    }
}
Write-Host "Game: $gameExe"
Write-Host "Editor: $editorExe"
if ($BuildOnly) { return }
if ($ValidationTier -ne "None") {
    if (-not $StudioUi) { throw "Studio validation requires StudioUi." }
    $runner = Join-Path $gameRoot "tools/studio/Run-StudioValidation.py"
    if (-not (Test-Path -LiteralPath $runner -PathType Leaf)) { throw "Selected game revision has no Studio validation runner." }
    $null = Get-Command python -ErrorAction Stop
    $validationArgs = @($runner,"--tier",$ValidationTier.ToLowerInvariant(),"--editor",$editorExe,"--game",$gameExe,
        "--project-root",$gameRoot,"--map",$mapPath,"--game-sha",$gameRevision,"--engine-sha",$pin,
        "--configuration","MSVC2022-x64-Debug","--output",(Join-Path $buildRoot "studio-validation"))
    if ($ValidationTier -eq "Full") { $validationArgs += @("--authored-test",$authoredTest) }
    Invoke-Checked python $validationArgs
}
if ($TestOnly) { return }

# Only an explicit SaveAs authorizes overwriting an existing document. Opening
# the example does not implicitly authorize writing back to it.
$launchArguments = @("--map", $mapPath, "--game", $gameExe)
if ($savePath) { $launchArguments += @("--save-as", $savePath) }
if ($keymapPath) { $launchArguments += @("--keymap", $keymapPath) }
if ($StudioUi) { $launchArguments += @("--studio-ui", "--project-root", $gameRoot, "--asset-manifest", $catalog) }
if ($studioLayoutPath) { $launchArguments += @("--studio-layout", $studioLayoutPath) }
if ($StudioUi -and $managed) {
    $help = & $editorExe --help
    if ($LASTEXITCODE -ne 0) { throw "Editor capability query failed." }
    $helpText = $help | Out-String
    if ($Workspace -ne "world") {
        if (-not $helpText.Contains("--workspace")) { throw "Selected engine has no workspace selection API." }
        $launchArguments += @("--workspace", $Workspace)
    }
    if ($helpText.Contains("--engine-revision")) {
        $launchArguments += @("--engine-revision",$pin,"--game-revision",$gameRevision,
            "--build-configuration","MSVC2022-x64-Debug")
    }
} elseif ($Workspace -ne "world") { $launchArguments += @("--workspace", $Workspace) }
Push-Location -LiteralPath $gameRoot
try {
    Invoke-Checked $editorExe $launchArguments
} finally {
    Pop-Location
}
