// The file name is made up (the original's isn't known).
// The mini map: a camera looking down on a part of the world, a picture of it on the HUD, and widgets
// showing where objects are on it, turned or cut off at its edge and drawn back to front. Then its
// script functions, named after them (real); the gmf prefix and the other names are made up.
#include "game/ui/IThinkMiniMap.h"
#include "game/minigames/downtown/ropeburn/RBWinch.h"
#include "game/util/MotionUtil.h"
#include "game/ui/DisplayLayout.h"
#include "game/ui/widgets/TextureWidget.h"
#include "game/ui/SBHUDisplayModule.h"
#include "engine/math/Vector3Normalize.h"
#include "engine/physics/CollisionMeshData.h"
#include "engine/objects/parts/IPfx.h"
#include "engine/math/MatrixUtil.h"
#include "engine/macros.h"
#include "engine/util/Construct.h"
#include "game/system/GameObjectType.h"
#include "gmThread.h"
#include "gmMachine.h"
#include "gmVector3Lib.h"
#include "engine/math/VectorSet.h"
#include <math.h>
#include <new>
#include <stdlib.h>
#include <string.h>

// The HUD's resolution and aspect ratios
struct HUDView {
    HUDView() {
        m_resolution.y = 0.0f;
        m_resolution.x = 0.0f;
        m_screenAspect = 0.0f;
        m_viewAspect = 0.0f;
        m_aspectRatio = 0.0f;
    }

    /* 0x00 */ Vector2 m_resolution;
    /* 0x08 */ float m_screenAspect;
    /* 0x0C */ float m_viewAspect;
    /* 0x10 */ float m_aspectRatio;
};

inline Vector3::Vector3() {}

static DisplayLayout* GetHUDLayout();
static int CompareMiniMapItems(const void* a_first, const void* a_second);

#pragma explicit_zero_data on
float g_defaultSortWeight = 0.0f;
#pragma explicit_zero_data off

static const char s_backingWidgetName[] = "MiniMapBackingTexture";

// The map's size in the world, corner to corner
static inline void GetMapExtent(Vector3& a_extent, const MiniMapSettings& a_settings)
{
    SetDifference(a_extent, a_settings.m_worldMax, a_settings.m_worldMin);
}

static inline float HeadingTo(float a_x, float a_y, float a_fromX, float a_fromY)
{
    return GetHeading2D(a_x - a_fromX, a_y - a_fromY);
}

// 0x802AE2AC
IThinkMiniMap::IThinkMiniMap()
    : IThink(0, UPDATE_IN_SHOWN_ZONE, 0), m_worldWidth(0.0f), m_worldHeight(0.0f), m_zoom(1.0f), m_isVisible(true),
      m_items(0x80), m_backingWidget(0)
{
}

// 0x802AE3B8
IThinkMiniMap::~IThinkMiniMap()
{
}

// 0x802AE46C
IThinkMiniMap* CreateIThinkMiniMap(GameObject* a_owner, MiniMapData* a_data)
{
    IThinkMiniMap* map = (IThinkMiniMap*)MemAlloc(sizeof(IThinkMiniMap), 0);
    ConstructAt(map);
    map->SetOwner(a_owner);
    map->m_settings = a_data->m_settings;
    BindMiniMapLib(g_scriptMachine);
    return map;
}

// 0x802AE568
void IThinkMiniMap::Release()
{
    this->~IThinkMiniMap();
    MemFree(this);
}

// 0x802AE5AC
void IThinkMiniMap::Update(float a_dt)
{
    if (!m_isVisible) {
        return;
    }
    PlaceCamera();
    UpdateBacking();
    SBHUDisplayModule* hud = GetHUD();
    HUDView view;
    hud->GetResolution(&view.m_resolution);
    view.m_screenAspect = hud->GetScreenAspect();
    view.m_viewAspect = hud->GetAspectRatio();
    view.m_aspectRatio = view.m_screenAspect / view.m_viewAspect;
    SortItems();
    for (Table::Iterator it(&m_items); it.m_node != 0; it.Next()) {
        UpdateItemWidget(&view, &it.m_node->m_value);
    }
}

// 0x802AE700
void IThinkMiniMap::SortItems()
{
    if (m_sortedItems.m_size == 0) {
        return;
    }
    bool useAxis = m_sortOrigin.m_isSet && m_sortDirection.m_isSet;
    for (unsigned int i = 0; i < m_sortedItems.m_size; i++) {
        MiniMapItem* item = m_sortedItems.m_data[i];
        //! @bug: items are never removed: once a sorted item's object is destroyed, this is NULL and both
        //! branches read through it. Nothing uses the sorting, though.
        GameObject* object = GetObject(item->m_object);
#if FIX_BUGS
        // the item of a destroyed object keeps its weight (its widget gets hidden)
        if (object == 0) {
            continue;
        }
#endif
        if (useAxis) {
            const RwV3d& pos = object->m_frame->modelling.pos;
            float offsetX = pos.x - m_sortOrigin.m_vector.x;
            float offsetY = pos.y - m_sortOrigin.m_vector.y;
            float offsetZ = pos.z - m_sortOrigin.m_vector.z;
            item->m_sortWeight =
                offsetX * m_sortDirection.m_vector.x + offsetY * m_sortDirection.m_vector.y +
                offsetZ * m_sortDirection.m_vector.z;
        } else {
            item->m_sortWeight = object->m_script->GetFloat("m_miniMapWeight", g_defaultSortWeight);
        }
    }
    qsort(m_sortedItems.m_data, m_sortedItems.m_size, sizeof(MiniMapItem*), CompareMiniMapItems);
    for (unsigned int i = 0; i < m_sortedWidgets.m_size; i++) {
        TextureWidget* widget = m_sortedWidgets.m_data[i];
        MiniMapItem* item = m_sortedItems.m_data[i];
        if (item->m_widget != widget) {
            item->m_widget = widget;
        }
    }
}

// 0x802AE870
// Highest weight first
static int CompareMiniMapItems(const void* a_first, const void* a_second)
{
    MiniMapItem* first = *(MiniMapItem* const*)a_first;
    MiniMapItem* second = *(MiniMapItem* const*)a_second;
    if (first->m_sortWeight > second->m_sortWeight) {
        return -1;
    }
    return first->m_sortWeight < second->m_sortWeight;
}

// Cuts a picture off at the edges of the map (with a_fill, stretches it to them)
static inline void ClipPicture(IThinkMiniMap* a_map, const MiniMapSettings& a_settings,
                               Vector2* a_center, Vector2* a_size,
                               MiniMapUV* a_uv, bool a_fill)
{
    a_map->ClipToRange(a_settings.m_screenX - 0.5f * a_settings.m_screenWidth,
                       a_settings.m_screenX + 0.5f * a_settings.m_screenWidth, &a_center->x, &a_size->x,
                       &a_uv->m_u0, &a_uv->m_u1, a_fill);
    a_map->ClipToRange(a_settings.m_screenY - 0.5f * a_settings.m_screenHeight,
                       a_settings.m_screenY + 0.5f * a_settings.m_screenHeight, &a_center->y, &a_size->y,
                       &a_uv->m_v0, &a_uv->m_v1, a_fill);
}

// 0x802AE89C
void IThinkMiniMap::UpdateItemWidget(const HUDView* a_view, const MiniMapItem* a_item)
{
    TextureWidget* widget = a_item->m_widget;
    GameObject* object = GetObject(a_item->m_object);
    if (object == 0) {
        widget->SetVisible(false);
        return;
    }
    IHierarchy* tree = object->GetOrCreateHierarchy();
    Vector3 pos;
    if (tree->GetParent() != 0) {
        const RwV3d& framePos = RwFrameGetLTM(object->m_frame)->pos;
        pos.x = framePos.x;
        pos.y = framePos.y;
        pos.z = framePos.z;
    } else {
        const RwV3d& framePos = object->m_frame->modelling.pos;
        pos.x = framePos.x;
        pos.y = framePos.y;
        pos.z = framePos.z;
    }
    Vector2 mapPos = WorldToMap(pos);
    bool turns = a_item->m_isTurning;
    Vector2 center = mapPos;
    Vector2 size(a_item->m_size.m_width / a_view->m_resolution.x,
                 a_view->m_aspectRatio * (a_item->m_size.m_height / a_view->m_resolution.y));
    MiniMapUV uv = a_item->m_uv;
    bool visible = true;
    if (!turns) {
        if (a_item->m_isClipped) {
            ClipPicture(this, m_settings, &center, &size, &uv, false);
            visible = size.x > 0.0f && size.y > 0.0f;
        }
    } else {
        Vector3 dir = object->m_frame->modelling.at;
        RotateVector((const RwMatrixTag*)&m_inverseCamera, &dir);
        if (!(dir.x == 0.0f && dir.y == 0.0f)) {
            float angle = HeadingTo(dir.x, dir.y, 0.0f, 0.0f);
            widget->SetRotation(1.5707964f - angle, 0.0f, 3);
        }
        if (center.x + 0.5f * size.x < m_settings.m_screenX - 0.5f * m_settings.m_screenWidth ||
            center.x - 0.5f * size.x > m_settings.m_screenX + 0.5f * m_settings.m_screenWidth ||
            center.y + 0.5f * size.y < m_settings.m_screenY - 0.5f * m_settings.m_screenHeight ||
            center.y - 0.5f * size.y > m_settings.m_screenY + 0.5f * m_settings.m_screenHeight) {
            visible = false;
        }
    }
    if (visible) {
        widget->SetVisible(true);
        widget->SetTextureUV(uv.m_u0, uv.m_v0, uv.m_u1, uv.m_v1, 0.0f, 3);
        widget->SetPosition(center.x, center.y, 0.0f, 3);
        widget->SetExtents(&size);
    } else {
        widget->SetVisible(false);
    }
}

// 0x802AEC34
void IThinkMiniMap::ClipToRange(float a_min, float a_max, float* a_center, float* a_size, float* a_uvStart,
                                float* a_uvEnd, bool a_force)
{
    float start = *a_center - 0.5f * *a_size;
    float end = *a_center + 0.5f * *a_size;
    if (a_force || start < a_min) {
        float excess = a_min - start;
        float fraction = excess / *a_size;
        *a_uvStart += fraction * (*a_uvEnd - *a_uvStart);
        *a_size -= excess;
        *a_center = 0.5f * *a_size + a_min;
    }
    if (a_force || end > a_max) {
        float excess = end - a_max;
        float fraction = excess / *a_size;
        *a_uvEnd -= fraction * (*a_uvEnd - *a_uvStart);
        *a_size -= excess;
        *a_center = a_max - 0.5f * *a_size;
    }
}

// 0x802AECE4
Vector2 IThinkMiniMap::WorldToMap(const Vector3& a_pos)
{
    Vector2 mapPos;
    mapPos.y = m_settings.m_screenY -
                  m_settings.m_screenHeight *
                      ((m_inverseCamera.m_pos.y +
                        (a_pos.z * m_inverseCamera.m_at.y +
                         (a_pos.x * m_inverseCamera.m_right.y + a_pos.y * m_inverseCamera.m_up.y))) /
                       m_worldHeight);
    mapPos.x = m_settings.m_screenWidth *
                      ((m_inverseCamera.m_pos.x +
                        (a_pos.z * m_inverseCamera.m_at.x +
                         (a_pos.x * m_inverseCamera.m_right.x + a_pos.y * m_inverseCamera.m_up.x))) /
                       m_worldWidth) +
                  m_settings.m_screenX;
    return mapPos;
}

// 0x802AED64
bool IThinkMiniMap::Activate()
{
    Setup();
    return true;
}

// 0x802AED88
void IThinkMiniMap::Deactivate()
{
}

// 0x802AED8C
void IThinkMiniMap::PlaceCamera()
{
    Vector3 center = (m_settings.m_worldMin + m_settings.m_worldMax) * 0.5f;
    Vector3 normal = m_settings.m_normal;
    Normalize(normal);
    Vector3 up = m_settings.m_up;
    Normalize(up);
    GameObject* object = GetObject(m_trackedObject);
    if (object != 0) {
        Plane plane(normal, m_settings.m_worldMin);
        const Vector3& pos = reinterpret_cast<const Vector3&>(RwFrameGetLTM(object->m_frame)->pos);
        float distance = -plane.DistanceTo(pos);
        center.x = pos.x + plane.m_normal.x * distance;
        center.y = pos.y + plane.m_normal.y * distance;
        center.z = pos.z + plane.m_normal.z * distance;
    }
    Vector3 eye = center + normal;
    Vector3 extent;
    GetMapExtent(extent, m_settings);
    const Vector3& side = Cross(normal, up);
    m_worldWidth = fabsf(Dot(side, extent));
    m_worldHeight = fabsf(Dot(up, extent));
    MatrixLookAtAxes((RwMatrixTag*)&m_camera, &eye, &center, &up, 2, 4);
    float zoom = m_zoom;
    m_camera.m_right.x *= zoom;
    m_camera.m_right.y *= zoom;
    m_camera.m_right.z *= zoom;
    m_camera.m_up.x *= zoom;
    m_camera.m_up.y *= zoom;
    m_camera.m_up.z *= zoom;
    m_camera.m_at.x *= zoom;
    m_camera.m_at.y *= zoom;
    m_camera.m_at.z *= zoom;
    m_inverseCamera = m_camera;
    TransformInvertRigid(&m_inverseCamera);
}

// 0x802AF318
void IThinkMiniMap::UpdateBacking()
{
    Vector3 mid = (m_settings.m_worldMin + m_settings.m_worldMax) * 0.5f;
    Vector2 center = WorldToMap(mid);
    Vector2 size(m_settings.m_screenWidth * m_zoom, m_settings.m_screenHeight * m_zoom);
    MiniMapUV uv(0.0f, 0.0f, 1.0f, 1.0f);
    ClipPicture(this, m_settings, &center, &size, &uv, true);
    if (size.x > 0.0f && size.y > 0.0f) {
        m_backingWidget->SetVisible(true);
        m_backingWidget->SetTextureUV(uv.m_u0, uv.m_v0, uv.m_u1, uv.m_v1, 0.0f, 3);
        m_backingWidget->SetPosition(center.x, center.y, 0.0f, 3);
        m_backingWidget->SetExtents(&size);
    } else {
        m_backingWidget->SetVisible(false);
    }
}

// 0x802AF5C8
void IThinkMiniMap::Setup()
{
    PlaceCamera();
    CreateBackingWidget();
}

// 0x802AF5FC
void IThinkMiniMap::AddItem(const GameObject* a_object, const String& a_texture, float a_width,
                            float a_height, bool a_turns, const MiniMapUV& a_uv,
                            bool a_clip)
{
    MiniMapItem item;
    item.m_object = a_object->m_handle;
    item.m_uv = a_uv;
    item.m_size.m_width = a_width;
    item.m_size.m_height = a_height;
    item.m_widget = CreateItemWidget(a_texture);
    item.m_isTurning = a_turns;
    item.m_isClipped = a_clip;
    m_items.Insert(a_object->m_handle.m_value, item);
    if (strcmp(a_texture.m_chars, m_sortingTexture.m_chars) == 0) {
        MiniMapItem* added = m_items.Find(a_object->m_handle.m_value);
        m_sortedItems.Add(added);
        m_sortedWidgets.Insert(0, added->m_widget);
    }
}

// 0x802AF7BC
TextureWidget* IThinkMiniMap::CreateItemWidget(const String& a_texture)
{
    DisplayLayout* layout = GetHUDLayout();
    TextureWidget* widget = static_cast<TextureWidget*>(layout->AddWidget("", WT_TEXTURE, -1));
    widget->SetTexture(a_texture);
    widget->m_justify = JT_MIDDLE_CENTER;
    widget->m_addressMode = AM_CLAMP;
    widget->m_useLayout = false;
    return widget;
}

// 0x802AF85C
void IThinkMiniMap::CreateBackingWidget()
{
    DisplayLayout* layout = GetHUDLayout();
    m_backingWidget = static_cast<TextureWidget*>(layout->AddWidget(s_backingWidgetName, WT_TEXTURE, -1));
    m_backingWidget->SetTexture(m_settings.m_textureName);
    Vector2 size;
    float height = m_settings.m_screenHeight;
    float width = m_settings.m_screenWidth;
    size.x = width;
    size.y = height;
    m_backingWidget->SetExtents(&size);
    m_backingWidget->SetPosition(m_settings.m_screenX, m_settings.m_screenY, 0.0f, 3);
    m_backingWidget->m_justify = JT_MIDDLE_CENTER;
    m_backingWidget->m_addressMode = AM_CLAMP;
    m_backingWidget->m_useLayout = false;
    m_backingWidget->SetVisible(false);
}

// 0x802AF96C
// The HUD's default layout
static DisplayLayout* GetHUDLayout()
{
    SBHUDisplayModule* hud = GetHUD();
    return hud->GetLayout(hud->GetDefaultLayoutName());
}

// The mini map of the script's object (NULL if it isn't one)
static inline IThinkMiniMap* ThisMiniMap(gmThread* a_thread)
{
    GameObject* self = (GameObject*)a_thread->ThisUser_NoChecks();
    if (self == 0 || self->GetType() != GOT_MINI_MAP) {
        return 0;
    }
    return static_cast<IThinkMiniMap*>(self->m_think);
}

// A parameter as a float, whether it's a float or an int
static inline float GetNumberParam(gmThread* a_thread, int a_index)
{
    if (a_thread->ParamType(a_index) == GM_INT) {
        return (float)a_thread->Param(a_index).m_value.m_int;
    }
    return a_thread->Param(a_index).m_value.m_float;
}

// 0x802AF9D4
// MiniMapSetSortingTexture(texture [, origin, direction])
static int gmfMiniMapSetSortingTexture(gmThread* a_thread)
{
    IThinkMiniMap* map = ThisMiniMap(a_thread);
    if (map == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_STRING_PARAM(texture, 0);
    map->m_sortingTexture = texture;
    if (a_thread->GetNumParams() > 2) {
        GM_CHECK_USER_PARAM(Vector3*, GM_VECTOR3, origin, 1);
        GM_CHECK_USER_PARAM(Vector3*, GM_VECTOR3, dir, 2);
        map->m_sortOrigin.m_vector.x = origin->x;
        map->m_sortOrigin.m_vector.y = origin->y;
        map->m_sortOrigin.m_vector.z = origin->z;
        map->m_sortOrigin.m_isSet = true;
        map->m_sortDirection.m_vector.x = dir->x;
        map->m_sortDirection.m_vector.y = dir->y;
        map->m_sortDirection.m_vector.z = dir->z;
        map->m_sortDirection.m_isSet = true;
    }
    return GM_OK;
}

// 0x802AFB40
// RegisterMiniMapItem(object, texture, width, height [, turns, u0, v0, u1, v1, clip])
static int gmfRegisterMiniMapItem(gmThread* a_thread)
{
    IThinkMiniMap* map = ThisMiniMap(a_thread);
    if (map == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_NUM_PARAMS(4);
    GM_CHECK_USER_PARAM(GameObject*, GM_GAMEOBJECT, object, 0);
    GM_CHECK_STRING_PARAM(texture, 1);
    float width = GetNumberParam(a_thread, 2);
    float height = GetNumberParam(a_thread, 3);
    bool turns = false;
    if (a_thread->GetNumParams() > 4) {
        GM_CHECK_INT_PARAM(value, 4);
        turns = value != 0;
    }
    MiniMapUV uv(0.0f, 0.0f, 1.0f, 1.0f);
    if (a_thread->GetNumParams() > 5) {
        uv.m_u0 = GetNumberParam(a_thread, 5);
    }
    if (a_thread->GetNumParams() > 6) {
        uv.m_v0 = GetNumberParam(a_thread, 6);
    }
    if (a_thread->GetNumParams() > 7) {
        uv.m_u1 = GetNumberParam(a_thread, 7);
    }
    if (a_thread->GetNumParams() > 8) {
        uv.m_v1 = GetNumberParam(a_thread, 8);
    }
    bool clip = true;
    if (a_thread->GetNumParams() > 9) {
        GM_CHECK_INT_PARAM(value, 9);
        clip = value != 0;
    }
    map->AddItem(object, texture, width, height, turns, uv, clip);
    return GM_OK;
}

// 0x802AFEFC
// ModifyMiniMapItemUVCoords(object, u0, v0, u1, v1)
static int gmfModifyMiniMapItemUVCoords(gmThread* a_thread)
{
    IThinkMiniMap* map = ThisMiniMap(a_thread);
    if (map == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_NUM_PARAMS(5);
    GM_CHECK_USER_PARAM(GameObject*, GM_GAMEOBJECT, object, 0);
    float u0 = GetNumberParam(a_thread, 1);
    float v0 = GetNumberParam(a_thread, 2);
    float u1 = GetNumberParam(a_thread, 3);
    float v1 = GetNumberParam(a_thread, 4);
    if (!map->SetItemUV(object, u0, v0, u1, v1)) {
        return GM_EXCEPTION;
    }
    return GM_OK;
}

// 0x802B012C
// MiniMapTrackObject([object])
static int gmfMiniMapTrackObject(gmThread* a_thread)
{
    IThinkMiniMap* map = ThisMiniMap(a_thread);
    if (map == 0) {
        return GM_EXCEPTION;
    }
    if (a_thread->GetNumParams() > 0) {
        GM_CHECK_USER_PARAM(GameObject*, GM_GAMEOBJECT, object, 0);
        map->m_trackedObject = object->m_handle;
    } else {
        map->m_trackedObject.m_value = 0;
    }
    return GM_OK;
}

// 0x802B020C
// MiniMapSetZoomFactor(zoom)
static int gmfMiniMapSetZoomFactor(gmThread* a_thread)
{
    IThinkMiniMap* map = ThisMiniMap(a_thread);
    if (map == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_FLOAT_PARAM(zoom, 0);
    map->m_zoom = zoom;
    return GM_OK;
}

// 0x802B0300
// MiniMapSetVisible(visible)
static int gmfMiniMapSetVisible(gmThread* a_thread)
{
    IThinkMiniMap* map = ThisMiniMap(a_thread);
    if (map == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_INT_PARAM(visible, 0);
    if (map->m_isVisible != (visible != 0)) {
        map->m_isVisible = visible != 0;
        if (!map->m_isVisible) {
            map->m_backingWidget->SetVisible(false);
            for (IThinkMiniMap::Table::Iterator it(&map->m_items); it.m_node != 0; it.Next()) {
                it.m_node->m_value.m_widget->SetVisible(false);
            }
        }
    }
    return GM_OK;
}

static gmFunctionEntry s_miniMapLib[] = {
    {"MiniMapSetSortingTexture", gmfMiniMapSetSortingTexture},
    {"RegisterMiniMapItem", gmfRegisterMiniMapItem},
    {"ModifyMiniMapItemUVCoords", gmfModifyMiniMapItemUVCoords},
    {"MiniMapTrackObject", gmfMiniMapTrackObject},
    {"MiniMapSetZoomFactor", gmfMiniMapSetZoomFactor},
    {"MiniMapSetVisible", gmfMiniMapSetVisible},
};

// 0x802B04A4
void BindMiniMapLib(gmMachine* a_machine)
{
    a_machine->RegisterTypeLibrary(GM_GAMEOBJECT, s_miniMapLib, ARRAY_SIZE(s_miniMapLib));
}
