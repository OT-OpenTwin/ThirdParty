# Gmsh 5.0.0 for OpenTwin on Windows x64

The TetMeshService links against bin/gmsh.dll.lib and uses api/gmsh.h_cwrap.
Deploy bin/gmsh.dll and bin/libomp.dll together. Gmsh and OpenTwin must use
the same OpenCASCADE build for importShapesNativePointer. This build uses
OpenCASCADE 7.8.0 and the dynamic MSVC runtime.

## Rebuilding

Use Visual Studio 2022 with the C++ and CMake tools, CMake 3.28 or later,
and [LLVM 20.1.8 for Windows x64](https://github.com/llvm/llvm-project/releases/download/llvmorg-20.1.8/LLVM-20.1.8-win64.exe).
Extract the LLVM package with 7-Zip into the sibling directory
gmsh/LLVM-20.1.8 (relative to the ThirdParty root). The build uses
bin/clang-cl.exe, bin/libomp.dll, lib/libomp.lib and lib/clang/20/include.
The compiler is only needed for a rebuild. The LLVM runtime license is in
LICENSE-OpenMP.txt.

Run build.bat in this directory. It initializes the VS x64 environment,
configures Ninja for a Release build with OpenMP and no FLTK, and copies
the DLLs and import library into bin. Use a fresh build_clang directory
when changing the toolchain. Verify the resulting SDK by building and
testing Services/TetMeshService in OpenTwin.

## Upstream and local changes

See the [Gmsh upgrade guide](../README.md) for the source patch, cancellation
points and verification steps when porting to another release.

[Official source archive](https://gmsh.info/src/gmsh-5.0.0-source.tgz)
(SHA-256 53c52947240ef56edd82ca568f82345a0b4b7814e6090bb473233dab32b56851).
The local variable names far in src/geo/OCCFace.cpp and near in
contrib/discreteCADModeler/DiscreteCADModeler.cpp were changed to isFar
and isNear to avoid Windows macros. See LICENSE.txt for the Gmsh license.

OpenTwin adds cooperative cancellation via api/gmshCancel.h. Deploy the
matching gmsh.dll with TetMeshService. Only gmshSetMeshCancellation(1)
may be called by the cancellation thread. The generator, Delaunay and
HXT loops and high-order conversion poll a process-wide atomic flag at
safe boundaries. A cancelled call can return normally with a partial mesh.
Discard that model and reset the flag with gmshSetMeshCancellation(0)
before starting the next run. Keep these patches when upgrading Gmsh.
