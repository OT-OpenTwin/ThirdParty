// OpenTwin extension for Gmsh 5.0. Only this flag may be changed from another
// thread. A stopped mesh must be discarded. Reset before the next operation.
#pragma once
#ifdef __cplusplus
extern "C" {
#endif
#if defined(_WIN32) && defined(GMSH_DLL_EXPORT)
__declspec(dllexport)
#endif
void gmshSetMeshCancellation(int requested);
int gmshMeshCancelled(void);
#ifdef __cplusplus
}
#endif
