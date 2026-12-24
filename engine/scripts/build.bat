@echo off
setlocal
pushd "%~dp0.." || exit /b 1
cmake --preset gcc
if not errorlevel 1 cmake --build --preset gcc
set "result=%errorlevel%"
popd
exit /b %result%
