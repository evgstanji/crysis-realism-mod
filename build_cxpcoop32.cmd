@echo off
rem CXPCoop: builds only CXPCoop.dll (32-bit, Release) from D:\Games\Crysis\cxp-coop
rem into D:\Games\Crysis\cxp-coop\build\Bin32. The coop launcher and test hook are not built.
rem After a change in a .h file add --clean-first (ninja may miss header dependencies).
set "VS=D:\Programs\Microsoft Visual Studio\18.2.0"
call "%VS%\VC\Auxiliary\Build\vcvars32.bat" >nul
if errorlevel 1 (
    echo VCVARS FAILED
    exit /b 1
)
set "PATH=%VS%\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin;%VS%\Common7\IDE\CommonExtensions\Microsoft\CMake\Ninja;%PATH%"
chcp 65001 >nul
set "B=D:\Games\Crysis\cxp-coop\build\Bin32"
if not exist "%B%\build.ninja" (
    cmake -S "D:\Games\Crysis\cxp-coop" -B "%B%" -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_C_COMPILER=cl -DCMAKE_CXX_COMPILER=cl
    if errorlevel 1 exit /b 1
)
cmake --build "%B%" --target CXPCoop %*
exit /b %errorlevel%
