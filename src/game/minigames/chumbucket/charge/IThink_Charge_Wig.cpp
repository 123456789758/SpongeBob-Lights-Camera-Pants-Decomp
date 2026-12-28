// Charge!: the think part of the charge wig, a leftover (nothing makes one): it blends the wig's
// empty and full animations by the player's charge, and makes lightning between two of its bones
// once that's high enough.
// The file name is made up (the original's isn't known), and so are the names.
#include "game/minigames/chumbucket/charge/IThink_Charge_Wig.h"
#include "game/minigames/chumbucket/charge/IThink_Charge_Player.h"
#include "game/util/RenderMatrix.h"
#include "engine/objects/parts/IFx.h"
#include "engine/objects/parts/IMoveFrame.h"
#include "engine/objects/parts/IRenderPart.h"
#include "engine/objects/parts/Module.h"
#include "game/system/GameObjectType.h"
#include "engine/macros.h"
#include <new>
#include <math.h>

static void NameWigAnims(void* a_data);
static void OnWigAnimEvent(void* a_data, AnimControllerEntry* a_anim, const char* a_event);

// Whether the render state for the effect is set up (FxP2P.cpp)
extern signed char g_p2pStateFlag;

inline IThink_Charge_Wig::IThink_Charge_Wig() : IThink(0, UPDATE_IN_SHOWN_ZONE, 0) {
    m_animController.m_owner = reinterpret_cast<AnimControllerOwner*>(this);
    m_animController.SetBlendTimes(0.25f, 0.25f);
    m_animController.m_setupCallback = NameWigAnims;
    m_animController.m_eventCallback = OnWigAnimEvent;
    for (int i = 0; i < ARRAY_SIZE(m_anims); i++) {
        m_animController.AddEntry(&m_anims[i]);
    }
    m_animController.Reset();
    m_player = 0;
    m_level = 0.0f;
    m_lightning = 0;
}

// 0x800F5004
IThink_Charge_Wig::~IThink_Charge_Wig() {
}

// 0x800F5094
IThink_Charge_Wig* CreateIThink_Charge_Wig(GameObject* a_object, IThink_Charge_WigData* a_data) {
    IThink_Charge_Wig* part = static_cast<IThink_Charge_Wig*>(MemAlloc(sizeof(IThink_Charge_Wig), 0));
    new (part) IThink_Charge_Wig;
    part->SetOwner(a_object);
    part->unk160 = a_data->unk70;
    part->m_boneName = a_data->m_boneName;
    part->m_offsetX = a_data->m_offsetX;
    part->m_offsetY = a_data->m_offsetY;
    part->m_offsetZ = a_data->m_offsetZ;
    part->m_angleX = a_data->m_angleX;
    part->m_angleY = a_data->m_angleY;
    part->m_angleZ = a_data->m_angleZ;
    part->m_lightningName = a_data->m_lightningName;
    part->m_startBoneName = a_data->m_startBoneName;
    part->m_endBoneName = a_data->m_endBoneName;
    part->m_lowCharge = a_data->m_lowCharge;
    part->m_lowCount = a_data->m_lowCount;
    part->m_midCharge = a_data->m_midCharge;
    part->m_midCount = a_data->m_midCount;
    part->m_highCharge = a_data->m_highCharge;
    part->m_highCount = a_data->m_highCount;
    return part;
}

// 0x800F524C
void IThink_Charge_Wig::Release() {
    this->~IThink_Charge_Wig();
    MemFree(this);
}

// 0x800F5290
// Takes over the object's animation controller, moves the object from its parent to the parent's
// bone (turned and offset as the data says), and finds the lightning effect
bool IThink_Charge_Wig::Activate() {
    if (IComponent::m_owner->m_animate != 0) {
        IComponent::m_owner->m_animate->m_controller = &m_animController;
    }
    IHierarchy* tree = IComponent::m_owner->GetOrCreateHierarchy();
    IHierarchy* parent = tree->GetParent();
    if (parent != 0) {
        m_player = parent->GetOwner();
        tree->RemoveChild();
        parent->AddChild(tree, m_boneName);
        RenderMatrix matrix;
        SetRotationX(matrix, 0.017453292f * m_angleX);
        TurnAboutY(matrix.m_matrix, 0.017453292f * m_angleY);
        TurnAboutZ(matrix.m_matrix, 0.017453292f * m_angleZ);
        matrix.m_matrix.pos.x = m_offsetX;
        matrix.m_matrix.pos.y = m_offsetY;
        matrix.m_matrix.pos.z = m_offsetZ;
        SetObjectTransform(IComponent::m_owner, matrix);
    }
    if (m_lightningName != 0) {
        ResourceFile* resource = FindResource(m_lightningName);
        if (resource != 0) {
            m_lightning = static_cast<FxP2P*>(resource->GetData());
        }
    }
    return true;
}

// 0x800F554C
void IThink_Charge_Wig::Deactivate() {
    m_lightning = 0;
}

// 0x800F5558
void Charge_PreDrawWig(IRender* a_part) {
    GameObject* object = a_part->IComponent::m_owner;
    IThink_Charge_Wig* wig = static_cast<IThink_Charge_Wig*>(object->m_think);
    if (wig->m_lightning == 0) {
        return;
    }
    float charge = 0.0f;
    GameObject* player = GetObject(wig->m_player);
    if (player != 0 && player->GetType() == GOT_CHARGE_PLAYER) {
        charge = static_cast<IThink_Charge_Player*>(player->m_think)->m_charge;
    }
    if (charge < wig->m_lowCharge) {
        return;
    }
    int count;
    if (charge < wig->m_midCharge) {
        count = wig->m_lowCount;
    } else if (charge < wig->m_highCharge) {
        count = wig->m_midCount;
    } else {
        count = wig->m_highCount;
    }
    if (count < 1) {
        return;
    }
    IHierarchy* tree = object->GetOrCreateHierarchy();
    if (tree == 0) {
        return;
    }
    RwV3d start;
    RwV3d end;
#if AVOID_UB
    // start or end would stay unset
    if (object->m_animate == 0 || tree->FindBoneId(wig->m_startBoneName) < 0 ||
        tree->FindBoneId(wig->m_endBoneName) < 0) {
        return;
    }
#endif
    int bone = tree->FindBoneId(wig->m_startBoneName);
    if (bone >= 0 && object->m_animate != 0) {
        Vector3 position = object->m_animate->GetBonePosition(bone, false);
        start.x = position.x;
        start.y = position.y;
        start.z = position.z;
    }
    bone = tree->FindBoneId(wig->m_endBoneName);
    if (bone >= 0 && object->m_animate != 0) {
        Vector3 position = object->m_animate->GetBonePosition(bone, false);
        end.x = position.x;
        end.y = position.y;
        end.z = position.z;
    }
    g_p2pStateFlag = -1;
    for (int i = 0; i < count; i++) {
        wig->m_lightning->SetStart(&start);
        wig->m_lightning->SetEnd(&end);
        wig->m_lightning->Update(0.001f);
        wig->m_lightning->Draw();
    }
    g_p2pStateFlag = 0;
}

// 0x800F5760
static void NameWigAnims(void* a_data) {
    IThink_Charge_Wig* wig = static_cast<IThink_Charge_Wig*>(a_data);
    wig->m_anims[IThink_Charge_Wig::ANIM_EMPTY].m_flags = ANIM_CYCLE;
    wig->m_anims[IThink_Charge_Wig::ANIM_EMPTY].m_name = "Empty";
    wig->m_anims[IThink_Charge_Wig::ANIM_FULL].m_flags = ANIM_CYCLE;
    wig->m_anims[IThink_Charge_Wig::ANIM_FULL].m_name = "Full";
}

// 0x800F57BC
static void OnWigAnimEvent(void* a_data, AnimControllerEntry* a_anim, const char* a_event) {
}

// 0x800F57C0
// Moves the level towards the player's charge (all the way in half a second) and blends by it
void IThink_Charge_Wig::Update(float a_dt) {
    IAnimate* anim = IComponent::m_owner->m_animate;
    if (anim == 0) {
        return;
    }
    m_animController.BeginUpdate(anim);
    GameObject* player = GetObject(m_player);
    if (player != 0 && player->GetType() == GOT_CHARGE_PLAYER) {
        IThink_Charge_Player* part = static_cast<IThink_Charge_Player*>(player->m_think);
        if (m_level < part->m_charge) {
            m_level += a_dt / 0.5f;
            if (m_level > part->m_charge) {
                m_level = part->m_charge;
            }
        } else if (m_level > part->m_charge) {
            m_level -= a_dt / 0.5f;
            if (m_level < part->m_charge) {
                m_level = part->m_charge;
            }
        }
    }
    m_anims[ANIM_EMPTY].m_weight = 1.0f - m_level;
    m_anims[ANIM_FULL].m_weight = m_level;
    m_animController.EndUpdate();
}
