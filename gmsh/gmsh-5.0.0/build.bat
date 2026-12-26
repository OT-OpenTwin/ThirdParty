@echo off
setlocal
cd /d "%~dp0"
for /f "tokens=*" %%i in ('"%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath') do set "VSROOT=%%i"
call "%VSROOT%\VC\Auxiliary\Build\vcvars64.bat" || exit /b 1
set "LLVM=%CD%\..\LLVM-20.1.8"
set "PATH=%LLVM%\bin;%VSROOT%\Common7\IDE\CommonExtensions\Microsoft\CMake\Ninja;%PATH%"
set "LIB=%LLVM%\lib;%LIB%"
set "OC=%CD%\..\..\OpenCASCADE\OpenCASCADE-7.8.0-vc14-64"
cmake -S . -B build_clang -G Ninja -DCMAKE_BUILD_TYPE=Release -DGMSH_RELEASE=ON ^
 -DCMAKE_C_COMPILER=clang-cl -DCMAKE_CXX_COMPILER=clang-cl ^
 -DENABLE_BUILD_SHARED=ON -DENABLE_BUILD_DYNAMIC=ON -DENABLE_FLTK=OFF -DENABLE_OPENMP=ON ^
 "-DCMAKE_PREFIX_PATH=%OC%\opencascade-7.8.0;%OC%\opencascade-7.8.0\win64\vc14;%OC%\freetype-2.5.5-vc14-64" ^
 -DOpenMP_C_FLAGS=-openmp -DOpenMP_CXX_FLAGS=-openmp -DOpenMP_C_LIB_NAMES=libomp -DOpenMP_CXX_LIB_NAMES=libomp "-DOpenMP_libomp_LIBRARY=%LLVM%\lib\libomp.lib" || exit /b 1
cmake --build build_clang --target shared --parallel 14 -- -k 12 || exit /b 1
if not exist bin mkdir bin
for %%f in (gmsh.dll gmsh.dll.lib) do copy /Y build_clang\%%f bin\ || exit /b 1
copy /Y "%LLVM%\bin\libomp.dll" bin\ || exit /b 1
