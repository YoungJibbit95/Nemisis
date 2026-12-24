# Windows PowerShell 5.1 and PowerShell 7
[CmdletBinding()]
param(
    [ValidateSet('Menu','Start','List','Stop','Join','Host')][string]$Action='Menu',
    [ValidateSet('outer-facility','dev-range','helion','nysa')][string]$Map='outer-facility',
    [ValidateSet('duel','tdm')][string]$Mode='duel',
    [ValidateRange(1,6)][int]$Team=1,
    [ValidateRange(0,11)][int]$Bots=1,
    [ValidateRange(1,10000)][int]$Score=10,
    [ValidateRange(1,3600)][int]$Seconds=180,
    [ValidateRange(1,65535)][int]$Port=27015,
    [string]$Bin
)
$ErrorActionPreference='Stop'
$root=Split-Path -Parent $PSScriptRoot
$directory=Join-Path $env:LOCALAPPDATA 'Nemisis\LocalServers'

function Find-MatchBinary([string]$Name) {
    $dirs=if ($Bin) { $Bin } else {
        @("$root\build\playtest-vulkan",$root,"$root\cmake-build-release","$root\cmake-build-dev-vulkan",
          "$root\cmake-build-debug","$root\build\Release","$root\build")
    }
    foreach ($dir in $dirs) {
        $path=Join-Path $dir $Name
        if (Test-Path -LiteralPath $path -PathType Leaf) { return (Resolve-Path -LiteralPath $path).Path }
    }
    throw "Missing $Name. Build the target in CLion or pass -Bin with the executable folder."
}

function Get-MatchListings {
    if (!(Test-Path -LiteralPath $directory -PathType Container)) { return }
    foreach ($file in Get-ChildItem -LiteralPath $directory -Filter '*.live' -File) {
        $age=([DateTime]::UtcNow-$file.LastWriteTimeUtc).TotalSeconds
        if ($age -lt -1 -or $age -gt 4 -or $file.Length -gt 256 -or $file.BaseName -cnotmatch '^[a-f0-9]{32}$') { continue }
        try {
            $s=([IO.File]::ReadAllText($file.FullName)).Trim().Split(' ')
            if ($s.Count -ne 12 -or $s[0] -cne 'NEM1' -or $s[1] -cne $file.BaseName -or
                $s[3] -notin @('outer-facility','dev-range','helion','nysa') -or $s[4] -notin @('duel','tdm') -or
                $s[10] -notin @('waiting','playing','finished')) { continue }
            $slots=2*[int]$s[5]
            $free=$slots-[int]$s[8]-[int]$s[9]
            [pscustomobject]@{Port=[uint16]$s[2];Map=$s[3];Mode=$s[4];Team=[int]$s[5];Score=[int]$s[6];
                Seconds=[int]$s[7];Bots=[int]$s[8];Players=[int]$s[9];Status=$s[10];Left=[int]$s[11];
                Open=($s[10] -eq 'waiting' -and $free -gt 0);Id=$file.BaseName}
        } catch { continue }
    }
}

function Show-MatchListings {
    $servers=@(Get-MatchListings | Sort-Object Port)
    if (!$servers.Count) { Write-Host '  No local servers online.' -ForegroundColor DarkGray; return }
    Write-Host '  PORT   MAP              MODE    PLAYERS  BOTS   LIMIT     LEFT    STATE' -ForegroundColor DarkGray
    foreach ($row in $servers) {
        $color=if ($row.Open) { 'Green' } else { 'Yellow' }
        $status=if ($row.Open) { 'JOIN' } elseif ($row.Status -eq 'waiting') { 'FULL' } else { $row.Status.ToUpperInvariant() }
        Write-Host ('  {0,-6} {1,-16} {2,-7} {3,2}/{4,-4} {5,3}   {6,5}    {7,4}s    {8}' -f
            $row.Port,$row.Map,$row.Mode,$row.Players,($row.Team*2-$row.Bots),$row.Bots,$row.Score,$row.Left,$status) -ForegroundColor $color
    }
}

function Find-MatchPort([int]$Number) {
    $rows=@(Get-MatchListings | Where-Object { $_.Port -eq $Number })
    if ($rows.Count -gt 1) { throw 'Duplicate port record. Wait four seconds and refresh.' }
    if ($rows.Count) { return $rows[0] }
}

function Start-LocalMatch {
    if ($Mode -eq 'duel' -and $Team -ne 1) { throw 'Duel requires -Team 1.' }
    if ($Mode -eq 'tdm' -and (($Map -eq 'nysa' -and $Team -ne 2) -or
        ($Map -eq 'helion' -and $Team -notin @(2,6)))) { throw 'TDM requires 2v2 on Nysa and 2v2 or 6v6 on Helion.' }
    if ($Bots -ge 2*$Team) { throw 'Reserve at least one seat for a player.' }
    if (Find-MatchPort $Port) { throw "Port $Port is already advertised." }
    $exe=Find-MatchBinary 'nemisis_match_server.exe'
    $null=[IO.Directory]::CreateDirectory($directory)
    $round=$Map.ToLowerInvariant()+','+$Mode.ToLowerInvariant()+",$Team,$Score,$Seconds"
    # Keep the server independent of the lifetime of a terminal or pipeline.
    # The validated round contains only slugs, bounded numbers and commas.
    $start=New-Object System.Diagnostics.ProcessStartInfo
    $start.FileName=$exe
    $start.WorkingDirectory=$root
    $start.UseShellExecute=$false
    $start.CreateNoWindow=$true
    $start.Arguments="--bind=127.0.0.1 --match-server=$Port --round=$round --match-bots=$Bots"
    $process=[System.Diagnostics.Process]::Start($start)
    for ($i=0;$i -lt 100;$i++) {
        Start-Sleep -Milliseconds 100
        if ($process.HasExited) { throw "Server exited ($($process.ExitCode)). Check the port, build and map files." }
        $row=Find-MatchPort $Port
        if ($row -and $row.Map -eq $Map -and $row.Bots -eq $Bots) {
            Write-Host "  ONLINE   127.0.0.1:$Port   $Map   $Mode   $Bots bots" -ForegroundColor Green
            Write-Host "  CLion    Game Modes > Local Servers   or   --join-local=$Port"
            return
        }
    }
    if (!$process.HasExited) { $process.Kill() }
    throw "No local heartbeat. Check that the binaries are current."
}

function Stop-LocalMatch {
    $row=Find-MatchPort $Port
    if (!$row) { throw "No local server at $Port." }
    $signal=Join-Path $directory ($row.Id+'.stop')
    $record=Join-Path $directory ($row.Id+'.live')
    [IO.File]::WriteAllText($signal,'stop')
    for ($i=0;$i -lt 40;$i++) {
        if (!(Test-Path -LiteralPath $record)) { Write-Host "  OFFLINE  $Port" -ForegroundColor Cyan; return }
        Start-Sleep -Milliseconds 100
    }
    throw 'Stop pending. The server may already have exited unexpectedly.'
}

function Join-LocalMatch {
    $row=Find-MatchPort $Port
    if (!$row -or !$row.Open) { throw "No open human seat at $Port." }
    Start-Process -FilePath (Find-MatchBinary 'nemisis_game.exe') -WorkingDirectory $root -ArgumentList "--join-local=$Port"
}

function Read-MatchNumber([string]$Title,[int]$Minimum,[int]$Maximum,[int]$DefaultValue) {
    while ($true) {
        $value=Read-Host "  $Title [$DefaultValue]"
        if (!$value) { return $DefaultValue }
        $number=0
        if ([int]::TryParse($value,[ref]$number) -and $number -ge $Minimum -and $number -le $Maximum) { return $number }
        Write-Host "  Choose $Minimum through $Maximum." -ForegroundColor Yellow
    }
}

switch ($Action) {
    'Start' { Start-LocalMatch;return }
    'Host' { $null=Find-MatchBinary 'nemisis_game.exe';Start-LocalMatch;Join-LocalMatch;return }
    'List' { Show-MatchListings;return }
    'Stop' { Stop-LocalMatch;return }
    'Join' { Join-LocalMatch;return }
}
while ($true) {
    Clear-Host
    Write-Host '  N E M I S I S     /     LOCAL MATCHES' -ForegroundColor Cyan
    Write-Host '  127.0.0.1  -------------------------------------------------------------' -ForegroundColor DarkGray
    Show-MatchListings
    Write-Host '  [1] Create    [2] Host + play   [3] Join   [4] Stop    [R] Refresh   [Q] Quit' -ForegroundColor Cyan
    Write-Host '  Servers keep running when this menu closes.' -ForegroundColor DarkGray
    $key=Read-Host '  Select'
    if ($key -eq 'q') { return }
    if ($key -notin @('1','2','3','4')) { continue }
    try {
        $Port=Read-MatchNumber 'UDP port' 1 65535 $Port
        if ($key -eq '3') { Join-LocalMatch }
        elseif ($key -eq '4') { Stop-LocalMatch }
        else {
            $maps=@('outer-facility','dev-range','helion','nysa')
            $Map=$maps[(Read-MatchNumber 'Map   1 Facility   2 Range   3 Helion   4 Nysa' 1 4 1)-1]
            $Mode=if ((Read-MatchNumber 'Mode   1 Duel   2 Team deathmatch' 1 2 1) -eq 1) { 'duel' } else { 'tdm' }
            $Team=1
            if ($Mode -eq 'tdm') {
                $Team=if ($Map -eq 'nysa') { 2 } elseif ($Map -eq 'helion') {
                    if ((Read-MatchNumber 'Teams   1 for 2v2   2 for 6v6' 1 2 1) -eq 1) { 2 } else { 6 }
                } else { Read-MatchNumber 'Players per team' 1 6 2 }
            }
            $Bots=Read-MatchNumber 'Bots (all other seats need humans)' 0 (2*$Team-1) (2*$Team-1)
            $Score=Read-MatchNumber 'Score limit' 1 10000 $Score
            $Seconds=Read-MatchNumber 'Seconds' 1 3600 $Seconds
            if ($key -eq '2') { $null=Find-MatchBinary 'nemisis_game.exe' }
            Start-LocalMatch
            if ($key -eq '2') { Join-LocalMatch }
        }
    } catch { Write-Host $_.Exception.Message -ForegroundColor Yellow }
    $null=Read-Host '  Enter to refresh'
}
