#ifndef GAME_FRAMINGCAMERAMODE_H
#define GAME_FRAMINGCAMERAMODE_H

#include "engine/camera/CameraMode.h"
#include "engine/physics/CollisionMeshData.h"
#include "engine/objects/ModelObject.h"
#include "game/rendering/BlobShadows.h"
#include "game/system/GameObjectType.h"

// The file name is made up (the original's isn't known).
// The camera mode that frames the objects the camera tracks (FramingCameraMode.cpp), and the object
// that casts a blob shadow (rendering/PlayerShadow.cpp). The names are made up; unknown ones keep
// their addresses.

struct FramingCameraData {
    /* 0x00 */ int m_mode;
    /* 0x04 */ float m_fovFractionX;
    /* 0x08 */ float m_fovFractionY;
    /* 0x0C */ float m_minDistance;
    /* 0x10 */ float m_maxDistance;
    /* 0x14 */ float m_offsetX;
    /* 0x18 */ float m_offsetY;
    /* 0x1C */ float m_offsetZ;
    /* 0x20 */ float m_moveTime;
    /* 0x24 */ float m_moveInTime;
    /* 0x28 */ float m_moveOutTime;
    /* 0x2C */ bool m_limitHeight;
    /* 0x30 */ float m_minHeight;
    /* 0x34 */ float m_maxHeight;
};

// Keeps the tracked objects in view, looking along the normal of a fixed plane
class FramingCameraMode : public CameraMode {
public:
    // Inlined into CreateFramingCameraMode, so it has no address of its own
    FramingCameraMode() {
        m_axes.flags = 0;
        m_fovFractionX = 0.8f;
        m_fovFractionY = 0.7f;
        m_minDistance = 10.0f;
        m_maxDistance = 50.0f;
        m_offset.x = m_offset.y = m_offset.z = 0.0f;
        m_moveTime = 0.4f;
        m_moveInTime = 2.0f;
        m_moveOutTime = 0.2f;
        m_viewPlane.m_normal = Vector3(0.0f, 0.0f, 1.0f);
        m_viewPlane.m_distance = 0.0f;
        // The identity
        m_axes.right.x = 1.0f;
        m_axes.up.x = 0.0f;
        m_axes.at.x = 0.0f;
        m_axes.pos.x = 0.0f;
        m_axes.right.y = 0.0f;
        m_axes.up.y = 1.0f;
        m_axes.at.y = 0.0f;
        m_axes.pos.y = 0.0f;
        m_axes.right.z = 0.0f;
        m_axes.up.z = 0.0f;
        m_axes.at.z = 1.0f;
        m_axes.pos.z = 0.0f;
        m_axes.flags = 0;
        m_axes.pad1 = 0;
        m_axes.pad2 = 0;
        m_axes.pad3 = 0;
        m_minHeight = -3.4028235e38f;
        m_maxHeight = 3.4028235e38f;
    }
    virtual ~FramingCameraMode();
    virtual void Update(float a_dt);

    // Also sets the view's axes from the plane's normal
    void SetViewPlane(const Plane* a_plane);

    void SetHeightRange(float a_low, float a_high) {
        m_minHeight = a_low;
        m_maxHeight = a_high;
    }

    /* 0x74 */ float m_fovFractionX;  // of the field of view across that the objects may fill
    /* 0x78 */ float m_fovFractionY;  // and up
    /* 0x7C */ float m_minDistance;   // from the nearest object along the view
    /* 0x80 */ float m_maxDistance;
    /* 0x84 */ Vector3 m_offset;      // across, up and along
    /* 0x90 */ float m_moveTime;      // eases the position
    /* 0x94 */ float m_moveInTime;    // eases moving forward
    /* 0x98 */ float m_moveOutTime;   // and back
    /* 0x9C */ Plane m_viewPlane;
    /* 0xAC */ Vector3Inline unkAC;    // never used
    /* 0xB8 */ Vector3Inline unkB8;    // never used
    /* 0xC4 */ Vector3Inline unkC4;    // never used
    /* 0xD0 */ Matrix m_axes;          // the view's
    /* 0x110 */ float m_minHeight;     // the objects' heights are clamped to these
    /* 0x114 */ float m_maxHeight;
};

// Makes the mode (a_data may be NULL)
CameraMode* CreateFramingCameraMode(Camera* a_camera, PartData* a_data);

// What a shadowed object is made from
struct PlayerShadowData : public ObjectData {
    /* 0x60 */ PartData* m_renderData;
    /* 0x64 */ PartData* m_moveData;
    /* 0x68 */ void* m_collideData;
    /* 0x6C */ const char* m_modelName;  // its model, and the model its shadow is cast by
    /* 0x70 */ const char* m_casterModelName;
    /* 0x74 */ float m_width;  // the shadow's size
    /* 0x78 */ float m_depth;
    /* 0x7C */ float m_height;
    /* 0x80 */ float m_maxDistance;
    /* 0x84 */ float m_fadeDistance;
    /* 0x88 */ const char* m_boneName;  // the bone it follows
    /* 0x8C */ bool m_hidesWhenAttached;
    /* 0x8D */ bool m_ignoresCollision;
    /* 0x8E */ bool m_followsOwnOffset;
    /* 0x8F */ bool m_usesOwnMatrix;
    /* 0x90 */ bool m_alwaysShown;
    /* 0x94 */ Vector3 m_offset;  // its offset
};

// An object that casts a blob shadow
class PlayerShadow : public ModelObject, public ShadowCaster {
public:
    PlayerShadow(const GameObjectHandle& a_handle);
    virtual ~PlayerShadow();
    virtual bool Init(World* a_world, ObjectData* a_data);
    virtual bool Unload();
    virtual void OnLoaded();
    // 0x801CFBD4
    virtual unsigned int GetType() {
        return GOT_PLAYER_SHADOW;
    }
    virtual void* GetShadowTexture();
    virtual bool IsShadowShown();
    virtual void GetShadowPosition(Vector3* a_position);
    virtual Zone* GetShadowZone();
    virtual RwMatrixTag* GetShadowMatrix();
    virtual void ScaleShadow(float* a_width, float* a_depth);
    virtual void RenderShadowTexture(RwCamera* a_camera);

    // Starts or stops rendering its model into the shadow's texture
    void SetShadowEnabled(bool a_isOn);
    // The model of the object it's attached to, and that object
    class IRender* GetParentRender();
    GameObject* GetParentObject();

    /* 0x88 */ RpClump* m_model;      // the model the shadow is cast by
    /* 0x8C */ RwTexture* m_texture;    // the shadow
    /* 0x90 */ RwRaster* m_blurRaster;     // and a raster to blur it in
    /* 0x94 */ unsigned char m_modelResource;  // the index of its model's resource
    /* 0x95 */ unsigned char m_casterResource;  // and of the one the shadow is cast by
    /* 0x96 */ bool m_isEnabled;
    /* 0x98 */ Vector3 m_offset;
    /* 0xA4 */ const char* m_boneName;
    /* 0xA8 */ bool m_hidesWhenAttached;
    /* 0xA9 */ bool m_ignoresCollision;
    /* 0xAA */ bool m_followsOwnOffset;
    /* 0xAB */ bool m_usesOwnMatrix;
    /* 0xAC */ bool m_alwaysShown;
    /* 0xB0 */ int m_boneId;  // the bone's index (-1 until found)
};

#endif
