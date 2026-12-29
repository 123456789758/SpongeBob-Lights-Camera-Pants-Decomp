// Hook, Line & Cheddar: The manager's think part: it keeps the players, the lines and the sea mines
// (inner tubes on screen), turns screen positions into world ones, gets players onto lines and off
// them, keeps safety lines coming, sinks the mines and picks what the computer players do. With the
// manager's script functions.
// The file name is made up (the original's isn't known). The gmf functions are named after their
// script functions (real); the other names are made up.
#include "game/minigames/bonus/hooklineandcheddar/IThinkHLCPlayer.h"
#include "game/minigames/bonus/hooklineandcheddar/IThink_HLC_PlayerPants.h"
#include "engine/memory/EngineHeap.h"
#include "engine/math/MatrixUtil.h"
#include "engine/macros.h"
#include "engine/world/World.h"
#include "engine/world/Zone.h"
#include "engine/rendering/RenderWareStartup.h"
#include "game/system/GameObjectType.h"
#include "gmCallScript.h"
#include "gmThread.h"
#include "gmMachine.h"
#include <new>

extern gmType GM_VECTOR3;
inline Vector3::Vector3() {}

// Without FIX_BUGS, the mine loop's index doesn't go below these after a mine's taken out
#pragma explicit_zero_data on
int g_HLC_goneMineMinIndex = 0;
int g_HLC_sunkMineMinIndex = 0;
int g_HLC_hitMineMinIndex = 0;
#pragma explicit_zero_data off

// The state a machine is in ("None" before it's in one). FSM's GetCurrentState() changes the
// code here.
static inline FSMState* CurrentState(FSM& a_fsm) {
    if (a_fsm.m_currentState == 0) {
        return a_fsm.m_def->FindState("None");
    }
    return a_fsm.m_currentState;
}

// Switches a player to a state if it isn't in it. A macro, so the name's String is made in the
// function that uses it
#define SWITCH_STATE(part, name)                            \
    if (IsNotState(CurrentState((part)->GetFSM()), name)) { \
        (part)->GetFSM().SetState(name, true, 0.0f);        \
    }

// Moves an object's frame to a position
static inline void MoveObject(GameObject* a_object, const Vector3& a_position) {
    HLCAlignedMatrix matrix = a_object->GetMatrix();
    matrix.pos.x = a_position.x;
    matrix.pos.y = a_position.y;
    matrix.pos.z = a_position.z;
    matrix.flags &= ~MATRIX_IDENTITY;
    RwFrameTransform(a_object->m_frame, &matrix, 0);
}

inline void IThink_HLC_Manager::AddMine(GameObject* a_mine, int a_mode, int a_lane) {
    HLCManager* const manager = GetManagerObject();
    m_mines.AddNew() = a_mine;
    float z = m_topLeft.z;
    float y = m_topLeft.y + manager->m_mineStartHeight;
    float x;
    if (a_mode == 1) {
        x = GetLaneX(a_lane);
    } else {
        // Never the same lane twice in a row
        int random;
        do {
            random = rand() % GetLaneCount();
        } while (random == m_lastMineLane);
        x = GetLaneX(random);
        m_lastMineLane = random;
    }
    MoveObject(a_mine, Vector3(x, y, z));
}

// 0x8028010C
IThink_HLC_Manager::~IThink_HLC_Manager() {
}

// 0x802801C0
IThink* CreateIThink_HLC_Manager(GameObject* a_object, ObjectData* a_data) {
    IThink_HLC_Manager* part = new (MemAlloc(sizeof(IThink_HLC_Manager), 0)) IThink_HLC_Manager;
    part->SetOwner(a_object);
    BindHLCManagerLib(g_scriptMachine);
    return part;
}

// 0x802802CC
void IThink_HLC_Manager::Release() {
    this->~IThink_HLC_Manager();
    MemFree(this);
}

// 0x80280310
// Runs the game once all four players are there
void IThink_HLC_Manager::Update(float dt) {
    if (m_players.m_size == 4) {
        RespawnFallenPlayers();
        UpdatePlayersAndLines();
        KeepSafetyLines();
        UpdateMines(dt);
        UpdateAI();
        for (int i = 0; i < (int)m_players.m_size; i++) {
            GetPlayer(i)->Update(dt);
        }
        for (int j = 0; j < (int)m_lines.m_size; j++) {
            GetLine(j)->Update(dt);
        }
        for (int k = 0; k < (int)m_players.m_size; k++) {
            IThink_HLC_PlayerPants* pants = GetPlayer(k)->GetPants();
            if (pants != 0) {
                pants->Update(dt);
            }
        }
    }
}

// 0x80280434
// Finds the camera
bool IThink_HLC_Manager::Activate() {
    HLCManager* manager = GetManagerObject();
    m_camera = manager->m_world->FindObject(manager->m_cameraName.CStr());
    UpdatePlayArea();
    return true;
}

// 0x80280484
void IThink_HLC_Manager::Deactivate() {
}

// 0x80280488
void IThink_HLC_Manager::CallScript(IScript* a_script, const String& a_name, GameObject* a_first,
                                    GameObject* a_second) {
    if (gmCallScript::BeginObject(a_name.CStr(), &a_script->m_table, a_script->GetUserObject(), false)) {
        if (a_first != 0) {
            gmCallScript::AddParamUser(a_first->m_script->GetUserObject());
        }
        if (a_second != 0) {
            gmCallScript::AddParamUser(a_second->m_script->GetUserObject());
        }
        gmCallScript::Thread()->m_user = (int)IComponent::m_owner;
        gmCallScript::End();
    }
}

// 0x80280760
IThinkHLCPlayer* IThink_HLC_Manager::GetPlayer(int a_index) {
    GameObject* object = GetObject(m_players[a_index]);
    if (object == 0) {
        return 0;
    }
    return static_cast<IThinkHLCPlayer*>(object->m_think);
}

// 0x802807B4
IThinkHLCLine* IThink_HLC_Manager::GetLine(int a_index) {
    GameObject* object = GetObject(m_lines[a_index]);
    if (object == 0) {
        return 0;
    }
    return static_cast<IThinkHLCLine*>(object->m_think);
}

// 0x80280808
void IThink_HLC_Manager::AddPlayer(GameObject* a_player) {
    GameObjectHandle handle(a_player);
    if (m_players.Find(handle) == -1) {
        m_players.Add(handle);
    }
}

// 0x802808C8
int IThink_HLC_Manager::GetPlayerCount() {
    return m_players.m_size;
}

// 0x802808D0
void IThink_HLC_Manager::AddLine(GameObject* a_line) {
    GameObjectHandle handle(a_line);
    if (m_lines.Find(handle) == -1) {
        m_lines.Add(handle);
    }
}

// 0x80280990
void IThink_HLC_Manager::RemoveLine(GameObject* a_line) {
    m_lines.Remove(GameObjectHandle(a_line));
}

// 0x80280A4C
// The point at a depth that's seen at a_point on the screen
Vector3 IThink_HLC_Manager::ScreenToWorld(float a_depth, const Vector3& a_point) {
    Vector3 local;
    local.x = -(a_point.x - 0.5f) * a_depth;
    local.y = a_depth * (-(a_point.y - 0.5f) * ((float)g_screenHeight / (float)g_screenWidth));
    local.z = a_depth;
    RwMatrixTag* camera = RwFrameGetLTM(GetObject(m_camera)->m_frame);
    Vector3 world;
    TransformPoint(&world, &local, reinterpret_cast<const Transform*>(camera));
    return world;
}

// Transforms a point by a matrix in place
static inline void TransformToView(Vector3* a_point, const Transform* a_matrix) {
    float x;
    float z;
    float y;
    x = a_point->x * a_matrix->m_right.x + a_point->y * a_matrix->m_up.x + a_point->z * a_matrix->m_at.x +
        a_matrix->m_pos.x;
    y = a_point->x * a_matrix->m_right.y + a_point->y * a_matrix->m_up.y + a_point->z * a_matrix->m_at.y +
        a_matrix->m_pos.y;
    z = a_point->x * a_matrix->m_right.z + a_point->y * a_matrix->m_up.z + a_point->z * a_matrix->m_at.z +
        a_matrix->m_pos.z;
    a_point->x = x;
    a_point->y = y;
    a_point->z = z;
}

// 0x80280BA8
// Where a_point is seen on the screen (its z is left as the depth)
Vector3 IThink_HLC_Manager::WorldToScreen(const Vector3& a_point) {
    float width = g_screenWidth;
    float height = g_screenHeight;
    Vector3 screen = a_point;
    HLCAlignedMatrix view = *RwFrameGetLTM(GetObject(m_camera)->m_frame);
    TransformInvertRigid(reinterpret_cast<Transform*>(&view));
    float aspect = height / width;
    TransformToView(&screen, reinterpret_cast<Transform*>(&view));
    screen.x = 0.5f + -screen.x / screen.z;
    screen.y = 0.5f + (-screen.y / screen.z) / aspect;
    return screen;
}

// 0x80280DBC
Vector3 IThink_HLC_Manager::AddSway(float a_time, const Vector3& a_point, const HLCLineWobble* a_wobble) {
    // z is never set, only multiplied by 0
    Vector3 sway;
    sway.x = sinf(a_time * a_wobble->m_values[HLC_SWAY_SPEED_X]);
    sway.y = sinf(a_time * a_wobble->m_values[HLC_SWAY_SPEED_Y]);
    sway.x *= a_wobble->m_values[HLC_SWAY_DISTANCE_X];
    sway.y *= a_wobble->m_values[HLC_SWAY_DISTANCE_Y];
#if AVOID_UB
    sway.z = 0.0f;
#else
    sway.z *= 0.0f;
#endif
    return a_point + sway;
}

// 0x80280E8C
Vector3 IThink_HLC_Manager::KeepInPlayArea(const Vector3& a_position, const Vector3& a_offset, bool a_useSize,
                                           Vector3* a_velocity, bool a_noBottom, bool a_noTop) {
    HLCManager* manager = GetManagerObject();
    const Vector3& size = a_useSize ? manager->m_playerSize : g_origin;
    // Half the mover's width, and its height
    Vector2f box(size.x / 2.0f, size.y);
    Vector3 push = g_origin;
    float left = a_position.x + a_offset.x;
    left -= box.x;
    if (left < m_topLeft.x) {
        if (a_velocity != 0) {
            a_velocity->x = 0.0f;
        }
        push.x = m_topLeft.x - left;
    }
    float right = a_position.x + a_offset.x;
    right += box.x;
    if (right > m_bottomRight.x) {
        if (a_velocity != 0) {
            a_velocity->x = 0.0f;
        }
        push.x = m_bottomRight.x - right;
    }
    if (!a_noTop) {
        float top = a_position.y + a_offset.y;
        top += box.y;
        if (top > m_topLeft.y) {
            if (a_velocity != 0) {
                a_velocity->y = 0.0f;
            }
            push.y = m_topLeft.y - top;
        }
    }
    if (!a_noBottom) {
        float bottom = a_position.y + a_offset.y;
        if (bottom < m_bottomRight.y) {
            if (a_velocity != 0) {
                a_velocity->y = 0.0f;
            }
            push.y = m_bottomRight.y - bottom;
        }
    }
    return a_position + push;
}

// 0x80280FCC
bool IThink_HLC_Manager::IsOutsidePlayArea(const Vector3& a_point, const Vector2f& a_size) {
    // Half the width, and the height
    Vector2f size = a_size;
    size.x /= 2.0f;
    Vector3 edge;
    edge.x = a_point.x - size.x;
    if (edge.x < m_topLeft.x) {
        return true;
    }
    edge.x = a_point.x + size.x;
    if (edge.x > m_bottomRight.x) {
        return true;
    }
    if (a_point.y + size.y > m_topLeft.y) {
        return true;
    }
    if (a_point.y < m_bottomRight.y) {
        return true;
    }
    return false;
}

// 0x80281040
void IThink_HLC_Manager::UpdatePlayArea() {
    HLCManager* manager = GetManagerObject();
    m_topLeft = ScreenToWorld(11.5f, Vector3(manager->m_playAreaLeft, manager->m_playAreaTop, 0.0f));
    m_bottomRight = ScreenToWorld(11.5f, Vector3(manager->m_playAreaRight, manager->m_playAreaBottom, 0.0f));
}

// 0x802812A4
Vector3 IThink_HLC_Manager::GetTopLeft() {
    return m_topLeft;
}

// 0x802812C0
Vector3 IThink_HLC_Manager::GetBottomRight() {
    return m_bottomRight;
}

// 0x802812DC
// Knocks the players near the mine off their lines and blows them away (not the gold line's rider)
void IThink_HLC_Manager::SeaMineExplosion(GameObject* a_mine) {
    HLCManager* manager = GetManagerObject();
    Vector3 minePosition(RwFrameGetLTM(a_mine->m_frame)->pos);
    for (int i = 0; i < (int)m_players.m_size; i++) {
        GameObject* player = GetObject(m_players[i]);
        IThinkHLCPlayer* part = HLC_GetPart<IThinkHLCPlayer>(m_players[i]);
        Vector3 atPlayerZ(minePosition.x, minePosition.y, part->GetPosition().z);
        const Vector3& position = part->GetPosition();
        if (sqrtf((position - atPlayerZ).LengthSquared()) <= manager->m_mineBlastRadius && !part->IsInvincible() &&
            (!part->IsOnLine() ||
             (part->IsOnLine() && part->GetLineObject()->m_kind != HLC_LINE_GOLD))) {
            if (part->IsOnLine()) {
                part->GetLine()->DetachPlayer(true);
                part->DetachFromLine();
            }
            if (part->IsHooked()) {
                part->GetHookingLine()->RemoveHookedPlayer(player);
                QueueDestroy(GetManagerObject()->m_world, part->GetPantsObject());
            }
            part->BlowAway(a_mine);
        }
    }
}

// 0x80281688
int IThink_HLC_Manager::GetMineCount() {
    return m_mines.m_size;
}

// 0x80281690
Vector3 IThink_HLC_Manager::GetMinePosition(int a_index) {
    Vector3 position(RwFrameGetLTM(GetObject(m_mines[a_index])->m_frame)->pos);
    return position;
}

// 0x80281714
int IThink_HLC_Manager::GetLaneCount() {
    return 5;
}

// 0x8028171C
float IThink_HLC_Manager::GetLaneX(int a_lane) {
    float right = m_bottomRight.x;
    float left = m_topLeft.x;
    float margin = 0.1f * (right - left);
    return 0.25f * a_lane * ((right - margin) - (left + margin)) + (left + margin);
}

static inline HLCLine* GetLineByHandle(const GameObjectHandle& a_handle) {
    return static_cast<HLCLine*>(GetObject(a_handle));
}

static inline float Square(float a_value) {
    return a_value * a_value;
}

// a_difference = a_first - a_second, z worked out first
static inline void Subtract(Vector3& a_difference, const Vector3& a_first, const Vector3& a_second) {
    float z = a_first.z - a_second.z;
    float y = a_first.y - a_second.y;
    float x = a_first.x - a_second.x;
    a_difference.x = x;
    a_difference.y = y;
    a_difference.z = z;
}

// 0x80281770
// Frees the hooking lines that have left, and has each player load, release, get on a line, be
// warned of one or be hooked by one
void IThink_HLC_Manager::UpdatePlayersAndLines() {
    for (int i = 0; i < (int)m_lines.m_size; i++) {
        GameObject* line = GetObject(m_lines[i]);
        IThinkHLCLine* linePart = HLC_GetPart<IThinkHLCLine>(m_lines[i]);
        if (linePart->IsHooking() && linePart->CheckOffScreen() && linePart->GetHookedPlayerCount() == 0) {
            QueueDestroy(GetManagerObject()->m_world, line);
        }
    }
    for (int j = 0; j < (int)m_players.m_size; j++) {
        GameObject* player = GetObject(m_players[j]);
        IThinkHLCPlayer* part = HLC_GetPart<IThinkHLCPlayer>(m_players[j]);
        if (part->IsOnLine()) {
            if (part->IsButtonHeld()) {
                if (part->CanLoad() && part->GetLine()->CanLoad()) {
                    part->StartLoading();
                    part->GetLine()->StartLoading();
                }
            } else if (part->GetLine()->IsLoading()) {
                part->GetLine()->ReleaseCharged(part->GetChargeTime());
                part->ReleaseLine();
                continue;
            }
        }
        // A cheese line in reach goes before any other line
        IThinkHLCLine* cheeseLine = FindCheeseLine(
            static_cast<HLCLine*>(GetObject(m_lines[0]))->m_attachRadius, part->GetPosition());
        for (int k = 0; k < (int)m_lines.m_size; k++) {
            HLCLine* line = GetLineByHandle(m_lines[k]);
            IThinkHLCLine* linePart = HLC_GetPart<IThinkHLCLine>(m_lines[k]);
            if (IsOutsidePlayArea(linePart->GetHangPosition(), g_zeroVector2f)) {
                continue;
            }
            Vector3 toPlayer;
            Subtract(toPlayer, linePart->GetHangPosition(), part->GetPosition());
            if (!linePart->HasPlayer() && !part->IsOnLine() && !part->IsHooked() &&
                (cheeseLine == 0 || cheeseLine == linePart) &&
                toPlayer.LengthSquared() < line->m_attachRadius * line->m_attachRadius &&
                linePart->CanAttach() && part->CanAttach() &&
                (linePart->GetPlayerObject(false) != player || linePart->GetTimeSinceDetach() > 1.0f)) {
                bool take = true;
                IThinkHLCPlayer* other;
                if (!part->IsPadControlled() && (other = linePart->GetPlayer(false)) != 0 &&
                    !other->IsPadControlled() &&
                    linePart->GetTimeSinceDetach() < 0.5f) {
                    take = false;
                }
                if (take) {
                    linePart->AttachPlayer(player, false, false);
                    part->AttachToLine(line, false, false);
                }
            }
            if (linePart->IsHooking() && !part->IsHooked()) {
                float hookSquared = Square(line->m_hookRadius);
                float distanceSquared = toPlayer.LengthSquared();
                if (distanceSquared < hookSquared) {
                    if (linePart->GetPlayerObject(false) != player && !part->IsInvincible() &&
                        (!part->IsOnLine() ||
                         (part->IsOnLine() && part->GetLineObject()->m_kind != HLC_LINE_GOLD))) {
                        if (part->IsOnLine()) {
                            part->GetLine()->DetachPlayer(true);
                            part->DetachFromLine();
                        }
                        linePart->AddHookedPlayer(player);
                        part->Hook(line);
                    }
                } else if (toPlayer.y >= 0.0f && distanceSquared <= line->m_warnRadius * line->m_warnRadius &&
                           distanceSquared > hookSquared) {
                    if (!linePart->HasWarned(GameObjectHandle(player)) &&
                        linePart->GetPlayerObject(false) != player && !part->IsInvincible() &&
                        (!part->IsOnLine() ||
                         (part->IsOnLine() && part->GetLineObject()->m_kind != HLC_LINE_GOLD))) {
                        part->CallScript("OnCloseHookingNotification", line, 0);
                        linePart->AddWarned(GameObjectHandle(player));
                    }
                }
            }
        }
    }
}

static inline World* GetWorld(HLCManager* a_manager) {
    return a_manager->m_world;
}

// 0x80281F50
// A player that's fallen off the screen comes back on a new line
void IThink_HLC_Manager::RespawnFallenPlayers() {
    for (int i = 0; i < (int)m_players.m_size; i++) {
        GameObject* player = GetObject(m_players[i]);
        IThinkHLCPlayer* part = HLC_GetPart<IThinkHLCPlayer>(m_players[i]);
        if (!part->IsOnLine() && part->CheckOffScreen()) {
            if (part->IsHooked()) {
                part->GetHookingLine()->RemoveHookedPlayer(player);
                QueueDestroy(GetWorld(GetManagerObject()), part->GetPantsObject());
            }
            if (!part->IsHooked() && !part->IsBlownAway()) {
                part->CallScript("OnFallDownOffScreen", 0, 0);
            }
            GameObject* line;
            IThinkHLCLine* linePart;
            CreateSafetyLine(&line, &linePart);
            float depth = linePart->GetDepth(true);
            float screenX = part->GetRespawnScreenX();
            Vector3 position = ScreenToWorld(depth, Vector3(screenX, 1.0f, 0.0f));
            linePart->SetPositionXY(position);
            linePart->AttachPlayer(player, true, true);
            part->AttachToLine(line, true, true);
        }
    }
}

// 0x802822E8
// Keeps two safety lines coming
void IThink_HLC_Manager::KeepSafetyLines() {
    HLCManager* manager = GetManagerObject();
    int count = 0;
    for (int i = 0; i < (int)m_lines.m_size; i++) {
        GameObject* line = LookUpHandle(m_lines[i]);
        IThinkHLCLine* linePart = HLC_GetPart<IThinkHLCLine>(m_lines[i]);
        if (static_cast<HLCLine*>(line)->m_kind == HLC_LINE_SAFETY && linePart->IsComingToSafety()) {
            count++;
        }
    }
    for (int j = 0; j < 2 - count; j++) {
        IThinkHLCLine* linePart;
        CreateSafetyLine(0, &linePart);
        float x;
        // Not near where the last one went
        float gap = 0.18f;
        do {
            x = RandRange(0.25f, 0.75f);
        } while (!(x >= m_lastSafetyX + gap || x <= m_lastSafetyX - gap));
        float y = RandRange(manager->m_safetyStartY.m_values[HLC_RANGE_MIN],
                            manager->m_safetyStartY.m_values[HLC_RANGE_MAX]);
        Vector3 position = ScreenToWorld(linePart->GetDepth(true), Vector3(x, y, 0.0f));
        m_lastSafetyX = x;
        linePart->StartSafety(RandRange(manager->m_safetyPauseTime.m_values[HLC_RANGE_MIN],
                                        manager->m_safetyPauseTime.m_values[HLC_RANGE_MAX]),
                              position);
    }
}

// 0x8028265C
// Sinks the sea mines and takes out the ones below the screen. A mine that touches a player leaves
// the list, and its script's OnPlayerCollide sets it off
void IThink_HLC_Manager::UpdateMines(float dt) {
    HLCManager* const manager = GetManagerObject();
    for (int i = 0; i < (int)m_mines.m_size; i++) {
        GameObject* mine = LookUpHandle(m_mines[i]);
        if (mine == 0) {
            m_mines.RemoveAt(i);
#if FIX_BUGS
            i--;
#else
            i = Max(i - 1, g_HLC_goneMineMinIndex);
#endif
            continue;
        }
        Vector3 minePosition(RwFrameGetLTM(mine->m_frame)->pos);
        HLCAlignedMatrix matrix = mine->GetMatrix();
        Vector3 moved = minePosition + Vector3(0.0f, -manager->m_mineSinkSpeed, 0.0f) * dt;
        matrix.pos.x = moved.x;
        matrix.pos.y = moved.y;
        matrix.pos.z = moved.z;
        matrix.flags &= ~MATRIX_IDENTITY;
        RwFrameTransform(mine->m_frame, &matrix, 0);
        if (minePosition.y < m_bottomRight.y - manager->m_mineLeaveDepth) {
            m_mines.RemoveAt(i);
            //! @bug: after the first mine is taken out, the index stays 0 and the loop's i++ skips the
            //! mine that was moved there: it doesn't move or hit anyone for that step
#if FIX_BUGS
            i--;
#else
            i = Max(i - 1, g_HLC_sunkMineMinIndex);
#endif
            continue;
        }
        for (int j = 0; j < (int)m_players.m_size; j++) {
            GameObject* player = GetObject(m_players[j]);
            IThinkHLCPlayer* part = HLC_GetPart<IThinkHLCPlayer>(m_players[j]);
            Vector3 atPlayerZ(minePosition.x, minePosition.y, part->GetPosition().z);
            const Vector3& position =
                part->GetBonePosition(static_cast<HLCPlayer*>(player)->m_bones.m_hitBone);
            if (sqrtf((position - atPlayerZ).LengthSquared()) <=
                manager->m_mineHitRadius && !part->IsInvincible() &&
                (!part->IsOnLine() ||
                 (part->IsOnLine() && part->GetLineObject()->m_kind != HLC_LINE_GOLD))) {
                CallScript(mine->m_script, "OnPlayerCollide", player, 0);
                //! @bug: the loop over the players goes on with the same mine. If it touches a second
                //! player in the same step, its script is called again and another mine (the one now at i,
                //! if any) leaves the list: that one stops where it is and can't hit anyone
                m_mines.RemoveAt(i);
#if FIX_BUGS
                i--;
                break;  // the mine has gone off; its blast reaches the other players too
#else
                i = Max(i - 1, g_HLC_hitMineMinIndex);
#endif
            }
        }
    }
}

// How many cheese lines still have their cheese
static inline int CountCheeseLines(IThink_HLC_Manager* a_manager) {
    int count = 0;
    for (int i = 0; i < (int)a_manager->m_lines.m_size; i++) {
        HLCLine* line = static_cast<HLCLine*>(GetObject(a_manager->m_lines[i]));
        IThinkHLCLine* linePart = HLC_GetPart<IThinkHLCLine>(a_manager->m_lines[i]);
        if (line->m_kind == HLC_LINE_CHEESE && linePart->HasCheese()) {
            count++;
        }
    }
    return count;
}

// The a_index'th cheese line that still has its cheese (an empty handle if there are fewer)
static inline GameObjectHandle GetCheeseLine(IThink_HLC_Manager* a_manager, int a_index) {
    int count = 0;
    for (int i = 0; i < (int)a_manager->m_lines.m_size; i++) {
        HLCLine* line = static_cast<HLCLine*>(GetObject(a_manager->m_lines[i]));
        IThinkHLCLine* linePart = HLC_GetPart<IThinkHLCLine>(a_manager->m_lines[i]);
        if (line->m_kind == HLC_LINE_CHEESE && linePart->HasCheese()) {
            if (count == a_index) {
                return a_manager->m_lines[i];
            }
            count++;
        }
    }
    return GameObjectHandle();
}

// 0x80282B98
// Picks what each computer player does: wandering, going for cheese, hooking another player, or
// dodging mines and hooks
void IThink_HLC_Manager::UpdateAI() {
    for (int i = 0; i < (int)m_players.m_size; i++) {
        GameObject* player = GetObject(m_players[i]);  // not used
        IThinkHLCPlayer* part = HLC_GetPart<IThinkHLCPlayer>(m_players[i]);
        if (part->IsPadControlled()) {
            continue;
        }
        if (part->IsOnLine()) {
            if (m_mines.m_size != 0 && part->GetLineObject()->m_kind != HLC_LINE_GOLD) {
                part->NoticeSeaMines(true);
            } else {
                part->NoticeSeaMines(false);
            }
            if (part->GetLineObject()->m_kind != HLC_LINE_GOLD) {
                for (int j = 0; j < (int)m_players.m_size; j++) {
                    if (j != i) {
                        IThinkHLCPlayer* other = HLC_GetPart<IThinkHLCPlayer>(m_players[j]);
                        if (!IsNotState(CurrentState(other->GetFSM()), "LineLoaded") &&
                            part->IsNearX(other->GetPosition())) {
                            part->ConsiderEvadingHook(other);
                            break;
                        }
                    }
                }
            }
            int mode = part->GetAIMode();
            if (mode == HLC_AI_NONE) {
                mode = part->ChooseAIMode();
            }
            if (mode == HLC_AI_WANDER) {
                SWITCH_STATE(part, "AILineWanderingDumb");
            } else if (mode == HLC_AI_CHEESE) {
                if (part->HasCheeseTarget()) {
                    if (part->GetReactionTime() <= 0.0f) {
                        SWITCH_STATE(part, "AILineCheeseMovement");
                        if (part->IsAtTargetLine()) {
                            part->GetLine()->DetachPlayer(false);
                            part->DetachFromLine();
                        }
                    }
                } else if (CountCheeseLines(this) != 0) {
                    part->SetTargetLine(GetCheeseLine(this, 0));
                    part->GetFSM().SetState("AILineCheeseReaction", true, 0.0f);
                } else {
                    SWITCH_STATE(part, "AILineWanderingPersuingCheese");
                }
            } else if (mode == HLC_AI_ATTACK) {
                if (!part->HasValidTarget()) {
                    part->SetTargetPlayer(PickTargetPlayer(part));
                }
                if (part->HasValidTarget() && part->IsReadyToStrike()) {
                    part->GetLine()->ReleaseCharged(part->GetChargeTime());
                    part->ReleaseLine();
                }
            } else if (mode == HLC_AI_EVADE_MINES) {
                SWITCH_STATE(part, "AILineEvadeSeaMines");
            } else if (mode == HLC_AI_EVADE_HOOKING) {
                SWITCH_STATE(part, "AILineEvadeHooking");
            }
        } else if (!part->CanReachSwimTarget()) {
            part->SetSwimTarget(PickSwimTarget(part));
        }
    }
}

// 0x802833E0
GameObjectHandle IThink_HLC_Manager::PickTargetPlayer(IThinkHLCPlayer* a_player) {
    Array<GameObjectHandle> players;
    for (int i = 0; i < (int)m_players.m_size; i++) {
        GameObject* player = GetObject(m_players[i]);
        IThinkHLCPlayer* other = HLC_GetPart<IThinkHLCPlayer>(m_players[i]);
        if (a_player->CanAttack(other) && !other->IsInvincible()) {
            players.AddNew() = player;
        }
    }
    int count = players.m_size;
    if (count != 0) {
        return players[rand() % count];
    }
    return GameObjectHandle();
}

// 0x80283588
GameObjectHandle IThink_HLC_Manager::PickSwimTarget(IThinkHLCPlayer* a_player) {
    Array<GameObjectHandle> lines;
    for (int i = 0; i < (int)m_lines.m_size; i++) {
        GameObject* line = GetObject(m_lines[i]);  // not used
        IThinkHLCLine* linePart = HLC_GetPart<IThinkHLCLine>(m_lines[i]);
        if (a_player->CanReachLine(linePart)) {
            lines.Add(m_lines[i]);
        }
    }
    int count = lines.m_size;
    if (count != 0) {
        return lines[rand() % count];
    }
    return GameObjectHandle();
}

// The layer the manager's lines are made in: the manager's own
static inline const char* GetLayerName(HLCManager* a_manager) {
    const char* name = a_manager->m_zones[0]->m_data->m_name;
    return name;
}

// 0x802836E0
bool IThink_HLC_Manager::CreateSafetyLine(GameObject** a_object, IThinkHLCLine** a_part) {
    HLCManager* manager = GetManagerObject();
    const char* layer = GetLayerName(manager);
    GameObject* line =
        manager->m_world->CreateObject(manager->GetRandomSafetyLineName().CStr(), 0, layer, true);
    if (line == 0) {
        return false;
    }
    if (a_object != 0) {
        *a_object = line;
    }
    if (a_part != 0) {
        *a_part = static_cast<IThinkHLCLine*>(line->m_think);
    }
    return true;
}

// 0x802837A4
IThinkHLCLine* IThink_HLC_Manager::FindCheeseLine(float a_radius, const Vector3& a_point) {
    float radiusSquared = a_radius * a_radius;
    for (int i = 0; i < (int)m_lines.m_size; i++) {
        GameObject* line = GetObject(m_lines[i]);  // not used
        IThinkHLCLine* linePart = HLC_GetPart<IThinkHLCLine>(m_lines[i]);
        const Vector3& hang = linePart->GetHangPosition();
        Vector3 toPoint(hang.x - a_point.x, hang.y - a_point.y, hang.z - a_point.z);
        if (linePart->HasCheese() && !IsOutsidePlayArea(linePart->GetHangPosition(), g_zeroVector2f) &&
            !linePart->HasPlayer() && toPoint.LengthSquared() < radiusSquared && linePart->CanAttach()) {
            return linePart;
        }
    }
    return 0;
}

// Puts a player on a line, if both can
static inline bool AttachPlayerToLine(GameObject* a_player, GameObject* a_line) {
    IThinkHLCPlayer* part = static_cast<IThinkHLCPlayer*>(a_player->m_think);
    IThinkHLCLine* linePart = static_cast<IThinkHLCLine*>(a_line->m_think);
    if (!part->CanAttach() || !linePart->CanAttach()) {
        return false;
    }
    part->AttachToLine(a_line, true, false);
    linePart->AttachPlayer(a_player, true, false);
    return true;
}

// 0x802839C0
// HLC_Manager_AttachPlayerToLine(player, line)
int gmfHLC_Manager_AttachPlayerToLine(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(2);
    GM_CHECK_USER_PARAM(GameObject*, GM_GAMEOBJECT, player, 0);
    GM_CHECK_USER_PARAM(GameObject*, GM_GAMEOBJECT, line, 1);
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    if (object == 0) {
        return GM_EXCEPTION;
    }
    if (object->m_think == 0) {
        return GM_EXCEPTION;
    }
    if (player->GetType() != GOT_HLC_PLAYER || line->GetType() != GOT_HLC_LINE) {
        return GM_EXCEPTION;
    }
    if (!AttachPlayerToLine(player, line)) {
        return GM_EXCEPTION;
    }
    return GM_OK;
}

// 0x80283B44
// HLC_Manager_RegisterSeaMine(mine, mode, lane): drops a sea mine, into the lane if mode is 1
int gmfHLC_Manager_RegisterSeaMine(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(3);
    GM_CHECK_USER_PARAM(GameObject*, GM_GAMEOBJECT, mine, 0);
    GM_CHECK_INT_PARAM(mode, 1);
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    if (object == 0) {
        return GM_EXCEPTION;
    }
    IThink_HLC_Manager* part = static_cast<IThink_HLC_Manager*>(object->m_think);
    if (part == 0) {
        return GM_EXCEPTION;
    }
    if (mode == 1) {
        GM_CHECK_INT_PARAM(lane, 2);
        part->AddMine(mine, mode, lane);
    } else {
        part->AddMine(mine, mode, -1);
    }
    return GM_OK;
}

// 0x80283FCC
// HLC_Manager_SeaMineExplosion(mine)
int gmfHLC_Manager_SeaMineExplosion(gmThread* a_thread)
{
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_USER_PARAM(GameObject*, GM_GAMEOBJECT, mine, 0);
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    if (object == 0) {
        return GM_EXCEPTION;
    }
    IThink_HLC_Manager* manager = static_cast<IThink_HLC_Manager*>(object->m_think);
    if (manager == 0) {
        return GM_EXCEPTION;
    }
    manager->SeaMineExplosion(mine);
    return GM_OK;
}

gmFunctionEntry s_HLC_ManagerLib[] = {
    {"HLC_Manager_AttachPlayerToLine", gmfHLC_Manager_AttachPlayerToLine},
    {"HLC_Manager_RegisterSeaMine", gmfHLC_Manager_RegisterSeaMine},
    {"HLC_Manager_SeaMineExplosion", gmfHLC_Manager_SeaMineExplosion},
};

// 0x8028406C
void BindHLCManagerLib(gmMachine* a_machine)
{
    a_machine->RegisterTypeLibrary(GM_GAMEOBJECT, s_HLC_ManagerLib, ARRAY_SIZE(s_HLC_ManagerLib));
}
