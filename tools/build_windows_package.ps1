# Run in a MinGW x64 development shell with Ninja and the Vulkan SDK.
[CmdletBinding()]
param([switch]$Development, [ValidateRange(1,32)][int]$Jobs=4)
$ErrorActionPreference='Stop'
function Invoke-BuildTool([string]$Tool, [string[]]$Arguments) {
    & $Tool @Arguments
    if ($LASTEXITCODE -ne 0) { throw "$Tool failed with code $LASTEXITCODE" }
}
Push-Location (Split-Path -Parent $PSScriptRoot)
try {
    $python = Join-Path $env:SystemRoot 'py.exe'
    if (!(Test-Path -LiteralPath $python)) { $python='py.exe' }
    $options=@('-3','-B')
    $build="build/windows-portable"
    $output="build/packages"
    $package="Nemisis-Windows-x64.zip"
    $argsForPack=@('tools/package_windows.py')
    if ($Development) {
        $package="Nemisis-LOCAL-ONLY.zip"
        $argsForPack+='--development'
    } elseif (Test-Path -LiteralPath $build) {
        throw 'Use a fresh windows-portable build directory for distribution.'
    }
    Invoke-BuildTool cmake @('--preset','windows-portable')
    Invoke-BuildTool cmake @('--build',$build,'--target','nemisis_game','nemisis_match_server','--parallel',"$Jobs")
    Invoke-BuildTool $python ($options + 'tests/windows_package_test.py')
    Invoke-BuildTool $python ($options + $argsForPack)
    Invoke-BuildTool $python ($options + @('tests/windows_package_test.py','--exercise',"$output/$package"))
    Invoke-BuildTool $python ($options + 'tools/package_launcher.py')
    Get-FileHash -Algorithm SHA256 -LiteralPath "$output/$package","$output/Nemisis-Launcher.zip"
} finally {
    Pop-Location
}
