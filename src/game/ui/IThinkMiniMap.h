#ifndef GAME_ITHINKMINIMAP_H
#define GAME_ITHINKMINIMAP_H

#include "engine/objects/GameObject.h"
#include "engine/objects/ScriptedObject.h"
#include "engine/physics/Transform.h"
#include "engine/memory/EngineHeap.h"
#include "game/util/ObjectHashTable.h"

// The file name is made up (the original's isn't known).
// The mini map, a think part (IThinkMiniMap.cpp). The names are made up.

class gmMachine;
class TextureWidget;
struct HUDView;
struct Vector2;

struct MiniMapUV {
    MiniMapUV() { m_u0 = m_v0 = m_u1 = m_v1 = 0.0f; }
    MiniMapUV(float a_u0, float a_v0, float a_u1, float a_v1)
        : m_u0(a_u0), m_v0(a_v0), m_u1(a_u1), m_v1(a_v1) {}
    MiniMapUV(const MiniMapUV& a_uv)
        : m_u0(a_uv.m_u0), m_v0(a_uv.m_v0), m_u1(a_uv.m_u1), m_v1(a_uv.m_v1) {}
    MiniMapUV& operator=(const MiniMapUV& a_uv) {
        m_u0 = a_uv.m_u0;
        m_v0 = a_uv.m_v0;
        m_u1 = a_uv.m_u1;
        m_v1 = a_uv.m_v1;
        return *this;
    }

    /* 0x00 */ float m_u0;
    /* 0x04 */ float m_v0;
    /* 0x08 */ float m_u1;
    /* 0x0C */ float m_v1;
} __attribute__((aligned(16)));

struct MiniMapSize {
    MiniMapSize() { m_width = m_height = 0.0f; }
    MiniMapSize& operator=(const MiniMapSize& a_size) {
        m_width = a_size.m_width;
        m_height = a_size.m_height;
        return *this;
    }

    /* 0x00 */ float m_width;
    /* 0x04 */ float m_height;
};

// An object shown on the map
struct MiniMapItem {
    MiniMapItem() : m_widget(0), m_sortWeight(0.0f), m_isTurning(false), m_isClipped(true) {}

    ~MiniMapItem() {}

    /* 0x00 */ MiniMapSize m_size;  // on the map
    /* 0x10 */ MiniMapUV m_uv;
    /* 0x20 */ GameObjectHandle m_object;
    /* 0x24 */ TextureWidget* m_widget;
    /* 0x28 */ float m_sortWeight;  // higher ones come first
    /* 0x2C */ bool m_isTurning;    // whether it turns with the object
    /* 0x2D */ bool m_isClipped;    // whether it's cut off at the edge of the map
};

// The map's settings, copied from the data it's made from
struct MiniMapSettings {
    /* 0x00 */ Vector3 m_worldMin;  // the corners of the part of the world it shows
    /* 0x0C */ Vector3 m_worldMax;
    /* 0x18 */ Vector3 m_up;
    /* 0x24 */ Vector3 m_normal;
    /* 0x30 */ float m_screenX;  // where it is on screen
    /* 0x34 */ float m_screenY;
    /* 0x38 */ float m_screenWidth;
    /* 0x3C */ float m_screenHeight;
    /* 0x40 */ const char* m_textureName;
};

// The data it's made from (only the parts used)
struct MiniMapData : public ScriptedObjectData {
    /* 0x78 */ MiniMapSettings m_settings;
};

// The camera over the map
struct MiniMapCamera : public Transform {
    MiniMapCamera() {
        SetColumns(1.0f, 0.0f, 0.0f, 0.0f,
                   0.0f, 1.0f, 0.0f, 0.0f,
                   0.0f, 0.0f, 1.0f, 0.0f);
    }

    // Only the constructor uses it
    void SetColumns(float x0, float x1, float x2, float x3, float y0, float y1, float y2, float y3,
                    float z0, float z1, float z2, float z3) {
        m_right.x = x0;
        m_up.x = x1;
        m_at.x = x2;
        m_pos.x = x3;
        m_right.y = y0;
        m_up.y = y1;
        m_at.y = y2;
        m_pos.y = y3;
        m_right.z = z0;
        m_up.z = z1;
        m_at.z = z2;
        m_pos.z = z3;
        m_flags = 0;
        m_pad1 = 0;
        m_pad2 = 0;
        m_pad3 = 0;
    }
};

// Its inverse (only its flags are set)
struct MiniMapInverse : public Transform {
    MiniMapInverse() { m_flags = 0; }
    void operator=(const Transform& a_matrix) {
        *reinterpret_cast<MatrixData*>(this) = reinterpret_cast<const MatrixData&>(a_matrix);
    }
};

// A direction that may not be set
struct MiniMapAxis {
    MiniMapAxis() : m_isSet(false) {}

    /* 0x00 */ RwV3d m_vector;
    /* 0x0C */ bool m_isSet;
};

// Shows a part of the world from above, and objects on it
class IThinkMiniMap : public IThink {
public:
    typedef ObjectHashTable<unsigned int, MiniMapItem> Table;

    IThinkMiniMap();
    virtual ~IThinkMiniMap();
    virtual void Update(float a_dt);
    virtual bool Activate();
    virtual void Release();
    virtual void Deactivate();

    // Lays out the widgets in their drawing order
    void SortItems();
    // Puts an item's widget where its object is
    void UpdateItemWidget(const HUDView* a_view, const MiniMapItem* a_item);
    // Cuts one axis of a picture and its texture coordinates to a_min..a_max
    void ClipToRange(float a_min, float a_max, float* a_center, float* a_size, float* a_uvStart,
                     float* a_uvEnd, bool a_force);
    Vector2 WorldToMap(const Vector3& a_pos);
    void Setup();
    void PlaceCamera();
    // Places the map's picture
    void UpdateBacking();
    // False if the object isn't on the map
    bool SetItemUV(GameObject* a_object, float a_u0, float a_v0, float a_u1, float a_v1) {
        MiniMapItem* item = m_items.Find(a_object->m_handle.m_value);
        if (item == 0) {
            return false;
        }
        item->m_uv.m_u0 = a_u0;
        item->m_uv.m_v0 = a_v0;
        item->m_uv.m_u1 = a_u1;
        item->m_uv.m_v1 = a_v1;
        return true;
    }
    void AddItem(const GameObject* a_object, const String& a_texture, float a_width, float a_height,
                 bool a_turns, const MiniMapUV& a_uv, bool a_clip);
    TextureWidget* CreateItemWidget(const String& a_texture);
    // Makes the widget of the map's picture
    void CreateBackingWidget();

    /* 0x28 */ MiniMapSettings m_settings;
    /* 0x70 */ MiniMapCamera m_camera;
    /* 0xB0 */ MiniMapInverse m_inverseCamera;
    /* 0xF0 */ float m_worldWidth;  // the size of the part of the world shown
    /* 0xF4 */ float m_worldHeight;
    /* 0xF8 */ float m_zoom;
    /* 0xFC */ bool m_isVisible;
    /* 0x100 */ MiniMapAxis m_sortOrigin;  // items are sorted by how far along m_sortDirection
    /* 0x110 */ MiniMapAxis m_sortDirection;  // from here they are
    /* 0x120 */ Table m_items;                // by their object's handle
    /* 0x12C */ Array<MiniMapItem*> m_sortedItems;
    /* 0x13C */ Array<TextureWidget*> m_sortedWidgets;  // their widgets, back to front
    /* 0x14C */ String m_sortingTexture;  // only items with this texture are sorted
    /* 0x150 */ GameObjectHandle m_trackedObject;  // the object it follows
    /* 0x154 */ TextureWidget* m_backingWidget;    // the map's picture
};

IThinkMiniMap* CreateIThinkMiniMap(GameObject* a_owner, MiniMapData* a_data);
void BindMiniMapLib(gmMachine* a_machine);

#endif
