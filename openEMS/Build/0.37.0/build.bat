@echo off
setlocal
pushd "%~dp0" || exit /b 1
set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
for /f "usebackq tokens=*" %%i in (`call "%VSWHERE%" -latest -products * -version "[17,18)" -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VS=%%i"
if not defined VS goto failed
call "%VS%\VC\Auxiliary\Build\vcvars64.bat" || goto failed
set "PATH=%VS%\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin;%VS%\Common7\IDE\CommonExtensions\Microsoft\CMake\Ninja;%PATH%"
set "ZLIB=%CD%\..\..\..\zlib\zlib-1.4\windows\Release"
cmake -P prepare.cmake || goto failed
cmake -S work/hdf5-2.2.0 -B work/hdf-build -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_TRY_COMPILE_CONFIGURATION=Release ^
 -DBUILD_SHARED_LIBS=OFF -DHDF5_BUILD_HL_LIB=ON -DBUILD_TESTING=OFF -DHDF5_BUILD_TOOLS=OFF -DHDF5_BUILD_EXAMPLES=OFF ^
 -DHDF5_ENABLE_ZLIB_SUPPORT=ON -DHDF5_USE_ZLIB_STATIC=ON -DZLIB_INCLUDE_DIR="%ZLIB%\include" -DZLIB_LIBRARY_RELEASE="%ZLIB%\lib\libzs.lib" ^
 -DCMAKE_INSTALL_PREFIX="%CD%\work\sdk" || goto failed
cmake --build work/hdf-build --parallel 6 || goto failed
cmake --install work/hdf-build || goto failed
cmake -S . -B work/solver -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_TRY_COMPILE_CONFIGURATION=Release || goto failed
cmake --build work/solver --target openEMS --parallel 5 || goto failed
cmake --install work/solver --prefix "%CD%\work\stage" || goto failed
if /I "%~1"=="install" (
    cmake --install work/solver --prefix "%CD%\..\..\openEMS_v0.37.0" || goto failed
)
popd
exit /b 0
:failed
echo openEMS build failed.
popd
exit /b 1
