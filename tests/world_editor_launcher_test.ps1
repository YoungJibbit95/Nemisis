#Requires -Version 5.1
$ErrorActionPreference = "Stop"
Set-StrictMode -Version Latest

function Git {
    param([string[]]$Arguments)
    $result = & git.exe @Arguments
    if ($LASTEXITCODE -ne 0) { throw "Fixture git failed: $($Arguments -join ' ')" }
    return (($result | Out-String).Trim())
}
function Commit {
    param([string]$Root, [string]$Message)
    $null = Git @("-C",$Root,"add",".")
    $null = Git @("-C",$Root,"-c","user.name=Launcher Contract","-c","user.email=fixture@example.invalid","commit","-m",$Message)
    return (Git @("-C",$Root,"rev-parse","HEAD"))
}
function Assert {
    param([bool]$Condition,[string]$Message)
    if (-not $Condition) { throw $Message }
}
$fixture = Join-Path ([IO.Path]::GetTempPath()) ("nova-launcher-" + [Guid]::NewGuid().ToString("N").Substring(0,10))
$null = New-Item -ItemType Directory -Path $fixture
$engine = Join-Path $fixture "engine"
$remote = Join-Path $fixture "origin.git"
$game = Join-Path $fixture "game"
$launcher = Join-Path $game "tools/Launch-WorldEditor.ps1"
$canonical = Join-Path $game "tools/Launch-NovaCoreStudio.ps1"
$gameRemote = Join-Path $fixture "game-origin.git"
$shell = (Get-Process -Id $PID).Path

function Launch-Check {
    param([string[]]$Extra, [bool]$ExpectSuccess, [string]$MessagePart)
    $savedPreference = $ErrorActionPreference
    try {
        # Capture the child shell's actual status and diagnostics, including
        # intentional refusal cases, without aborting the fixture prematurely.
        $ErrorActionPreference = "Continue"
        $result = & $shell -NoProfile -File $launcher -EngineRepository $engine -ValidateOnly @Extra 2>&1
        $code = $LASTEXITCODE
    } finally {
        $ErrorActionPreference = $savedPreference
    }
    $message = ($result | Out-String)
    Write-Host $message
    Assert (($code -eq 0) -eq $ExpectSuccess) "Unexpected launcher exit code $code"
    Assert ($message.Contains($MessagePart)) "Missing expected launcher diagnostic: $MessagePart"
}
try {
    $null = Git @("init","--bare","--initial-branch=main",$remote)
    $null = Git @("init","--initial-branch=main",$engine)
    $null = New-Item -ItemType Directory -Path (Join-Path $engine "tools/world_editor") -Force
    Set-Content -LiteralPath (Join-Path $engine "tools/world_editor/main.cpp") -Value "// fixture only" -Encoding ascii
    $mainPin = Commit $engine "main engine fixture"
    $null = Git @("-C",$engine,"remote","add","origin",$remote)
    $null = Git @("-C",$engine,"push","origin","main")
    $null = Git @("-C",$engine,"checkout","-b","editor/test-candidate")
    Set-Content -LiteralPath (Join-Path $engine "tools/world_editor/main.cpp") -Value "// candidate fixture" -Encoding ascii
    $candidatePin = Commit $engine "unmerged candidate"
    $null = Git @("-C",$engine,"push","origin","editor/test-candidate")
    $null = Git @("-C",$engine,"checkout","main")
    # Original checkout contains an unpublished user file; launcher must not
    # reset, stash, remove or modify it while constructing the pinned worktree.
    Set-Content -LiteralPath (Join-Path $engine "user-local.txt") -Value "preserve me" -Encoding ascii
    $engineStatus = Git @("-C",$engine,"status","--porcelain")

    $null = Git @("init","--initial-branch=main",$game)
    foreach ($directory in @("tools","cmake","configs/maps","configs/assets")) {
        $null = New-Item -ItemType Directory -Path (Join-Path $game $directory) -Force
    }
    Copy-Item -LiteralPath (Join-Path $PSScriptRoot "../tools/Launch-WorldEditor.ps1") -Destination $launcher
    Set-Content -LiteralPath (Join-Path $game ".gitignore") -Value "build/" -Encoding ascii
    Set-Content -LiteralPath (Join-Path $game "configs/maps/editor-room.world.json") -Value "{}" -Encoding ascii
    Set-Content -LiteralPath (Join-Path $game "configs/assets/nemisis_assets.json") -Value "{}" -Encoding ascii
    Set-Content -LiteralPath (Join-Path $game "cmake/novacore-revision.txt") -Value $mainPin -Encoding ascii
    Set-Content -LiteralPath (Join-Path $game "cmake/novacore-ui-revision.txt") -Value $mainPin -Encoding ascii
    Copy-Item -LiteralPath (Join-Path $PSScriptRoot "../tools/Launch-NovaCoreStudio.ps1") -Destination $canonical
    $gamePin = Commit $game "game fixture"
    $null = Git @("init","--bare","--initial-branch=main",$gameRemote)
    $null = Git @("-C",$game,"remote","add","origin",$gameRemote)
    $null = Git @("-C",$game,"push","origin","main")
    Set-Content -LiteralPath (Join-Path $game "unpublished.txt") -Value "keep local" -Encoding ascii
    $gameStatus = Git @("-C",$game,"status","--porcelain")
    foreach ($offline in @($false,$true)) {
        $extra = @()
        if ($offline) { $extra += "-NoUpdate" }
        $result = & $shell -NoProfile -File $canonical -EngineRepository $engine -ValidateOnly @extra
        Assert ($LASTEXITCODE -eq 0) "Canonical launcher validation failed"
        Assert (($result | Out-String).Contains("Nemisis: $gamePin")) "Incorrect selected game revision"
    }
    Assert ((Git @("-C",$game,"status","--porcelain")) -ceq $gameStatus) "Canonical launcher modified user game"
    $gameWorktree = Join-Path $game ("build/studio-source/g" + $gamePin.Substring(0,12))
    Assert ((Git @("-C",$gameWorktree,"rev-parse","HEAD")) -ceq $gamePin) "Incorrect isolated game"
    Set-Content -LiteralPath (Join-Path $gameWorktree "local-dirty.txt") -Value "keep" -Encoding ascii
    $savedPreference = $ErrorActionPreference
    try {
        $ErrorActionPreference = "Continue"
        $rejected = & $shell -NoProfile -File $canonical -EngineRepository $engine -ValidateOnly -NoUpdate 2>&1
        $code = $LASTEXITCODE
    } finally { $ErrorActionPreference = $savedPreference }
    Assert ($code -ne 0 -and ($rejected | Out-String).Contains("cleanliness")) "Dirty isolated game not rejected"
    Assert ((Get-Content -LiteralPath (Join-Path $gameWorktree "local-dirty.txt") -Raw).Trim() -ceq "keep") "Dirty game overwritten"
    Remove-Item -LiteralPath (Join-Path $gameWorktree "local-dirty.txt")
    function Canonical-Refusal {
        param([string[]]$Extra,[string]$Expected)
        $savedPreference = $ErrorActionPreference
        try {
            $ErrorActionPreference = "Continue"
            $output = & $shell -NoProfile -File $canonical -EngineRepository $engine @Extra 2>&1
            $code = $LASTEXITCODE
        } finally { $ErrorActionPreference = $savedPreference }
        Assert ($code -ne 0 -and ($output | Out-String).Contains($Expected)) "Expected canonical refusal: $Expected"
    }
    Canonical-Refusal @("-NoUpdate","-ValidateOnly","-GameRef","editor/not-cached") "rev-parse"
    Canonical-Refusal @("-NoUpdate","-TestOnly") "No successful build stamp"
    $managedBuild = Join-Path $game ("build/s/g" + $gamePin.Substring(0,12) +
        "-e" + $mainPin.Substring(0,12) + "-ui-vs17d")
    Assert (Test-Path -LiteralPath (Join-Path $managedBuild "world-editor-revisions.txt")) "Missing isolated build outside source cache"
    $fakeGame = Join-Path $managedBuild "Debug/nemisis_game.exe"
    $fakeEditor = Join-Path $managedBuild "Novacore-Engine/Debug/novacore_world_editor.exe"
    foreach ($fake in @($fakeGame,$fakeEditor)) {
        $null = New-Item -ItemType Directory -Path (Split-Path -Parent $fake) -Force
        Set-Content -LiteralPath $fake -Value "not an executable; must never launch"
    }
    @{game=$gamePin;engine=$mainPin;configuration="MSVC2022-x64-Debug";
        executables=@(@{path=$fakeGame;sha256=("0"*64)},@{path=$fakeEditor;sha256=("0"*64)})} |
        ConvertTo-Json -Depth 4 | Set-Content -LiteralPath (Join-Path $managedBuild "studio-build-success.json") -Encoding UTF8
    Canonical-Refusal @("-NoUpdate","-TestOnly") "Build stamp executable missing or changed"
    # A failed configure must erase the successful-build marker and never run
    # either fake executable. The fixture injects only a failing build tool.
    $stub = Join-Path $fixture "failed-build-tool"
    $null = New-Item -ItemType Directory -Path $stub
    Set-Content -LiteralPath (Join-Path $stub "cmake.cmd") -Value @("@echo off","exit /b 23") -Encoding ascii
    $oldPath=$env:PATH
    try {
        $env:PATH="$stub;$oldPath"
        Canonical-Refusal @("-BuildOnly") "cmake failed with exit code 23"
    } finally { $env:PATH=$oldPath }
    Assert (-not (Test-Path -LiteralPath (Join-Path $managedBuild "studio-build-success.json"))) "Failed build retained success stamp"


    Launch-Check @() $true "NovaCore: $mainPin"
    Launch-Check @("-Keymap","absent.keymap") $false "Editor keymap does not exist"
    $personal = Join-Path $fixture "personal.keymap"
    Set-Content -LiteralPath $personal -Value "camera=V" -Encoding ascii
    Launch-Check @("-Keymap",$personal) $true "Editor keymap: $personal"
    Assert ((Get-Content -LiteralPath $personal -Raw).Trim() -ceq "camera=V") "Personal keymap overwritten"
    $layout = Join-Path $fixture "studio.ini"
    Launch-Check @("-StudioLayout",$layout) $false "StudioLayout requires StudioUi"
    Launch-Check @("-StudioUi","-StudioLayout",(Join-Path $fixture "studio.txt")) $false "explicit .ini file"
    Launch-Check @("-StudioUi","-StudioLayout",$layout) $true "Studio UI: opt-in docking candidate"
    Assert (-not (Test-Path -LiteralPath $layout)) "ValidateOnly wrote Studio layout"
    # Integrated Studio needs no candidate reference and must preserve personal
    # layout data. The catalog is mandatory for the real Asset Browser.
    Set-Content -LiteralPath $layout -Value "[Window][Personal]" -Encoding ascii
    Launch-Check @("-StudioUi","-StudioLayout",$layout) $true "NovaCore: $mainPin (reachable from refs/heads/main)"
    Assert ((Get-Content -LiteralPath $layout -Raw).Trim() -ceq "[Window][Personal]") "Personal layout overwritten"
    Launch-Check @("-StudioUi","-CandidateRef","main") $false "CandidateRef must be an explicit editor/"
    $catalogPath = Join-Path $game "configs/assets/nemisis_assets.json"
    $catalogBackup = "$catalogPath.bak"
    Move-Item -LiteralPath $catalogPath -Destination $catalogBackup
    try {
        Launch-Check @("-StudioUi") $false "Nemisis asset catalog is missing"
    } finally {
        Move-Item -LiteralPath $catalogBackup -Destination $catalogPath
    }
    $pinnedMain = Join-Path $game ("build/world-editor-local/e" + $mainPin.Substring(0,12))
    Assert ((Git @("-C",$pinnedMain,"rev-parse","HEAD")) -ceq $mainPin) "Incorrect main worktree pin"
    Assert ((Git @("-C",$engine,"status","--porcelain")) -ceq $engineStatus) "Original engine modified"
    Assert ((Get-Content -LiteralPath (Join-Path $engine "user-local.txt") -Raw).Trim() -ceq "preserve me") "User file modified"

    Set-Content -LiteralPath (Join-Path $game "cmake/novacore-revision.txt") -Value $candidatePin -Encoding ascii
    Set-Content -LiteralPath (Join-Path $game "cmake/novacore-ui-revision.txt") -Value $candidatePin -Encoding ascii
    Launch-Check @() $false "not reachable"
    Launch-Check @("-CandidateRef","editor/test-candidate") $true "UNMERGED development candidate"
    $pinnedCandidate = Join-Path $game ("build/world-editor-local/e" + $candidatePin.Substring(0,12))
    Assert ((Git @("-C",$pinnedCandidate,"rev-parse","HEAD")) -ceq $candidatePin) "Incorrect candidate worktree pin"
    Launch-Check @("-EngineCheckout",$pinnedCandidate,"-CandidateRef","editor/test-candidate") $true "NovaCore: $candidatePin"
    Set-Content -LiteralPath (Join-Path $pinnedCandidate "local-dirty.txt") -Value "keep" -Encoding ascii
    Launch-Check @("-EngineCheckout",$pinnedCandidate,"-CandidateRef","editor/test-candidate") $false "local changes"

    Set-Content -LiteralPath (Join-Path $game "cmake/novacore-ui-revision.txt") -Value $mainPin -Encoding ascii
    Launch-Check @() $false "Both NovaCore engine pins"
    Assert ((Git @("-C",$engine,"rev-parse","HEAD")) -ceq $mainPin) "Original engine HEAD moved"
    Assert ((Git @("-C",$engine,"status","--porcelain")) -ceq $engineStatus) "Original engine was modified"
    Assert (-not (Get-ChildItem -LiteralPath (Join-Path $game "build/world-editor-local") -Recurse -Filter CMakeCache.txt)) "ValidateOnly invoked a build"
    Write-Host "Windows launcher revision/isolated-worktree safety contract passed"
} finally {
    # Only the unique temporary fixture, never a real project checkout.
    if (Test-Path -LiteralPath $fixture) { Remove-Item -LiteralPath $fixture -Recurse -Force }
}
