#requires -Version 7.2
<#
.SYNOPSIS
    Install the shared studio directories, check native discovery, or start a studio session.
.EXAMPLE
    .\Nemisis\tools\studio_workspace.ps1 -Mode Install
.EXAMPLE
    ..\Nemisis\tools\studio_workspace.ps1 -Mode Start
#>
[CmdletBinding()]
param(
    [ValidateSet('Install', 'Verify', 'Start')][string]$Mode = 'Verify',
    [string]$CodexPath,
    [string]$Prompt
)

Set-StrictMode -Version Latest
$ErrorActionPreference = 'Stop'
$game = (Resolve-Path -LiteralPath (Join-Path $PSScriptRoot '..')).Path
$workspace = Split-Path -Parent $game
$engine = Join-Path $workspace 'Novacore-Engine'
$roots = @($workspace, $game, $engine)
if (!(Test-Path -LiteralPath (Join-Path $engine 'AGENTS.md')) -or
    !(Test-Path -LiteralPath (Join-Path $game 'AGENTS.md'))) {
    throw 'Expected sibling NovaCore and Nemisis checkouts.'
}

$markerName = '.novacore-studio'
$marker = Join-Path $workspace $markerName
$nativeArgs = @('-c', ('project_root_markers=["{0}"]' -f $markerName))
$names = @('.agents', '.codex')

function Test-StudioLink([string]$Path, [string]$Target) {
    $item = Get-Item -Force -LiteralPath $Path -ErrorAction SilentlyContinue
    if (!$item -or !$item.LinkType) { return $false }
    $resolved = $item.ResolveLinkTarget($true)
    return $resolved -and $resolved.FullName -eq $Target
}

function Test-LegacyCopy([string]$Path, [string]$Source) {
    # A pre-existing workspace directory may hold independent user files. Move only a
    # verified subset of the canonical tree. Never rewrite an existing divergent copy.
    $item = Get-Item -Force -LiteralPath $Path
    if ($item.LinkType -or !$item.PSIsContainer) { throw "Unexpected projection: $Path" }
    foreach ($entry in Get-ChildItem -Force -Recurse -LiteralPath $Path) {
        if ($entry.LinkType) { throw "Review nested link before installing: $($entry.FullName)" }
        $relative = [IO.Path]::GetRelativePath($Path, $entry.FullName)
        $other = Join-Path $Source $relative
        if ($entry.PSIsContainer -and (Test-Path -LiteralPath $other -PathType Container)) { continue }
        if ($entry.PSIsContainer -or !(Test-Path -LiteralPath $other -PathType Leaf) -or
            (Get-FileHash -LiteralPath $entry.FullName).Hash -ne (Get-FileHash -LiteralPath $other).Hash) {
            throw "Workspace copy differs. Reconcile it before installing: $($entry.FullName)"
        }
    }
}

if ($Mode -eq 'Install') {
    $pending = @()
    foreach ($name in $names) {
        $target = Join-Path $game $name
        $path = Join-Path $workspace $name
        if (!(Test-Path -LiteralPath $target -PathType Container)) { throw "Missing $target" }
        if (Test-StudioLink $path $target) { continue }
        if (Get-Item -LiteralPath $path -Force -ErrorAction SilentlyContinue) { Test-LegacyCopy $path $target }
        $pending += $name
    }
    $storage = Join-Path $workspace '.backup-pre-sync'
    if ((Test-Path -LiteralPath $storage) -and (Get-Item -Force -LiteralPath $storage).LinkType) {
        throw "Unexpected backup link: $storage"
    }
    $backup = Join-Path $storage ('studio-' + [guid]::NewGuid().ToString('N'))
    foreach ($name in $pending) {
        $path = Join-Path $workspace $name
        $target = Join-Path $game $name
        if (Test-Path -LiteralPath $path) {
            if ((Resolve-Path -LiteralPath $path).Path -ne (Join-Path $workspace $name)) {
                throw "Unexpected projection path: $path"
            }
            $null = New-Item -ItemType Directory -Path $backup -Force
            $destination = Join-Path (Resolve-Path -LiteralPath $backup).Path $name
            if ([IO.Path]::GetDirectoryName($destination) -ne $backup) { throw "Unexpected backup path: $destination" }
            Move-Item -LiteralPath $path -Destination $destination
            Write-Output "Previous verified copy preserved in $backup/$name"
        }
        $linkType = if ($IsWindows) { 'Junction' } else { 'SymbolicLink' }
        try {
            $null = New-Item -ItemType $linkType -Path $path -Target $target
        } catch {
            $saved = Join-Path $backup $name
            if (!(Test-Path -LiteralPath $path) -and (Test-Path -LiteralPath $saved)) {
                Move-Item -LiteralPath $saved -Destination $path
            }
            throw
        }
    }
    if (!(Test-Path -LiteralPath $marker)) {
        Set-Content -LiteralPath $marker -Value 'NovaCore and Nemisis shared Codex workspace.' -Encoding utf8
    }
}

if (!(Test-Path -LiteralPath $marker -PathType Leaf)) { throw 'Install the studio workspace first.' }
foreach ($name in $names) {
    if (!(Test-StudioLink (Join-Path $workspace $name) (Join-Path $game $name))) {
        throw "Projection drift at $name. Inspect the directory and rerun Install."
    }
}
if ($Mode -eq 'Install') { return }
if (!$CodexPath) {
    $executable = Get-Command codex.exe -ErrorAction SilentlyContinue
    if (!$executable) { $executable = Get-Command codex }
    $CodexPath = $executable.Source
}
if ($Mode -eq 'Start') {
    $current = (Get-Location).Path
    if ($roots -notcontains $current) { throw "Start from the workspace or a repository root: $current" }
    if ($Prompt) { & $CodexPath @nativeArgs $Prompt } else { & $CodexPath @nativeArgs }
    exit $LASTEXITCODE
}

$expectedRoles = @(Get-ChildItem -LiteralPath (Join-Path $game '.codex/agents') -Filter '*.toml' -File |
    Select-Object -ExpandProperty BaseName)
$expectedSkills = @(Get-ChildItem -LiteralPath (Join-Path $game '.agents/skills') -Directory |
    Where-Object { Test-Path -LiteralPath (Join-Path $_.FullName 'SKILL.md') } | Select-Object -ExpandProperty Name)
$roster = Get-Content -Raw -Encoding utf8 -LiteralPath (Join-Path $game 'docs/recovery/studio/ROSTER.md')
$roleRows = [regex]::Matches($roster, '(?m)^\| `([a-z0-9_]+)` \| [^|\r\n]+\| ([^|\r\n]+)\|')
$assigned = @{}
foreach ($row in $roleRows) {
    $id = $row.Groups[1].Value
    if ($id -notin $expectedRoles) { throw "Roster references missing profile $id" }
    $assigned[$id] = $true
    $profileText = Get-Content -Raw -Encoding utf8 -LiteralPath (Join-Path $game ".codex/agents/$id.toml")
    foreach ($field in [regex]::Matches($row.Groups[2].Value, '`([a-z0-9-]+)`')) {
        $skill = $field.Groups[1].Value
        if ($skill -notin $expectedSkills -or !$profileText.Contains($skill)) {
            throw "Skill assignment drift in ${id}: $skill"
        }
    }
}
foreach ($role in $expectedRoles) {
    if (!$assigned.ContainsKey($role)) { throw "Missing roster assignment for $role" }
}
foreach ($skill in $expectedSkills) {
    if (!$roster.Contains(('`{0}`' -f $skill))) { throw "Missing studio skill assignment for $skill" }
}
foreach ($root in $roots) {
    Push-Location -LiteralPath $root
    try {
        $null = & $CodexPath @nativeArgs --strict-config app-server --print-startup-config
        if ($LASTEXITCODE) { throw "Codex configuration rejected at $root" }
        $raw = & $CodexPath @nativeArgs debug prompt-input
        if ($LASTEXITCODE) { throw "Cannot load Codex context at $root" }
        $inputItems = ($raw -join "`n") | ConvertFrom-Json
        $namespaces = ($inputItems | Where-Object type -eq 'additional_tools').tools
        $spawn = ($namespaces | Where-Object name -eq 'collaboration').tools | Where-Object name -eq 'spawn_agent'
        $roles = $spawn.parameters.properties.agent_type.description
        $messages = (($inputItems | Where-Object type -eq 'message').content.text) -join "`n"
        $skillPath = (Join-Path $game '.agents/skills').Replace('\', '/')
        $aliasPattern = '(?im)^- `(r\d+)` = `' + [regex]::Escape($skillPath) + '`\r?$'
        $sourceRoot = [regex]::Match($messages, $aliasPattern)
        if (!$sourceRoot.Success) { throw "Canonical skill directory missing at $root" }
        foreach ($role in $expectedRoles) {
            if ($roles -notmatch ('(?m)^' + [regex]::Escape($role) + ': \{')) { throw "Undiscovered $role at $root" }
        }
        foreach ($skill in $expectedSkills) {
            $catalogPath = $sourceRoot.Groups[1].Value + '/' + $skill + '/SKILL.md'
            $entry = '(?m)^- ' + [regex]::Escape($skill) + ': [^\r\n]*?\(file: ' + [regex]::Escape($catalogPath) + '\)'
            if (![regex]::IsMatch($messages, $entry)) {
                throw "Undiscovered $skill at $root"
            }
        }
        Write-Output "$root discovers $($expectedRoles.Count) studio roles and $($expectedSkills.Count) studio skills."
    } finally {
        Pop-Location
    }
}
