#ifndef GAME_ITHINK_PM_BURGERMANAGER_H
#define GAME_ITHINK_PM_BURGERMANAGER_H

#include "engine/objects/GameObject.h"
#include "game/util/RenderMatrix.h"

// Flippin' Out: The burger manager's think part (IThink_PM_BurgerManager.cpp): one team's two benches,
// the food on them and in the air, the customers, and the manager's script functions.
// The file name is made up (the original's isn't known). The script parts of the gmf names are real,
// the other names made up; unknown things keep their address names.

class gmThread;
class gmMachine;

// The kinds of food
enum {
    PM_FOOD_KRABBY_PATTIE,
    PM_FOOD_CHUM_BURGER,
    PM_FOOD_ASH  // a burnt Krabby Patty
};

// What IThink_PM_BurgerManager::Flip did
enum {
    PM_FLIP_PASSED,           // flipped over to the partner
    PM_FLIP_NOTHING_TO_PASS,
    PM_FLIP_FLICKED,          // a chum burger flicked away
    PM_FLIP_NOTHING_TO_FLICK,
    PM_FLIP_NOT_ALLOWED
};

// A kind of food that's cooked
struct PM_FoodType {
    /* 0x00 */ const char* m_modelName;  // the object it's made from
    /* 0x04 */ int m_catchScore;         // for catching it
    /* 0x08 */ float m_lifeTime;         // on the bench, before it burns or springs over
    /* 0x0C */ float m_flashTime;        // it flashes this long before that
    /* 0x10 */ float m_flashPeriod;
    /* 0x14 */ float m_darkening;        // how much darker it gets halfway through (0 to 1)
    /* 0x18 */ float m_spinSpeed;        // in degrees per second in the data, radians once read
    /* 0x1C */ int m_flipScore;          // for flipping it off the bench
};

struct PMBurgerManagerData : public ObjectData {
    /* 0x60 */ PartData* m_scriptData;
    /* 0x64 */ PM_FoodType m_krabbyPattie;
    /* 0x84 */ PM_FoodType m_chumBurger;
    /* 0xA4 */ const char* m_ashPileName;
    /* 0xA8 */ const char* m_bagNames[2];  // a caught Krabby Patty's and chum burger's
    /* 0xB0 */ float m_flightTime;
    /* 0xB4 */ float m_arcHeight;
    /* 0xB8 */ float m_riseTime;           // how food comes up out of the bench
    /* 0xBC */ float m_riseDepth;
    /* 0xC0 */ const char* m_posNames[6];  // the objects marking the benches' positions
};

// A position on a bench
struct PM_BenchPos {
    PM_BenchPos() {
        m_isFree = true;
        m_isReady = false;
        m_matrix.SetIdentity();
        m_food = 0;
    }
    /* 0x00 */ bool m_isFree;
    /* 0x01 */ bool m_isReady;  // the food has risen and can be flipped
    /* 0x10 */ RenderMatrix m_matrix;
    /* 0x50 */ struct PM_Food* m_food;
};

// A piece of food
struct PM_Food {
    PM_Food() {
        m_object = 0;
        m_velocity.x = 0.0f;
        m_velocity.y = 0.0f;
        m_velocity.z = 0.0f;
        m_time = 0.0f;
        m_angle = 0.0f;
        m_spinSpeed = 1.0f;
        m_catcher = 0;
        m_benchPos = 0;
        m_isCaught = false;
        m_type = PM_FOOD_KRABBY_PATTIE;
        m_duration = 1.0f;
        m_arcHeight = 1.0f;
        m_brightness = 0xFF;
    }
    /* 0x00 */ GameObjectHandle m_object;
    /* 0x04 */ Vector3 m_start;              // of its flight
    /* 0x10 */ Vector3 m_target;
    /* 0x1C */ Vector3 m_velocity;           // once it's been dropped
    /* 0x28 */ float m_time;                 // in its current stage
    /* 0x2C */ float m_duration;             // of its flight
    /* 0x30 */ float m_arcHeight;
    /* 0x34 */ float m_angle;                // how far it has spun
    /* 0x38 */ float m_spinSpeed;
    /* 0x3C */ GameObjectHandle m_catcher;   // 0 if it was flicked away
    /* 0x40 */ int m_benchPos;               // where it was flipped from
    /* 0x44 */ bool m_isCaught;
    /* 0x48 */ int m_type;                   // PM_FOOD_...
    /* 0x4C */ int m_brightness;             // 0xFF fresh, lower as it darkens
};

// One team's think part (made by CreateIThink_PM_BurgerManager). It has two benches, one per player, of
// three positions each
class IThink_PM_BurgerManager : public IThink {
public:
    IThink_PM_BurgerManager() : IThink(0, UPDATE_IN_SHOWN_ZONE, 0) {
        m_speedModifier = 1.0f;
        m_isActive = false;
        m_isPaused = false;
        m_servedCustomer = 0;
        m_queueShift = 0;
        m_isShuffling = false;
    }
    virtual ~IThink_PM_BurgerManager();
    virtual void Release();
    virtual bool Activate();
    virtual void Deactivate();
    virtual void Update(float a_dt);

    bool IsPosFree(int a_bench, int a_pos) {
        if (a_pos < 0 || a_pos > 2) {
            return false;
        }
        if (a_bench < 0 || a_bench > 1) {
            return false;
        }
        if (a_bench == 1) {
            a_pos += 3;
        }
        return m_positions[a_pos]->m_isFree;
    }
    // Deletes the food on a position that's taken (not its object) and frees the position
    void ClearPos(int a_bench, int a_pos) {
        if (a_pos < 0 || a_pos > 2) {
            return;
        }
        if (a_bench < 0 || a_bench > 1) {
            return;
        }
        if (a_bench == 1) {
            a_pos += 3;
        }
        if (!m_positions[a_pos]->m_isFree) {
            m_positions[a_pos]->m_isFree = true;
            m_positions[a_pos]->m_isReady = false;
            delete m_positions[a_pos]->m_food;
            m_positions[a_pos]->m_food = 0;
        }
    }
    void SetPlayer(const GameObjectHandle& a_player, int a_bench);
    String GetPlayerNames(int a_bench);  // one bench's player's object name ("" if none)
    // Finds food that's ready on a bench: its position and kind (PM_FOOD_...)
    bool FindReadyFood(int a_bench, int* a_pos, int* a_type);
    // A player flips the food at a position, to the partner (a_isPass) or away (chum burgers only).
    // Returns PM_FLIP_...; a_score gets the points, if any
    int Flip(int a_bench, int a_pos, bool a_isPass, int* a_score);
    bool AddFoodItem(int a_type, int a_bench, int a_pos);
    RenderMatrix GetPosMatrix(int a_bench, int a_pos);
    GameObjectHandle GetPartner(int a_bench);  // the other bench's player

    void UpdateBenches(float a_dt);      // the food rising, cooking and burning
    void UpdatePassedFood(float a_dt);   // flying between the players
    void UpdateBags(float a_dt);         // flying to the customers
    void UpdateDroppedFood(float a_dt);  // falling
    // The customers move up one spot
    void StartShuffle();
    void UpdateShuffle(float a_dt);
    void FinishShuffle();

    /* 0x28 */ bool m_isActive;
    /* 0x29 */ bool m_isPaused;
    /* 0x2C */ GameObjectHandle m_players[2];  // one per bench
    /* 0x34 */ PM_FoodType m_foodTypes[2];     // Krabby Patty and chum burger
    /* 0x74 */ const char* m_ashPileName;
    /* 0x78 */ const char* m_bagNames[2];
    /* 0x80 */ Array<PM_Food*> m_passedFood;
    /* 0x90 */ Array<PM_Food*> m_droppedFood;
    /* 0xA0 */ Array<PM_Food*> m_bags;          // oldest first
    /* 0xB0 */ PM_BenchPos* m_positions[6];     // bench 0's three, then bench 1's
    /* 0xC8 */ float m_speedModifier;           // scales the time step
    /* 0xCC */ float m_flightTime;
    /* 0xD0 */ float m_arcHeight;
    /* 0xD4 */ float m_riseTime;
    /* 0xD8 */ float m_riseDepth;
    /* 0xDC */ const char* m_posNames[6];
    /* 0xF4 */ Vector3 m_position;              // the object's, where the bags fly
    /* 0x100 */ Array<GameObjectHandle> m_customers;
    /* 0x110 */ Array<Vector3> m_customerSpots;  // where each was to start with
    /* 0x120 */ int m_servedCustomer;            // the customer the next bag is for
    /* 0x124 */ int m_queueShift;                // how many spots the customers have moved up
    /* 0x128 */ float m_shuffleTime;
    /* 0x12C */ float m_shuffleDuration;
    /* 0x130 */ bool m_isShuffling;
};

IThink* CreateIThink_PM_BurgerManager(GameObject* a_object, ObjectData* a_data);

// Registers the burger manager's script functions
void BindPMBMLib(gmMachine* a_machine);

// Named after their script functions (real); the gmf prefix is made up
int gmfPM_BM_IsBenchFree(gmThread* a_thread);
int gmfPM_BM_AddFoodItem(gmThread* a_thread);
int gmfPM_BM_SetSpeedModifier(gmThread* a_thread);

#endif
