param([string]$Target = "SplatWalkEditor", [string]$Configuration = "Development")
$engine = "C:\Program Files\Epic Games\UE_5.8\Engine"
& "$engine\Build\BatchFiles\Build.bat" $Target Win64 $Configuration "-Project=$PSScriptRoot\SplatWalk.uproject" -WaitMutex -NoHotReloadFromIDE
exit $LASTEXITCODE
