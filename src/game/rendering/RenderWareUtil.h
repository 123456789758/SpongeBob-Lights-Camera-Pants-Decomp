#ifndef GAME_RENDERWAREUTIL_H
#define GAME_RENDERWAREUTIL_H

// The file name is made up (the original's isn't known).
// RenderWare frame, clump and material helpers (RenderWareUtil.cpp). The names are made up; unknown
// things keep their address names.

struct RwV3d;
struct RwMatrixTag;
struct RwFrame;
struct RwCamera;
struct RpClump;
struct RwSphere;
struct RpAtomic;
struct RpMaterial;
struct RpHAnimHierarchy;

// Moves a frame to a world position
void SetFramePosition(RwFrame* a_frame, const RwV3d* a_position);
// Transforms a frame by a world matrix (a_combine: 0 replaces, 1 and 2 combine)
RwFrame* TransformFrame(RwFrame* a_frame, const RwMatrixTag* a_matrix, int a_combine);
// Aims a matrix from a position at a target (a_up NULL for the world's up)
extern "C" void AimMatrix(RwMatrixTag* a_matrix, const RwV3d* a_position, const RwV3d* a_target,
                          const RwV3d* a_up);
// The same for a frame
extern "C" void AimFrame(RwFrame* a_frame, const RwV3d* a_position, const RwV3d* a_target,
                         const RwV3d* a_up);
// The sphere around a clump's atomics
RpClump* GetClumpBoundingSphere(RpClump* a_clump, RwSphere* a_sphere);
// Gives a clump another frame and returns the old one
RwFrame* SetClumpFrame(RpClump* a_clump, RwFrame* a_frame);
// The "BoneID" of a frame (-1 if it has none)
int GetBoneId(void* a_frame);
// The frame with a name in a frame's tree, or a clump's (NULL if none)
RwFrame* FindFrameByName(RwFrame* a_frame, const char* a_name);
void* FindClumpFrame(void* a_clump, const char* a_name);
// A frame's or material's name ("" if it has none)
const char* GetFrameName(RwFrame* a_frame);
const char* GetMaterialName(RpMaterial* a_material);
// Begin and end a camera update with the depth nudged towards the camera
RwCamera* EndNudgedUpdate(RwCamera* a_camera);
void BeginNudgedUpdate(RwCamera* a_camera);
// The first animation hierarchy among a clump's frames
RpHAnimHierarchy* FindClumpHierarchy(RpClump* a_clump);
// Tints an atomic by an RGBA color (NULL removes the tint)
RpAtomic* SetAtomicTint(RpAtomic* a_atomic, void* a_rgba);
// Orders two materials (0 if alike)
int CompareMaterials(RpMaterial* a_first, RpMaterial* a_second, unsigned char a_isStrict);

#endif
