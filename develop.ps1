<#
    .SYNOPSIS
        Script to install dependencies for Dissolve development environment in Visual Studio.
    .DESCRIPTION
        Installs the following dependencies for Dissolve (separate and prior to Conan-managed packages):
            - Python 3.12 (unless stated otherwise)
            - CMake 3.x
            - ninja
            - pkgconfiglite
            - Qt6 <VERSION>
            - Antlr4 (Java backend)
            - Java JDK (latest), unless not requested in which case we will attempt to use the local installation of Java
        
        These packages are installed into a folder called 'dependencies'.
    .PARAMETER qtVersion
        Qt version to install. Defaults to existing system Qt6 installation if none specified.
    .PARAMETER systemQt
        Path to existing installation of Qt6.
    .PARAMETER pythonPath
        Path to a Python executable.
    .PARAMETER forcePythonVersion
        Force installation of a given Python version.
    .PARAMETER antlrVersion
        ANTLR version to install. Defaults to ANTLR 4.13.1.
    .PARAMETER noJava
        Flag - do not install Java SDK, and attempt to use system Java instead.
    .PARAMETER msvcVersion
        Version of MSVC to use.
    .PARAMETER generator
        Generator to use (options are "Visual Studio 17 2022", "Ninja").
    .PARAMETER release
        Flag - install packages for release, otherwise debug.
    .PARAMETER benchmarks
        Flag - build benchmarks.
    .PARAMETER clean
        Flag - remove existing setup folders and files before running script. Invoking this flag deletes the following:
            - Dissolve installation folders ("/out", "/build")
            - dependencies folder
            - CMakeUserPresets.json
#>

param (
    [string]$qtVersion,
    [string]$systemQt,
    [string]$pythonPath,
    [string]$forcePythonVersion,
    [string]$msvcVersion,
    [ValidateSet("aqt", "naqt")]
    [string]$qtInstaller = "aqt",
    [string]$generator = "Visual Studio 17 2022",
    [string]$antlrVersion = "4.13.1",
    [switch]$noJava = $false,
    [switch]$release = $false,
    [switch]$benchmarks = $false,
    [switch]$clean = $false
)

$build = "Debug"
$binSuffix = "d"

if ($release) {
    $build = "Release"
    $binSuffix = ""
}

$info_colors = @{
    ForegroundColor = "White"
    BackgroundColor = "Black"
}

Write-Host "Building dependencies in $build configuration... " @info_colors

[System.Net.ServicePointManager]::SecurityProtocol = [System.Net.SecurityProtocolType]::Tls12

$projectDir = Get-Location

$threading = [bool]::Parse('True')

function Find-And-Remove {
    <#
        .SYNOPSIS
            Remove Dissolve environment object, and recursively remove contents, if found in Dissolve project directory.
        .DESCRIPTION
            Deletes  specified folder and contents, or file, if it exists. Path is relative to the Dissolve project directory.
        .PARAMETER relativePath
            Relative path to object for deletion.
    #>
    param (
        [string]$relativePath = ""
    )

    if (Test-Path -Path $relativePath) {
        Write-Host "Existing instance of object $relativePath found, cleaning up... " @info_colors
        Remove-Item $relativePath -Recurse -Force
    }
    else {
        Write-Host "Existing instance of object $relativePath NOT found, could not clean up." @warn_colors
    }
}

function Normalise-Path {
    <#
        .SYNOPSIS
            Normalise path using spearator '\' to '/'.
        .DESCRIPTION
            Changes all occurences of Windows-specific path separator '\' to '/' for compatibility.
        .PARAMETER path
            Path to be normalised.

        .OUTPUT
            Normalised path.
    #>

    param(
        [string]$path
    )

    return (Resolve-Path $path).Path -replace '\\', '/'
}

# Clean existing environment
if ($clean) {
    Find-And-Remove -relativePath "out"
    Find-And-Remove -relativePath "build"
    Find-And-Remove -relativePath "dependencies"
    Find-And-Remove -relativePath "CMakeUserPresets.json"
    Find-And-Remove -relativePath "msvc-env"
    Find-And-Remove -relativePath "cmake/Modules/conan_provider.cmake"
}

$dependenciesDir = Join-Path -Path $projectDir -ChildPath "dependencies"
if (-not (Test-Path -Path $dependenciesDir)) {
    Write-Host "Existing dependencies directory was NOT found - creating one in $dependenciesDir" @info_colors
    New-Item -ItemType Directory -Path "dependencies" -ErrorAction SilentlyContinue
}

#Install key dependencies with Chocolatey
[System.Net.ServicePointManager]::SecurityProtocol = [System.Net.ServicePointManager]::SecurityProtocol -bor 3072
iex ((New-Object System.Net.WebClient).DownloadString('https://community.chocolatey.org/install.ps1'))

Import-Module $env:ChocolateyInstall\helpers\chocolateyProfile.psm1

Write-Host "Installing key dependencies with Chocolatey... " @info_colors
choco install -y ninja pkgconfiglite
choco install -y cmake --version=3.30.1 --force
Write-Output "Java installation located at $env:JAVA_HOME" @info_colors
if (-not $noJava) {
    choco install microsoft-openjdk-21 -y
    $javaInstallDir = Join-Path -Path $dependenciesDir -ChildPath "OpenJDK"
    New-Item -ItemType Directory -Path $javaInstallDir -ErrorAction SilentlyContinue
    Copy-Item -Path "$(Get-ChildItem 'C:\Program Files\Microsoft' -Directory | Where-Object Name -Like '*jdk-21*' | Select-Object -First 1 -ExpandProperty FullName)\*" -Destination $javaInstallDir -Recurse -Force
}

# Ensure CMake version is 3.30.1
$cmakeVersion = "$(cmake --version)"
if (-not ($cmakeVersion -like "*3.30.1*")) {
    choco install -y cmake.install --version=3.30.1 --force --installargs "ADD_CMAKE_TO_PATH=User"
}

# Find git, install if not found
try {
    & "git" --version
    Write-Output "Found system Git..."
}
catch {
    Write-Output "Could not find system Git - installing with Chocolatey..."
    choco install -y git
}

# Find python, install if not found
if (-not [string]::IsNullOrEmpty($pythonPath)) {
    Write-Output "Using Python with path $pythonPath..." @info_colors
    $python = $pythonPath
}
else {
    if (-not [string]::IsNullOrEmpty($forcePythonVersion)) {
        Write-Output "Installing requested Python version $forcePythonVersion..." @info_colors
        choco install -y python --version=$forcePythonVersion --force
    }
    else {
        try {
            & "python" --version
            Write-Output "Found system Python..." @info_colors
            $pythonVersion = $(python -c "import sys; v = sys.version_info; print(v.major == 3, v.minor == 12)")
            $versionParts = $pythonVersion -split " "
            if (-not ($versionParts[0] -eq "True" -and $versionParts[1] -eq "True")) {
                Write-Output "System Python is version $(python --version) and it is recommended to be version == 3.12 - installing with Chocolatey..." @info_colors
                choco install -y python --version=3.12.0
            }
        }
        catch {
            Write-Output "Could not find system Python - installing with Chocolatey..." @info_colors
            choco install -y python --version=3.12.0
        }
    }

    $python = "python"
}

refreshenv

# Setup Python packages
Write-Host "Creating a local Python virtual environment with $(& $python --version)... " @info_colors
& $python -m venv msvc-env

Write-Host "Checking Python compiler type... " @info_colors
if ($(& $python -c "import sys; print(sys.version)") -match "MSC v\.\d+") {
    Write-Host " ...Python compiler type evaluated to MSC" @info_colors
    $pythonEnvSourceDir = "Scripts"
}
else {
    Write-Host " ...Python compiler type is not MSC" @info_colors
    $pythonEnvSourceDir = "bin"
}

$activate = "./msvc-env/$pythonEnvSourceDir/Activate.ps1"

Write-Host "Activating Python virtual environment... " @info_colors
& $activate

Write-Host "Installing Python packages... " @info_colors
& $python -m pip install --upgrade pip
& $python -m pip install py7zr==1.1.0 aqtinstall conan cmake-format

$pythonEnvPath = Join-Path -Path $projectDir -ChildPath "msvc-env\$pythonEnvSourceDir"

# Install Qt6, or find existing system Qt6 installation
$qt6CMakeDir = ""

if (-not [string]::IsNullOrEmpty($qtVersion)) {
    $qtInstallationDir = Join-Path -Path "dependencies" -ChildPath "qt"
    New-Item -ItemType Directory -Path $qtInstallationDir -ErrorAction SilentlyContinue

    if ($qtInstaller -eq "aqt") {
        Write-Host "Installing Qt6 using aqt with $(& $python --version)... " @info_colors
        & $python -m aqt install-qt --outputdir $qtInstallationDir windows desktop $qtVersion win64_msvc2019_64 -m all
    }
    elseif ($qtInstaller -eq "naqt") {
        $dotnet = (Get-Command dotnet).Source
        Write-Host "Installing Qt6 using naqt with dotnet version $(& $dotnet --version)... " @info_colors
        $naqtArchive = "https://github.com/jdpurcell/naqt/releases/latest/download/naqt.zip"
        Write-Host "Getting the naqt dll from $naqtArchive"
        $naqtArchiveDir = Join-Path -Path "dependencies" -ChildPath "naqt"
        $naqtOutput = Join-Path -Path "dependencies" -ChildPath "naqt-lib"
        Invoke-WebRequest -Uri $naqtArchive -OutFile $naqtArchiveDir
        Expand-Archive -Path $naqtArchiveDir -DestinationPath $naqtOutput -Force
        & dotnet $("dependencies/naqt-lib/naqt.dll") install-qt windows desktop $qtVersion win64_msvc2019_64
    }

    # Export Qt6_DIR to system environment variables
    $qt6Dir = Join-Path -Path $dependenciesDir -ChildPath "qt\$qtVersion\msvc2019_64"
    $qt6BinDir = Join-Path -Path $qt6Dir -ChildPath "bin"
    $qt6CMakeDir = Join-Path -Path $qt6Dir -ChildPath "lib\cmake"

}
else {
    # We attempt to use an existing installation of Qt
    Write-Host "Attempting to use existing system installation of Qt6... " @info_colors

    if (-not [string]::IsNullOrEmpty($systemQt)) {
        $qt6Version = Get-ChildItem -Path $systemQt -Directory | Where-Object { $_.Name -match '^\d+\.\d+\.\d+$' } | Select-Object -First 1
        $qt6ToolChain = Get-ChildItem -Path (Join-Path -Path $systemQt -ChildPath $qt6Version) -Directory | Where-Object { $_.Name -match '^msvc\d{4}_x64$' } | Select-Object -ExpandProperty Name
        $qt6BinDir = "$systemQt\$($qt6Version.Name)\$qt6ToolChain\bin"
        $qt6CMakeDir = "$systemQt\$($qt6Version.Name)\$qt6ToolChain\lib\cmake"

        if (-not (Test-Path -Path $qt6CMakeDir -PathType Container)) {
            Write-Host "Attempted to find the directory $qt6CMakeDir. Could NOT find a valid Qt6 installation." @warn_colors
        }
    }
    else {
        Write-Host "Could NOT find a Qt6 installation. No path to Qt6 was supplied." @warn_colors
    }
}

# Get ANTLR and Java
Set-Location -Path $projectDir

$antlrUri = "https://www.antlr.org/download/antlr-$antlrVersion-complete.jar"
$antlrOutput = "antlr-$antlrVersion-complete.jar"

Set-Location -Path "dependencies"

Write-Host "Downloading ANTLR... " @info_colors
Invoke-WebRequest -Uri $antlrUri -OutFile $antlrOutput

if (-not $noJava) {
    $javaExePath = Join-Path -Path $javaInstallDir -ChildPath "bin\java.exe"
}
else {
    $javaExePath = Join-Path -Path $env:JAVA_HOME -ChildPath "bin\java.exe"
}

$antlrExePath = "$dependenciesDir\$antlrOutput"
New-Item -ItemType Directory -Path $antlrExePath -ErrorAction SilentlyContinue
Move-Item -Path $antlrOutput -Destination $antlrExePath

# Set Conan
Set-Location -Path $projectDir

New-Item -ItemType Directory -Path "conan" -ErrorAction SilentlyContinue

$env:CONAN_HOME = Join-Path -Path (Get-Location) -ChildPath "conan"
$conanProfiles = Join-Path -Path $env:CONAN_HOME -ChildPath "profiles"
$defaultConanProfilePath = Join-Path -Path $conanProfiles -ChildPath "default"

New-Item -ItemType Directory -Force -Path $conanProfiles | Out-Null
$profileContent = @"
[settings]
arch=x86_64
build_type=$build
compiler=msvc
compiler.cppstd=14
compiler.runtime=dynamic
compiler.version=194
os=Windows
"@

Set-Content -Path $defaultConanProfilePath -Value $profileContent -Encoding UTF8

Write-Host "Default conan profile with content: " @info_colors
Get-Content $defaultConanProfilePath
Write-Host "written to location $defaultConanProfilePath" @info_colors

# Generate Cmake user presets JSON for MSVC Cmake configurations
$out = Join-Path -Path $projectDir -ChildPath "build"
$cacheVariables = @{
    CMAKE_C_COMPILER     = "cl"
    CMAKE_CXX_COMPILER   = "cl"
    ANTLR_EXECUTABLE     = Normalise-Path -path $antlrExePath
    Java_JAVA_EXECUTABLE = Normalise-Path -path $javaExePath
    MULTI_THREADING      = $threading
    MSVC_DEV             = "ON"
    BUILD_BENCHMARKS     = if ($benchmarks) { "ON" } else { "OFF" }
    CMAKE_PREFIX_PATH    = Normalise-Path -path "$qt6CMakeDir"
    CMAKE_MODULE_PATH    = "`$penv{CONAN_HOME}"
}

# For MSVC version != v143 latest, and Visual Studio generator specified, set toolset with cache variable
if ((-not [string]::IsNullOrEmpty($msvcVersion)) -and ($generator -eq "Visual Studio 17 2022")) {
    $cacheVariables["CMAKE_GENERATOR_TOOLSET"] = "version=$msvcVersion"
}

# For MSVC version != v143 latest, and Ninja generator specified, set toolset at preset level
if ((-not [string]::IsNullOrEmpty($msvcVersion)) -and ($generator -eq "Ninja")) {
    $toolset = @{
        value    = "version=$msvcVersion"
        strategy = "external"
    }
}

$cmakeUserPresets = [PSCustomObject]@{
    version              = 3
    cmakeMinimumRequired = @{
        major = 3
        minor = 21
    }
    configurePresets     = @()
}

$presets = @(
    [PSCustomObject]@{
        name        = "CLI-$build-MSVC"
        displayName = "CLI $build Build"
        description = "The preset for a CLI $build build on MSVC"
        generator   = $generator
        inherits    = @("CLI-$build")
    },
    [PSCustomObject]@{
        name        = "GUI-$build-MSVC"
        displayName = "GUI $build Build"
        description = "The preset for a GUI $build build on MSVC"
        generator   = $generator
        inherits    = @("GUI-$build")
    }
)

$environment = @{
    PATH       = "$(Normalise-Path -path $qt6BinDir);$(Normalise-Path -path $pythonEnvPath);`$penv{PATH}"
    CONAN_HOME = Normalise-Path -path $env:CONAN_HOME
}

foreach ($preset in $presets) {
    # Set CMake cache variables
    $preset | Add-Member -MemberType NoteProperty -Name cacheVariables -Value $cacheVariables

    # Set environment variables
    $preset | Add-Member -MemberType NoteProperty -Name environment -Value $environment

    # Set toolset
    if ($toolset) {
        $preset | Add-Member -MemberType NoteProperty -Name toolset -Value $toolset
    }

    $cmakeUserPresets.configurePresets += $preset
}

Write-Host "Outputting CMakeUserPresets Json for Dissolve MSVC configuration... " @info_colors
$cmakeUserPresetsJson = $cmakeUserPresets | ConvertTo-Json -Depth 10 -Compress

[System.IO.File]::WriteAllText(
    (Join-Path $projectDir "CMakeUserPresets.json"),
    $cmakeUserPresetsJson,
    (New-Object System.Text.UTF8Encoding($false))  # $false = no BOM
)

# Print resulting CMake user presets to CLI
Write-Output $cmakeUserPresetsJson