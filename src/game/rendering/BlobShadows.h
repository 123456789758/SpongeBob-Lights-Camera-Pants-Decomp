#ifndef GAME_BLOBSHADOWS_H
#define GAME_BLOBSHADOWS_H

// The file name is made up (the original's isn't known).
// Blob shadows: the base of what casts them, and the manager that keeps and draws them
// (BlobShadows.cpp). The names are made up; unknown things keep their address names.

#include "engine/objects/ModelObject.h"
#include "engine/physics/CollisionMeshData.h"
#include "engine/text/TextRenderer.h"
#include "engine/memory/EngineHeap.h"
#include "engine/objects/GameObject.h"
#include "gmHash.h"

struct RpClump;
struct RpWorld;
struct RwCamera;
struct RwRaster;
struct RwTexture;
class CollisionObject;
class IRender;

class ShadowCaster;

// A shadow, kept in a hash table by its caster
struct Shadow : public gmHashNode<unsigned int, Shadow> {
    Shadow() {
        m_size = 0.0f;
        m_triangles = 0;
        m_triangleCount = 0;
        m_caster = 0;
        m_key = 0;
    }
    ~Shadow();
    const unsigned int& GetKey() const { return m_key; }
    ShadowCaster* GetCaster() const { return m_caster; }
    void SetCaster(ShadowCaster* a_caster);

    /* 0x04 */ Shadow* unk4;                       // never used
    /* 0x08 */ struct ShadowTriangle* m_triangles; // the ground it falls on
    /* 0x0C */ unsigned int m_triangleCount;
    /* 0x10 */ Vector3 m_center; // of the box the triangles were collected in
    /* 0x1C */ float m_size;     // that box's half width (0: not collected yet)
    /* 0x20 */ ShadowCaster* m_caster;
    /* 0x24 */ unsigned int m_key; // the caster's address
};

// Something that casts a blob shadow
class ShadowCaster {
public:
    ShadowCaster();
    virtual ~ShadowCaster();
    virtual void* GetShadowTexture() = 0;                 // the shadow's RwTexture
    virtual bool IsShadowShown() = 0;                  // whether to draw it
    virtual void GetShadowPosition(Vector3* a_position) = 0;
    virtual Zone* GetShadowZone() = 0;                 // the zone it's in
    virtual RwMatrixTag* GetShadowMatrix() = 0;          // the direction it faces
    virtual void ScaleShadow(float* a_width, float* a_depth) {} // 0x801D18C4
    // Renders its model into its texture
    virtual void RenderShadowTexture(RwCamera* a_camera) {} // 0x801D18C0
    float GetWidth() const { return m_width * (1.0f / 255.0f); }
    float GetDepth() const { return m_depth * (1.0f / 255.0f); }
    float GetHeight() const { return m_height * (1.0f / 255.0f); }

    /* 0x04 */ unsigned char m_width;    // the shadow box, in 1/255 units
    /* 0x05 */ unsigned char m_depth;
    /* 0x06 */ unsigned short m_height;
    /* 0x08 */ float m_maxDistance;  // from the camera; no shadow beyond it
    /* 0x0C */ float m_fadeDistance; // it fades out over this much before m_maxDistance
    /* 0x10 */ int unk10;  // never used
    /* 0x14 */ Shadow* m_shadow;
};

// A triangle a shadow falls on
struct ShadowTriangle {
    /* 0x00 */ Vector3 m_corners[3];
    /* 0x24 */ Vector3 m_normal;
};

typedef gmHash<unsigned int, Shadow> ShadowTable;

// Keeps and draws the blob shadows
class ShadowManager {
public:
    ShadowManager();
    virtual ~ShadowManager();

    void RenderTextures(); // not in the game
    void Draw();    // draws the shadows
    void AddShadow(ShadowCaster* a_caster);
    void RemoveShadow(ShadowCaster* a_caster);
    void RemoveAll(); // removes all shadows

    /* 0x04 */ ShadowTable m_table;
    // Work lists, kept to save allocations
    /* 0x10 */ Array<int> m_polygons;
    /* 0x20 */ Array<ShadowTriangle> m_triangles;
    /* 0x30 */ Array<TextVertex3D> m_vertices;
    /* 0x40 */ Array<CollisionObject*> m_objects;
    /* 0x50 */ RwCamera* m_camera; // for rendering the casters' textures
    /* 0x54 */ RpWorld* m_world;   // the camera's
};

// Set on a caster's model part to be called before it's drawn: adds its shadow
void ShadowPreDraw(IRender* a_part);

#endif
