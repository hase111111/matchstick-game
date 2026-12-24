@echo off
setlocal
pushd "%~dp0.." || exit /b 1
if not exist "out\gcc\sunny_demo.exe" (
    echo sunny_demo.exe is missing. Run build.bat first. 1>&2
    popd
    exit /b 1
)
cd out\gcc || (popd & exit /b 1)
"sunny_demo.exe" %*
set "result=%errorlevel%"
popd
exit /b %result%
