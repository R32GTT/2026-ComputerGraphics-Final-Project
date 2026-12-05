# VS Code에서 기존 .vcxproj를 MSBuild로 빌드하는 스크립트.
# vswhere로 설치된 Visual Studio의 MSBuild를 찾기 때문에 에디션/설치 경로가 달라도 동작한다.
param(
    [ValidateSet('Debug', 'Release')]
    [string]$Configuration = 'Debug',

    [ValidateSet('Build', 'Rebuild', 'Clean')]
    [string]$Target = 'Build'
)

$ErrorActionPreference = 'Stop'

$root    = Split-Path -Parent $PSScriptRoot
$project = Join-Path $root '2026 ComputerGraphics Final Project\2026 ComputerGraphics Final Project.vcxproj'

$vswhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'
if (-not (Test-Path $vswhere)) {
    Write-Error 'vswhere.exe를 찾을 수 없습니다. Visual Studio(C++ 데스크톱 개발 워크로드)를 설치하세요.'
}

$msbuild = & $vswhere -latest -prerelease -products * `
    -requires Microsoft.Component.MSBuild Microsoft.VisualStudio.Component.VC.Tools.x86.x64 `
    -find 'MSBuild\**\Bin\MSBuild.exe' | Select-Object -First 1
if (-not $msbuild) {
    Write-Error 'MSBuild.exe를 찾을 수 없습니다. Visual Studio에 MSVC(v145) 도구가 설치되어 있는지 확인하세요.'
}

Write-Host "MSBuild : $msbuild"
Write-Host "Project : $project ($Configuration|x64, $Target)"

& $msbuild $project `
    "/t:$Target" `
    "/p:Configuration=$Configuration" `
    '/p:Platform=x64' `
    '/p:GenerateFullPaths=true' `
    '/m' '/nologo' '/v:minimal'

exit $LASTEXITCODE
