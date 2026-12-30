@echo off
setlocal

set "PROJECT_DIR=%~dp0.."
for %%I in ("%PROJECT_DIR%") do set "PROJECT_DIR=%%~fI"
set "PROJECT=%PROJECT_DIR%\BadThefAuto.uproject"

if not defined UE_5_9_ROOT set "UE_5_9_ROOT=%ProgramFiles%\Epic Games\UE_5.9"
set "UAT=%UE_5_9_ROOT%\Engine\Build\BatchFiles\RunUAT.bat"

if not exist "%PROJECT%" (
    echo ERROR: Unreal project not found: "%PROJECT%"
    exit /b 1
)
if not exist "%PROJECT_DIR%\Content\Maps\BankPrologue.umap" (
    echo ERROR: Game map is missing: "%PROJECT_DIR%\Content\Maps\BankPrologue.umap"
    echo Open Unreal Engine 5.9 and run Content\Python\CreateBankPrologueMap.py before packaging.
    exit /b 3
)
if not exist "%UAT%" (
    echo ERROR: RunUAT.bat not found: "%UAT%"
    echo Set UE_5_9_ROOT to your Unreal Engine 5.9 installation directory.
    exit /b 2
)

call "%UAT%" BuildCookRun -project="%PROJECT%" -noP4 -platform=Android -clientconfig=Development -cook -build -stage -pak -package -archive -archivedirectory="%PROJECT_DIR%\Build\Android" -cookflavor=ASTC -utf8output
if errorlevel 1 (
    echo ERROR: Unreal Android packaging failed. Check Android SDK/NDK/JDK in Project Settings.
    exit /b 3
)

echo Android Development package archived under "%PROJECT_DIR%\Build\Android".
exit /b 0
