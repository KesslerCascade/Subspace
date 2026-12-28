@rem Sets up the latest Visual Studio that is installed. The argument is 32 or 64.
@for /f "usebackq delims=" %%i in (`"%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do @set "VSDIR=%%i"
@if not defined VSDIR (
    echo Visual Studio with C++ was not found
    exit /b 1
)
@call "%VSDIR%\VC\Auxiliary\Build\vcvars%1.bat"
