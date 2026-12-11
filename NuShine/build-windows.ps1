# Build NuShine for Windows (run on a Windows machine with Visual Studio 2022).
#
# Prerequisite: Visual Studio 2022 with the "Desktop development with C++"
# workload installed (provides MSVC + the Windows SDK). No other tools needed:
# JUCE is vendored next to this project in ..\JUCE.
#
# Usage (PowerShell, from this folder):
#   .\build-windows.ps1
#
# Output (Release):
#   build-windows\NuShine_artefacts\Release\VST3\NuShine.vst3
#   build-windows\NuShine_artefacts\Release\Standalone\NuShine.exe

$ErrorActionPreference = "Stop"

cmake -S . -B build-windows -G "Visual Studio 17 2022" -A x64
if ($LASTEXITCODE -ne 0) { throw "CMake configure failed" }

cmake --build build-windows --config Release --target NuShine_VST3 NuShine_Standalone
if ($LASTEXITCODE -ne 0) { throw "Build failed" }

Write-Host ""
Write-Host "Built:"
Write-Host "  build-windows\NuShine_artefacts\Release\VST3\NuShine.vst3"
Write-Host "  build-windows\NuShine_artefacts\Release\Standalone\NuShine.exe"
Write-Host ""
Write-Host "Install the VST3 by copying the whole NuShine.vst3 folder to:"
Write-Host "  C:\Program Files\Common Files\VST3"
