// Rope Burn: the manager: the batteries, their terminals and winches, and the players
// who carry them.
// The file name is made up (the original's isn't known). The RB_Manager_ names are real (scripts),
// the rest made up.

#include "game/minigames/downtown/ropeburn/IThink_RB_Manager.h"
#include "game/minigames/downtown/ropeburn/IThink_RB_Wincher.h"
#include "engine/objects/GameObject.h"
#include "game/minigames/downtown/ropeburn/IThink_RB_Winch.h"
#include "engine/objects/parts/Module.h"
#include "engine/objects/parts/IMoveBiPed.h"
#include "engine/objects/parts/IPfx.h"
#include "engine/memory/EngineHeap.h"
#include "engine/math/Vector3Normalize.h"
#include "engine/world/World.h"
#include "game/system/GameObjectType.h"
#include "gmCallScript.h"
#include "engine/macros.h"

// 0x80007C74
inline Vector3::Vector3() {
}

// 0x801B560C
IThink_RB_Manager::~IThink_RB_Manager() {
}

inline IThink_RB_ManagerPlaces::IThink_RB_ManagerPlaces() {
    m_pickUpRange = 1.0f;
    m_terminalRange = 1.5f;
    m_safeZoneRadius = 2.0f;
    m_safeZoneNames[0] = 0;
    m_safeZones[0].x = m_safeZones[0].y = m_safeZones[0].z = 0.0f;
    m_safeZoneNames[1] = 0;
    m_safeZones[1].x = m_safeZones[1].y = m_safeZones[1].z = 0.0f;
    for (int i = 0; i < ARRAY_SIZE(m_terminalNames); i++) {
        m_terminalNames[i] = 0;
        m_terminals[i] = 0;
        m_winchNames[i] = 0;
        m_winches[i] = 0;
        m_terminalColours[i] = 0;
    }
}

inline IThink_RB_Manager::IThink_RB_Manager() : IThink(0, UPDATE_IN_SHOWN_ZONE, 0) {
    m_playerCount = 0;
    m_players[0] = 0;
    m_players[1] = 0;
}

// 0x801B5690
IThink_RB_Manager* CreateIThink_RB_Manager(GameObject* a_object, IThink_RB_ManagerData* a_data) {
    IThink_RB_Manager* manager = (IThink_RB_Manager*)MemAlloc(sizeof(IThink_RB_Manager), 0);
    new (manager) IThink_RB_Manager;
    manager->SetOwner(a_object);
    manager->m_places.m_carryHeight = a_data->m_carryHeight;
    manager->m_places.m_batteryRadius = a_data->m_batteryRadius;
    manager->m_places.m_beltLength = a_data->m_beltLength;
    manager->m_places.m_pickUpRange = a_data->m_pickUpRange;
    manager->m_places.m_terminalRange = a_data->m_terminalRange;
    manager->m_places.m_safeZoneRadius = a_data->m_safeZoneRadius;
    manager->m_places.m_safeZoneNames[0] = a_data->m_firstSafeZoneName;
    manager->m_places.m_safeZoneNames[1] = a_data->m_secondSafeZoneName;
    manager->m_places.m_winchNames[0] = a_data->m_terminals[0].m_winchName;
    manager->m_places.m_terminalNames[0] = a_data->m_terminals[0].m_terminalName;
    manager->m_places.m_winchNames[1] = a_data->m_terminals[1].m_winchName;
    manager->m_places.m_terminalNames[1] = a_data->m_terminals[1].m_terminalName;
    manager->m_places.m_winchNames[2] = a_data->m_terminals[2].m_winchName;
    manager->m_places.m_terminalNames[2] = a_data->m_terminals[2].m_terminalName;
    manager->m_places.m_winchNames[3] = a_data->m_terminals[3].m_winchName;
    manager->m_places.m_terminalNames[3] = a_data->m_terminals[3].m_terminalName;
    BindRBManagerLib(g_scriptMachine);
    return manager;
}

// 0x801B58D0
// Also destroys the batteries
void IThink_RB_Manager::Release() {
    for (unsigned int i = 0; i < m_batteries.m_size; i++) {
        RB_Battery* entry = m_batteries.m_data[i];
        GameObject* battery = GetObject(entry->m_object);
        if (battery != 0) {
            battery->Destroy();
        }
        delete entry;
    }
    m_batteries.Clear();
    this->~IThink_RB_Manager();
    MemFree(this);
}

// 0x801B59CC
// Finds the terminals, winches and safe zones by name
bool IThink_RB_Manager::Activate() {
    int i;
    for (i = 0; i < ARRAY_SIZE(m_places.m_winchNames); i++) {
        GameObject* winch = IComponent::m_owner->m_world->FindObject(m_places.m_winchNames[i]);
        if (winch != 0) {
            m_places.m_winches[i] = winch;
        }
        GameObject* terminal = IComponent::m_owner->m_world->FindObject(m_places.m_terminalNames[i]);
        if (terminal != 0) {
            m_places.m_terminals[i] = terminal;
        }
    }
    for (i = 0; i < ARRAY_SIZE(m_places.m_safeZoneNames); i++) {
        GameObject* zone = IComponent::m_owner->m_world->FindObject(m_places.m_safeZoneNames[i]);
        if (zone != 0) {
            m_places.m_safeZones[i] = PositionOf(zone);
        }
    }
    return true;
}

// 0x801B5AC4
void IThink_RB_Manager::Deactivate() {
}

// 0x801B5AC8
void IThink_RB_Manager::Update(float a_dt) {
    UpdateBatteries(a_dt);
}

// 0x801B5AE8
void IThink_RB_Manager::AddPlayer(GameObject* a_player) {
    if (m_playerCount <= 1) {
        m_players[m_playerCount] = a_player;
        m_playerCount++;
    }
}

// 0x801B5B38
GameObject* IThink_RB_Manager::GetOtherPlayer(GameObject* a_player) {
    GameObject* first = GetObject(m_players[0]);
    if (first != a_player) {
        return first;
    }
    return GetObject(m_players[1]);
}

// 0x801B5BA4
// Also drops the batteries whose objects are gone
void IThink_RB_Manager::UpdateBatteries(float a_dt) {
    for (int i = 0; i < (int)m_batteries.m_size; i++) {
        RB_Battery* entry = m_batteries[i];
        GameObject* battery = GetObject(entry->m_object);
        if (battery != 0) {
            switch (entry->m_state) {
                case RB_Battery::BATTERY_ON_BELT:
                    break;
                case RB_Battery::BATTERY_CARRIED:
                    UpdateCarriedBattery(a_dt, entry, battery);
                    break;
                case RB_Battery::BATTERY_INSTALLED:
                    UpdateInstalledBattery(a_dt, entry, battery);
                    break;
            }
        } else {
            m_batteries.RemoveAt(i);
            i--;
            delete entry;
        }
    }
}

// 0x801B5CE8
GameObject* IThink_RB_Manager::FindBatteryToPickUp(GameObject* a_player, int a_colour) {
    GameObject* best = 0;
    float centreX = IComponent::m_owner->m_frame->modelling.pos.x;
    float halfLength = 0.5f * m_places.m_beltLength;
    Vector3 from(a_player->m_frame->modelling.pos);
    float bestDistance = m_places.m_pickUpRange;
    for (int i = 0; i < (int)m_batteries.m_size; i++) {
        RB_Battery* entry = m_batteries[i];
        if (entry->m_state == RB_Battery::BATTERY_ON_BELT && (a_colour == -1 || a_colour == entry->m_colour)) {
            GameObject* battery = GetObject(entry->m_object);
            if (battery != 0) {
                Vector3 position(battery->m_frame->modelling.pos);
                if (position.x > centreX - halfLength && position.x < centreX + halfLength) {
                    Vector3 offset = position - from;
                    offset.y = 0.0f;
                    float distance = sqrtf(offset.LengthSquared());
                    if (distance < bestDistance && distance > 0.000001f) {
                        bestDistance = distance;
                        best = battery;
                    }
                }
            }
        }
    }
    return best;
}

// 0x801B5ED0
int IThink_RB_Manager::PickUpBattery(GameObject* a_player, const char* a_bone, GameObject* a_battery) {
    for (int i = 0; i < (int)m_batteries.m_size; i++) {
        RB_Battery* entry = m_batteries[i];
        GameObject* object = GetObject(entry->m_object);
        if (object != 0 && object == a_battery) {
            if (entry->m_state == RB_Battery::BATTERY_ON_BELT) {
                GiveBattery(entry, a_player, a_bone);
                return entry->m_colour;
            }
            return -1;
        }
    }
    return -1;
}

// 0x801B5F90
void IThink_RB_Manager::GiveBattery(RB_Battery* a_battery, GameObject* a_holder, const char* a_bone) {
    a_battery->m_holder = a_holder;
    a_battery->m_state = RB_Battery::BATTERY_CARRIED;
    a_battery->m_bone = a_bone;
}

// 0x801B5FE4
// Into the terminal in front of a_player if it takes the battery's colour, else back on the belt
bool IThink_RB_Manager::PutDownBattery(GameObject* a_player, Vector3& a_position, GameObject** a_winch) {
    if (a_winch != 0) {
        *a_winch = 0;
    }
    RB_Battery* held = 0;
    for (unsigned int i = 0; i < m_batteries.m_size; i++) {
        RB_Battery* entry = m_batteries.m_data[i];
        if (GetObject(entry->m_holder) == a_player) {
            held = entry;
            break;
        }
    }
    if (held == 0) {
        return true;
    }
    Vector3 from(a_player->m_frame->modelling.pos);
    Vector3 facing(a_player->m_frame->modelling.at);
    GameObject* terminal = 0;
    GameObject* winch = 0;
    GameObject* winches[2];
    winches[0] = 0;
    winches[1] = 0;
    int colours[2];
    GetSideWinches(a_position, &winches[0], &winches[1], true, &colours[0], &colours[1]);
    if (winches[0] == 0 || winches[1] == 0) {
        return false;
    }
    for (unsigned int i = 0; i < ARRAY_SIZEU(m_places.m_terminals); i++) {
        GameObject* terminalObject = GetObject(m_places.m_terminals[i]);
        GameObject* winchObject = GetObject(m_places.m_winches[i]);
        if (winchObject == 0 || (winchObject != winches[0] && winchObject != winches[1]) || terminalObject == 0) {
            continue;
        }
        Vector3 offset(terminalObject->m_frame->modelling.pos);
        offset -= from;
        offset.y = 0.0f;
        float distance = sqrtf(offset.LengthSquared());
        if (distance < m_places.m_terminalRange && distance > 0.000001f) {
            offset *= 1.0f / distance;
            if (Dot(offset, facing) > 0.0f) {
                unsigned int j;
                for (j = 0; j < m_batteries.m_size; j++) {
                    RB_Battery* entry = m_batteries.m_data[j];
                    if (entry != held && GetObject(entry->m_holder) == terminalObject) {
                        break;
                    }
                }
                if (j >= m_batteries.m_size) {
                    if (held->m_colour == m_places.m_terminalColours[i]) {
                        terminal = terminalObject;
                        winch = GetObject(m_places.m_winches[i]);
                        break;
                    }
                    CallScriptWithTerminal("OnWrongWinchColour", a_player, i);
                    return false;
                }
            }
        }
    }
    if (terminal != 0) {
        held->m_holder = terminal;
        held->m_state = RB_Battery::BATTERY_INSTALLED;
        if (winch != 0 && winch->GetType() == GOT_RB_WINCH) {
            IThink_RB_Winch* winchPart = static_cast<IThink_RB_Winch*>(winch->m_think);
            if (GetObject(held->m_object) != 0) {
                winchPart->StartWinding();
                CallScript("OnWinchWindUp", winch);
            }
        }
        if (a_winch != 0) {
            *a_winch = winch;
        }
        return true;
    } else {
        // Back onto the belt, at the height and depth it came from
        float centreX = IComponent::m_owner->m_frame->modelling.pos.x;
        float halfLength = 0.5f * m_places.m_beltLength;
        if (from.x < centreX - halfLength || from.x > centreX + halfLength) {
            return false;
        }
        Vector3 offset(from.x, held->m_returnPosition.y, held->m_returnPosition.z);
        offset -= from;
        offset.y = 0.0f;
        float distance = sqrtf(offset.LengthSquared());
        if (distance < m_places.m_terminalRange && distance > 0.000001f) {
            offset *= 1.0f / distance;
            if (Dot(offset, facing) > 0.0f) {
                GameObject* battery = GetObject(held->m_object);
                if (battery != 0) {
                    Vector3 back(held->m_returnPosition);
                    back.x = from.x;
                    for (unsigned int j = 0; j < m_batteries.m_size; j++) {
                        RB_Battery* entry = m_batteries.m_data[j];
                        if (entry != held) {
                            GameObject* other = GetObject(entry->m_object);
                            if (other != 0) {
                                Vector3 position(other->m_frame->modelling.pos);
                                float gap = sqrtf((position - back).LengthSquared());
                                if (gap < 1.95f * m_places.m_batteryRadius) {
                                    CallScript("OnBatteryReturnCollide", a_player);
                                    return false;
                                }
                            }
                        }
                    }
                    held->m_holder = 0;
                    held->m_state = RB_Battery::BATTERY_ON_BELT;
                    held->m_returnPosition = back;
                    Matrix matrix = battery->GetMatrix();
                    matrix.pos.x = back.x;
                    matrix.pos.y = back.y;
                    matrix.pos.z = back.z;
                    matrix.flags &= ~MATRIX_IDENTITY;
                    RwFrameTransform(battery->m_frame, &matrix, 0);
                    CallScript("OnBatteryReturn", battery);
                }
                return true;
            }
        }
        return false;
    }
}

// 0x801B691C
// At the holder's bone, a little ahead of where the holder is going
void IThink_RB_Manager::UpdateCarriedBattery(float a_dt, RB_Battery* a_battery, GameObject* a_object) {
    GameObject* holder = GetObject(a_battery->m_holder);
    if (holder != 0) {
        Matrix matrix = holder->GetMatrix();
        Vector3 position(matrix.pos);
        matrix = a_object->GetMatrix();
        IHierarchy* hierarchy = holder->GetOrCreateHierarchy();
        if (hierarchy != 0) {
            int bone = hierarchy->FindBoneId(a_battery->m_bone.CStr());
            if (bone >= 0) {
                position = holder->m_animate->GetBonePosition(bone, false);
            }
        }
        if (holder->m_move != 0) {
            Vector3* velocity = static_cast<IMoveBiPed*>(holder->m_move)->GetActualVelocity();
            position.x += velocity->x * a_dt;
            position.z += velocity->z * a_dt;
        }
        position.y += m_places.m_carryHeight;
        matrix.pos.x = position.x;
        matrix.pos.y = position.y;
        matrix.pos.z = position.z;
        matrix.flags &= ~MATRIX_IDENTITY;
        RwFrameTransform(a_object->m_frame, &matrix, 0);
    } else {
        a_battery->m_holder = 0;
        a_battery->m_state = RB_Battery::BATTERY_ON_BELT;
    }
}

// 0x801B6BB8
// Moves halfway to the terminal each step
void IThink_RB_Manager::UpdateInstalledBattery(float a_dt, RB_Battery* a_battery, GameObject* a_object) {
    GameObject* terminal = GetObject(a_battery->m_holder);
    if (terminal != 0) {
        Matrix matrix = a_object->GetMatrix();
        Vector3 terminalHalf(terminal->m_frame->modelling.pos);
        Vector3 position(matrix.pos);
        position *= 0.5f;
        terminalHalf *= 0.5f;
        position += terminalHalf;
        matrix.pos.x = position.x;
        matrix.pos.y = position.y;
        matrix.pos.z = position.z;
        matrix.flags &= ~MATRIX_IDENTITY;
        RwFrameTransform(a_object->m_frame, &matrix, 0);
    } else {
        a_battery->m_holder = 0;
        a_battery->m_state = RB_Battery::BATTERY_ON_BELT;
    }
}

// 0x801B6D2C
void IThink_RB_Manager::CallScript(const char* a_name, GameObject* a_object) {
    IScript* script = a_object->m_script;
    if (script != 0) {
        if (gmCallScript::BeginObject(a_name, &script->m_table, script->GetUserObject(), true)) {
            gmCallScript::Thread()->m_user = (int)a_object;
            gmCallScript::End();
        }
    }
}

// 0x801B6F54
void IThink_RB_Manager::CallScriptWithTerminal(const char* a_name, GameObject* a_object, int a_terminal) {
    IScript* script = a_object->m_script;
    if (script != 0) {
        if (gmCallScript::BeginObject(a_name, &script->m_table, script->GetUserObject(), true)) {
            gmCallScript::Thread()->m_user = (int)a_object;
            gmCallScript::AddParamInt(a_terminal);
            gmCallScript::End();
        }
    }
}

// 0x801B71A4
void IThink_RB_Manager::PushOutOfSafeZone(GameObject* a_player, Vector3& a_position) {
    const Vector3& side = a_position -
                          Vector3(IComponent::m_owner->m_frame->modelling.pos);
    Vector3 position(a_player->m_frame->modelling.pos);
    Vector3 centre;
    if (side.x < 0.0f) {
        centre = m_places.m_safeZones[1];
    } else {
        centre = m_places.m_safeZones[0];
    }
    Vector3 offset = position - centre;
    offset.y = 0.0f;
    float distance = Normalize(offset);
    if (distance < m_places.m_safeZoneRadius) {
        offset *= m_places.m_safeZoneRadius - distance;
        IMoveBiPed* mover = static_cast<IMoveBiPed*>(a_player->m_move);
        if (mover != 0) {
            mover->MoveBy(&offset, true);
        }
    }
}

// 0x801B73B4
void IThink_RB_Manager::GetSideWinches(Vector3 a_position, GameObject** a_first,
                                       GameObject** a_second, bool a_isSameSide, int* a_firstColour,
                                       int* a_secondColour) {
    float centreX = IComponent::m_owner->m_frame->modelling.pos.x;
    float side = a_position.x - centreX;
    if (!a_isSameSide) {
        side *= -1.0f;
    }
    int found = 0;
    for (int i = 0; i < ARRAY_SIZE(m_places.m_winches); i++) {
        GameObject* winch = GetObject(m_places.m_winches[i]);
        if (winch != 0) {
            float winchSide = winch->m_frame->modelling.pos.x - centreX;
            if (winchSide * side > 0.0f) {
                if (found) {
                    *a_second = winch;
                    *a_secondColour = m_places.m_terminalColours[i];
                    return;
                }
                *a_first = winch;
                found = 1;
                *a_firstColour = m_places.m_terminalColours[i];
            }
        }
    }
}

// 0x801B7518
bool IThink_RB_Manager::GetTerminalPosition(GameObject* a_winch, Vector3* a_out) {
    for (int i = 0; i < ARRAY_SIZE(m_places.m_winches); i++) {
        if (GetObject(m_places.m_winches[i]) == a_winch) {
            GameObject* terminal = GetObject(m_places.m_terminals[i]);
            if (terminal != 0) {
                *a_out = PositionOf(terminal);
            }
            return true;
        }
    }
    return false;
}

// 0x801B75D0
GameObject* IThink_RB_Manager::FindNearestBattery(const Vector3* a_position, int a_colour) {
    GameObject* best = 0;
    float centreX = IComponent::m_owner->m_frame->modelling.pos.x;
    float halfLength = 0.5f * m_places.m_beltLength;
    float bestDistance = 1000.0f;
    for (unsigned int i = 0; i < m_batteries.m_size; i++) {
        RB_Battery* entry = m_batteries.m_data[i];
        if (entry->m_state == RB_Battery::BATTERY_ON_BELT && entry->m_colour == a_colour) {
            GameObject* battery = GetObject(entry->m_object);
            if (battery != 0) {
                Vector3 offset(battery->m_frame->modelling.pos);
                if (offset.x > centreX - halfLength && offset.x < centreX + halfLength) {
                    offset -= *a_position;
                    float distance = sqrtf(offset.LengthSquared());
                    if (distance < bestDistance) {
                        bestDistance = distance;
                        best = battery;
                    }
                }
            }
        }
    }
    return best;
}

// 0x801B77B0
// Searches from one end of the belt, at the height and depth of a battery that isn't installed
bool IThink_RB_Manager::FindReturnPlace(Vector3* a_out, const Vector3& a_position) {
    bool found = false;
    Vector3 place;
    for (unsigned int i = 0; i < m_batteries.m_size; i++) {
        RB_Battery* entry = m_batteries.m_data[i];
        if (entry->m_state != RB_Battery::BATTERY_INSTALLED) {
            place = entry->m_returnPosition;
            found = true;
            break;
        }
    }
    if (found) {
        Vector3 middle(IComponent::m_owner->m_frame->modelling.pos);
        float side = 1.0f;
        if (a_position.x - middle.x > 0.0f) {
            side = -1.0f;
        }
        place.x = middle.x - 0.5f * side * m_places.m_beltLength;
        //! @bug: the end should be side * middle.x + half the belt. From the manager's +x side
        //! (side -1), with the level's manager at x = 1.28, the search stops at x = 1.52, not -1.52. No
        //! effect in the game: batteries come at least 1.4 apart, so that stretch has room, or has it
        //! again a moment later
#if FIX_BUGS
        while (side * place.x < 0.5f * m_places.m_beltLength + side * middle.x)
#else
        while (side * place.x < 0.5f * side * m_places.m_beltLength + middle.x)
#endif
        {
            unsigned int i;
            bool clear = true;
            for (i = 0; i < m_batteries.m_size; i++) {
                RB_Battery* entry = m_batteries.m_data[i];
                GameObject* battery = GetObject(entry->m_object);
                if (battery != 0) {
                    Vector3 position(battery->m_frame->modelling.pos);
                    if (sqrtf((position - place).LengthSquared()) < 1.95f * m_places.m_batteryRadius) {
                        place.x = 2.0f * side * m_places.m_batteryRadius + position.x;
                        clear = false;
                        break;
                    }
                }
            }
            if (clear) {
                *a_out = place;
                return true;
            }
        }
    }
    return false;
}

// The manager of the object the script runs on (NULL if it isn't one)
static inline IThink_RB_Manager* GetManager(gmThread* a_thread) {
    GameObject* object = static_cast<GameObject*>(a_thread->ThisUser_NoChecks());
    if (object == 0) {
        return 0;
    }
    if (object->GetType() != GOT_RB_MANAGER) {
        return 0;
    }
    return static_cast<IThink_RB_Manager*>(object->m_think);
}

// Named after their script functions (real); the gmf prefix is made up

// 0x801B7A18
// RB_Manager_RegisterBattery(battery, colour, terminal): on the belt, or in terminal 0-3
int gmfRB_Manager_RegisterBattery(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(2);
    IThink_RB_Manager* manager = GetManager(a_thread);
    if (manager == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_USER_PARAM(GameObject*, GM_GAMEOBJECT, battery, 0);
    GM_CHECK_INT_PARAM(colour, 1);
    int slot = a_thread->ParamInt(2, -1);
    if (battery != 0) {
        RB_Battery* entry = new RB_Battery;
        entry->m_object = battery;
        if (slot < 0 || slot > 3) {
            entry->m_returnPosition = PositionOf(battery);
            entry->m_colour = colour;
        } else {
            GameObject* terminal = GetObject(manager->m_places.m_terminals[slot]);
            GameObject* winch = LookUpHandle(manager->m_places.m_winches[slot]);
            if (terminal != 0) {
                entry->m_holder = terminal;
                entry->m_state = RB_Battery::BATTERY_INSTALLED;
                entry->m_colour = manager->m_places.m_terminalColours[slot];
                if (winch != 0 && winch->GetType() == GOT_RB_WINCH) {
                    static_cast<IThink_RB_Winch*>(winch->m_think)->StartWinding();
                    manager->CallScript("OnWinchWindUp", winch);
                }
            }
        }
        manager->m_batteries.Add(entry);
    }
    return GM_OK;
}

// 0x801B7CF8
// RB_Manager_UnregisterBattery(battery): also tells the wincher who had it, or stops its winch
int gmfRB_Manager_UnregisterBattery(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    IThink_RB_Manager* manager = GetManager(a_thread);
    if (manager == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_USER_PARAM(GameObject*, GM_GAMEOBJECT, battery, 0);
    for (unsigned int i = 0; i < manager->m_batteries.m_size; i++) {
        RB_Battery* entry = manager->m_batteries.m_data[i];
        if (GetObject(entry->m_object) == battery) {
            manager->m_batteries.RemoveAt(i);
            GameObject* holder = LookUpHandle(entry->m_holder);
            if (holder != 0) {
                if (holder->GetType() == GOT_RB_WINCHER) {
                    IThink_RB_Wincher* wincher = static_cast<IThink_RB_Wincher*>(holder->m_think);
                    wincher->m_carriedColour = -1;
                    wincher->m_isTakingBack = false;
                } else {
                    for (int j = 0; j < ARRAY_SIZE(manager->m_places.m_terminals); j++) {
                        if (holder == GetObject(manager->m_places.m_terminals[j])) {
                            //! @bug: overwrites holder with the winch: if this terminal has none,
                            //! holder is NULL and later terminals are compared with NULL instead. Nothing
                            //! uses this: each terminal in the level has a winch.
                            holder = LookUpHandle(manager->m_places.m_winches[j]);
                            if (holder != 0) {
                                if (holder->GetType() == GOT_RB_WINCH) {
                                    static_cast<IThink_RB_Winch*>(holder->m_think)->StopWinding();
                                    manager->CallScript("OnBatteryExpired", holder);
                                }
                                break;
                            }
#if FIX_BUGS
                            break;  // this terminal has no winch
#endif
                        }
                    }
                }
            }
            delete entry;
        }
    }
    return GM_OK;
}

// 0x801B7FA8
// RB_Manager_SetWinchColours(c0, c1, c2, c3): the battery colour each terminal takes
int gmfRB_Manager_SetWinchColours(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(4);
    IThink_RB_Manager* manager = GetManager(a_thread);
    if (manager == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_INT_PARAM(colour0, 0);
    GM_CHECK_INT_PARAM(colour1, 1);
    GM_CHECK_INT_PARAM(colour2, 2);
    GM_CHECK_INT_PARAM(colour3, 3);
    manager->m_places.m_terminalColours[0] = colour0;
    manager->m_places.m_terminalColours[1] = colour1;
    manager->m_places.m_terminalColours[2] = colour2;
    manager->m_places.m_terminalColours[3] = colour3;
    return GM_OK;
}

gmFunctionEntry s_RB_ManagerLib[] = {
    {"RB_Manager_RegisterBattery", gmfRB_Manager_RegisterBattery},
    {"RB_Manager_UnregisterBattery", gmfRB_Manager_UnregisterBattery},
    {"RB_Manager_SetWinchColours", gmfRB_Manager_SetWinchColours},
};

// 0x801B80D4
void BindRBManagerLib(gmMachine* a_machine) {
    a_machine->RegisterTypeLibrary(GM_GAMEOBJECT, s_RB_ManagerLib, ARRAY_SIZE(s_RB_ManagerLib));
}
