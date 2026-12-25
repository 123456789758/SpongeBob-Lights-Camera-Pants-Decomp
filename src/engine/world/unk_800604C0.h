#ifndef ENGINE_UNK_800604C0_H
#define ENGINE_UNK_800604C0_H

#include "engine/objects/unk_80021BB0.h"
#include "engine/memory/unk_8009597C.h"
#include "engine/world/unk_800630F4.h"

// The rest of the world (unk_80061BC0.cpp), the level being played and the systems it runs, and the
// waypoints things find their way along. Placeholder names throughout.

// A sector of waypoints: whether it's used, how many waypoints and the first
struct Struct_80062440_Sector {
    bool unk0;
    unsigned short unk2;
    unsigned short unk4;
};

// A waypoint: where it is, the room it's in, and its links (how many, and the first)
struct Struct_80062440_Point {
    float unk0;
    float unk4;
    float unk8;
    const char* unkC;
    unsigned short unk10;
    unsigned short unk12;
};

// A named waypoint (its sector and its index in it)
struct Struct_80062440_Name {
    const char* unk0;
    unsigned short unk4;
    unsigned short unk6;
};

// What the search knows of a waypoint: whether it can be used, its room, where it was reached from,
// whether it's open (1) or closed (2), and the costs (total, so far, and the guess to the end)
struct Struct_80062440_Info {
    bool unk0;
    Struct_8006E550* unk4;
    unsigned short unk8;
    unsigned short unkA;
    float unkC;
    float unk10;
    float unk14;
};

// The waypoints' data (a chunk of type 0xA0008)
struct Struct_80062440_Data {
    unsigned int unk0;
    void* unk4;
    unsigned short unk8;
    unsigned short unkA;
    unsigned short unkC;
    Struct_80062440_Sector* unk10;
    Struct_80062440_Point* unk14;
    Struct_80062440_Name* unk18;
    unsigned short* unk1C;
    float* unk20;
};

// A path being found: from and to (sector << 16 | waypoint), and the waypoints found
struct Struct_80062440_node {
    // No path found yet, and no ends
    Struct_80062440_node() {
        unk10 = 0;
        unk0 = unk4 = 0;
        unk8 = unkC = -1;
    }

    Struct_80062440_node* unk0;
    Struct_80062440_node* unk4;
    unsigned int unk8;
    unsigned int unkC;
    Struct_80009A94<unsigned long>* unk10;
};

// The paths queued (a ring of nodes through this head, which is laid out like a node's first two
// words)
struct Struct_80062440_Queue {
    Struct_80062440_Queue() {
        unk0 = (Struct_80062440_node*)this;
        unk4 = (Struct_80062440_node*)this;
    }

    Struct_80062440_node* unk0;
    Struct_80062440_node* unk4;
};

// The waypoints things find their way along (a search over them, a few a frame)
class Struct_80062440 {
public:
    Struct_80062440(Struct_8005DF84* world);
    virtual ~Struct_80062440();
    // Sets it up from its data
    virtual bool fn_vt0C(void* data);
    // Finds at most two of the paths queued
    virtual bool fn_vt10(float dt);
    virtual bool fn_vt14();

    // The waypoint nearest p (in room, if given; in sector if not -1; only used ones if used)
    int fn_800626D4(const Struct_80007C74* p, Struct_8006E550* room, unsigned int sector,
                    bool used);
    // The waypoint with the given name (-1 if none)
    int fn_80062820(const char* name);
    // Finds node's path
    void fn_80062860(Struct_80062440_node* node);
    // Queues node (or finds its path now)
    void fn_80062FC4(Struct_80062440_node* node, bool now);
    // Takes node off the queue
    void fn_8006304C(Struct_80062440_node* node);
    // Frees node's path
    void fn_8006307C(Struct_80062440_node* node);

    Struct_8005DF84* unk4;
    unsigned int unk8;
    Struct_80062440_Sector* unkC;
    unsigned int unk10;
    Struct_80062440_Point* unk14;
    unsigned int unk18;
    Struct_80062440_Name* unk1C;
    Struct_800630F4 unk20;
    unsigned short* unk2C;
    float* unk30;
    Struct_80062440_Info* unk34;
    // The open waypoints, and the ones to look at again
    Struct_80009A94<unsigned short> unk38;
    Struct_80009A94<unsigned short> unk48;
    // The queue
    Struct_80062440_Queue unk58;
    // The free lists, and the pool they come from
    Struct_80009A94<unsigned long>* unk60;
    Struct_80095A70 unk64;
};

// Makes the world
Struct_8005DF84* fn_80061F90();

#endif
