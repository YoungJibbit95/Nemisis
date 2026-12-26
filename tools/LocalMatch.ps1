# Windows PowerShell 5.1 and PowerShell 7
[CmdletBinding()]
param(
    [ValidateSet('Menu','Start','List','Stop','Join','Host')][string]$Action='Menu',
    [ValidateSet('outer-facility','dev-range','helion','nysa','aurelia')][string]$Map='outer-facility',
    [ValidateSet('duel','tdm')][string]$Mode='duel',
    [ValidateRange(1,6)][int]$Team=1,
    [ValidateRange(0,11)][int]$Bots=1,
    [ValidateSet('easy','normal','hard')][string]$BotDifficulty='normal',
    [ValidateRange(1,10000)][int]$Score=10,
    [ValidateRange(1,3600)][int]$Seconds=180,
    [ValidateRange(0,65535)][int]$Port=0,
    [string]$Bin
)
$ErrorActionPreference='Stop'
# Long inherited PATH values can be discarded by the parent cmd.exe.
$python = Join-Path $env:SystemRoot 'py.exe'
if (!(Test-Path -LiteralPath $python -PathType Leaf)) {
    $python = Join-Path $env:LOCALAPPDATA 'Programs\Python\Launcher\py.exe'
}
if (!(Test-Path -LiteralPath $python -PathType Leaf)) {
    $python = (Get-Command py.exe -CommandType Application -ErrorAction SilentlyContinue | Select-Object -First 1).Source
}
$options=@()
if ($python) { $options+= '-3' }
else { $python=(Get-Command python.exe -CommandType Application -ErrorAction SilentlyContinue | Select-Object -First 1).Source }
if (!$python) {
    Write-Error 'Install Python 3.10 or later to open Local Match.'
}
$options+= '-Es'
$options+= '-B'
$options+= Join-Path $PSScriptRoot 'launch_local_match.py'
foreach ($key in $PSBoundParameters.Keys) {
    $options+= "-$key"
    $options+= [string]$PSBoundParameters[$key]
}
& $python @options
exit $LASTEXITCODE
