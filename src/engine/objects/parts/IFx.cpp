// The file name is made up (the original's isn't known).
// The effect part: a beam between two objects, or a mesh played where the object is. It moves and
// widens the beam, frees the object once a one-shot mesh is done, and draws the effect when it's
// in view. Then its script functions.
// The gmf functions' names are real (scripts); the other names are made up, and the functions whose
// purpose is unknown keep their address names.
#include "engine/objects/parts/IFx.h"
#include "engine/macros.h"
#include "game/effects/FxMesh.h"
#include "game/rendering/WorldRenderer.h"
#include "engine/objects/parts/Module.h"
#include "engine/memory/EngineHeap.h"
#include "engine/world/World.h"
#include <math.h>
#include <string.h>
#include "gmThread.h"
#include "gmMachine.h"
#include <new>

struct RwCamera;

extern "C" {
RwV3d* RwV3dTransformPoint(RwV3d* a_out, const RwV3d* a_point, const RwMatrixTag* a_matrix);
int RwCameraFrustumTestSphere(const RwCamera* camera, const IRenderSphere* sphere);
float fn_80309598(float a_value);
}
// Moves a frame to a point
void SetFramePosition(RwFrame* frame, const RwV3d* a_point);
// Puts a clump on a frame (returning the one it was on)
RwFrame* SetClumpFrame(RpClump* clump, RwFrame* frame);
// Tints an atomic with a color, or clears the tint if it's NULL
RpAtomic* SetAtomicTint(RpAtomic* a_atomic, void* a_data);

extern gmType GM_VECTOR3;

// Whether the game's paused
extern bool g_animationPaused;

// What the object's data gives the part
struct IFxInit {
    /* 0x00 */ int m_kind;
    /* 0x04 */ const char* m_resourceName;
    /* 0x08 */ unsigned char m_isShown;
    /* 0x0C */ int m_type;  // 1 for a beam, 2 for a mesh
    union {
        /* 0x10 */ struct {
            /* 0x00 */ const char* m_fromName;  // the objects at its ends
            /* 0x04 */ const char* m_toName;
            /* 0x08 */ RwV3d m_fromOffset;  // where on them
            /* 0x14 */ RwV3d m_toOffset;
        } m_beam;
        /* 0x10 */ struct {
            /* 0x00 */ bool m_isOneShot;
            /* 0x04 */ float m_time;
        } m_mesh;
    };
};

// 0x800431AC
IRender* CreateIFx(GameObject* a_object, PartData* a_data) {
    IFx* part = (IFx*)MemAlloc(sizeof(IFx), 0);
    new (part) IFx(0);
    if (!part->Setup(a_object, a_data)) {
        part->~IFx();
        MemFree(part);
        part = 0;
    }
    return part;
}

// 0x80043244
IFx::IFx(GameObject* a_object) : IRender(a_object, UPDATE_IN_SHOWN_ZONE) {
    m_effectResource = -1;
    m_effect = 0;
    m_playTime = 0.0f;
    unk48 = 0.0f;
    m_data = 0;
}

// 0x800432BC
bool IFx::Setup(GameObject* a_object, PartData* a_data) {
    const IFxInit* data = reinterpret_cast<const IFxInit*>(a_data);
    SetOwner(a_object);
    m_enabled = data->m_isShown != 0;
    m_effectResource = a_object->FindResourceIndex(data->m_resourceName);
    if (data->m_type == 1) {
        IFxBeamData* beam = (IFxBeamData*)MemAlloc(sizeof(IFxBeamData), 0);
        new (beam) IFxBeamData;
        beam->m_fromOffset = data->m_beam.m_fromOffset;
        beam->m_toOffset = data->m_beam.m_toOffset;
        beam->m_fromName = data->m_beam.m_fromName;
        if (beam->m_fromName != 0 && beam->m_fromName[0] == '\0') {
            beam->m_fromName = 0;
        }
        beam->m_toName = data->m_beam.m_toName;
        if (beam->m_toName != 0 && beam->m_toName[0] == '\0') {
            beam->m_toName = 0;
        }
        m_data = beam;
    } else if (data->m_type == 2) {
        IFxMeshData* mesh = (IFxMeshData*)MemAlloc(sizeof(IFxMeshData), 0);
        new (mesh) IFxMeshData;
        mesh->m_isOneShot = data->m_mesh.m_isOneShot;
        mesh->m_time = data->m_mesh.m_time;
        m_data = mesh;
    } else {
        return false;
    }
    return true;
}

// 0x80043454
void IFx::Release() {
    if (m_data != 0) {
#if AVOID_UB || FIX_BUGS
        // the beam's names are strings
        if (m_data->m_type == 1) {
            static_cast<IFxBeamData*>(m_data)->~IFxBeamData();
        }
#endif
        MemFree(m_data);
    }
    this->~IFx();
    MemFree(this);
}

// 0x800434AC
void IFx::Update(float a_dt) {
    if (g_animationPaused) {
        return;
    }
    if (m_effect != 0 && m_enabled) {
        UpdateEffect(a_dt);
        m_effect->Update(a_dt);
        if (m_tinted && m_effect != 0 && m_effect->GetType() == FX_TYPE_MESH) {
            RpClump* clump = static_cast<FxMesh*>(m_effect)->m_clump;
            if (clump != 0) {
                RpClumpForAllAtomics(clump, SetAtomicTint, m_tint);
            }
        }
    }
}

// Whether a sphere is outside the frustum (0), inside it (1) or crossing it (2)
static inline int TestFrustum(const Frustum* a_frustum, const IRenderSphere* a_sphere) {
    float radius = a_sphere->m_radius;
    int planeCount = 6;
    bool crossing = false;
    while (planeCount-- != 0) {
        const Plane& plane = a_frustum->m_planes[planeCount];
        float distance = plane.m_normal.x * a_sphere->m_center.x + plane.m_normal.y * a_sphere->m_center.y +
            plane.m_normal.z * a_sphere->m_center.z - plane.m_distance;
        if (distance < -radius) {
            return 0;
        }
        if (distance < radius) {
            crossing = true;
        }
    }
    if (crossing) {
        return 2;
    }
    return 1;
}

// 0x80043580
bool IFx::PrepareDraw() {
    if (m_effect != 0 && m_enabled) {
        bool seen = false;
        WorldRenderer* view = GetWorldRenderer();
        const Frustum* frustum = view->m_useFrustum != 0 ? &view->m_frustum : 0;
        if (frustum != 0) {
            if (TestFrustum(frustum, &m_sphere) != 0) {
                seen = true;
            }
        } else if (RwCameraFrustumTestSphere(view->m_camera, &m_sphere)) {
            seen = true;
        }
        if (seen) {
            m_effect->Draw();
        }
    }
    return true;
}

// 0x800436C4
bool IFx::Activate() {
    if (m_effect == 0) {
        FxEffect* resource =
            m_effectResource != -1 ?
                static_cast<FxEffect*>(IComponent::m_owner->GetResourceData(m_effectResource)) : 0;
        if (resource != 0) {
            m_effect = resource->Clone();
        } else {
            return false;
        }
    }
    if (m_effect->GetType() == FX_TYPE_P2P) {
        IFxBeamData* beam = static_cast<IFxBeamData*>(m_data);
        if (beam->m_type != 1) {
            Deactivate();
            return false;
        }
        GameObject* object = IComponent::m_owner->m_world->FindObject(beam->m_fromName);
        if (object != 0) {
            beam->m_objects[0] = object->m_handle;
        }
        object = IComponent::m_owner->m_world->FindObject(beam->m_toName);
        if (object != 0) {
            beam->m_objects[1] = object->m_handle;
        }
        UpdateEffect(0.0f);
    } else {
        if (m_effect->GetType() == FX_TYPE_MESH) {
            IFxMeshData* mesh = static_cast<IFxMeshData*>(m_data);
            if (mesh->m_type != 2) {
                Deactivate();
                return false;
            }
            FxMesh* effect = static_cast<FxMesh*>(m_effect);
            if (effect->m_clump != 0) {
                RwFrameDestroy(SetClumpFrame(effect->m_clump, IComponent::m_owner->m_frame));
            }
            effect->m_time = mesh->m_time;
            if (mesh->m_isOneShot) {
                effect->m_oneShot = true;
            }
        } else {
            Deactivate();
            return false;
        }
    }
    return true;
}

// 0x80043890
void IFx::Deactivate() {
    if (m_effect != 0) {
        if (m_effect->GetType() == FX_TYPE_MESH) {
            FxMesh* effect = static_cast<FxMesh*>(m_effect);
            if (effect->m_clump != 0) {
                RwFrame* frame = RwFrameCreate();
                SetClumpFrame(effect->m_clump, frame);
            }
        }
        delete m_effect;
        m_effect = 0;
    }
}

// Moves a width towards a key's, and takes the key out once it's there
static inline void MoveWidth(Array<IFxWidthKey>& a_keys, unsigned int& a_index, float& a_value, float a_dt) {
    const IFxWidthKey& key = a_keys.m_data[a_index];
    float to;
    float from = a_value;
    to = key.m_width;
    float now = a_dt * key.m_rate + from;
    if ((from < to && now >= to) || (from > to && now <= to)) {
        now = to;
        unsigned int count = a_keys.m_size;
        unsigned int at = a_index--;
        if (at < count) {
            memmove(&a_keys.m_data[at], &a_keys.m_data[at + 1], (count - (at + 1)) * sizeof(IFxWidthKey));
            a_keys.m_size--;
        }
    }
    a_value = now;
}

// 0x80043930
bool IFx::UpdateEffect(float a_dt) {
    m_playTime += a_dt;
    if (m_effect->GetType() == FX_TYPE_P2P) {
        IFxBeamData* data = static_cast<IFxBeamData*>(m_data);
        FxP2P* beam = static_cast<FxP2P*>(m_effect);
        GameObject* from = data->m_fromName != 0 ? GetObject(data->m_objects[0]) : 0;
        GameObject* to = data->m_toName != 0 ? GetObject(data->m_objects[1]) : 0;
        if (from == 0 || to == 0) {
            return false;
        }
        RwV3d fromPos;
        RwV3d toPos;
        RwV3dTransformPoint(&fromPos, &data->m_fromOffset, RwFrameGetLTM(from->m_frame));
        RwV3dTransformPoint(&toPos, &data->m_toOffset, RwFrameGetLTM(to->m_frame));
        beam->SetStart(&fromPos);
        beam->SetEnd(&toPos);
        RwV3d mid;
        mid.x = 0.5f * (toPos.x - fromPos.x) + fromPos.x;
        mid.y = 0.5f * (toPos.y - fromPos.y) + fromPos.y;
        mid.z = 0.5f * (toPos.z - fromPos.z) + fromPos.z;
        float length = Distance(fromPos, toPos);
        SetFramePosition(IComponent::m_owner->m_frame, &mid);
        m_sphere.m_center = mid;
        m_sphere.m_radius = 0.5f * length;
        for (unsigned int i = 0; i < m_widthKeys.m_size; i++) {
            switch (m_widthKeys.m_data[i].m_end) {
            case 1:
                MoveWidth(m_widthKeys, i, beam->m_startWidth, a_dt);
                break;
            case 2:
                MoveWidth(m_widthKeys, i, beam->m_endWidth, a_dt);
                break;
            }
        }
    } else if (m_effect->GetType() == FX_TYPE_MESH) {
        IFxMeshData* data = static_cast<IFxMeshData*>(m_data);
        FxMesh* mesh = static_cast<FxMesh*>(m_effect);
        RwMatrixTag* matrix = RwFrameGetLTM(IComponent::m_owner->m_frame);
        float rightSq = matrix->right.x * matrix->right.x + matrix->right.y * matrix->right.y +
            matrix->right.z * matrix->right.z;
        float upSq = matrix->up.x * matrix->up.x + matrix->up.y * matrix->up.y + matrix->up.z * matrix->up.z;
        float atSq = matrix->at.x * matrix->at.x + matrix->at.y * matrix->at.y + matrix->at.z * matrix->at.z;
        float largest = rightSq > upSq ? rightSq : upSq;
        largest = largest > atSq ? largest : atSq;
        float scale = fn_80309598(largest);
        m_sphere.m_radius = scale * mesh->m_sphere.radius;
        m_sphere.m_center.x = matrix->pos.x;
        m_sphere.m_center.y = matrix->pos.y;
        m_sphere.m_center.z = matrix->pos.z;
        if (data->m_isOneShot && m_playTime >= mesh->GetLength()) {
            // Played once: the world frees the object
            World* world = IComponent::m_owner->m_world;
            GameObjectHandle handle(IComponent::m_owner);
            if (world->m_destroyQueue.Find(handle) == -1) {
                world->m_destroyQueue.Add(handle);
            }
            m_enabled = false;
            return false;
        }
    }
    return true;
}

// 0x80043F2C
void IFx::SetTint(bool a_isTinted, unsigned char* a_rgba) {
    if (m_effect != 0 && m_effect->GetType() == FX_TYPE_MESH) {
        IRender::SetTint(a_isTinted, a_rgba);
        RpClump* clump = static_cast<FxMesh*>(m_effect)->m_clump;
        if (clump != 0) {
            RpClumpForAllAtomics(clump, SetAtomicTint, a_isTinted ? a_rgba : 0);
        }
    }
}

// 0x80043FD0
void IFx::P2PSetWidthEnd(float a_width, float a_time) {
    if (m_effect->GetType() == FX_TYPE_P2P) {
        FxP2P* beam = static_cast<FxP2P*>(m_effect);
        IFxWidthKey& key = NewWidthKey();
        key.m_end = 2;
        key.m_width = a_width;
        key.m_rate = (a_width - beam->m_endWidth) / a_time;
    }
}

// 0x8004409C
void IFx::P2PSetParams(const char* a_from, const char* a_to, const RwV3d* a_fromOffset,
                       const RwV3d* a_toOffset) {
    if (m_effect->GetType() == FX_TYPE_P2P) {
        IFxBeamData* beam = static_cast<IFxBeamData*>(m_data);
        //! @bug: keeps the caller's string pointers, which may be gone when Activate reads the names
        //! again. Nothing uses this: Activate runs once, before the names are set
        beam->m_objects[0].m_value = 0;
        beam->m_objects[1].m_value = 0;
        beam->m_fromName = 0;
        beam->m_toName = 0;
        GameObject* object;
        if (a_from != 0 && a_from[0] != '\0' && (object = IComponent::m_owner->m_world->FindObject(a_from)) != 0) {
            beam->m_objects[0] = GameObjectHandle(object);
#if AVOID_UB || FIX_BUGS
            beam->m_fromNameCopy = a_from;  // a_from may not last
            beam->m_fromName = beam->m_fromNameCopy.m_chars;
#else
            beam->m_fromName = a_from;
#endif
        }
        if (a_to != 0 && a_to[0] != '\0' && (object = IComponent::m_owner->m_world->FindObject(a_to)) != 0) {
            beam->m_objects[1] = GameObjectHandle(object);
#if AVOID_UB || FIX_BUGS
            beam->m_toNameCopy = a_to;
            beam->m_toName = beam->m_toNameCopy.m_chars;
#else
            beam->m_toName = a_to;
#endif
        }
        beam->m_fromOffset = *a_fromOffset;
        beam->m_toOffset = *a_toOffset;
    }
}

// Named after their script functions (real); the gmf prefix is made up

static inline IFx* GetEffectPart(GameObject* a_object) {
    if (a_object != 0) {
        IRender* render = a_object->m_render;
        if (render != 0 && render->GetType() == 3) {
            return static_cast<IFx*>(a_object->m_render);
        }
    }
    return 0;
}

// 0x800441C0
// IFxMeshSetOneShot(on = 1): a one-shot mesh frees the object when done
int gmfIFxMeshSetOneShot(gmThread* a_thread) {
    IFx* part = GetEffectPart((GameObject*)a_thread->ThisUser_NoChecks());
    if (part != 0) {
        int on = a_thread->ParamInt(0, 1);
        if (part->m_effect->GetType() == FX_TYPE_MESH) {
            FxMesh* mesh = static_cast<FxMesh*>(part->m_effect);
            bool isOneShot = on != 0;
            static_cast<IFxMeshData*>(part->m_data)->m_isOneShot = isOneShot;
            mesh->m_oneShot = isOneShot;
        }
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x800442CC
// IFxP2PSetWidthStart(width, time): changes the beam's width at its start over time
int gmfIFxP2PSetWidthStart(gmThread* a_thread) {
    IFx* part = GetEffectPart((GameObject*)a_thread->ThisUser_NoChecks());
    if (part != 0) {
        GM_CHECK_NUM_PARAMS(2);
        GM_CHECK_FLOAT_PARAM(width, 0);
        GM_CHECK_FLOAT_PARAM(time, 1);
        part->P2PSetWidthStart(width, time);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x800444C0
// IFxP2PSetWidthEnd(width, time): changes the beam's width at its end over time
int gmfIFxP2PSetWidthEnd(gmThread* a_thread) {
    IFx* part = GetEffectPart((GameObject*)a_thread->ThisUser_NoChecks());
    if (part != 0) {
        GM_CHECK_NUM_PARAMS(2);
        GM_CHECK_FLOAT_PARAM(width, 0);
        GM_CHECK_FLOAT_PARAM(time, 1);
        part->P2PSetWidthEnd(width, time);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x800446B4
// IFxP2PSetParams(from, to, fromOffset, toOffset): sets the objects at the beam's ends, and where on
// them
int gmfIFxP2PSetParams(gmThread* a_thread) {
    IFx* part = GetEffectPart((GameObject*)a_thread->ThisUser_NoChecks());
    if (part != 0) {
        GM_CHECK_NUM_PARAMS(4);
        GM_CHECK_STRING_PARAM(from, 0);
        GM_CHECK_STRING_PARAM(to, 1);
        GM_CHECK_USER_PARAM(RwV3d*, GM_VECTOR3, fromOffset, 2);
        GM_CHECK_USER_PARAM(RwV3d*, GM_VECTOR3, toOffset, 3);
        part->P2PSetParams(from, to, fromOffset, toOffset);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

gmFunctionEntry s_IFxLib[] = {
    {"IFxMeshSetOneShot", gmfIFxMeshSetOneShot},
    {"IFxP2PSetWidthStart", gmfIFxP2PSetWidthStart},
    {"IFxP2PSetWidthEnd", gmfIFxP2PSetWidthEnd},
    {"IFxP2PSetParams", gmfIFxP2PSetParams},
};

// 0x800448C8
void BindIFxLib(gmMachine* a_machine, int a_type) {
    a_machine->RegisterTypeLibrary(a_type, s_IFxLib, ARRAY_SIZE(s_IFxLib));
}
