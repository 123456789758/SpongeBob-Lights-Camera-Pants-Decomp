// The file name is made up (the original's isn't known).
// The cut scenes: a cut scene object's player, which streams the scene's file in shot by shot (each
// shot has a camera track, the actors' animations and paths, and timed events), makes the scene's
// set, actors, lights and effects, moves the camera and the actors, runs the events (showing and
// hiding objects and actors, linking objects to actors' bones, effects, fades, lights, fog and
// script calls), and tells the object's script when it begins and ends. Then the scripts'
// functions for playing a cut scene and asking how it ended. The gmf functions' names are real
// (scripts) behind our gmf prefix, and the events are named as the scenes' files have them; the other
// names are made up.
#include "engine/cutscenes/CutScenePlayer.h"
#include "engine/sound/SoundManager.h"
#include "engine/objects/Light.h"
#include "engine/text/FontCache.h"
#include "engine/input/Gamepad.h"
#include "game/rendering/WorldRenderer.h"
#include "game/rendering/PluginData.h"
#include "engine/objects/parts/IPfx.h"
#include "engine/files/ResourceSystem.h"
#include "engine/rendering/RenderSystem.h"
#include "engine/cutscenes/CutSceneObject.h"
#include "engine/sound/StringArray.h"
#include "engine/world/Zone.h"
#include "engine/camera/CameraModeUtil.h"
#include "engine/text/StringTable.h"
#include "engine/objects/parts/Module.h"
#include "engine/macros.h"
#include "game/rendering/RenderWareUtil.h"
#include "game/rendering/Viewport.h"
#include "game/system/GameObjectType.h"
#include "gmCallScript.h"
#include "gmThread.h"
#include "gmMachine.h"
#include "engine/world/ObjectWorld.h"
#include "engine/math/MatrixHelpers.h"
#include "engine/math/VectorSet.h"
#if FASTER_LOADING
#include "engine/util/Clock.h"
#endif
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// The vectors here are left unset when made
inline Vector3::Vector3() {}

// RenderWare (only the parts used)
extern "C" {
RpClump* RpClumpForAllAtomics(RpClump* clump, RpAtomic* (*callback)(RpAtomic* atomic, void* data),
                              void* data);
bool RpClumpDestroy(RpClump* clump);
RwMatrixTag* RwMatrixTransform(RwMatrixTag* matrix, const RwMatrixTag* transform, int combine);
RwFrame* RwFrameUpdateObjects(RwFrame* frame);
void RpDMorphAtomicSetAnimation(RpAtomic* atomic, void* anim);
void RpDMorphAtomicAddTime(RpAtomic* atomic, float time);
void fn_80351788(RpClump* clump);
RpClump* fn_80351C54(void* data);
void RtAnimInterpolatorAddAnimTime(RtAnimInterpolator* interp, float time);
void RtAnimInterpolatorSetCurrentTime(RtAnimInterpolator* interp, float time);
RtAnimInterpolatorInfo* fn_8037C88C(int type);
void fn_8032C154(RpHAnimHierarchy* hierarchy);
void RpHAnimHierarchyUpdateMatrices(RpHAnimHierarchy* hierarchy);
int RpHAnimIDGetIndex(RpHAnimHierarchy* hierarchy, int id);
}

// The atomics' plugin data: flags, and the actor an atomic belongs to
extern int g_atomicDataOffset;
extern int g_clumpDataOffset;

// The world the cut scene is in, and the script machine
extern World* g_world;
extern gmMachine* g_scriptMachine;
// The cut scene playing (its object), whether one is, and whether the game's paused for one
extern GameObject* g_cutSceneObject;
extern bool g_autoFrameRate;
extern bool g_forceHalfRate;
extern bool g_animationPaused;
// The screens (the game's own first)
extern ViewportManager* g_viewportManager;

// A light object (only the parts used): its light's slot
class CutScenePlayerLight : public GameObject {
public:
    /* 0x70 */ float m_radius;
    /* 0x74 */ RpLight* m_light;
    /* 0x78 */ unsigned char m_lightSlot;
};

// Others used
bool SetTextFont(const char* font);
extern "C" void QueueTextAtPoint(const unsigned short* a_text, const Vector3* a_pos, int a_align);
void* BorrowReadBuffer(int* a_size, bool a_wait);
void ReturnReadBuffer();
void* FindPackDesc(void* data, const char* name);

// The limits the camera's blend between keys is kept to
#pragma explicit_zero_data on
float g_minCameraKeyBlend = 0.0f;
#pragma explicit_zero_data off
float g_maxCameraKeyBlend = 1.0f;

// The streaming buffer cut scenes are to use instead of the usual one (NULL for none)
static void* s_cutSceneBuffer;
static int s_cutSceneBufferSize;

#if FASTER_LOADING
// How much of a scene is read before it starts, in seconds
static const float s_startLength = 5.0f;
// How much of the one playing has to be read before the next one is, in seconds
static const float s_enoughLength = 10.0f;
// How long a frame may go on reading for that, in seconds
static const float s_maxReadingTime = 0.01f;
// Whether the next scene is being read while another plays
static bool s_isReadingNext;

static inline void FadeTo(Viewport* a_view, float a_time, float a_alpha);
static inline void FadeIn(Viewport* a_view, float a_time);
#endif

// 0x80054EDC
void SetCutSceneBuffer(void* a_data, int a_size) {
    s_cutSceneBuffer = a_data;
    s_cutSceneBufferSize = a_size;
}

// 0x80054EE8
void ClearCutSceneBuffer() {
    s_cutSceneBuffer = 0;
    s_cutSceneBufferSize = 0;
}

#if FASTER_LOADING
bool HasCutSceneBuffer() {
    return s_cutSceneBuffer != 0;
}
#endif

// 0x80054EF8
// Marks an atomic as the set's
RpAtomic* MarkSetAtomic(RpAtomic* a_atomic, void*) {
    GetAtomicData(a_atomic)->m_flags |= ATOMIC_LIT;
    return a_atomic;
}

// 0x80054F10
// Sets an atomic's morph animation
RpAtomic* SetAtomicMorphAnim(RpAtomic* a_atomic, void* a_anim) {
    RpDMorphAtomicSetAnimation(a_atomic, a_anim);
    return a_atomic;
}

// 0x80054F40
// Moves an atomic's morph animation on by *a_dt
RpAtomic* AddAtomicMorphTime(RpAtomic* a_atomic, void* a_dt) {
    RpDMorphAtomicAddTime(a_atomic, *(float*)a_dt);
    return a_atomic;
}

// Moves a_link on to the next one (staying at the end once there)
static inline void NextLink(CutSceneActorLinks::Node*& a_link) {
    if (a_link != 0) {
        a_link = a_link->next;
    }
}

// Goes through an actor's links
struct CutSceneActorLinkIter {
    CutSceneActorLinkIter(CutSceneActor* a_actor) { m_link = a_actor->m_links.m_head; }
    void Next() { NextLink(m_link); }

    /* 0x00 */ CutSceneActorLinks::Node* m_link;
};

// Removes a_link from a_actor, moving a_link on to the next one
static inline void RemoveAndAdvance(CutSceneActor* a_actor, CutSceneActorLinks::Node*& a_link) {
    CutSceneActorLinks::Node* dead = a_link;
    if (dead != 0) {
        NextLink(a_link);
        a_actor->m_links.Remove(dead);
    }
}

// The point a_fraction of the way from a_from to a_to
static inline Vector3 PointBetween(const Vector3& a_from, const Vector3& a_to, float a_fraction) {
    Vector3 difference = a_to - a_from;
    return a_from + difference * a_fraction;
}

// 0x80054F74
bool CutSceneActor::Step(float a_dt, unsigned int a_flags) {
    if (m_clump != 0 && m_anim != 0 && m_anim->m_hasAnim && m_hierarchy != 0) {
        m_time += a_dt;
        if (m_time > m_anim->m_rtAnim.duration) {
            m_anim->m_hasAnim = false;
            return false;
        }
        if (a_flags & CAMERA_KEY_HOLD) {
            return true;
        }
        if (a_flags & CAMERA_KEY_CUT) {
            SetTime(m_time, false, a_flags);
        } else {
            if (a_dt) {
                RtAnimInterpolatorAddAnimTime(m_hierarchy->interpolator, a_dt);
            }
            if (m_anim->m_morphAnims != 0 && a_dt) {
                RpClumpForAllAtomics(m_clump, AddAtomicMorphTime, &a_dt);
            }
        }
        m_needsUpdate = true;
        bool wasOnPath = m_onPath;
        //! @bug: not set if this animation has no path while the last step had one. Nothing uses
        //! this: every skeletal animation in the game's scenes has a path
        Vector3 center;
        Vector3 lastCenter(m_sphere.center);
#if AVOID_UB || FIX_BUGS
        center = lastCenter;
#endif
        m_onPath = false;
        if (GetPathPosition(m_time, &m_position, &m_target)) {
            m_onPath = true;
            Vector3 halfway = (m_target - m_position) * 0.5f;
            // (the difference is worked out a second time, as in the original)
            center = PointBetween(m_position, m_target, 0.5f);
            m_sphere.center.x = center.x;
            m_sphere.center.y = center.y;
            m_sphere.center.z = center.z;
            m_sphere.radius = sqrtf(halfway.LengthSquared());
        }
        if (m_zone != 0 && wasOnPath) {
            m_zone = g_world->m_collisionWorld->FindZoneAfterMove(m_zone, lastCenter, center);
        }
        if (m_callback != 0) {
            m_callback(this, 1);
        }
        if (m_links.m_head != 0) {
            RpHAnimHierarchyUpdateMatrices(m_hierarchy);
            m_needsUpdate = false;
        }
        CutSceneActorLinks::Node* link = m_links.m_head;
        while (link != 0) {
            GameObject* object = GetObject(link->value.m_object);
            if (object != 0) {
                if (object->m_collide == 0) {
                  RwMatrixTag boneMatrix;
                  boneMatrix = *(RwMatrixTag*)&fn_8032C22C(m_hierarchy)[link->value.m_bone];
                  RwMatrixTag matrix;
                  matrix = *RwFrameGetLTM(static_cast<RwFrame*>(m_clump->object.parent));
                  RwMatrixTransform(&matrix, &boneMatrix, 1);
                  if (object->m_zoneCount != 0) {
                      Vector3 from(object->m_frame->modelling.pos);
                      Vector3 to(matrix.pos);
                      Zone* lastRoom = GetZone(object);
                      Zone* room = g_world->m_collisionWorld->FindZoneAfterMove(lastRoom, from, to);
                      if (room != lastRoom) {
                          object->SetZones(&room, 1);
                      }
                  }
                  RwMatrixTransform(&object->m_frame->modelling, &matrix, 0);
                  RwFrameUpdateObjects(object->m_frame);
                }
                NextLink(link);
            } else {
                RemoveAndAdvance(this, link);
            }
        }
        return true;
    }
    return false;
}

// 0x8005553C
// Sets an atomic's bounding sphere to its actor's
RpAtomic* SetActorSphere(RpAtomic* a_atomic, void* a_data) {
    CutSceneActor* actor = (CutSceneActor*)a_data;
    RwSphere* sphere = &a_atomic->worldBoundingSphere;
    if (actor->m_onPath) {
        *sphere = actor->m_sphere;
        return a_atomic;
    }
    sphere->center.x = 0.0f;
    sphere->center.y = 0.0f;
    sphere->center.z = 0.0f;
    sphere->radius = 2000.0f;
    return a_atomic;
}

// 0x80055588
bool CutSceneActor::SetTime(float a_time, bool a_step, unsigned int a_flags) {
    if (m_anim != 0 && m_anim->m_hasAnim && m_hierarchy != 0) {
        m_time = a_time;
        if (!(a_flags & CAMERA_KEY_HOLD)) {
            RtAnimInterpolatorSetCurrentTime(m_hierarchy->interpolator, a_time);
            if (m_anim->m_morphAnims != 0) {
                RpClumpForAllAtomics(m_clump, SetAtomicMorphAnim, m_anim->m_morphAnims);
                RpClumpForAllAtomics(m_clump, AddAtomicMorphTime, &a_time);
            }
        }
        if (a_step) {
            return Step(0.0f, a_flags);
        }
        return true;
    }
    return false;
}

// 0x8005566C
bool CutSceneActor::GetPathPosition(float a_time, Vector3* a_position, Vector3* a_target) const {
    if (m_anim != 0) {
        ShotActorAnim* anim = m_anim;
        ActorPathKey* keys = anim->m_pathKeys;
        if (keys != 0) {
            int lo = 0;
            int hi = anim->m_pathKeyCount - 1;
            if (a_time < keys[0].m_time) {
                *a_position = keys[0].m_position;
                *a_target = anim->m_pathKeys[0].m_target;
                return true;
            }
#if AVOID_UB
            // at the time of an only key, the search below reads a second one
            if (a_time > anim->GetPathKey(hi)->m_time || hi == 0)
#else
            if (a_time > anim->GetPathKey(hi)->m_time)
#endif
            {
                *a_position = anim->GetPathKey(hi)->m_position;
                *a_target = anim->GetPathKey(hi)->m_target;
                return true;
            }
            while (hi >= lo) {
                int mid = (lo + hi) >> 1;
                ActorPathKey* key = anim->GetPathKey(mid);
                float start = key->m_time;
                if (start <= a_time && a_time <= key[1].m_time) {
                    float fraction = (a_time - start) / (key[1].m_time - start);
                    SetLerp(*a_position, key->m_position, anim->GetPathKey(mid + 1)->m_position, fraction);
                    SetLerp(*a_target, m_anim->m_pathKeys[mid].m_target, m_anim->m_pathKeys[mid + 1].m_target,
                            fraction);
                    return true;
                }
                if (a_time < start) {
                    hi = mid - 1;
                } else {
                    lo = mid + 1;
                }
            }
        }
    }
    return false;
}

// 0x8005583C
CutScenePlayer::CutScenePlayer(CutSceneObject* a_object) : IThink(a_object, UPDATE_BY_OWNER, 0) {
    m_sound = 0;
    m_set = 0;
    m_streamState = 0;
    m_headerData = 0;
    m_headerBuffer = 0;
    m_playbackEndStatus = 0;
    m_loadedFont = false;
    m_streamBuffer = 0;
    m_streamBufferSize = 0;
    m_fog = false;
    m_fogColorBytes[0] = 0;
    m_fogColorBytes[1] = 0;
    m_fogColorBytes[2] = 0;
    m_fogColorBytes[3] = 0xFF;
    m_fogDistance = 1.0f;
#if FASTER_LOADING
    m_state = CUTSCENE_IDLE;
    m_isReadingAhead = false;
    m_isBufferFull = false;
    m_hasReadBuffer = false;
    m_font = 0;
#endif
    Stop();
    BindCutSceneLib();
}

// 0x800559C0
CutScenePlayer::~CutScenePlayer() {
    Stop();
}

// Destroys the actor's clump, and tells whoever's watching it that it's going
inline CutSceneActor::~CutSceneActor() {
    if (m_clump != 0) {
        RpClumpDestroy(m_clump);
    }
    if (m_callback != 0) {
        m_callback(this, 0);
    }
}

// The script of an object
static inline IScript* GetObjectScript(GameObject* a_object) { return a_object->m_script; }
// The script machine
static inline gmMachine* GetScriptMachine() { return g_scriptMachine; }

void OnCutSceneSound(SoundInstance* a_sound, void* a_data, int a_event);

// 0x80055B5C
bool CutScenePlayer::Stop() {
    if (m_state == CUTSCENE_PLAYING) {
        WorldRenderer* renderer = GetWorldRenderer();
        if (renderer->m_lightSetLock == 0 && renderer->m_lightSets.m_size > 1) {
            renderer->m_lightSets.m_size--;
        }
    }
    if (m_streamState == STREAM_CHUNK || m_streamState == STREAM_TRACKS) {
        int status = 1;
        while (status == 1) {
#if FASTER_LOADING
            status = CheckStreamReads();
#else
            int unused;
            status = m_file.CheckRead(m_request, &unused);
#endif
        }
    }
    m_file.Close();
#if FASTER_LOADING
    if (m_hasReadBuffer) {
        ReturnReadBuffer();
        m_hasReadBuffer = false;
    }
    if (m_font != 0) {
        m_font->Release();
        m_font = 0;
    }
    if (m_isReadingAhead && HasReadStart() && g_cutSceneObject == 0) {
        // Update kept the screen black
        Viewport* view = g_viewportManager->GetFirstViewport();
        if (view != 0) {
            FadeIn(view, 0.2f);
        }
    }
    if (m_isReadingAhead) {
        s_isReadingNext = false;
    }
    m_isReadingAhead = false;
    m_isBufferFull = false;
    m_lightNames.Clear();
#endif
    if (m_streamBuffer != 0) {
#if !FASTER_LOADING
        ReturnReadBuffer();
#endif
        m_streamBuffer = 0;
        m_streamBufferSize = 0;
    }
    m_headerData = 0;
    if (m_headerBuffer != 0) {
        delete[] m_headerBuffer;
        m_headerBuffer = 0;
    }
    m_streamState = STREAM_IDLE;
    m_state = CUTSCENE_IDLE;
    m_chunkStart = 0.0f;
    m_time = 0.0f;
    m_shotStart = 0.0f;
    m_chunkEnd = 0.0f;
    m_chunkLength = 1.0f;
    m_shotEnd = 0.0f;
    m_shot = 0;
    m_readChunk = 0;
    m_readShot = 0;
    m_readShotEnd = 0;
    m_starting = true;
    m_paused = false;
    m_loadingTextDelay = 2;
    unk148 = false;
    m_fog = false;
    if (g_cutSceneObject == IComponent::m_owner) {
        g_cutSceneObject = 0;
        IComponent::m_owner->m_world->EndCutScene();
        {
            GameObject* owner = IComponent::m_owner;
            IScript* script = GetObjectScript(owner);
            if (script != 0) {
                if (gmCallScript::BeginObject("OnEvent", &script->m_table, script->GetUserObject(), true)) {
                    gmCallScript::Thread()->m_user = (int)IComponent::m_owner;
                    gmCallScript::AddParamString("End");
                    gmCallScript::End();
                }
            }
        }
        DestroyCamera();
        gmMachine* machine = GetScriptMachine();
        if (machine != 0 && IComponent::m_owner != 0 && IComponent::m_owner->m_script != 0) {
            gmVariable variable;
            variable.SetUser(IComponent::m_owner->m_script->GetUserObject());
            machine->Signal(variable, 0, 0);
        }
        FadeScreen(FADE_AFTER_END);
        Viewport* view = g_viewportManager->GetFirstViewport();
        if (view != 0) {
            view->m_showBars = false;
        }
    }
    m_fadeFlags = 0;
    m_lastFade = 0;
    m_chunks.Clear();
    m_shotChunks.Clear();
    unsigned int i;
    for (i = 0; i < m_actors.m_size; i++) {
        if (m_actors.m_data[i] != 0) {
            delete m_actors.m_data[i];
            m_actors.m_data[i] = 0;
        }
    }
    m_actors.Clear();
    m_setName.Empty();
    if (m_set != 0) {
        RpClumpDestroy(m_set);
    }
    m_set = 0;
    m_cameraTrack = 0;
    m_cameraKeys = 0;
    m_actorAnims.Clear();
    m_shots.Clear();
    m_loadedChunks.Clear();
    // The sounds are stopped before they're deleted
    for (i = 0; i < m_actorResources.m_size; i++) {
        m_actorResources.m_data[i]->UnloadResources();
        delete m_actorResources.m_data[i];
    }
    m_actorResources.Clear();
    for (i = 0; i < m_actorPacks.m_size; i++) {
        delete m_actorPacks.m_data[i];
    }
    m_actorPacks.Clear();
    if (m_sound != 0) {
        SetSoundCallback(m_sound, 0, 0);
        m_sound->Stop(0.0f, false);
        m_sound = 0;
    }
    for (unsigned int i = 0; i < m_effects.m_size; i++) {
        GameObject* effect = GetObject(m_effects.m_data[i]);
        if (effect != 0) {
            effect->Destroy();
        }
    }
    m_effects.Clear();
    for (unsigned int i = 0; i < m_lights.m_size; i++) {
        GameObject* light = GetObject(m_lights.m_data[i]);
        if (light != 0) {
            light->Destroy();
        }
    }
    m_lights.Clear();
    m_nameSwaps.Clear();
    m_playbackEndStatus = 0;
    if (m_loadedFont) {
        UnloadFont("sbloading.fon");
        m_loadedFont = false;
    }
#if FASTER_LOADING
    if (g_cutSceneObject != 0) {
        // Another one is playing while this one is made or destroyed
        return true;
    }
#endif
    g_autoFrameRate = false;
    g_forceHalfRate = false;
    g_animationPaused = false;
    return true;
}

// 0x80056414
bool CutScenePlayer::CutScenePlay(unsigned int a_fadeFlags, const char* a_names) {
    if (g_cutSceneObject == 0 && IComponent::m_owner->m_world->PrepareCutScene()) {
        FreeUnusedResources(0);
        g_cutSceneObject = IComponent::m_owner;
#if FASTER_LOADING
        m_fadeFlags = a_fadeFlags;
        m_lastFade = 0;
        if (m_isReadingAhead) {
            m_isReadingAhead = false;
            s_isReadingNext = false;
            if (HasReadStart() && (m_fadeFlags & FADE_BEFORE_START) != 0) {
                m_lastFade = FADE_BEFORE_START;  // the screen is still black
            }
            if (m_state > CUTSCENE_READING_HEADER) {
                BeginScene();
            }
            if (m_state == CUTSCENE_BUFFERING) {
                UseCutSceneBuffer();
            }
        } else {
            m_state = CUTSCENE_OPENING;
            SetNames(a_names);
        }
#else
        m_state = CUTSCENE_OPENING;
        m_fadeFlags = a_fadeFlags;
        m_lastFade = 0;
        StringArray parts;
        {
            String list(a_names);
            list.Split(&parts, ',', true);
        }
        for (unsigned int i = 0; i < parts.m_size; i++) {
            CutSceneNameSwap* swap = m_nameSwaps.Add();
            int eq = parts.m_data[i].FindFirst('=');
            swap->m_from = parts.m_data[i].Left(eq);
            int start = eq + 1;
            swap->m_to = parts.m_data[i].Suffix(start);
        }
#endif
        if (!SetTextFont("sbloading.fon")) {
            m_loadedFont = true;
            LoadFont("sbloading.fon");
        }
#if FASTER_LOADING
        if (m_font != 0) {
            m_font->Release();
            m_font = 0;
        }
#endif
        return true;
    }
    return false;
}

#if FASTER_LOADING
void CutScenePlayer::SetNames(const char* a_names) {
    StringArray parts;
    String list(a_names);
    list.Split(&parts, ',', true);
    for (unsigned int i = 0; i < parts.m_size; i++) {
        CutSceneNameSwap* swap = m_nameSwaps.Add();
        int equals = parts.m_data[i].FindFirst('=');
        swap->m_from = parts.m_data[i].Left(equals);
        swap->m_to = parts.m_data[i].Suffix(equals + 1);
    }
}

void CutScenePlayer::ReadAhead(const char* a_names) {
    m_state = CUTSCENE_OPENING;
    m_isReadingAhead = true;
    SetNames(a_names);
    // CutScenePlay couldn't load it while the loader's buffer is lent
    m_font = LoadResource("sbloading.fon", 0);
}

void CutScenePlayer::BeginScene() {
    World* world = IComponent::m_owner->m_world;
    for (unsigned int i = 0; i < m_lightNames.m_size && m_lights.m_size < 4; i++) {
        GameObject* light = world->CreateObject(m_lightNames.m_data[i].m_chars, 0, "zpw", false);
        if (light != 0) {
            if (!(light->m_typeFlags & TYPE_FLAG_LIGHT)) {
                light->Destroy();
                continue;
            }
            m_lights.Add(light->m_handle);
        }
    }
    IScript* script = GetObjectScript(IComponent::m_owner);
    if (script != 0) {
        if (gmCallScript::BeginObject("OnEvent", &script->m_table, script->GetUserObject(), true)) {
            gmCallScript::Thread()->m_user = (int)IComponent::m_owner;
            gmCallScript::AddParamString("Begin");
            gmCallScript::End();
        }
    }
}

bool CutScenePlayer::HasReadEnough() const {
    return m_state == CUTSCENE_PLAYING && !m_hasReadBuffer &&
           (m_isBufferFull || m_loadedChunks.Count() * m_chunkLength >= s_enoughLength);
}

bool CutScenePlayer::IsInStreamBuffer(unsigned int a_chunk) {
    unsigned char* data = GetChunk(a_chunk)->m_data;
    return data >= (unsigned char*)m_streamBuffer && data < (unsigned char*)m_streamBuffer + m_streamBufferSize;
}

void CutScenePlayer::UseCutSceneBuffer() {
    if (s_cutSceneBuffer != 0) {
        m_streamBuffer = s_cutSceneBuffer;
        m_streamBufferSize = s_cutSceneBufferSize;
        ReturnUnusedReadBuffer();
    }
}

void CutScenePlayer::ReturnUnusedReadBuffer() {
    if (!m_hasReadBuffer || m_streamBuffer != s_cutSceneBuffer) {
        return;
    }
    if (m_loadedChunks.Count() != 0 && !IsInStreamBuffer(m_loadedChunks.m_head->value)) {
        return;
    }
    if (m_streamState != STREAM_IDLE && !IsInStreamBuffer(m_readChunk)) {
        return;
    }
    ReturnReadBuffer();
    m_hasReadBuffer = false;
}
#endif

CutSceneActor::CutSceneActor(CutScenePlayer* a_player) : m_player(a_player) {
    m_clump = 0;
    m_hierarchy = 0;
    m_skin = 0;
    m_anim = 0;
    m_time = 0.0f;
    m_morphing = false;
    m_hidden = false;
    m_onPath = false;
    m_needsUpdate = true;
    GameObject* owner = m_player->IComponent::m_owner;
    m_zone = owner->m_zoneCount != 0 ? owner->m_zones[0] : 0;
    unk68 = 0;
    m_callback = 0;
    unk5C = 0.0f;
    m_resources = 0;
}

// A chunk's entry in the scene's file: where it is, how big, and how big its two parts are
struct CutSceneFileChunk {
    /* 0x00 */ int m_offset;
    /* 0x04 */ unsigned int m_maxSize;
    /* 0x08 */ unsigned int m_mainSize;
    /* 0x0C */ unsigned int m_streamedSize;  // room for the streamed actors' tracks
};

// The scene file's header
struct CutSceneFileHeader {
    /* 0x00 */ unsigned int m_magic;
    /* 0x04 */ unsigned int m_headerSize;
    // How many actors, shots and chunks there are, how long a chunk lasts at most, and where the
    // set's name is
    /* 0x08 */ unsigned int m_actorCount;
    /* 0x0C */ unsigned int m_shotCount;
    /* 0x10 */ unsigned int m_chunkCount;
    /* 0x14 */ float m_chunkLength;
    /* 0x18 */ unsigned int m_setName;
    // The chunks, then each shot's first chunk, the sounds, the lights, the actors and the names
    /* 0x1C */ CutSceneFileChunk m_chunks[1];
};

// The actors' entries in the scene's file
struct CutSceneFileActor {
    /* 0x00 */ unsigned int m_resourceName;
    /* 0x04 */ unsigned int m_name;
    /* 0x08 */ float unk8;  // only copied to unk5C; 0 in all the game's cutscenes
    /* 0x0C */ unsigned int m_variant;
};

// The list's a_index'th actor
static inline CutSceneActor* GetActor(const Array<CutSceneActor*>& a_list, unsigned int a_index) {
    CutSceneActor* actor = a_list[a_index];
    return actor;
}

// A world's data
static inline void* GetWorldData(World* a_world) {
    return a_world->m_data;
}

// The world an object is in
static inline World* GetWorld(GameObject* a_object) {
    return a_object->m_world;
}

// 0x8005660C
void CutScenePlayer::Update(float a_dt) {
#if FASTER_LOADING
    if (m_isReadingAhead) {
        s_isReadingNext = !HasReadStart();
    }
#endif
    int state = m_state;
    if (state == CUTSCENE_OPENING) {
        if (IComponent::m_owner->ResourceUser::m_isLoaded) {
#if FASTER_LOADING
            m_file.m_useDiscCache = s_cutSceneBuffer != 0;
#endif
            if (m_file.Open(static_cast<CutSceneObject*>(IComponent::m_owner)->m_fileName, ARCHIVE_OPEN_ASYNC)) {
                m_headerBuffer = new unsigned char[0x40];
                m_headerData = (unsigned int*)(((unsigned int)m_headerBuffer + 0x1F) & ~0x1F);
                m_request = m_file.ReadAsync(m_headerData, 0, 0x20);
                if (m_request != 0) {
                    m_state = CUTSCENE_READING_SIZE;
                    return;
                }
            }
            Stop();
        }
    } else if (state == CUTSCENE_READING_SIZE) {
        int unused;
        int status = m_file.CheckRead(m_request, &unused);
        if (status != 1) {
            if ((status == 2 || status == 3) && m_headerData[0] == 'CSR7') {
                unsigned int size = (m_headerData[1] + 0x1F) & ~0x1F;
                delete[] m_headerBuffer;
                m_headerBuffer = new unsigned char[size + 0x20];
                m_headerData = (unsigned int*)(((unsigned int)m_headerBuffer + 0x1F) & ~0x1F);
                m_request = m_file.ReadAsync(m_headerData, 0, size);
                m_state = CUTSCENE_READING_HEADER;
            } else {
                Stop();
            }
        }
    } else if (state == CUTSCENE_READING_HEADER) {
        int unused;
        int status = m_file.CheckRead(m_request, &unused);
        if (status == 1) {
            return;
        }
        if (status == 2 || status == 3) {
            CutSceneFileChunk* chunks;
            CutSceneFileChunk* chunk;
            unsigned long* camera;
            CutSceneFileActor* actor;
            unsigned int i;
            CutSceneFileHeader* header;
            unsigned int* sounds;
            unsigned int* soundNames;
            unsigned int soundCount;
            unsigned int* lights;
            unsigned long* cameras;
            CutSceneFileActor* actors;
            unsigned int lightCount;
            char* names;
            header = (CutSceneFileHeader*)m_headerData;
            m_chunkLength = header->m_chunkLength;
            chunks = header->m_chunks;
            chunk = chunks;
            for (i = 0; i < header->m_chunkCount; i++, chunk++) {
                CutSceneChunk& newChunk = m_chunks.AddNew();
                newChunk.m_offset = chunk->m_offset;
                newChunk.m_size = (chunk->m_maxSize + 0x1F) & ~0x1F;
                newChunk.m_mainSize = (chunk->m_mainSize + 0x1F) & ~0x1F;
                newChunk.m_streamedSize = (chunk->m_streamedSize + 0x1F) & ~0x1F;
                newChunk.m_data = 0;
            }
            // (The chunks' order was checked here, in the debug build)
            for (i = 0; i < header->m_chunkCount - 2; i++) {
            }
            cameras = (unsigned long*)&chunks[header->m_chunkCount];
            camera = cameras;
            for (unsigned int k = 0; k < header->m_shotCount; k++, camera++) {
                m_shotChunks.Add(*camera);
            }
            sounds = (unsigned int*)(cameras + header->m_shotCount);
            soundCount = sounds[0];
            soundNames = sounds + 2;
            lightCount = soundNames[soundCount * 2];
            lights = soundNames + soundCount * 2 + 1;
            actors = (CutSceneFileActor*)(lights + lightCount);
            actor = actors;
            names = (char*)(actors + header->m_actorCount);
            for (unsigned int j = 0; j < header->m_actorCount; actor++, j++) {
                String name(names + actor->m_name);
                String which(names + actor->m_variant);
                if (which.Length() == 0 || strcmp(GetSwapName(name.m_chars).m_chars, which.m_chars) == 0) {
                    m_actors.Add(new CutSceneActor(this));
                    unsigned int last = m_actors.m_size - 1;
                    m_actors.m_data[last]->m_resourceName = names + actor->m_resourceName;
                    m_actors.m_data[last]->m_name = name;
                    m_actors.m_data[last]->unk5C = actor->unk8;
                    m_actors.m_data[last]->m_variant = which;
                }
            }
            m_actorAnims.Resize(m_actors.m_size);
            m_setName = names + header->m_setName;
            if (soundCount == 1) {
                m_soundName = names + soundNames[1];
            } else if (soundCount > 1) {
                String key(names + sounds[1]);
                String swap;
                if (key.Length() != 0) {
                    swap = GetSwapName(key.m_chars);
                }
                for (unsigned int j = 0; j < soundCount; j++) {
                    String choice(names + soundNames[j * 2]);
                    if (strcmp(choice.m_chars, swap.m_chars) == 0) {
                        m_soundName = names + soundNames[j * 2 + 1];
                        break;
                    }
                }
                if (m_soundName.Length() == 0) {
                    m_soundName = names + soundNames[1];
                }
            }
            World* world = GetWorld(IComponent::m_owner);
#if FASTER_LOADING
            for (unsigned int j = 0; j < lightCount; j++) {
                *m_lightNames.Add() = names + lights[j];
            }
#else
            if (world != 0) {
                for (unsigned int j = 0; j < lightCount && m_lights.m_size < 4; j++) {
                    GameObject* light = world->CreateObject(names + lights[j], 0, "zpw", false);
                    if (light != 0) {
                        //! @bug: what isn't a light is destroyed, yet its handle is still read (from freed memory)
                        //! and added. Nothing uses this: the scenes only name lights
                        if (!(light->m_typeFlags & TYPE_FLAG_LIGHT)) {
                            light->Destroy();
#if AVOID_UB || FIX_BUGS
                            continue;
#endif
                        }
                        m_lights.Add(light->m_handle);
                    }
                }
            }
#endif
            m_headerData = 0;
            if (m_headerBuffer != 0) {
                delete[] m_headerBuffer;
                m_headerBuffer = 0;
            }
#if FASTER_LOADING
            if (!m_isReadingAhead) {
                BeginScene();
            }
#else
            {
                IScript* script = GetObjectScript(IComponent::m_owner);
                if (script != 0) {
                    if (gmCallScript::BeginObject("OnEvent", &script->m_table, script->GetUserObject(), true)) {
                        gmCallScript::Thread()->m_user = (int)IComponent::m_owner;
                        gmCallScript::AddParamString("Begin");
                        gmCallScript::End();
                    }
                }
            }
#endif
            void* data;
            if (world != 0 && (data = GetWorldData(world)) != 0) {
                SetPriorityLoading(true);
                for (unsigned int j = 0; j < m_actors.m_size; j++) {
                    void* pack = FindPackDesc(data, m_actors.m_data[j]->m_resourceName.m_chars);
                    if (pack != 0) {
                        ResourceSet* packSet = new ResourceSet;
                        ResourceUser* resources = new ResourceUser;
                        packSet->SetDesc(pack);
                        resources->TakeResources(packSet);
                        resources->LoadResources();
                        m_actorPacks.Add(packSet);
                        m_actorResources.Add(resources);
                        m_actors.m_data[j]->m_resources = resources;
                    }
                }
                SetPriorityLoading(false);
                m_state = CUTSCENE_LOADING_ACTORS;
                return;
            }
        }
        Stop();
    } else if (state == CUTSCENE_LOADING_ACTORS) {
        unsigned int i;
        for (i = 0; i < m_actorPacks.m_size; i++) {
            m_actorPacks.m_data[i]->Update();
        }
        bool loaded = true;
        for (i = 0; i < m_actorResources.m_size; i++) {
            if (!m_actorResources.m_data[i]->m_isLoaded) {
                loaded = false;
            }
        }
        if (loaded) {
            for (unsigned int j = 0; j < m_actors.m_size; j++) {
                CutSceneActor* actor = GetActor(m_actors, j);
                void* data;
                if (actor->m_resourceName.m_chars != 0 && actor->m_resources != 0 &&
                    (data = actor->m_resources->FindResourceData(actor->m_resourceName.m_chars)) != 0) {
                    actor->m_clump = fn_80351C54(data);
                    GetWorldRenderer()->AddClump(actor->m_clump, 0);
                    *(RwSphere**)((char*)actor->m_clump + g_clumpDataOffset) = &actor->m_sphere;
                    actor->m_hierarchy = GetClumpHierarchy(actor->m_clump);
                    if (actor->m_hierarchy != 0) {
                        actor->m_skin = GetClumpSkin(actor->m_clump);
                        if (actor->m_skin != 0) {
                            SetClumpHierarchy(actor->m_clump, actor->m_hierarchy);
                        } else {
                            // RenderWare's flag, as AnimBlender::SetHierarchy sets for a_modelling
                            actor->m_hierarchy->flags |= 0x1000;
                        }
                    }
                }
            }
            CreateSet();
            m_state = CUTSCENE_GETTING_BUFFER;
        }
    } else if (state == CUTSCENE_GETTING_BUFFER) {
        m_streamBuffer = BorrowReadBuffer(&m_streamBufferSize, false);
        if (m_streamBuffer != 0) {
#if FASTER_LOADING
            m_hasReadBuffer = true;
            if (!m_isReadingAhead) {
                UseCutSceneBuffer();
            }
#else
            if (s_cutSceneBuffer != 0) {
                m_streamBuffer = s_cutSceneBuffer;
                m_streamBufferSize = s_cutSceneBufferSize;
            }
#endif
            m_state = CUTSCENE_BUFFERING;
        }
    } else if (state == CUTSCENE_BUFFERING) {
#if FASTER_LOADING
        // A step only starts a read or ends one. The frames matter while another scene is playing
        bool isOtherPlaying = m_isReadingAhead && g_cutSceneObject != 0;
        Stopwatch timer;
        do {
            Stream();
        } while (m_state == CUTSCENE_BUFFERING && !m_isBufferFull &&
                 (isOtherPlaying ? m_streamState == STREAM_IDLE : timer.Elapsed() < s_maxReadingTime));
        if (m_isReadingAhead && HasReadStart() && g_cutSceneObject == 0) {
            // It's about to start: no loading screen in between
            Viewport* view = g_viewportManager->GetFirstViewport();
            if (view != 0) {
                FadeTo(view, 0.0f, 1.0f);
            }
        }
#else
        if (!Stream()) {
            Stop();
        }
#endif
    } else if (state == CUTSCENE_WAITING_FOR_SOUND) {
        // nothing to do (the original tests for it all the same)
    } else if (state == CUTSCENE_FADING_OUT) {
        Viewport* view = g_viewportManager->GetFirstViewport();
        if (view != 0) {
            if (IsViewportFadeDone(view)) {
                StartPlayback();
            }
        } else {
            StartPlayback();
        }
    } else if (state == CUTSCENE_PLAYING) {
        if (!Stream()) {
            Stop();
        } else if (m_loadedChunks.Count() != 0 && GetShotCount() > 0 && !m_paused) {
            float lastTime = m_time;
            m_time = lastTime + a_dt;
            if (m_starting) {
                StartShot(a_dt);
                RunEvents(lastTime, m_time);
                if (m_sound != 0 && m_sound->IsPaused()) {
                    m_sound->Resume();
                }
                m_starting = false;
            } else {
                if (m_shot == m_shotChunks.m_size - 1) {
                    if (m_time >= m_shotEnd - 0.2f) {
                        FadeScreen(FADE_AT_END);
                    }
                    if (m_time >= m_shotEnd) {
                        RunEvents(lastTime, 3.4028235e38f);
                        Stop();
                        return;
                    }
                }
                if (m_time >= m_chunkEnd) {
                    m_loadedChunks.PopFront();
                    if (m_loadedChunks.Count() != 0) {
                        StartShot(m_time - m_chunkEnd);
                        RunEvents(lastTime, m_time);
                    } else {
                        if (m_sound != 0 && !m_sound->IsPaused()) {
                            m_sound->Pause();
                        }
                        m_starting = true;
                    }
                } else {
                    unsigned int flags;
                    UpdateCamera(&flags);
                    CutSceneShot* shot = m_shots.GetFirst();
                    for (unsigned int i = 0; i < shot->m_actors.m_size; i++) {
                        CutSceneActor* actor = m_actors.m_data[shot->m_actors[i].m_actor];
                        if (actor != 0) {
                            actor->Step(a_dt, flags);
                        }
                    }
                    RunEvents(lastTime, m_time);
                }
            }
        }
#if FASTER_LOADING
        ReturnUnusedReadBuffer();
#endif
        m_playbackEndStatus = 0;
        if (m_paused && m_loadingTextDelay != -1) {
            if (m_loadingTextDelay != 0) {
                m_loadingTextDelay--;
            } else {
                // Shows the loading text in front of the camera
                Matrix matrix;
                matrix.flags = 0;
                GetCameraMatrix(&matrix);
                Vector3 at(matrix.at);
                Vector3 pos(matrix.pos);
                at *= 0.2f;
                pos += at;
                const unsigned short* text = 0;
                if (GetTableString("1000-230", &text, 0)) {
                    SetTextFont("sbloading.fon");
                    QueueTextAtPoint(text, &pos, 1);
                }
            }
        }
        if (g_world->IsButtonPressed(GAMEPAD_START, false)) {
            SetPaused(!m_paused);
        }
        if (g_world->IsButtonPressed(GAMEPAD_A, false)) {
            Stop();
            m_playbackEndStatus = 1;
        } else if (g_world->IsButtonPressed(GAMEPAD_B, false)) {
            Stop();
            m_playbackEndStatus = 2;
        }
    }
}

// 0x8005775C
bool CutScenePlayer::DrawScene() {
    if (m_state == CUTSCENE_PLAYING && GetShotCount() > 0) {
        if (m_set != 0) {
            fn_80351788(m_set);
        }
        CutSceneShot* shot = m_shots.GetFirst();
        for (int i = 0; i < shot->m_actors.m_size; i++) {
            CutSceneActor* actor = GetActor(m_actors, shot->m_actors.m_data[i].m_actor);
            if (actor != 0 && actor->m_clump != 0 && actor->m_anim != 0 && actor->m_anim->m_moves &&
                !actor->m_hidden && actor->m_hierarchy != 0) {
                if (actor->m_anim->m_hasAnim && actor->m_needsUpdate) {
                    RpHAnimHierarchyUpdateMatrices(actor->m_hierarchy);
                }
                RpClumpForAllAtomics(actor->m_clump, SetActorSphere, actor);
                fn_80351788(actor->m_clump);
            }
        }
    }
    return true;
}

// 0x80057884
void CutScenePlayer::SetPaused(bool a_pause) {
    m_paused = a_pause;
    if (m_paused && m_sound != 0 && !m_sound->IsPaused()) {
        m_sound->Pause();
    }
    if (!m_paused && m_sound != 0 && m_sound->IsPaused()) {
        m_sound->Resume();
    }
    g_animationPaused = a_pause;
}

// 0x80057948
void CutScenePlayer::FadeToStart() {
    FadeScreen(FADE_BEFORE_START);
    m_state = CUTSCENE_FADING_OUT;
}

// 0x80057980
void CutScenePlayer::StartPlayback() {
    gmMachine* const machine = g_scriptMachine;
    if (machine != 0 && IComponent::m_owner != 0 && IComponent::m_owner->m_script != 0) {
        gmVariable variable;
        variable.SetUser(IComponent::m_owner->m_script->GetUserObject());
        machine->Signal(variable, 0, 0);
    }
    m_chunkEnd = 0.0f;
    m_time = 0.0f;
    m_shotStart = 0.0f;
    m_starting = false;
    StartShot(0.0f);
    UpdateCamera(0);
    CreateCamera();
    FadeScreen(FADE_AT_START);
    Viewport* view = g_viewportManager->GetFirstViewport();
    if (view != 0) {
        view->m_showBars = true;
    }
    LightSet lights;
    lights.m_all = -1;
    for (unsigned int i = 0; i < m_lights.m_size && i < 4; i++) {
        GameObject* light = GetObject(m_lights.m_data[i]);
        if (light != 0) {
            lights.m_slots[i] = static_cast<CutScenePlayerLight*>(light)->m_lightSlot;
        }
    }
    WorldRenderer* renderer = GetWorldRenderer();
    if (renderer->m_lightSetLock == 0) {
        renderer->m_lightSets.Add(lights);
    }
    m_state = CUTSCENE_PLAYING;
    if (m_sound != 0) {
        m_sound->Resume();
    }
    g_autoFrameRate = true;
    g_forceHalfRate = true;
}

// Turns a_vector round
static inline void Negate(RwV3d* a_vector) {
    Vector3 negated(-a_vector->x, -a_vector->y, -a_vector->z);
    a_vector->x = negated.x;
    a_vector->y = negated.y;
    a_vector->z = negated.z;
}

// 0x80057B60
void CutScenePlayer::GetCameraMatrix(RwMatrixTag* a_matrix) {
    MatrixFromQuat(a_matrix, &m_cameraRotation);
    Negate(&a_matrix->at);
    Negate(&a_matrix->right);
    a_matrix->pos.x = m_cameraPos.x;
    a_matrix->pos.y = m_cameraPos.y;
    a_matrix->pos.z = m_cameraPos.z;
}

// 0x80057C00
bool CutScenePlayer::CreateSet() {
    void* data;
    if (m_setName.Length() != 0 && (data = IComponent::m_owner->FindResourceData(m_setName.m_chars)) != 0) {
        m_set = fn_80351C54(data);
        RpClump* set = m_set;
        if (set != 0) {
            GetWorldRenderer()->AddClump(set, 0);
            RpClumpForAllAtomics(m_set, MarkSetAtomic, 0);
            return true;
        }
    }
    return false;
}

// The cut scene's sound telling it it's ended (3) or been freed (0)
void OnCutSceneSound(SoundInstance* a_sound, void* a_data, int a_event);

// Where chunk a_chunk's tracks are (its own table, or the one after its header)
static inline unsigned int* GetTrackTable(CutScenePlayer* a_player, const unsigned int& a_chunk) {
    if (((unsigned int*)a_player->GetChunk(a_chunk)->m_data)[1] != 0) {
        return (unsigned int*)(a_player->GetChunk(a_chunk)->m_data +
                               ((unsigned int*)a_player->GetChunk(a_chunk)->m_data)[1]);
    }
    return (unsigned int*)(a_player->GetChunk(a_chunk)->m_data + 8);
}

// 0x80057C98
bool CutScenePlayer::Stream() {
    CutSceneShot* shot;
    bool done = false;
    switch (m_streamState) {
    case STREAM_IDLE: {
#if FASTER_LOADING
        // The loader's buffer is too small to catch up later
        if (m_state == CUTSCENE_BUFFERING && s_cutSceneBuffer != 0 &&
            m_loadedChunks.Count() * m_chunkLength >= s_startLength) {
            done = true;
            break;
        }
        if (m_state == CUTSCENE_PLAYING && s_isReadingNext &&
            m_loadedChunks.Count() * m_chunkLength >= s_startLength) {
            // Taking turns, the drive would seek all the time
            break;
        }
#endif
        if (m_readChunk < m_chunks.m_size) {
#if FASTER_LOADING
            // What was read ahead can still be in the loader's buffer
            if (m_loadedChunks.Count() == 0 || !IsInStreamBuffer(m_loadedChunks.m_tail->value))
#else
            if (m_loadedChunks.Count() == 0)
#endif
            {
                GetChunk(m_readChunk)->m_data = (unsigned char*)m_streamBuffer;
            } else {
                unsigned int firstIndex = m_loadedChunks.m_head->value;
#if FASTER_LOADING
                HeapList<unsigned int>::Node* node = m_loadedChunks.m_head;
                while (!IsInStreamBuffer(node->value)) {
                    node = node->next;
                }
                firstIndex = node->value;
#endif
                unsigned int lastIndex = m_loadedChunks.m_tail->value;
                if (GetChunk(firstIndex)->m_data <= GetChunk(lastIndex)->m_data) {
                    GetChunk(m_readChunk)->m_data = GetChunk(lastIndex)->m_data + GetChunk(lastIndex)->m_size;
                    CutSceneChunk* chunk = &m_chunks[m_readChunk];
                    if (chunk->m_data + chunk->m_size > (unsigned char*)m_streamBuffer + m_streamBufferSize) {
                        chunk->m_data = (unsigned char*)m_streamBuffer;
                        chunk = &m_chunks[m_readChunk];
                        if (chunk->m_data + chunk->m_size > GetChunk(firstIndex)->m_data) {
                            done = true;
                            break;
                        }
                    }
                } else {
                    GetChunk(m_readChunk)->m_data = GetChunk(lastIndex)->m_data + GetChunk(lastIndex)->m_size;
                    CutSceneChunk* chunk = &m_chunks[m_readChunk];
                    if (chunk->m_data + chunk->m_size > GetChunk(firstIndex)->m_data) {
                        done = true;
                        break;
                    }
                }
            }
            CutSceneChunk* chunk = &m_chunks[m_readChunk];
            m_request = m_file.ReadAsync(chunk->m_data, chunk->m_offset, chunk->m_mainSize);
            m_streamState = STREAM_CHUNK;
        } else {
            done = true;
        }
        break;
    }
    case STREAM_CHUNK:
    case STREAM_TRACKS: {
#if FASTER_LOADING
        int status = CheckStreamReads();
#else
        int unused;
        int status = m_file.CheckRead(m_request, &unused);
#endif
        if (status == 1 || (status != 2 && status != 3)) {
            break;
        }
        if (m_streamState == STREAM_CHUNK) {
            if (((unsigned int*)m_chunks[m_readChunk].m_data)[1] != 0) {
                float length = ReadShot(m_readChunk);
                m_readShotEnd = m_readChunk - 1 + (unsigned int)ceilf(length / m_chunkLength);
                m_readShot++;
            }
            CutSceneChunk* chunk = &m_chunks[m_readChunk];
            m_readDest = chunk->m_data + chunk->m_mainSize;
            m_readActor = 0;
            chunk = &m_chunks[m_readChunk];
            chunk->m_size = chunk->m_mainSize;
#if FASTER_LOADING
            if (ReadTracks()) {
                m_streamState = STREAM_TRACKS;
                break;
            }
        }
#else
        } else {
            m_readActor++;
        }
        shot = m_shots.GetLast();
        unsigned int offset = 0;
        unsigned int size = 0;
        unsigned int* table = 0;
        while (m_readActor < shot->m_actors.m_size) {
            ShotActor* track = &shot->m_actors[m_readActor];
            if (track->m_streamed) {
                table = GetTrackTable(this, m_readChunk) + shot->m_cameraCount;
                offset = table[track->m_track];
                unsigned int* sizes = table + shot->m_trackCount;
                size = sizes[track->m_track];
                if (offset != 0) {
                    break;
                }
            }
            m_readActor++;
        }
        if (m_readActor < shot->m_actors.m_size) {
            if (size & 0x1F) {
                size >>= 5;
                size++;
                size <<= 5;
            }
            m_request = m_file.ReadAsync(m_readDest, offset + m_chunks[m_readChunk].m_offset, size);
            table[shot->m_actors[m_readActor].m_track] = m_readDest - GetChunk(m_readChunk)->m_data;
            GetChunk(m_readChunk)->m_size += size;
            m_readDest += size;
            m_streamState = STREAM_TRACKS;
            break;
        }
#endif
        m_loadedChunks.PushBack(m_readChunk);
        if (m_readChunk == m_readShotEnd && m_readShot < m_shotChunks.m_size) {
            m_readChunk = m_shotChunks.m_data[m_readShot];
        } else {
            m_readChunk++;
        }
        m_streamState = STREAM_IDLE;
        break;
    }
    }
#if FASTER_LOADING
    m_isBufferFull = done;
    if (done && m_state == CUTSCENE_BUFFERING && !m_isReadingAhead)
#else
    if (done && m_state == CUTSCENE_BUFFERING)
#endif
    {
        World* world = IComponent::m_owner->m_world;
        world->BeginCutScene(0);
        if (m_soundName.Length() != 0) {
            m_sound = IComponent::m_owner->m_world->m_sounds->PlaySound(m_soundName, false, 0.0f);
        }
        if (m_sound != 0) {
            SetSoundCallback(m_sound, OnCutSceneSound, this);
            m_state = CUTSCENE_WAITING_FOR_SOUND;
            m_sound->Pause();
        } else {
            FadeToStart();
        }
    }
    return m_streamState != 3;  // (there is no state 3)
}

#if FASTER_LOADING
bool CutScenePlayer::ReadTracks() {
    CutSceneShot* shot = m_shots.GetLast();
    CutSceneChunk* chunk = GetChunk(m_readChunk);
    unsigned int* offsets = GetTrackTable(this, m_readChunk) + shot->m_cameraCount;
    unsigned int* sizes = offsets + shot->m_trackCount;
    for (unsigned int i = 0; i < shot->m_actors.m_size; i++) {
        const ShotActor& actor = shot->m_actors[i];
        if (actor.m_streamed && offsets[actor.m_track] != 0) {
            unsigned int size = (sizes[actor.m_track] + 0x1F) & ~0x1F;
            m_trackRequests.Add(m_file.ReadAsync(m_readDest, offsets[actor.m_track] + chunk->m_offset, size));
            offsets[actor.m_track] = m_readDest - chunk->m_data;
            chunk->m_size += size;
            m_readDest += size;
        }
    }
    return m_trackRequests.m_size != 0;
}

int CutScenePlayer::CheckStreamReads() {
    int unused;
    if (m_streamState == STREAM_CHUNK) {
        return m_file.CheckRead(m_request, &unused);
    }
    // The last one ends last
    while (m_trackRequests.m_size != 0) {
        int status = m_file.CheckRead(m_trackRequests[m_trackRequests.m_size - 1], &unused);
        if (status == 1) {
            return 1;
        }
        m_trackRequests.Resize(m_trackRequests.m_size - 1);
    }
    return 2;
}
#endif

// 0x800581F8
const String& CutScenePlayer::GetSwapName(const char* a_name) {
    if (*a_name == '\0') {
        return String::EmptyString();
    }
    for (unsigned int i = 0; i < m_nameSwaps.m_size; i++) {
        if (strcmp(m_nameSwaps.m_data[i].m_from.m_chars, a_name) == 0 || m_nameSwaps.m_data[i].m_from.Length() == 0) {
            return m_nameSwaps.m_data[i].m_to;
        }
    }
    return String::EmptyString();
}

// A shot's entries in the scene's file
struct ShotFileData {
    /* 0x00 */ int m_magic;  // 'CSB4'
    /* 0x04 */ int m_tableOffset;
    /* 0x08 */ unsigned int m_actorCount;
    /* 0x0C */ unsigned int m_cameraCount;
    /* 0x10 */ unsigned int m_soundCount;
    /* 0x14 */ unsigned int m_cameraName;
    /* 0x18 */ unsigned int m_soundName;
    /* 0x1C */ unsigned int m_names;
    /* 0x20 */ unsigned int m_actors[1];
};

// A camera a shot can be filmed by
struct ShotFileCamera {
    /* 0x0 */ unsigned int m_name;  // where its name is
    /* 0x4 */ float m_length;       // how long it films for
};

// Lesser with its numbers by value, which this code needs
static inline float Smaller(float a_first, float a_second) {
    return a_first < a_second ? a_first : a_second;
}

// How long camera a_index of a_cameras films for
static inline float GetCameraLength(const ShotFileCamera* a_cameras, unsigned int a_index) {
    return a_cameras[a_index].m_length;
}

// An event of a shot in the scene's file
struct ShotFileEvent {
    /* 0x0 */ float m_time;        // when it is
    /* 0x4 */ unsigned int m_text; // where its text is
};

// 0x800582B4
float CutScenePlayer::ReadShot(int a_chunk) {
    CutSceneShot* shot = new CutSceneShot;
    shot->m_prev = m_shots.m_ends.m_prev;
    shot->m_next = m_shots.GetEnd();
    m_shots.m_ends.m_prev->m_next = shot;
    m_shots.m_ends.m_prev = shot;
    ShotFileData* data = (ShotFileData*)GetChunk(a_chunk)->m_data;
    unsigned int j;
    char* base = (char*)GetChunk(a_chunk)->m_data;
    char* names = base + data->m_names;
    unsigned int* entries = data->m_actors;
    shot->m_trackCount = 0;
    shot->m_actors.Resize(data->m_actorCount);
    for (j = 0; j < data->m_actorCount; j++) {
        unsigned int* entry = (unsigned int*)(GetChunk(a_chunk)->m_data + entries[j]);
        const char* name = names + entry[0];
        unsigned int* choices = entry + 2;
        shot->m_actors[j].m_track = 0;
        shot->m_actors[j].m_actor = 0;
        String which;
        if (entry[1] == 1) {
            shot->m_actors[j].m_track = shot->m_trackCount;
        } else {
            which = GetSwapName(name);
            for (unsigned int k = 0; k < entry[1]; k++) {
                String choice(names + choices[k]);
                if (choice.Length() == 0 || strcmp(choice.m_chars, which.m_chars) == 0) {
                    shot->m_actors[j].m_track = shot->m_trackCount + k;
                    break;
                }
            }
        }
        for (unsigned int k = 0; k < m_actors.m_size; k++) {
            if (strcmp(m_actors.m_data[k]->m_name.m_chars, name) == 0 &&
                strcmp(m_actors.m_data[k]->m_variant.m_chars, which.m_chars) == 0) {
                shot->m_actors[j].m_actor = k;
                break;
            }
        }
        shot->m_actors[j].m_streamed = entry[1] > 1;
        shot->m_trackCount += entry[1];
    }
    ShotFileCamera* cameras = (ShotFileCamera*)(entries + data->m_actorCount);
    shot->m_cameraCount = data->m_cameraCount;
    shot->m_camera = 0;
    String camera(names + data->m_cameraName);
    if (camera.Length() != 0) {
        const String& swap = GetSwapName(camera.m_chars);
        for (unsigned int k = 0; k < shot->m_cameraCount; k++) {
            String choice(names + cameras[k].m_name);
            if (strcmp(choice.m_chars, swap.m_chars) == 0) {
                shot->m_camera = k;
                break;
            }
        }
    }
    float length = Smaller(3.4028235e38f, GetCameraLength(cameras, shot->m_camera));
    unsigned int* sounds = (unsigned int*)(cameras + shot->m_cameraCount);
    shot->m_soundCount = data->m_soundCount;
    shot->m_sound = 0;
    String sound(names + data->m_soundName);
    if (sound.Length() != 0) {
        String swap(GetSwapName(sound.m_chars));
        for (unsigned int k = 0; k < shot->m_soundCount; k++) {
            String choice(names + sounds[k]);
            if (strcmp(choice.m_chars, swap.m_chars) == 0) {
                shot->m_sound = k;
                break;
            }
        }
    }
    unsigned int* events = (unsigned int*)(GetChunk(a_chunk)->m_data + (sounds + shot->m_soundCount)[shot->m_sound]);
    unsigned int count = events[0];
    shot->m_events.Resize(count);
    ShotFileEvent* eventList = (ShotFileEvent*)(events + 1);
    for (j = 0; j < count; j++) {
        shot->m_events.m_data[j].m_time = eventList[j].m_time;
        shot->m_events.m_data[j].m_text = names + eventList[j].m_text;
    }
    shot->m_length = length;
    return length;
}

// An actor's animation data in a shot
struct ShotActorAnimData {
    /* 0x00 */ int m_magic;  // 'ACTB'
    /* 0x04 */ unsigned int m_flags;  // ACTOR_ANIM_
    /* 0x08 */ int m_morphOffset;
    /* 0x0C */ int m_pathOffset;
    /* 0x10 */ int m_keyFrameType;
    /* 0x14 */ int m_keyFrameCount;
    /* 0x18 */ int m_numNodes;
    /* 0x1C */ int m_keyFrameSize;
    /* 0x20 */ float m_duration;
    /* 0x24 */ int m_keyFrames[1];
};

// An actor's animation data's flags
enum {
    ACTOR_ANIM_SKELETAL = 2,
    ACTOR_ANIM_MORPH = 4,
    ACTOR_ANIM_PATH = 8
};

// The size of a morph animation's key
enum { MORPH_KEY_SIZE = 0x14 };

// The morph animations' data: how many, then each one's key count and keys
struct ShotMorphAnims {
    /* 0x00 */ unsigned int m_count;
    /* 0x04 */ struct Entry {
        /* 0x00 */ int m_keyCount;
        /* 0x04 */ void* m_keys;
    }* m_anims;
};

// A key frame starts with its previous one: an offset into the key frames in the file (below 0 for
// none), made a pointer once loaded
union PreviousFrame {
    int m_offset;
    char* m_frame;
};

// 0x800588BC
bool CutScenePlayer::StartShot(float a_time) {
    unsigned int chunk = m_loadedChunks.m_head->value;
    unsigned int* data = (unsigned int*)GetChunk(chunk)->m_data;
    unsigned int* table;
    CutSceneActor* actor;
    unsigned int i;
    unsigned int offset = data[1];
    if (offset != 0) {
        if (m_loadedChunks.m_head->value != 0) {
            m_shot++;
            CutSceneShot* oldShot = static_cast<CutSceneShot*>(m_shots.m_ends.m_next);
            if (static_cast<CutSceneShotLink*>(oldShot) == &m_shots.m_ends) {
                oldShot = 0;
            } else {
                oldShot->m_next->m_prev = oldShot->m_prev;
                oldShot->m_prev->m_next = oldShot->m_next;
            }
            if (oldShot != 0) {
                delete oldShot;
            }
            m_shotStart = m_chunkEnd;
        }
        m_shotEnd = m_chunkEnd + m_shots.GetFirst()->m_length;
        table = (unsigned int*)(GetChunk(chunk)->m_data + offset);
    } else {
        table = data + 2;
    }
    CutSceneShot* shot = m_shots.GetFirst();
    m_cameraTrack = (ShotCameraTrack*)(GetChunk(chunk)->m_data + table[shot->m_camera]);
    m_cameraKeys = (ShotCameraKey*)(m_cameraTrack + 1);
    unsigned int* anims = table + shot->m_cameraCount;
    for (i = 0; i < shot->m_actors.m_size; i++) {
        ShotActorAnim* anim = &m_actorAnims[shot->m_actors[i].m_actor];
        anim->m_hasAnim = false;
        anim->m_morphAnims = 0;
        anim->m_pathKeyCount = 0;
        anim->m_pathKeys = 0;
        unsigned int offset = anims[shot->m_actors[i].m_track];
        if (offset == 0) {
            anim->m_moves = false;
            continue;
        }
        ShotActorAnimData* animData = (ShotActorAnimData*)(m_chunks[chunk].m_data + offset);
        anim->m_moves = true;
        if (animData->m_flags & ACTOR_ANIM_SKELETAL) {
            anim->m_hasAnim = true;
            int* frames = animData->m_keyFrames;
            anim->m_rtAnim.interpInfo = fn_8037C88C(animData->m_keyFrameType);
            anim->m_rtAnim.numFrames = animData->m_keyFrameCount;
            anim->m_rtAnim.flags = 0;
            anim->m_rtAnim.duration = animData->m_duration;
            anim->m_rtAnim.pFrames = frames;
            anim->m_rtAnim.customData = 0;
            PreviousFrame* frame = (PreviousFrame*)frames;
            for (unsigned int k = 0; k < (unsigned int)animData->m_keyFrameCount; k++) {
                if (frame->m_offset < 0) {
                    frame->m_frame = 0;
                } else {
                    frame->m_frame = (char*)frames + frame->m_offset;
                }
                frame = (PreviousFrame*)((char*)frame + animData->m_keyFrameSize);
            }
        }
        if (animData->m_flags & ACTOR_ANIM_MORPH) {
            ShotMorphAnims* morph = (ShotMorphAnims*)((char*)animData + animData->m_morphOffset);
            unsigned int k;
            unsigned int count = morph->m_count;
            morph->m_anims = (ShotMorphAnims::Entry*)(morph + 1);
            char* keys = (char*)(morph->m_anims + count);
            int index = 0;
            for (k = 0; k < count; k++) {
                morph->m_anims[k].m_keys = keys + index * MORPH_KEY_SIZE;
                index += morph->m_anims[k].m_keyCount;
            }
            anim->m_morphAnims = morph;
        }
        if (animData->m_flags & ACTOR_ANIM_PATH) {
            int* path = (int*)((char*)animData + animData->m_pathOffset);
            anim->m_pathKeyCount = path[1];
            anim->m_pathKeys = (ActorPathKey*)(path + 2);
        }
    }
    m_chunkStart = m_chunkEnd;
    m_chunkEnd = Lesser(m_chunkStart + m_chunkLength, m_shotEnd);
    unsigned int flags;
    UpdateCamera(&flags);
    for (i = 0; i < shot->m_actors.m_size; i++) {
        int index = shot->m_actors[i].m_actor;
        actor = m_actors[index];
        if (actor == 0) {
            continue;
        }
        ShotActorAnim* anim = &m_actorAnims[index];
        if (actor->m_clump != 0 && actor->m_hierarchy != 0) {
            actor->m_anim = anim;
            actor->m_time = 0.0f;
            if (actor->m_anim->m_hasAnim) {
                if (actor->m_hierarchy->numNodes == fn_8037CE58(&actor->m_anim->m_rtAnim)) {
                    if (fn_8037CF68(actor->m_hierarchy->interpolator, &actor->m_anim->m_rtAnim) && actor->m_skin == 0) {
                        fn_8032C154(actor->m_hierarchy);
                    }
                } else {
                    actor->m_anim->m_hasAnim = false;
                }
            }
            if (actor->m_anim->m_morphAnims != 0) {
                RpClumpForAllAtomics(actor->m_clump, SetAtomicMorphAnim, actor->m_anim->m_morphAnims);
                actor->m_morphing = true;
            } else if (actor->m_morphing) {
                actor->m_morphing = false;
                RpClumpForAllAtomics(actor->m_clump, SetAtomicMorphAnim, 0);
            }
        }
        m_actors.m_data[shot->m_actors[i].m_actor]->SetTime(a_time, true, flags);
    }
    return true;
}

// a_out set to a_in
static inline void CopyQuat(RtQuat& a_out, const RtQuat& a_in) {
    a_out.imag.x = a_in.imag.x;
    a_out.imag.y = a_in.imag.y;
    a_out.imag.z = a_in.imag.z;
    a_out.real = a_in.real;
}

// Puts a_object in the room it's in after moving from a_from to a_to
static inline void MoveObjectRoom(GameObject* a_object, const Vector3& a_from, const Vector3& a_to) {
    if (a_object->m_zoneCount != 0) {
        Zone* lastRoom = a_object->m_zones[0];
        Zone* room = g_world->m_collisionWorld->FindZoneAfterMove(lastRoom, a_from, a_to);
        if (lastRoom != room) {
            a_object->SetZones(&room, 1);
        }
    }
}

// 0x80058ED4
bool CutScenePlayer::UpdateCamera(unsigned int* a_flags) {
    if (a_flags != 0) {
        *a_flags = 0;
    }
    if (m_cameraTrack != 0) {
        float time = m_time - m_chunkStart;
        if (time > m_cameraTrack->m_length) {
            return false;
        }
        ShotCameraKey* keys = m_cameraKeys;
        int lo = 0;
        int hi = m_cameraTrack->m_keyCount - 1;
#if AVOID_UB
        // the search below reads two keys
        if (hi < 1) {
            return false;
        }
#endif
        if (time < keys[0].m_time) {
            return false;
        }
        if (time > keys[hi].m_time) {
            return false;
        }
        int mid;
        while (hi >= lo) {
            mid = (lo + hi) >> 1;
            if (keys[mid].m_time <= time && time <= keys[mid + 1].m_time) {
                break;
            }
            if (time < keys[mid].m_time) {
                hi = mid - 1;
            } else {
                lo = mid + 1;
            }
        }
        ShotCameraKey* from = &keys[mid];
        ShotCameraKey* to = &keys[mid + 1];
        if (a_flags != 0) {
            *a_flags = from->m_flags;
        }
        m_lastCameraPos = m_cameraPos;
        if (!(from->m_flags & CAMERA_KEY_HOLD)) {
            Vector3 fromPosition(from->m_position);
            RtQuat fromRotation;
            CopyQuat(fromRotation, from->m_rotation);
            float fromFov = 360.0f * (3.0518509e-05f * from->m_fov);
            float fromTime = from->m_time;
            float elapsed = time - fromTime;
            Vector3 toPosition(to->m_position);
            RtQuat toRotation;
            CopyQuat(toRotation, to->m_rotation);
            float toFov = 360.0f * (3.0518509e-05f * to->m_fov);
            float fraction = elapsed / (to->m_time - fromTime);
            fraction = ClampToRange(fraction, g_minCameraKeyBlend, g_maxCameraKeyBlend);
            SetLerp(m_cameraPos, fromPosition, toPosition, fraction);
            QuatSlerp(&m_cameraRotation, &fromRotation, &toRotation, fraction);
            m_cameraFov = fraction * (toFov - fromFov) + fromFov;
            m_cameraFov = 0.017453292f * m_cameraFov;
        }
    }
    GameObject* camera = GetObject(m_camera);
    if (camera != 0) {
        Matrix matrix;
        matrix.flags = 0;
        GetCameraMatrix(&matrix);
        static_cast<Camera*>(camera)->SetFov(m_cameraFov);
        MoveObjectRoom(camera, m_lastCameraPos, m_cameraPos);
        RwFrameTransform(camera->m_frame, &matrix, 0);
    }
    return true;
}

// Fades the screen to black (as opaque as a_alpha) over a_time
static inline void FadeTo(Viewport* a_view, float a_time, float a_alpha) {
    RwRGBAReal color;
    SetColor(&color, 0.0f, 0.0f, 0.0f, a_alpha);
    FadeViewportTo(a_view, a_time, &color, 0);
}

// Fades the screen from its color to clear over a_time
static inline void FadeFromColor(Viewport* a_view, float a_time) {
    RwRGBAReal color;
    SetColor(&color, 0.0f, 0.0f, 0.0f, 0.0f);
    if (GetViewportFadeColor(a_view, &color)) {
        color.alpha = 0.0f;
    }
    FadeViewportTo(a_view, a_time, &color, 0);
}

static inline void FadeIn(Viewport* a_view, float a_time) {
    FadeFromColor(a_view, a_time);
}

// 0x800592A8
bool CutScenePlayer::FadeScreen(int a_fade) {
    if (a_fade != m_lastFade) {
        Viewport* view = g_viewportManager->GetFirstViewport();
        if (view != 0) {
            switch (a_fade) {
            case FADE_BEFORE_START:
                if (m_fadeFlags & FADE_BEFORE_START) {
                    FadeTo(view, 0.2f, 1.0f);
                }
                break;
            case FADE_AT_START:
                if (m_fadeFlags & FADE_AT_START) {
                    FadeTo(view, 0.0f, 1.0f);
                    FadeIn(view, 0.2f);
                }
                break;
            case FADE_AT_END:
                if (m_fadeFlags & FADE_AT_END) {
                    FadeTo(view, 0.2f, 1.0f);
                }
                break;
            case FADE_AFTER_END:
                if (m_fadeFlags & FADE_AFTER_END) {
                    FadeTo(view, 0.0f, 1.0f);
                    FadeIn(view, 0.2f);
                } else if (m_fadeFlags & FADE_AT_END) {
                    FadeTo(view, 0.0f, 1.0f);
                }
                break;
            default:
                return false;
            }
            m_lastFade = a_fade;
            return true;
        }
    }
    return false;
}

// The camera's data as it's made
struct CutSceneCameraData {
    /* 0x00 */ unsigned int m_type;
    /* 0x04 */ int m_chunks;
    /* 0x08 */ RwMatrixTag m_matrix;
    /* 0x48 */ const char* m_name;
    /* 0x4C */ const char* m_zoneName;
    /* 0x50 */ const char* m_group;
    /* 0x54 */ int m_packIndex;
    /* 0x58 */ int m_flags;
    /* 0x5C */ int m_objectType;
    /* 0x60 */ int m_scriptData;
    /* 0x64 */ float m_fov;
    /* 0x68 */ float m_viewOffsetX;
    /* 0x6C */ float m_viewOffsetY;
    /* 0x70 */ float m_nearPlane;
    /* 0x74 */ float m_farPlane;
    /* 0x78 */ const char* m_trackNames;
    /* 0x7C */ bool m_weighted;
};

// 0x80059500
bool CutScenePlayer::CreateCamera() {
    CutSceneObject* object = static_cast<CutSceneObject*>(IComponent::m_owner);
    String zoneName;
    if (object->m_zoneCount != 0) {
        zoneName = object->m_zones[0]->m_data->m_name;
    } else {
        zoneName = "zpw";
    }
    CutSceneCameraData data;
    data.m_type = 0xA0003;
    data.m_chunks = 0;
    data.m_name = "__cutscene";
    data.m_zoneName = zoneName.m_chars;
    data.m_group = "";
    data.m_packIndex = -1;
    data.m_flags = 0;
    data.m_objectType = 3;
    Matrix matrix;
    matrix.flags = 0;
    GetCameraMatrix(&matrix);
    memcpy(&data.m_matrix, &matrix, sizeof(data.m_matrix));
    data.m_scriptData = 0;
    data.m_fov = 60.0f;
    data.m_viewOffsetX = 0.0f;
    data.m_viewOffsetY = 0.0f;
    data.m_nearPlane = object->m_nearPlane;
    data.m_farPlane = object->m_farPlane;
    data.m_trackNames = "";
    data.m_weighted = false;
    GameObject* camera = object->m_world->CreateObjectFromData((ObjectData*)&data, true, false);
    if (camera != 0) {
        m_camera = camera;
        Camera* cutCamera = static_cast<Camera*>(GetObject(m_camera));
        cutCamera->CameraSetMode(CAMERA_MODE_NONE, 0, 0.0f);
        g_viewportManager->GetFirstViewport()->PushCamera(cutCamera, false, 0.0f);
        return true;
    }
    return false;
}

// 0x80059764
bool CutScenePlayer::DestroyCamera() {
    Camera* camera = static_cast<Camera*>(GetObject(m_camera));
    if (camera != 0) {
        if (camera->m_viewport != 0) {
            camera->m_viewport->CameraPop(0.0f);
        }
        camera->Destroy();
        m_camera.m_value = 0;
        return true;
    }
    m_camera.m_value = 0;
    return false;
}

// 0x80059810
// The name an effect made by a cut scene gets
String CutScenePlayer::GetEffectName(const String& a_name) {
    return "TMP_" + a_name.GetFilenameNoExt();
}

// 0x80059868
bool CutScenePlayer::RunEvents(float a_from, float a_to) {
    CutSceneShot* shot = m_shots.GetFirst();
    for (unsigned int i = 0; i < shot->m_events.m_size; i++) {
        ShotEvent event = shot->m_events.m_data[i];
        float when = event.m_time + m_shotStart;
        if (when >= a_from && when < a_to) {
            RunEvent(shot->m_events.m_data[i].m_text.m_chars);
        }
    }
    return true;
}

// 0x80059940
void CutScenePlayer::CreateCSEffect(const char* a_args) {
    int length = strlen(a_args);
    if (*a_args != '(' || a_args[length - 1] != ')') {
        return;
    }
    String list(a_args + 1, length - 2);
    StringArray parts;
    list.Split(&parts, ',', true);
    if (parts.m_size != 1 && parts.m_size != 4 && parts.m_size != 7) {
        return;
    }
    String name(GetEffectName(parts.m_data[0]));
    GameObject* effect = IComponent::m_owner->m_world->CreateObject(name.m_chars, 0, "zpw", false);
    if (effect != 0) {
        m_effects.Add(effect->m_handle);
        if (parts.m_size > 3) {
            Vector3 pos(atof(parts.m_data[1].m_chars), atof(parts.m_data[2].m_chars), atof(parts.m_data[3].m_chars));
            float rz = 0.0f;
            float ry = 0.0f;
            float rx = 0.0f;
            if (parts.m_size > 6) {
                rz = atof(parts.m_data[6].m_chars);
                ry = atof(parts.m_data[5].m_chars);
                rx = atof(parts.m_data[4].m_chars);
            }
            Matrix matrix;
            SetIdentity(matrix);
            TurnDegreesAboutX(matrix, rx);
            TurnDegreesAboutY(matrix, ry);
            TurnDegreesAboutZ(matrix, rz);
            matrix.pos.x = pos.x;
            matrix.pos.y = pos.y;
            matrix.pos.z = pos.z;
            if (effect->m_zoneCount != 0) {
                Vector3 from(effect->m_frame->modelling.pos);
                Zone* lastRoom = effect->m_zones[0];
                Zone* room = g_world->m_collisionWorld->FindZoneAfterMove(lastRoom, from, pos);
                if (room != lastRoom) {
                    effect->SetZones(&room, 1);
                }
            }
            matrix.flags &= ~MATRIX_IDENTITY;
            RwFrameTransform(effect->m_frame, &matrix, 0);
        }
    }
}

// 0x80059E14
void CutScenePlayer::AttachCSEffect(const char* a_args) {
    int length = strlen(a_args);
    if (*a_args != '(' || a_args[length - 1] != ')') {
        return;
    }
    String list(a_args + 1, length - 2);
    StringArray parts;
    list.Split(&parts, ',', true);
    if (parts.m_size != 1 && parts.m_size != 3 && parts.m_size != 4) {
        return;
    }
    String name(GetEffectName(parts.m_data[0]));
    GameObject* effect = IComponent::m_owner->m_world->CreateObject(name.m_chars, 0, "zpw", false);
    if (effect != 0) {
        m_effects.Add(effect->m_handle);
        CutSceneActor* actor;
        void* bone;
        if (parts.m_size > 2 && (actor = FindActor(parts.m_data[1].m_chars)) != 0 && actor->m_clump != 0 &&
            (bone = FindClumpFrame(actor->m_clump, parts.m_data[2].m_chars)) != 0) {
            CutSceneActorLinks::Node* link = actor->m_links.Add();
            link->value.m_object = effect->m_handle;
            link->value.m_bone = RpHAnimIDGetIndex(actor->m_hierarchy, GetBoneId(bone));
            if (parts.m_size > 3) {
                link->value.m_name = parts.m_data[3];
            }
        }
    }
}

// 0x8005A09C
void CutScenePlayer::DetachCSEffect(const char* a_args) {
    int length = strlen(a_args);
    if (*a_args != '(' || a_args[length - 1] != ')') {
        return;
    }
    String list(a_args + 1, length - 2);
    StringArray parts;
    list.Split(&parts, ',', true);
    if (parts.m_size < 1 || parts.m_size > 3) {
        return;
    }
    CutSceneActorLinks::Node* link;
    for (unsigned int i = 0; i < m_actors.m_size; i++) {
        CutSceneActor* actor = m_actors.m_data[i];
        if (actor == 0 || (parts.m_size >= 2 && strcmp(actor->m_name.m_chars, parts.m_data[1].m_chars) != 0)) {
            continue;
        }
        RpClump* clump = m_actors.m_data[i]->m_clump;
        if (clump != 0) {
            void* bone = 0;
            int id = 0;
            if (parts.m_size > 2 && (bone = FindClumpFrame(clump, parts.m_data[2].m_chars)) != 0) {
                id = RpHAnimIDGetIndex(m_actors[i]->m_hierarchy, GetBoneId(bone));
            }
            if (parts.m_size < 3 || bone != 0) {
                for (link = m_actors.m_data[i]->m_links.m_head; link != 0; NextLink(link)) {
                    if (strcmp(link->value.m_name.m_chars, parts.m_data[0].m_chars) == 0 &&
                        (bone == 0 || id == link->value.m_bone)) {
                        m_actors.m_data[i]->RemoveLink(link);
                        break;
                    }
                }
            }
        }
        if (parts.m_size > 1) {
            break;
        }
    }
}

// 0x8005A30C
void CutScenePlayer::ScreenFade(const char* a_args) {
    int length = strlen(a_args);
    if (*a_args != '(' || a_args[length - 1] != ')') {
        return;
    }
    String list(a_args + 1, length - 2);
    StringArray parts;
    list.Split(&parts, ',', true);
    if (parts.m_size != 1 && parts.m_size != 2 && parts.m_size != 5) {
        return;
    }
    float time = 0.0f;
    if (parts.m_size > 1) {
        time = atof(parts.m_data[1].m_chars);
    }
    RwRGBAReal color;
    SetColor(&color, 0.0f, 0.0f, 0.0f, 1.0f);
    if (parts.m_size == 5) {
        color.red = atof(parts.m_data[2].m_chars);
        color.green = atof(parts.m_data[3].m_chars);
        color.blue = atof(parts.m_data[4].m_chars);
    }
    Viewport* view = g_viewportManager->GetFirstViewport();
    if (view != 0) {
        if (stricmp(parts.m_data[0].m_chars, "in") == 0) {
            FadeViewportTo(view, 0.0f, &color, 0);
            FadeIn(view, time);
        } else if (stricmp(parts.m_data[0].m_chars, "out") == 0) {
            FadeViewportTo(view, time, &color, 0);
        }
    }
}

// A number in an event's arguments
static inline float ParseFloat(const char* a_text) { return atof(a_text); }

inline void CutScenePlayer::UpdateEffects() {
    for (unsigned int i = 0; i < m_effects.m_size; i++) {
        GameObject* effect = GetObject(m_effects.m_data[i]);
        if (effect != 0) {
            effect->RefreshLights();
        }
    }
}

// 0x8005A540
void CutScenePlayer::SetLightPos(const char* a_args) {
    int length = strlen(a_args);
    if (*a_args != '(' || a_args[length - 1] != ')') {
        return;
    }
    String list(a_args + 1, length - 2);
    StringArray parts;
    list.Split(&parts, ',', true);
    if (parts.m_size != 4) {
        return;
    }
    unsigned int number = atoi(parts.m_data[0].m_chars);
    GameObject* light;
    if (number != 0 && number <= m_lights.m_size && (light = GetObject(m_lights.m_data[number - 1])) != 0) {
        Matrix matrix = light->m_frame->modelling;
        float x = atof(parts.m_data[1].m_chars);
        float y = atof(parts.m_data[2].m_chars);
        float z = atof(parts.m_data[3].m_chars);
        matrix.pos.x = x;
        matrix.pos.y = y;
        matrix.pos.z = z;
        matrix.flags &= ~MATRIX_IDENTITY;
        RwFrameTransform(light->m_frame, &matrix, 0);
        UpdateEffects();
        return;
    }
}

// 0x8005A820
void CutScenePlayer::SetLightRot(const char* a_args) {
    int length = strlen(a_args);
    if (*a_args != '(' || a_args[length - 1] != ')') {
        return;
    }
    String list(a_args + 1, length - 2);
    StringArray parts;
    list.Split(&parts, ',', true);
    if (parts.m_size != 4) {
        return;
    }
    unsigned int number = atoi(parts.m_data[0].m_chars);
    GameObject* light;
    if (number != 0 && number <= m_lights.m_size && (light = GetObject(m_lights.m_data[number - 1])) != 0) {
        Matrix matrix = light->m_frame->modelling;
        float px = matrix.pos.x;
        float py = matrix.pos.y;
        float pz = matrix.pos.z;
        float rx = atof(parts.m_data[1].m_chars);
        float ry = atof(parts.m_data[2].m_chars);
        float rz = atof(parts.m_data[3].m_chars);
        SetIdentity(matrix);
        TurnDegreesAboutX(matrix, rx);
        TurnDegreesAboutY(matrix, ry);
        TurnDegreesAboutZ(matrix, rz);
        matrix.pos.x = px;
        matrix.pos.y = py;
        matrix.pos.z = pz;
        matrix.flags &= ~MATRIX_IDENTITY;
        RwFrameTransform(light->m_frame, &matrix, 0);
        return;
    }
}

// Sets a light's color
inline bool CutScenePlayer::SetLightColor(const char* a_args) {
    int length = strlen(a_args);
    if (*a_args != '(' || a_args[length - 1] != ')') {
        return false;
    }
    String list(a_args + 1, length - 2);
    StringArray parts;
    list.Split(&parts, ',', true);
    if (parts.m_size != 4) {
        return false;
    }
    unsigned int number = atoi(parts.m_data[0].m_chars);
    GameObject* light;
    if (number != 0 && number <= m_lights.m_size && (light = LookUpHandle(m_lights.m_data[number - 1])) != 0) {
        float blue = ParseFloat(parts.m_data[3].m_chars);
        float green = ParseFloat(parts.m_data[2].m_chars);
        RwRGBAReal color;
        color.red = atof(parts.m_data[1].m_chars);
        color.green = green;
        color.blue = blue;
        color.alpha = 1.0f;
        static_cast<Light*>(light)->SetColor(&color);
        return true;
    }
    return false;
}

// Sets a light's radius (and updates the effects)
bool CutScenePlayer::SetLightRadius(const char* a_args) {
    int length = strlen(a_args);
    if (*a_args != '(' || a_args[length - 1] != ')') {
        return false;
    }
    String list(a_args + 1, length - 2);
    StringArray parts;
    list.Split(&parts, ',', true);
    if (parts.m_size != 2) {
        return false;
    }
    unsigned int number = atoi(parts.m_data[0].m_chars);
    GameObject* light;
    if (number != 0 && number <= m_lights.m_size && (light = LookUpHandle(m_lights.m_data[number - 1])) != 0) {
        static_cast<Light*>(light)->SetRadius(atof(parts.m_data[1].m_chars));
        UpdateEffects();
        return true;
    }
    return false;
}

// Sets the camera's near and far clip planes
void CutScenePlayer::SetDrawDistance(const char* a_args) {
    int length = strlen(a_args);
    if (*a_args != '(' || a_args[length - 1] != ')') {
        return;
    }
    String list(a_args + 1, length - 2);
    StringArray parts;
    list.Split(&parts, ',', true);
    if (parts.m_size != 2) {
        return;
    }
    float nearZ = atof(parts.m_data[0].m_chars);
    float farZ = atof(parts.m_data[1].m_chars);
    if (0.0f < nearZ && nearZ < farZ) {
        Camera* camera = static_cast<Camera*>(GetObject(m_camera));
        if (camera != 0) {
            camera->m_nearPlane = nearZ;
            camera->m_farPlane = farZ;
        }
    }
}

// Turns the fog on, with its color and distance
inline void CutScenePlayer::EnableFog(const char* a_args) {
    int length = strlen(a_args);
    if (*a_args != '(' || a_args[length - 1] != ')') {
        return;
    }
    String list(a_args + 1, length - 2);
    StringArray parts;
    list.Split(&parts, ',', true);
    if (parts.m_size != 4) {
        return;
    }
    float red = ParseFloat(parts.m_data[0].m_chars);
    float green = ParseFloat(parts.m_data[1].m_chars);
    float blue = ParseFloat(parts.m_data[2].m_chars);
    m_fog = true;
    float scale = 255.0f;
    m_fogColorBytes[1] = (unsigned char)(scale * red);
    m_fogColorBytes[2] = (unsigned char)(scale * green);
    m_fogColorBytes[3] = (unsigned char)(scale * blue);
    m_fogColorBytes[0] = (unsigned char)scale;
    m_fogDistance = atof(parts.m_data[3].m_chars);
}

// AttachCameraObject(name,distance): puts the named object in front of the camera
static inline void AttachCameraObject(CutScenePlayer* a_player, const char* a_args) {
    int length = strlen(a_args);
    if (*a_args == '(' && a_args[length - 1] == ')') {
        String list(a_args + 1, length - 2);
        StringArray parts;
        list.Split(&parts, ',', true);
        if (parts.m_size != 2) {
            return;
        }
        GameObject* object = a_player->IComponent::m_owner->m_world->FindObject(parts.m_data[0].m_chars);
        if (object != 0 && object->ResourceUser::m_isLoaded) {
            a_player->m_effects.Add(object->m_handle);
            GameObject* camera = LookUpHandle(a_player->m_camera);
            if (camera != 0) {
                camera->GetOrCreateHierarchy()->AddChild(object->GetOrCreateHierarchy(), 0);
                float distance = atof(parts.m_data[1].m_chars);
                Matrix matrix = object->GetMatrix();
                matrix.pos.x = 0.0f;
                matrix.pos.y = 0.0f;
                matrix.pos.z = distance;
                matrix.flags &= ~MATRIX_IDENTITY;
                RwFrameTransform(object->m_frame, &matrix, 0);
            }
        }
    }
}

// SetUVAnimFrame(name,frame): shows every actor's named UV animation at that frame (30 a second)
static inline void SetUVAnimFrame(CutScenePlayer* a_player, const char* a_args) {
    char* comma;
    if (*a_args == '(' && (comma = strchr(a_args, ',')) != 0) {
        *comma = '\0';
        const char* anim = a_args + 1;
        float frame = 0.033333335f * (float)atof(comma + 1);
        CutSceneShot* shot = a_player->m_shots.GetFirst();
        for (unsigned int i = 0; i < shot->m_actors.m_size; i++) {
            CutSceneActor* actor = a_player->GetActors()[shot->m_actors[i].m_actor];
            if (actor != 0 && actor->m_clump != 0) {
                SetUVAnimTime(actor->m_clump, anim, frame);
            }
        }
        *comma = ',';
    }
}

// 0x8005ACB0
bool CutScenePlayer::RunEvent(const char* a_event) {
    String text(a_event);
    int open = text.FindFirst('(');
    if (open > 0) {
        String name(text.Left(open));
        String arg(text.Suffix(open + 1));
        int close = arg.FindFirst(')');
        if (close >= 0) {
            arg = arg.Left(close);
        }
        arg.TrimLeft();
        arg.TrimRight();
        if (strcmp(name.m_chars, "HideObject") == 0) {
            GameObject* object = IComponent::m_owner->m_world->FindObject(arg.m_chars);
            if (object != 0) {
                object->SetRenderEnabled(false);
            }
        } else if (strcmp(name.m_chars, "ShowObject") == 0) {
            GameObject* object = IComponent::m_owner->m_world->FindObject(arg.m_chars);
            if (object != 0) {
                object->SetRenderEnabled(true);
            }
        } else if (strcmp(name.m_chars, "HideActor") == 0) {
            CutSceneActor* actor = FindActor(arg.m_chars);
            if (actor != 0) {
                actor->m_hidden = true;
            }
        } else if (strcmp(name.m_chars, "ShowActor") == 0) {
            CutSceneActor* actor = FindActor(arg.m_chars);
            if (actor != 0) {
                actor->m_hidden = false;
            }
        } else if (strcmp(name.m_chars, "Zone") == 0) {
            Camera* camera = static_cast<Camera*>(GetObject(m_camera));
            if (camera != 0 && camera->m_zoneCount != 0) {
                Zone* room = IComponent::m_owner->m_world->FindZone(arg.m_chars);
                Zone* lastRoom = camera->m_zones[0];
                if (room != 0 && room != lastRoom) {
                    camera->SetZones(&room, 1);
                }
            }
        } else if (strcmp(name.m_chars, "ZoneActor") == 0) {
            char actorName[128];
            char roomName[64];
            arg.Replace(',', ' ');
            if (sscanf(arg.m_chars, "%s %s", actorName, roomName) == 2) {
                Zone* room = IComponent::m_owner->m_world->FindZone(roomName);
                CutSceneActor* actor = FindActor(actorName);
                if (actor != 0 && room != 0) {
                    actor->m_zone = room;
                }
            }
        } else if (strcmp(name.m_chars, "Link") == 0) {
            char objectName[128];
            char actorName[128];
            char boneName[128];
            arg.Replace(',', ' ');
            if (sscanf(arg.m_chars, "%s %s %s", objectName, actorName, boneName) == 3) {
                CutSceneActor* actor = FindActor(actorName);
                GameObject* object = IComponent::m_owner->m_world->FindObject(objectName);
                void* bone;
                if (actor != 0 && actor->m_clump != 0 && (bone = FindClumpFrame(actor->m_clump, boneName)) != 0 &&
                    object != 0) {
                    CutSceneActorLinks::Node* link = actor->m_links.Add();
                    link->value.m_object = object->m_handle;
                    link->value.m_bone = RpHAnimIDGetIndex(actor->m_hierarchy, GetBoneId(bone));
                }
            }
        } else if (strcmp(name.m_chars, "Unlink") == 0) {
            char objectName[128];
            char actorName[128];
            arg.Replace(',', ' ');
            if (sscanf(arg.m_chars, "%s %s", objectName, actorName) == 2) {
                CutSceneActor* actor = FindActor(actorName);
                GameObject* object = IComponent::m_owner->m_world->FindObject(objectName);
                if (actor != 0 && object != 0) {
                    for (CutSceneActorLinkIter it(actor); it.m_link != 0; it.Next()) {
                        if (it.m_link->value.m_object.m_value == object->m_handle.m_value) {
                            actor->RemoveLink(it.m_link);
                            break;
                        }
                    }
                }
            }
        } else if (strcmp(name.m_chars, "OnEvent") == 0) {
            {
                IScript* script = GetObjectScript(IComponent::m_owner);
                if (script != 0) {
                    if (gmCallScript::BeginObject("OnEvent", &script->m_table, script->GetUserObject(), true)) {
                        gmCallScript::Thread()->m_user = (int)IComponent::m_owner;
                        gmCallScript::AddParamString(arg.m_chars);
                        gmCallScript::End();
                    }
                }
            }
        } else if (strncmp(a_event, "SetUVAnimFrame", strlen("SetUVAnimFrame")) == 0) {
            SetUVAnimFrame(this, a_event + strlen("SetUVAnimFrame"));
            return true;
        } else if (strncmp(a_event, "AttachCameraObject", strlen("AttachCameraObject")) == 0) {
            AttachCameraObject(this, a_event + strlen("AttachCameraObject"));
            return true;
        } else if (strncmp(a_event, "CreateCSEffect", strlen("CreateCSEffect")) == 0) {
            CreateCSEffect(a_event + strlen("CreateCSEffect"));
            return true;
        } else if (strncmp(a_event, "AttachCSEffect", strlen("AttachCSEffect")) == 0) {
            AttachCSEffect(a_event + strlen("AttachCSEffect"));
            return true;
        } else if (strncmp(a_event, "DetachCSEffect", strlen("DetachCSEffect")) == 0) {
            DetachCSEffect(a_event + strlen("DetachCSEffect"));
            return true;
        } else if (strncmp(a_event, "CSScreenFade", strlen("CSScreenFade")) == 0) {
            ScreenFade(a_event + strlen("CSScreenFade"));
            return true;
        } else if (strncmp(a_event, "SetLightPos", strlen("SetLightPos")) == 0) {
            SetLightPos(a_event + strlen("SetLightPos"));
            return true;
        } else if (strncmp(a_event, "SetLightRot", strlen("SetLightRot")) == 0) {
            SetLightRot(a_event + strlen("SetLightRot"));
            return true;
        } else if (strncmp(a_event, "SetLightColor", strlen("SetLightColor")) == 0) {
            SetLightColor(a_event + strlen("SetLightColor"));
            return true;
        } else if (strncmp(a_event, "SetLightRadius", strlen("SetLightRadius")) == 0) {
            SetLightRadius(a_event + strlen("SetLightRadius"));
            return true;
        } else if (strncmp(a_event, "SetDrawDistance", strlen("SetDrawDistance")) == 0) {
            SetDrawDistance(a_event + strlen("SetDrawDistance"));
            return true;
        } else if (strncmp(a_event, "EnableFog", strlen("EnableFog")) == 0) {
            EnableFog(a_event + strlen("EnableFog"));
            return true;
        } else if (strncmp(a_event, "DisableFog", strlen("DisableFog")) == 0) {
            const char* args = a_event + strlen("DisableFog");  // unused
            m_fog = false;
            return true;
        }
    }
    return true;
}

// 0x8005C2D4
CutSceneActor* CutScenePlayer::FindActor(const char* a_name) {
    for (unsigned int i = 0; i < m_actors.m_size; i++) {
        if (m_actors.m_data[i] != 0 && strcmp(m_actors.m_data[i]->m_name.m_chars, a_name) == 0) {
            return m_actors.m_data[i];
        }
    }
    return 0;
}

// 0x8005C370
void OnCutSceneSound(SoundInstance* a_sound, void* a_data, int a_event) {
    CutScenePlayer* player = (CutScenePlayer*)a_data;
    if (a_event == 3) {
        player->FadeToStart();
    } else if (a_event == 0) {
        player->m_sound = 0;
    }
}

// The scripts' functions for cut scene objects

// The game objects' type in the scripts
extern gmType GM_GAMEOBJECT;

// A cut scene object's player (NULL if a_object isn't a cut scene object)
static inline CutScenePlayer* GetCutScenePlayer(GameObject* a_object) {
    if (a_object != 0 && a_object->GetType() == GOT_CUT_SCENE_OBJECT) {
        return static_cast<CutScenePlayer*>(a_object->m_think);
    }
    return 0;
}

// 0x8005C3B0
// CutScenePlay(flags, names): plays the object's cut scene, with flags a string of four '0's and
// '1's (all set by default) and names a list of "name=other" swaps; whether it started
int gmfCutScenePlay(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(2);
    GM_CHECK_STRING_PARAM(flags, 0);
    GM_CHECK_STRING_PARAM(names, 1);
    CutScenePlayer* player = GetCutScenePlayer((GameObject*)a_thread->ThisUser_NoChecks());
    if (player != 0) {
        unsigned int fadeFlags = FADE_BEFORE_START | FADE_AT_START | FADE_AT_END | FADE_AFTER_END;
        if (flags != 0 && strlen(flags) == 4) {
            fadeFlags = 0;
            if (flags[0] == '1') {
                fadeFlags |= FADE_BEFORE_START;
            }
            if (flags[1] == '1') {
                fadeFlags |= FADE_AT_START;
            }
            if (flags[2] == '1') {
                fadeFlags |= FADE_AT_END;
            }
            if (flags[3] == '1') {
                fadeFlags |= FADE_AFTER_END;
            }
        }
        a_thread->PushInt(player->CutScenePlay(fadeFlags, names) != 0);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x8005C53C
// GetPlaybackEndStatus(): how the object's cut scene ended (0 if it isn't a cut scene object)
int gmfGetPlaybackEndStatus(gmThread* a_thread) {
    CutScenePlayer* player = GetCutScenePlayer((GameObject*)a_thread->ThisUser_NoChecks());
    if (player != 0) {
        a_thread->PushInt(player->m_playbackEndStatus);
    } else {
        a_thread->PushInt(0);
    }
    return GM_OK;
}

gmFunctionEntry s_cutSceneLib[] = {
    {"CutScenePlay", gmfCutScenePlay},
    {"GetPlaybackEndStatus", gmfGetPlaybackEndStatus},
};

// 0x8005C630
void CutScenePlayer::BindCutSceneLib() {
    g_scriptMachine->RegisterTypeLibrary(GM_GAMEOBJECT, s_cutSceneLib, ARRAY_SIZE(s_cutSceneLib));
}
