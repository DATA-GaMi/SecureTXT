param(
    [string]$Configuration = "Release",
    [string]$QtPath = "C:/Qt/5.15.2/msvc2019_64",
    [string]$DriveLetter = "Z:"
)

$ErrorActionPreference = "Stop"

$ProjectRoot = Split-Path -Parent $MyInvocation.MyCommand.Path
$BuildDir = Join-Path $ProjectRoot "build"
$PackageDir = Join-Path $ProjectRoot "SecureTXT-$Configuration"

function Invoke-Checked {
    param(
        [string]$FilePath,
        [string[]]$Arguments
    )

    & $FilePath @Arguments
    if ($LASTEXITCODE -ne 0) {
        throw "Command failed: $FilePath $($Arguments -join ' ')"
    }
}

function Remove-SubstDrive {
    param([string]$Drive)

    $existing = subst | Where-Object { $_ -like "$Drive*" }
    if ($existing) {
        cmd /c "subst $Drive /d" | Out-Null
    }
}

Write-Host "SecureTXT build started" -ForegroundColor Cyan
Write-Host "Project: $ProjectRoot"
Write-Host "Qt:      $QtPath"
Write-Host "Config:  $Configuration"

Remove-SubstDrive -Drive $DriveLetter

try {
    Invoke-Checked -FilePath "subst.exe" -Arguments @($DriveLetter, $ProjectRoot)

    $SubstRoot = "$DriveLetter\"
    $SubstBuild = "$DriveLetter\build"

    if (-not (Test-Path -LiteralPath $SubstRoot)) {
        throw "Unable to create temporary build drive $DriveLetter for $ProjectRoot"
    }

    Invoke-Checked -FilePath "cmake.exe" -Arguments @("-S", $SubstRoot, "-B", $SubstBuild, "-A", "x64", "-DCMAKE_PREFIX_PATH=$QtPath")
    Invoke-Checked -FilePath "cmake.exe" -Arguments @("--build", $SubstBuild, "--config", $Configuration)

    Write-Host ""
    Write-Host "Build completed." -ForegroundColor Green
    Write-Host "Runtime output: $BuildDir\dist\$Configuration"
    Write-Host "Package output: $PackageDir"
}
finally {
    Remove-SubstDrive -Drive $DriveLetter
}
