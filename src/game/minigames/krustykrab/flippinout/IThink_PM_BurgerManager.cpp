// Flippin' Out: The burger manager's think part: a team's two benches, where food rises, is flipped
// between the two players and burns if it's left; the bags thrown to the customers, the line of
// customers, and the manager's script functions.
// The file name is made up (the original's isn't known). The script parts of the gmf names are real,
// the other names made up.
#include "game/minigames/krustykrab/flippinout/IThink_PM_BurgerManager.h"
#include "game/minigames/krustykrab/flippinout/IThink_PM_Player.h"
#include "game/util/RenderMatrix.h"
#include "engine/objects/parts/IPfx.h"
#include "engine/world/Zone.h"
#include "engine/objects/parts/IRenderPart.h"
#include "engine/objects/GameObject.h"
#include "engine/EngineTypes.h"
#include "game/system/GameObjectType.h"
#include "engine/macros.h"
#include "gmCallScript.h"
#include "gmArrayLib.h"
#include "gmMachine.h"
#include "gmThread.h"
#include <math.h>

inline Vector3::Vector3() {}

static inline Vector3 LerpPoint(Vector3 a_from, const Vector3& a_to, float a_fraction) {
    return a_from + (a_to - a_from) * a_fraction;
}

// 0x80104D88
IThink_PM_BurgerManager::~IThink_PM_BurgerManager() {
}

// Copies a kind of food's data, turning its spin into radians
static inline void ReadFoodType(PM_FoodType* a_to, const PM_FoodType& a_from) {
    a_to->m_modelName = a_from.m_modelName;
    a_to->m_catchScore = a_from.m_catchScore;
    a_to->m_lifeTime = a_from.m_lifeTime;
    a_to->m_flashTime = a_from.m_flashTime;
    a_to->m_flashPeriod = a_from.m_flashPeriod;
    a_to->m_darkening = a_from.m_darkening;
    a_to->m_spinSpeed = 0.017453292f * a_from.m_spinSpeed;
    a_to->m_flipScore = a_from.m_flipScore;
}

// 0x80104E6C
IThink* CreateIThink_PM_BurgerManager(GameObject* a_object, ObjectData* a_data) {
    PMBurgerManagerData* data = static_cast<PMBurgerManagerData*>(a_data);
    IThink_PM_BurgerManager* manager = (IThink_PM_BurgerManager*)MemAlloc(sizeof(IThink_PM_BurgerManager), 0);
    new (manager) IThink_PM_BurgerManager;
    manager->SetOwner(a_object);
    ReadFoodType(&manager->m_foodTypes[PM_FOOD_KRABBY_PATTIE], data->m_krabbyPattie);
    ReadFoodType(&manager->m_foodTypes[PM_FOOD_CHUM_BURGER], data->m_chumBurger);
    manager->m_ashPileName = data->m_ashPileName;
    manager->m_bagNames[PM_FOOD_KRABBY_PATTIE] = data->m_bagNames[PM_FOOD_KRABBY_PATTIE];
    manager->m_bagNames[PM_FOOD_CHUM_BURGER] = data->m_bagNames[PM_FOOD_CHUM_BURGER];
    manager->m_flightTime = data->m_flightTime;
    manager->m_shuffleTime = 0.0f;
    manager->m_shuffleDuration = manager->m_flightTime;
    manager->m_arcHeight = data->m_arcHeight;
    manager->m_riseTime = data->m_riseTime;
    manager->m_riseDepth = data->m_riseDepth;
    for (int i = 0; i < ARRAY_SIZE(manager->m_posNames); i++) {
        manager->m_posNames[i] = data->m_posNames[i];
    }
    BindPMBMLib(g_scriptMachine);
    return manager;
}

// 0x801050A4
// Destroys the food in the air and on the floor, and frees itself
void IThink_PM_BurgerManager::Release() {
    unsigned int i;
    for (i = 0; i < m_passedFood.m_size; i++) {
        PM_Food* food = m_passedFood.m_data[i];
        GameObject* object = LookUpHandle(food->m_object);
        if (object != 0) {
            object->Destroy();
        }
        delete food;
    }
    m_passedFood.Clear();
    for (i = 0; i < m_droppedFood.m_size; i++) {
        PM_Food* food = m_droppedFood.m_data[i];
        GameObject* object = LookUpHandle(food->m_object);
        if (object != 0) {
            object->Destroy();
        }
        delete food;
    }
    m_droppedFood.Clear();
    for (i = 0; i < m_bags.m_size; i++) {
        PM_Food* food = m_bags.m_data[i];
        GameObject* object = LookUpHandle(food->m_object);
        if (object != 0) {
            object->Destroy();
        }
        delete food;
    }
    m_bags.Clear();
    m_customers.Clear();
    m_customerSpots.Clear();
    this->~IThink_PM_BurgerManager();
    MemFree(this);
}

// 0x8010530C
// Makes the six positions, each where its marker object is
bool IThink_PM_BurgerManager::Activate() {
    RwMatrixTag* frame = &GetOwner()->m_frame->modelling;
    m_position.x = frame->pos.x;
    m_position.y = frame->pos.y;
    m_position.z = frame->pos.z;
    for (int i = 0; i < ARRAY_SIZE(m_positions); i++) {
        PM_BenchPos* benchPos = new PM_BenchPos;
        GameObject* marker = GetOwner()->m_world->FindObject(m_posNames[i]);
        if (marker != 0) {
            benchPos->m_matrix = RenderMatrix(*RwFrameGetLTM(marker->m_frame));
        } else {
            benchPos->m_matrix.SetIdentity();
        }
        m_positions[i] = benchPos;
    }
    m_isActive = true;
    return true;
}

// 0x80105574
// Destroys the food on the benches and deletes the positions
void IThink_PM_BurgerManager::Deactivate() {
    for (int i = 0; i < ARRAY_SIZE(m_positions); i++) {
        PM_BenchPos* benchPos = m_positions[i];
        if (benchPos->m_food != 0) {
            GameObject* object = LookUpHandle(benchPos->m_food->m_object);
            if (object != 0) {
                object->Destroy();
            }
            delete benchPos->m_food;
        }
        delete benchPos;
        m_positions[i] = 0;
    }
}

// 0x80105634
void IThink_PM_BurgerManager::Update(float a_dt) {
    float scaledDt = a_dt * m_speedModifier;
    if (!m_isPaused) {
        UpdateBenches(scaledDt);
        UpdatePassedFood(scaledDt);
        UpdateBags(scaledDt);
        UpdateDroppedFood(scaledDt);
        UpdateShuffle(scaledDt);
    }
}

// 0x801056B8
void IThink_PM_BurgerManager::SetPlayer(const GameObjectHandle& a_player, int a_bench) {
    if (a_bench == 0 || a_bench == 1) {
        m_players[a_bench] = a_player;
    }
}

// 0x801056DC
String IThink_PM_BurgerManager::GetPlayerNames(int a_bench) {
    if (a_bench == 0 || a_bench == 1) {
        GameObject* player = LookUpHandle(m_players[a_bench]);
        if (player != 0) {
            return player->m_name;
        }
    }
    return String("");
}

// 0x80105760
// Looks along the bench from a random position
bool IThink_PM_BurgerManager::FindReadyFood(int a_bench, int* a_pos, int* a_type) {
    if (a_bench < 0 || a_bench > 1) {
        return false;
    }
    int first = 0;
    if (a_bench == 1) {
        first = 3;
    }
    int start = (int)RandRange(0.0f, 3.0f);
    for (int i = 0; i < 3; i++) {
        int pos = (i + start) % 3;
        if (m_positions[pos + first]->m_isReady) {
            *a_pos = pos;
            *a_type = m_positions[pos + first]->m_food->m_type;
            return true;
        }
    }
    return false;
}

// Darkens a piece of food's model to its brightness
static inline void Shade(GameObject* a_object, PM_Food* a_food) {
    IRender* model = a_object->m_render;
    if (model != 0) {
        unsigned char brightness = a_food->m_brightness;
        unsigned char rgba[4];
        rgba[0] = rgba[1] = rgba[2] = brightness;
        rgba[3] = 0xFF;
        model->SetTint(true, rgba);
    }
}

// Puts an object at a_pos, turned by a_angle about the z axis
static inline void PlaceSpun(GameObject* a_object, RenderMatrix& a_matrix, float a_angle, const Vector3& a_pos) {
    a_matrix.SetIdentity();

    float sine = sinf(a_angle);
    float cosine = cosf(a_angle);
    a_matrix.m_matrix.right.x = cosine;
    a_matrix.m_matrix.up.y = cosine;
    a_matrix.m_matrix.right.y = sine;
    a_matrix.m_matrix.up.x = -sine;
    a_matrix.m_matrix.pos.x = a_pos.x;
    a_matrix.m_matrix.pos.y = a_pos.y;
    a_matrix.m_matrix.pos.z = a_pos.z;
    SetObjectTransform(a_object, a_matrix);
}

// How far a piece of food is through its flight (0 to 1)
static inline float FlightFraction(const PM_Food* a_food) {
    return a_food->m_time / a_food->m_duration;
}

static inline void SetLerp(Vector3& a_out, const Vector3& a_from, const Vector3& a_to, float a_fraction) {
    a_out = a_from * (1.0f - a_fraction);
    a_out += a_to * a_fraction;
}

// Where a flying piece of food is: on the line from start to target, raised in an arc
static inline void GetArcPos(Vector3& a_out, const PM_Food* a_food) {
    float fraction = FlightFraction(a_food);
    SetLerp(a_out, a_food->m_start, a_food->m_target, fraction);
    float height = a_food->m_arcHeight * sinf(3.1415927f * fraction);
    a_out.y += height;
}

static inline void Spin(PM_Food* a_food, float a_dt) {
    a_food->m_angle = a_food->m_spinSpeed * a_dt + a_food->m_angle;
    if (a_food->m_angle > 6.2831855f) {
        a_food->m_angle = a_food->m_angle - 6.2831855f;
    }
}

// 0x80105880
// Passing takes a ready Krabby Patty, chum burger or ash pile off the bench; flicking takes only a
// chum burger. The script's OnFlipItem is called and the food flies off (ash is left to the script)
int IThink_PM_BurgerManager::Flip(int a_bench, int a_pos, bool a_isPass, int* a_score) {
    if (a_pos < 0 || a_pos > 2) {
        return PM_FLIP_NOT_ALLOWED;
    }
    if (a_bench < 0 || a_bench > 1) {
        return PM_FLIP_NOT_ALLOWED;
    }
    int index = a_pos;
    if (a_bench == 1) {
        index += 3;
    }
    int result;
    if (m_positions[index]->m_isReady) {
        PM_Food* food = m_positions[index]->m_food;
        if (a_isPass || food->m_type == PM_FOOD_CHUM_BURGER) {
            if (a_isPass) {
                result = PM_FLIP_PASSED;
                if (food->m_type == PM_FOOD_KRABBY_PATTIE) {
                    *a_score = m_foodTypes[food->m_type].m_flipScore;
                }
            } else {
                result = PM_FLIP_FLICKED;
                if (food->m_type == PM_FOOD_CHUM_BURGER) {
                    *a_score = m_foodTypes[food->m_type].m_flipScore;
                }
            }
            m_positions[index]->m_isFree = true;
            m_positions[index]->m_isReady = false;
            m_positions[index]->m_food = 0;
            if (food != 0) {
                GameObject* owner = GetOwner();
                IScript* script = owner->m_script;
                if (script != 0 &&
                    gmCallScript::BeginObject("OnFlipItem", &script->m_table, script->GetUserObject(), true)) {
                    gmCallScript::Thread()->m_user = (int)owner;
                    GameObject* object = LookUpHandle(food->m_object);
                    if (object != 0) {
                        gmCallScript::AddParamString(object->m_name.m_chars);
                    } else {
                        gmCallScript::AddParamString("");
                    }
                    gmCallScript::AddParamInt(food->m_type);
                    gmCallScript::End();
                }
                if (food->m_type == PM_FOOD_ASH) {
                    delete food;
                } else {
                    bool isFlicked = false;
                    if (food->m_type == PM_FOOD_CHUM_BURGER && !a_isPass) {
                        isFlicked = true;
                    }
                    GameObject* object = LookUpHandle(food->m_object);
                    RwMatrixTag* frame = &object->m_frame->modelling;
                    food->m_start.x = frame->pos.x;
                    food->m_start.y = frame->pos.y;
                    food->m_start.z = frame->pos.z;
                    object->m_render->Enable(true);
                    food->m_time = 0.0f;
                    food->m_angle = 0.0f;
                    food->m_spinSpeed = m_foodTypes[food->m_type].m_spinSpeed;
                    if ((a_bench == 0 && !isFlicked) || (a_bench == 1 && isFlicked)) {
                        food->m_spinSpeed *= -1.0f;
                    }
                    if (isFlicked) {
                        food->m_catcher = 0;
                        // away from the partner: an end of the other bench, mirrored through the start
                        if (a_bench == 1) {
                            food->m_target = m_positions[0]->m_matrix.m_matrix.pos;
                        } else {
                            food->m_target = m_positions[5]->m_matrix.m_matrix.pos;
                        }
                        food->m_target -= food->m_start;
                        food->m_target *= -1.0f;
                        food->m_target += food->m_start;
                    } else {
                        food->m_catcher = GetPartner(a_bench);
                        IThink_PM_Player* catcher = 0;
                        GameObject* catcherObject = LookUpHandle(food->m_catcher);
                        if (catcherObject != 0 && catcherObject->GetType() == GOT_PM_PLAYER) {
                            catcher = static_cast<IThink_PM_Player*>(catcherObject->m_think);
                            food->m_target = catcher->GetCatchPos(a_pos);
                            if (food->m_type == PM_FOOD_CHUM_BURGER) {
                                catcher->QueueMove(food->m_benchPos, true);
                            } else {
                                catcher->QueueMove(food->m_benchPos, false);
                            }
                        }
                    }
                    m_passedFood.Add(food);
                }
            }
        } else {
            result = PM_FLIP_NOT_ALLOWED;
        }
    } else if (a_isPass) {
        result = PM_FLIP_NOTHING_TO_PASS;
    } else {
        result = PM_FLIP_NOTHING_TO_FLICK;
    }
    return result;
}

// 0x80105F8C
// Puts a new Krabby Patty or chum burger on a free position, below the bench so that it rises
bool IThink_PM_BurgerManager::AddFoodItem(int a_type, int a_bench, int a_pos) {
    bool isAdded = false;
    if (a_pos < 0 || a_pos > 2) {
        return false;
    }
    if (a_bench < 0 || a_bench > 1) {
        return false;
    }
    if (a_type != PM_FOOD_CHUM_BURGER) {
        a_type = PM_FOOD_KRABBY_PATTIE;
    }
    int index = a_pos;
    if (a_bench == 1) {
        index = a_pos + 3;
    }
    if (m_positions[index]->m_isFree) {
        GameObject* object = GetOwner()->m_world->CreateObject(m_foodTypes[a_type].m_modelName, 0,
                                                               GetOwner()->m_zones[0]->m_data->m_name, true);
        if (object != 0) {
            RenderMatrix matrix = m_positions[index]->m_matrix;
            Vector3 pos = matrix.m_matrix.pos;
            pos.y -= m_riseDepth;
            matrix.SetPosition(pos);
            RwFrameTransform(object->m_frame, &matrix.m_matrix, 0);
            PM_Food* food = new PM_Food;
            isAdded = true;
            food->m_object = object->m_handle;
            food->m_type = a_type;
            food->m_benchPos = a_pos;
            food->m_duration = m_flightTime;
            food->m_arcHeight = m_arcHeight;
            food->m_time = 0.0f;
            m_positions[index]->m_food = food;
            m_positions[index]->m_isFree = false;
            m_positions[index]->m_isReady = false;
        }
    }
    return isAdded;
}

// 0x801061EC
// The first position's if there's no such one
RenderMatrix IThink_PM_BurgerManager::GetPosMatrix(int a_bench, int a_pos) {
    if (a_pos < 0 || a_pos > 2) {
        a_pos = 0;
    }
    if (a_bench < 0 || a_bench > 1) {
        a_bench = 0;
    }
    if (a_bench == 1) {
        a_pos += 3;
    }
    return m_positions[a_pos]->m_matrix;
}

// 0x801062B0
GameObjectHandle IThink_PM_BurgerManager::GetPartner(int a_bench) {
    if (a_bench == 0) {
        return m_players[1];
    }
    return m_players[0];
}

// Passes food over without a player (a chum burger springing by itself scores nothing)
static inline void PassByItself(IThink_PM_BurgerManager* a_manager, int a_bench, int a_pos) {
    int score = 0;
    a_manager->Flip(a_bench, a_pos, true, &score);
}

// 0x801062D0
// New food rises out of the bench. Once up it darkens and flashes, and when its time is over a chum
// burger springs to the partner and a Krabby Patty burns to an ash pile
void IThink_PM_BurgerManager::UpdateBenches(float a_dt) {
    for (int i = 0; i < ARRAY_SIZE(m_positions); i++) {
        PM_BenchPos* benchPos = m_positions[i];
        if (benchPos->m_isFree) {
            continue;
        }
        PM_Food* food = benchPos->m_food;
        if (food->m_type == PM_FOOD_ASH) {
            continue;
        }
        food->m_time += a_dt;
        GameObject* object = LookUpHandle(food->m_object);
        if (object != 0 && m_foodTypes[food->m_type].m_darkening > 0.01f) {
            Shade(object, food);
        }
        if (m_positions[i]->m_isReady) {
            if (m_foodTypes[food->m_type].m_lifeTime > 0.0f) {
                // darkens over half a second, halfway through its time
                if (m_foodTypes[food->m_type].m_darkening > 0.01f) {
                    float lifeFraction = food->m_time / m_foodTypes[food->m_type].m_lifeTime;
                    lifeFraction = Clamp(lifeFraction, 0.0f, 1.0f);
                    if (lifeFraction > 0.5f) {
                        float fraction = (food->m_time - m_foodTypes[food->m_type].m_lifeTime / 2.0f) / 0.5f;
                        fraction = Clamp(fraction, 0.0f, 1.0f);
                        fraction *= m_foodTypes[food->m_type].m_darkening;
                        food->m_brightness = (int)(255.0f * (1.0f - fraction));
                    }
                }
                if (m_foodTypes[food->m_type].m_flashTime > 0.0f &&
                    (m_foodTypes[food->m_type].m_lifeTime - food->m_time) < m_foodTypes[food->m_type].m_flashTime) {
                    IRender* model = object->m_render;
                    if ((float)fmod(food->m_time, m_foodTypes[food->m_type].m_flashPeriod) >
                        0.5f * m_foodTypes[food->m_type].m_flashPeriod) {
                        model->Enable(false);
                    } else {
                        model->Enable(true);
                    }
                }
                if (food->m_time > m_foodTypes[food->m_type].m_lifeTime) {
                    int bench = i / 3;
                    int pos = i % 3;
                    if (food->m_type == PM_FOOD_CHUM_BURGER) {
                        PassByItself(this, bench, pos);
                        GameObject* owner = GetOwner();
                        IScript* script = owner->m_script;
                        if (script != 0 &&
                            gmCallScript::BeginObject("OnSpring", &script->m_table, script->GetUserObject(), true)) {
                            gmCallScript::Thread()->m_user = (int)owner;
                            gmCallScript::AddParamInt(bench);
                            gmCallScript::AddParamString(object->m_name.m_chars);
                            gmCallScript::End();
                        }
                    } else {
                        food->m_type = PM_FOOD_ASH;
                        GameObject* pattie = LookUpHandle(food->m_object);
                        pattie->Destroy();
                        GameObject* ash = GetOwner()->m_world->CreateObject(
                            m_ashPileName, 0, GetOwner()->m_zones[0]->m_data->m_name, true);
                        if (ash != 0) {
                            food->m_object = ash->m_handle;
                            SetObjectTransform(ash, m_positions[i]->m_matrix);
                        }
                        GameObject* owner = GetOwner();
                        IScript* script = owner->m_script;
                        if (script != 0 && gmCallScript::BeginObject("OnBurnKrabbyPattie", &script->m_table,
                                                                     script->GetUserObject(), true)) {
                            gmCallScript::Thread()->m_user = (int)owner;
                            gmCallScript::AddParamInt(bench);
                            gmCallScript::AddParamInt(pos);
                            if (ash != 0) {
                                gmCallScript::AddParamString(ash->m_name.m_chars);
                            } else {
                                gmCallScript::AddParamString("");
                            }
                            gmCallScript::End();
                        }
                    }
                }
            }
        } else {
            if (object != 0) {
                RenderMatrix matrix = GetRenderMatrix(object);
                Vector3 pos = matrix.m_matrix.pos;
                float speed = m_riseDepth / m_riseTime;
                pos.y += speed * a_dt;
                matrix.SetPosition(pos);
                RwFrameTransform(object->m_frame, &matrix.m_matrix, 0);
            }
            if (food->m_time > m_riseTime) {
                food->m_time = 0.0f;
                m_positions[i]->m_isReady = true;
                SetObjectTransform(object, m_positions[i]->m_matrix);
            }
        }
    }
}

// 0x80106CF0
// The partner catches passed food (it then goes into a bag thrown to the customers) or lets it drop
void IThink_PM_BurgerManager::UpdatePassedFood(float a_dt) {
    for (int i = 0; i < (int)m_passedFood.m_size; i++) {
        PM_Food* food = m_passedFood[i];
        GameObject* object = LookUpHandle(food->m_object);
        bool isDropped = false;
        food->m_time += a_dt;
        if (object != 0) {
            if (m_foodTypes[food->m_type].m_darkening > 0.01f) {
                Shade(object, food);
            }
            RenderMatrix matrix = GetRenderMatrix(object);
            Vector3 pos;
            GetArcPos(pos, food);
            Spin(food, a_dt);
            PlaceSpun(object, matrix, food->m_angle, pos);
            if (!food->m_isCaught) {
                GameObject* catcherObject = LookUpHandle(food->m_catcher);
                if (catcherObject != 0) {
                    if (catcherObject->GetType() == GOT_PM_PLAYER) {
                        IThink_PM_Player* catcher = static_cast<IThink_PM_Player*>(catcherObject->m_think);
                        int catchResult = catcher->CheckCatch(&pos, food->m_type);
                        if (catchResult == PM_CATCH_CAUGHT) {
                            food->m_isCaught = true;
                            int score = m_foodTypes[food->m_type].m_catchScore;
                            // half for a darkened Krabby Patty
                            if (food->m_type == PM_FOOD_KRABBY_PATTIE && food->m_brightness < 0xFA) {
                                score /= 2;
                            }
                            catcher->Catch(score, food->m_type);
                            m_passedFood.RemoveAt(i);
                            GameObject* owner = GetOwner();
                            IScript* script = owner->m_script;
                            if (script != 0 && gmCallScript::BeginObject("OnCatchFood", &script->m_table,
                                                                         script->GetUserObject(), true)) {
                                gmCallScript::Thread()->m_user = (int)owner;
                                gmCallScript::AddParamUser(object->GetOrCreateScript()->GetUserObject());
                                gmCallScript::AddParamInt(food->m_type);
                                gmCallScript::End();
                            }
                            GameObject* bag = GetOwner()->m_world->CreateObject(
                                m_bagNames[food->m_type], 0, GetOwner()->m_zones[0]->m_data->m_name, true);
                            if (bag != 0) {
                                food->m_object = bag->m_handle;
                            }
                            food->m_velocity.z = 0.0f;
                            food->m_velocity.y = 0.0f;
                            food->m_velocity.x = 0.0f;
                            food->m_time = 0.0f;
                            food->m_catcher = 0;
                            food->m_benchPos = 0;
                            food->m_isCaught = false;
                            food->m_brightness = 0xFF;
                            food->m_start.x = pos.x;
                            food->m_start.y = pos.y;
                            food->m_start.z = pos.z;
                            food->m_target.x = m_position.x;
                            food->m_target.y = m_position.y;
                            food->m_target.z = m_position.z;
                            food->m_arcHeight *= 2.0f;
                            m_bags.Add(food);
                            i--;
                            continue;
                        } else if (catchResult == PM_CATCH_IN_REACH) {
                            // not under it: aim lower, so that it falls past
                            food->m_target.y -= a_dt * (food->m_arcHeight / (food->m_duration / 2.0f));
                        } else if (catchResult == PM_CATCH_DROPPED) {
                            isDropped = true;
                        }
                    }
                } else if (food->m_time > food->m_duration) {
                    isDropped = true;
                }
            }
        }
        if (isDropped) {
            m_passedFood.RemoveAt(i);
            m_droppedFood.Add(food);
            i--;
            food->m_velocity.z = 0.0f;
            food->m_velocity.y = 0.0f;
            food->m_velocity.x = 0.0f;
            food->m_velocity.y = -food->m_arcHeight / (food->m_duration / 2.0f);
        }
    }
}

// 0x80107578
// The customer at the front catches each bag that arrives
void IThink_PM_BurgerManager::UpdateBags(float a_dt) {
    for (int i = 0; i < (int)m_bags.m_size; i++) {
        PM_Food* const food = ElementAt(m_bags, i);
        GameObject* object = LookUpHandle(food->m_object);
        food->m_time += a_dt;
        if (object != 0) {
            RenderMatrix matrix = GetRenderMatrix(object);
            Vector3 pos;
            GetArcPos(pos, food);
            Spin(food, a_dt);
            PlaceSpun(object, matrix, food->m_angle, pos);
            if (food->m_time > food->m_duration) {
                // they all take as long, so this is the oldest one
                m_bags.EraseOrdered(0);
                StartShuffle();
                GameObject* owner = GetOwner();
                IScript* script = owner->m_script;
                if (script != 0 &&
                    gmCallScript::BeginObject("OnCustomerCatch", &script->m_table, script->GetUserObject(), true)) {
                    gmCallScript::Thread()->m_user = (int)owner;
                    gmCallScript::AddParamUser(object->GetOrCreateScript()->GetUserObject());
                    GameObject* customer = LookUpHandle(m_customers.m_data[m_servedCustomer]);
                    if (customer != 0) {
                        gmCallScript::AddParamUser(customer->GetOrCreateScript()->GetUserObject());
                    }
                    gmCallScript::AddParamInt(food->m_type);
                    gmCallScript::End();
                }
                delete food;
                i--;
            }
        }
    }
}

// 0x80107BBC
// Dropped food falls for ten seconds and is destroyed
void IThink_PM_BurgerManager::UpdateDroppedFood(float a_dt) {
    for (int i = 0; i < (int)m_droppedFood.m_size; i++) {
        PM_Food* const food = ElementAt(m_droppedFood, i);
        GameObject* object = LookUpHandle(food->m_object);
        food->m_velocity.y = food->m_velocity.y + -10.0f * a_dt;
        food->m_time += a_dt;
        if (object != 0) {
            if (m_foodTypes[food->m_type].m_darkening > 0.01f) {
                Shade(object, food);
            }
            RenderMatrix matrix = GetRenderMatrix(object);
            Vector3 pos = matrix.m_matrix.pos;
            pos += food->m_velocity * a_dt;
            Spin(food, a_dt);
            PlaceSpun(object, matrix, food->m_angle, pos);
            if (food->m_time > 10.0f) {
                m_droppedFood.RemoveAt(i);
                if (object != 0) {
                    object->Destroy();
                }
                delete food;
                i--;
            }
        }
    }
}

// 0x80107F28
// The line moves up in the time until the next bag arrives (it stays if that's 0.2 s or less). A
// move still going is finished first
void IThink_PM_BurgerManager::StartShuffle() {
    if (m_bags.m_size == 0) {
        m_shuffleDuration = m_flightTime;
    } else {
        PM_Food* next = m_bags.m_data[0];
        m_shuffleDuration = next->m_duration - next->m_time;
    }
    if (m_isShuffling) {
        FinishShuffle();
        m_isShuffling = false;
    }
    if (m_shuffleDuration > 0.2f) {
        m_shuffleTime = 0.0f;
        m_isShuffling = true;
    }
}

// 0x80107FBC
// Eases each customer to the next spot (the one on the last spot waits for FinishShuffle)
void IThink_PM_BurgerManager::UpdateShuffle(float a_dt) {
    if (m_isShuffling) {
        m_shuffleTime += a_dt;
        RenderMatrix matrix;
        float fraction = Clamp(m_shuffleTime / m_shuffleDuration, 0.0f, 1.0f);
        float eased = (1.0f - (float)cos(3.1415927f * fraction)) / 2.0f;
        for (unsigned int i = 0; i < m_customers.m_size; i++) {
            GameObject* customer = LookUpHandle(m_customers.m_data[i]);
            if (customer != 0) {
                matrix = GetRenderMatrix(customer);
                unsigned int spot = (i + m_queueShift) % m_customerSpots.m_size;
                if (spot != m_customers.m_size - 1) {
                    Vector3 pos = LerpPoint(m_customerSpots.m_data[spot], m_customerSpots.m_data[spot + 1], eased);
                    matrix.m_matrix.pos.x = pos.x;
                    matrix.m_matrix.pos.y = pos.y;
                    matrix.m_matrix.pos.z = pos.z;
                    SetObjectTransform(customer, matrix);
                }
            }
        }
        if (m_shuffleTime > m_shuffleDuration) {
            m_isShuffling = false;
            FinishShuffle();
        }
    }
}

// 0x80108240
// Puts every customer on the next spot
void IThink_PM_BurgerManager::FinishShuffle() {
    // with no customers the remainder below divides by zero
#if AVOID_UB
    if (m_customers.m_size == 0) {
        return;
    }
#endif
    m_servedCustomer--;
    if (m_servedCustomer < 0) {
        m_servedCustomer = m_customers.m_size - 1;
    }
    m_queueShift++;
    m_queueShift = m_queueShift % (int)m_customers.m_size;
    RenderMatrix matrix;
    for (unsigned int i = 0; i < m_customers.m_size; i++) {
        GameObject* customer = LookUpHandle(m_customers.m_data[i]);
        if (customer != 0) {
            matrix = GetRenderMatrix(customer);
            Vector3* spot = &m_customerSpots.m_data[(i + m_queueShift) % m_customerSpots.m_size];
            matrix.m_matrix.pos.x = spot->x;
            matrix.m_matrix.pos.y = spot->y;
            matrix.m_matrix.pos.z = spot->z;
            SetObjectTransform(customer, matrix);
        }
    }
}

static inline IThink_PM_BurgerManager* ManagerOf(GameObject* a_object) {
    if (a_object == 0) {
        return 0;
    }
    if (a_object->GetType() != GOT_PM_BURGER_MANAGER) {
        return 0;
    }
    return static_cast<IThink_PM_BurgerManager*>(a_object->m_think);
}

// The burger manager a script function is called on (NULL if it isn't one)
static IThink_PM_BurgerManager* ThisManager(gmThread* a_thread) {
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    if (object == 0) {
        return 0;
    }
    if (object->GetType() != GOT_PM_BURGER_MANAGER) {
        return 0;
    }
    return static_cast<IThink_PM_BurgerManager*>(object->m_think);
}

// 0x80108418
// PM_BM_IsBenchFree(bench, pos)
int gmfPM_BM_IsBenchFree(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(2);
    IThink_PM_BurgerManager* manager = ThisManager(a_thread);
    if (manager == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_INT_PARAM(bench, 0);
    GM_CHECK_INT_PARAM(pos, 1);
    a_thread->PushInt(manager->IsPosFree(bench, pos));
    return GM_OK;
}

// 0x8010857C
// PM_BM_AddFoodItem(type, bench, pos): whether the food was put there
int gmfPM_BM_AddFoodItem(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(3);
    IThink_PM_BurgerManager* manager = ThisManager(a_thread);
    if (manager == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_INT_PARAM(type, 0);
    GM_CHECK_INT_PARAM(bench, 1);
    GM_CHECK_INT_PARAM(pos, 2);
    bool isAdded = manager->AddFoodItem(type, bench, pos);
    a_thread->PushInt(isAdded);
    return GM_OK;
}

// 0x801086B8
// PM_BM_SetSpeedModifier(speed)
int gmfPM_BM_SetSpeedModifier(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    IThink_PM_BurgerManager* manager = ThisManager(a_thread);
    if (manager == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_FLOAT_PARAM(speed, 0);
    manager->m_speedModifier = speed;
    return GM_OK;
}

// The two players' scores together (-1 if either is missing)
static inline int TeamScore(IThink_PM_BurgerManager* a_manager) {
    GameObject* firstObject = LookUpHandle(a_manager->m_players[0]);
    GameObject* secondObject = LookUpHandle(a_manager->m_players[1]);
    if (firstObject != 0 && secondObject != 0) {
        IThink_PM_Player* first = 0;
        IThink_PM_Player* second = 0;
        if (firstObject->GetType() == GOT_PM_PLAYER) {
            first = static_cast<IThink_PM_Player*>(firstObject->m_think);
        }
        if (secondObject->GetType() == GOT_PM_PLAYER) {
            second = static_cast<IThink_PM_Player*>(secondObject->m_think);
        }
        if (first != 0 && second != 0) {
            return first->m_score + second->m_score;
        }
    }
    return -1;
}

// 0x801087C8
// PM_BM_GetScore(): the team's score
int gmfPM_BM_GetScore(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    IThink_PM_BurgerManager* manager = ManagerOf(object);
    if (manager == 0) {
        return GM_EXCEPTION;
    }
    a_thread->PushInt(TeamScore(manager));
    return GM_OK;
}

// 0x80108970
// PM_BM_Pause()
int gmfPM_BM_Pause(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    IThink_PM_BurgerManager* manager = ThisManager(a_thread);
    if (manager == 0) {
        return GM_EXCEPTION;
    }
    manager->m_isPaused = true;
    return GM_OK;
}

// 0x80108A18
// PM_BM_Unpause()
int gmfPM_BM_Unpause(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    IThink_PM_BurgerManager* manager = ThisManager(a_thread);
    if (manager == 0) {
        return GM_EXCEPTION;
    }
    manager->m_isPaused = false;
    return GM_OK;
}

// 0x80108AC0
// PM_BM_GetPlayerNames(): an array of the two players' object names
int gmfPM_BM_GetPlayerNames(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    IThink_PM_BurgerManager* manager = ThisManager(a_thread);
    if (manager == 0) {
        return GM_EXCEPTION;
    }
    gmUserArray* names = gmUserArray_Create(a_thread->GetMachine(), 2);
    a_thread->PushNewUser(names, GM_ARRAY);
    names->SetAt(0, gmVariable(a_thread->GetMachine()->AllocStringObject(manager->GetPlayerNames(0).m_chars)));
    names->SetAt(1, gmVariable(a_thread->GetMachine()->AllocStringObject(manager->GetPlayerNames(1).m_chars)));
    return GM_OK;
}

// 0x80108C60
// PM_BM_RegisterCustomer(name, isServed): adds a customer to the line; the one with isServed 1 is at
// the front, and gets the first bag
int gmfPM_BM_RegisterCustomer(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(2);
    IThink_PM_BurgerManager* manager = ThisManager(a_thread);
    if (manager == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_STRING_PARAM(name, 0);
    GM_CHECK_INT_PARAM(isServed, 1);
    GameObject* customer = manager->GetOwner()->m_world->FindObject(name);
    if (customer != 0) {
        manager->m_customers.Add(customer->m_handle);
        RwMatrixTag* frame = &customer->m_frame->modelling;
        Vector3 spot(frame->pos);
        manager->m_customerSpots.Add(spot);
        if (isServed == 1) {
            manager->m_servedCustomer = manager->m_customers.m_size - 1;
        }
    }
    return GM_OK;
}

// 0x80108E40
// PM_BM_ClearBench(bench, pos): frees a taken position (the script destroys the food's object)
int gmfPM_BM_ClearBench(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(2);
    IThink_PM_BurgerManager* manager = ThisManager(a_thread);
    if (manager == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_INT_PARAM(bench, 0);
    GM_CHECK_INT_PARAM(pos, 1);
    manager->ClearPos(bench, pos);
    return GM_OK;
}

gmFunctionEntry s_PM_BMLib[] = {
    {"PM_BM_IsBenchFree", gmfPM_BM_IsBenchFree},
    {"PM_BM_AddFoodItem", gmfPM_BM_AddFoodItem},
    {"PM_BM_SetSpeedModifier", gmfPM_BM_SetSpeedModifier},
    {"PM_BM_GetScore", gmfPM_BM_GetScore},
    {"PM_BM_Pause", gmfPM_BM_Pause},
    {"PM_BM_Unpause", gmfPM_BM_Unpause},
    {"PM_BM_GetPlayerNames", gmfPM_BM_GetPlayerNames},
    {"PM_BM_RegisterCustomer", gmfPM_BM_RegisterCustomer},
    {"PM_BM_ClearBench", gmfPM_BM_ClearBench},
};

// 0x80108F98
void BindPMBMLib(gmMachine* a_machine) {
    a_machine->RegisterTypeLibrary(GM_GAMEOBJECT, s_PM_BMLib, ARRAY_SIZE(s_PM_BMLib));
}
