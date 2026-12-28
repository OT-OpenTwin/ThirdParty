# Updating Gmsh for OpenTwin

TetMeshService uses a locally built Gmsh DLL with cooperative cancellation.
The current service cannot load if the DLL lacks `gmshSetMeshCancellation`.
Keep this guide outside the versioned source directories. The
[5.0.0 build notes](gmsh-5.0.0/OpenTwin-build.md) record the source checksum,
toolchain, OpenCASCADE version and Windows compatibility edits.

## 1. Prepare the new version

Extract the official sources into a new sibling of `gmsh-5.0.0`. Keep the old
version available for comparison. Record the archive URL and checksum, keep
the upstream licenses and review the new release for native cancellation
support. If it covers all required algorithms, consider adapting the service
to that API instead of maintaining the hooks below.

Copy and review `build.bat`, `OpenTwin-build.md` and the OpenMP runtime license.
Check whether the Windows macro conflicts with `far` in `src/geo/OCCFace.cpp`
and `near` in `contrib/discreteCADModeler/DiscreteCADModeler.cpp` still require
the local renames to `isFar` and `isNear`. These edits predate the cancellation
patch. Adapt [the ignore rules](.gitignore) for the new build directory.

## 2. Transfer the cancellation patch

Use [opentwin-gmsh-cancellation.patch](opentwin-gmsh-cancellation.patch)
directly. It contains the 11 source changes from the OpenTwin 5.0.0 import
(`e365afc379c`) to the cancellation revision (`e2d24e7528a`). All paths are
relative to the Gmsh source root. Run PowerShell from the **ThirdParty
repository root** and replace `X.Y.Z` with the target version.

```powershell
$target = 'gmsh/gmsh-X.Y.Z'
$patch = 'gmsh/opentwin-gmsh-cancellation.patch'
git apply --stat $patch
git apply --check --directory=$target $patch
```

After a successful check, apply the patch in the same shell.

```powershell
git apply --directory=$target $patch
git status --short -- $target
```

If the check fails, inspect the patch and port the affected loops by purpose.
Even when it applies cleanly, check for new implementations behind the same
algorithm settings. Compare any later OpenTwin changes against this baseline.

## 3. Review the cancellation points

| File in Gmsh | Behaviour to preserve |
| --- | --- |
| `api/gmshCancel.h` | C-compatible declarations for C++ and HXT C sources. Export the setter from the Windows DLL with C linkage. Keep this header separate from generated API files. |
| `src/mesh/Generator.cpp` | Own the single process-wide atomic flag, initially false. Skip pending edge and face jobs, stop between volume components and return at dimension boundaries. |
| `src/mesh/meshGFaceDelaunay.cpp` and `meshGFaceDelaunayFlat.cpp` | Stop the surface insertion and active-triangle loops, including frontal variants. |
| `src/mesh/meshGRegionDelaunay.cpp` and `meshGRegionDelaunayFlat.cpp` | Stop volume point insertion between iterations. |
| `src/mesh/meshGRegionParallelDelaunay.cpp` | Stop refinement rounds. In 5.0.0 return 0 after cancelled refinement to avoid a fallback. After optimization skip export only for the final mesh (`!points`). Intermediate point meshes still need their vertex mapping. Recheck return conventions on upgrade. |
| `src/mesh/meshGRegionParallelOptimize.cpp` | Stop optimization rounds, skip pending work and suppress Steiner point insertion. |
| `contrib/hxt/tetMesh/src/hxt_tetRefine.c` and `hxt_tetOpti.c` | Poll at refinement and optimization iteration boundaries. Ensure both C objects can link to the internal getter. |
| `src/mesh/HighOrder.cpp` | Stop between edges, faces and regions. Skip the final high-order quality check on cancellation. |

Keep checks at consistent mesh states. Let workers finish their current unit
of work and reach required OpenMP barriers. Preserve lock release and cleanup.
Avoid exceptions through C or OpenMP and avoid terminating worker threads.
Cancellation latency depends on the longest uninterrupted unit of work.

### Contract with TetMeshService

* The lifecycle is in `OpenTwin/Services/TetMeshService/include/MeshingRun.h`.
  The service reserves one run per process. The owner clears the flag with
  `gmshSetMeshCancellation(0)` at start and teardown.
* The abort handler calls `gmshSetMeshCancellation(1)`. This is the only Gmsh
  call made by the cancelling thread. The internal `gmshMeshCancelled()`
  reads a relaxed atomic boolean. It does not synchronize access to mesh data.
* A cancelled generation can return normally with an incomplete mesh. The
  meshing thread checks the service cancellation state, stops logging,
  finalizes Gmsh and discards the result. Never infer success from the Gmsh
  return value alone. Keep the old mesh until publication begins.
* CAD model building uses separate OpenCASCADE progress callbacks and service
  checks in `src/ModelBuilder.cpp`. These remain necessary even if Gmsh adds
  native cancellation. The final model replacement cannot be interrupted.

## 4. Rebuild and verify

1. Run `build.bat` in the new source directory with a fresh `build_clang`.
   Match OpenTwin's OpenCASCADE build and runtime because
   `importShapesNativePointer` passes native shapes across the DLL boundary.
   In a Visual Studio developer shell, verify the exported symbol with
   `dumpbin /exports bin\gmsh.dll | Select-String gmshSetMeshCancellation`.
2. Update `GMSH_ROOT_INC` and `GMSH_ROOT_BIN` in `ThirdParty/SetupEnvironment.py`.
   Refresh the developer environment and verify that the headers, import
   library and runtime DLL all come from the new version.
3. In `OpenTwin/Services/TetMeshService` run `build.bat RELEASE` followed by
   `test.bat RELEASE`. Repeat for Debug. Check especially
   `AbortDuringModelBuildingStopsSelection` and `AbortDuringEdgeMeshingAndRestart`.
4. Deploy the rebuilt service with `bin/gmsh.dll` and `bin/libomp.dll`.
   Restart the services. Use a sufficiently large model with an existing mesh.
   Abort separately during CAD construction, surface meshing, Delaunay,
   Parallel Delaunay, HXT, optimization and high-order conversion.
5. Verify the abort message, closed progress bar, unlocked UI and unchanged
   previous mesh. Remaining selections and a waiting GetDP run must stop.
   Immediately run again without restarting. Verify successful generation and
   compare the mesh quality with a normal run.

After porting, refresh the patch for the next upgrade. Set `$base` and
`$ported` to the new import and cancellation revisions and reuse `$target`
and `$patch` from section 2. Adjust the source directories if needed.

```powershell
git diff --relative=$target --output=$patch $base $ported -- "$target/api" "$target/src" "$target/contrib"
git apply --reverse --check --directory=$target $patch
```

Update the revision IDs, file count and cancellation points in this guide.
