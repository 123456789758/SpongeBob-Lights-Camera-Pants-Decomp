#ifndef ENGINE_UNK_8005C3B0_H
#define ENGINE_UNK_8005C3B0_H

#include "engine/unk_types.h"
#include "engine/physics/unk_8001EBCC.h"
#include "engine/util/unk_8009A140.h"
#include "engine/files/unk_80063AFC.h"

// The world (unk_8005D11C.cpp): a level's rooms, its objects (kept in a list,
// by name in a hash table, and by group), the resources of each pack, the parts updated each frame,
// the groups of rooms shown together, and the fog blended between rooms. Placeholder names
// throughout.

class Struct_80021F3C;
class Struct_8006E550;
class Struct_8002CE84;
class Struct_80062440;
class Struct_8002EE6C;
class Struct_800489D8;
struct Struct_80022270;
struct Struct_80022270_Chunk;
union Struct_80026CAC;
struct RwMatrix;

// A group of rooms shown together: its name, and its rooms
struct Struct_8005DF84_Group {
    const char* unk0;
    unsigned int unk4;
    unsigned int* unk8;
};

// The level's data (a chunk of type 0xA0001)
struct Struct_8005DF84_Data {
    // The chunk of the given type (0 if there isn't one)
    Struct_80022270_Chunk* fn_findChunk(unsigned int type);
    // The index of the pack with the given name (-1 if none)
    int fn_8005D164(const char* name) const;

    unsigned int unk0;
    Struct_80022270_Chunk* unk4;
    // Its version (0x32)
    unsigned int unk8;
    int unkC;
    unsigned int unk10;
    Struct_8006477C_Desc* unk14;
    // The rooms' data
    unsigned int unk18;
    Struct_80022270_Chunk** unk1C;
    // The room to start in
    const char* unk20;
    // The camera to start with, the script and the music
    const char* unk24;
    const char* unk28;
    const char* unk2C;
    // The objects' data
    unsigned int unk30;
    Struct_80022270** unk34;
    unsigned int unk38;
    Struct_8005DF84_Group* unk3C;
};

// The pack with the given name in the level's data (0 if none)
void* fn_8005D11C(void* data, const char* name);

// The objects by name (a chained hash table, each chain kept sorted)
class Struct_80061900 {
public:
    Struct_80061900(unsigned int size);
    ~Struct_80061900();
    // Adds o (returns the one with its name if there's one already)
    Struct_80021F3C* fn_800619C4(Struct_80021F3C* o);
    // Takes o out
    Struct_80021F3C* fn_80061A94(Struct_80021F3C* o);
    // The object with the given name (0 if none)
    Struct_80021F3C* fn_80061B14(const char* const& name);

    Struct_80021F3C** unk0;
    unsigned int unk4;
    unsigned int unk8;
};

// The parts updated this frame and what they were updated with (a chained hash table keyed by
// address, each chain kept sorted)
class Struct_80061688 {
public:
    struct Entry {
        Struct_8002CE84* unk0;
        const int* unk4;
        Entry* unk8;
    };

    Struct_80061688(unsigned int size);
    ~Struct_80061688();
    // The value for key (0 if none)
    const int** fn_80061750(Struct_8002CE84* const& key);
    // Adds key (false if it's there already)
    bool fn_800617B0(Struct_8002CE84* const& key, const int* const& value);
    // Frees every entry
    void fn_80061884();

    Entry** unk0;
    unsigned int unk4;
    unsigned int unk8;
};

// The objects' data waiting to be made from (a list of them)
struct Struct_8005DF84_Pending {
    struct Node {
        Struct_80022270* unk0;
        Node* unk4;
        Node* unk8;
    };

    Struct_8005DF84_Pending() {
        unk0 = 0;
        unk4 = 0;
    }
    ~Struct_8005DF84_Pending();

    Node* unk0;
    Node* unk4;
};

// The world the objects are in (unk_8005D11C.cpp)
class Struct_8005DF84 {
public:
    Struct_8005DF84();
    virtual ~Struct_8005DF84();
    // Frees it
    virtual void fn_vt0C();
    // Loads the level with the given name, and unloads it
    virtual bool fn_vt10(const char* name);
    virtual bool fn_vt14();
    // Starts picking the groups of rooms shown, hides and shows one, hides all, and shows the ones
    // picked
    virtual bool fn_vt18();
    virtual bool fn_vt1C(const char* name);
    virtual bool fn_vt20(const char* name);
    virtual bool fn_vt24();
    virtual bool fn_vt28();
    // Shows a group (with at most one other), hides one, hides the one the camera isn't in, and
    // hides all but one
    virtual bool fn_vt2C(const char* name);
    virtual bool fn_vt30(const char* name);
    virtual bool fn_vt34();
    virtual bool fn_vt38(const char* name);
    // Makes a room from its data
    virtual Struct_8006E550* fn_vt3C(Struct_80022270_Chunk* data);
    // Makes an object from its data (placing it in its room or on its parent if place)
    virtual Struct_80021F3C* fn_vt40(Struct_80022270* data, bool place, bool x);
    // Lets go of an object
    virtual void fn_vt44(Struct_80021F3C* o);
    // Makes an object from waiting data, and from a pack's resources
    virtual Struct_80021F3C* fn_vt48(const char* from, const char* name, const char* parent,
                                     bool children);
    virtual Struct_80021F3C* fn_vt4C(const char* pack, const char* name, const char* parent);
    virtual Struct_80021F3C* fn_vt50(const char* pack, const char* name, const char* parent);
    virtual bool fn_vt54();
    // Marks the parts updated for the objects with the given flags, and unmarks them
    virtual bool fn_vt58(unsigned int mask);
    virtual bool fn_vt5C();
    virtual void fn_vt60();
    // Steps it on by dt
    virtual void fn_vt64(float dt);
    // Draws it
    virtual void fn_vt68();
    // Makes its collision world
    virtual Struct_8001ED98* fn_vt6C();
    // Whether a button has been pressed
    virtual bool fn_vt70(int button, int x) { return false; }
    virtual int fn_vt74() { return 0; }
    // Steps the parts on a list on by dt (the second only ones not marked)
    virtual int fn_vt78(float dt, Struct_80008A8C* list);
    virtual int fn_vt7C(float dt, Struct_80008A8C* list);

    // The room and the object with the given name (0 if there isn't one)
    Struct_8006E550* fn_8005DF84(const char* name) const;
    Struct_80021F3C* fn_8005E4E0(const char* name);
    // The first room that can be played in (-1 if none)
    int fn_8005E000();
    // Makes the room with the given name one that can't be played in
    Struct_8006E550* fn_8005E020(const char* name);
    // The portal with the given name
    Struct_8001EBCC_Portal* fn_8005E16C(const char* name) const;
    // The objects with any of the given flags
    void fn_8005E50C(Struct_80009A94<Struct_80021F3C*>* out, unsigned int mask);
    Struct_80021F3C* fn_8005E97C(Struct_80022270* data, const char* name, const char* parent,
                                 bool children);
    // The waiting data with the given name
    Struct_80022270* fn_8005EB00(const char* name);
    // Marks o's model (and its children's) to be shown
    void fn_8005EB80(Struct_80021F3C* o);
    // The group with the given name, and puts o in it
    class Struct_80021D14* fn_8005F140(const char* name);
    bool fn_8005F1F8(Struct_80021F3C* o, const char* name);
    // The resources of the pack with the given index (the level's own if there's no such pack)
    Struct_8006477C* fn_8005F4CC(unsigned int i);
    // Blends the fog to room's
    void fn_8005F56C(float dt, Struct_8006E550* room);
    // Moves o to m in room
    bool fn_8005F8B8(Struct_80021F3C* o, Struct_8006E550* room, RwMatrix* m);
    void fn_8005FB9C(float dt);
    // Keeps the data of an object made later (true if it's made from a pack's resources)
    bool fn_80060224(Struct_80022270* data);
    void fn_800604C0();
    // Marks the models of objects to draw
    void fn_800609CC(Struct_80009A94<Struct_80021F3C*>* objects, bool b);
    // The index of the group with the given name (-1 if none), and how many are shown
    int fn_findGroup(const char* name);
    int fn_groupsShown();

    // Whether a level is loaded
    bool unk4;
    // The frame drawn, and the one last updated
    unsigned int unk8;
    int unkC;
    // The level's code module
    class Struct_80097A70* unk10;
    Struct_8005DF84_Data* unk14;
    Struct_8009A2A8 unk18;
    // The rooms
    unsigned int unk1C;
    Struct_8006E550** unk20;
    // The camera's room, and how many times it changed
    Struct_8006E550* unk24;
    int unk28;
    // Whether the groups shown are being picked, and which are
    bool unk2C;
    int* unk30;
    int unk34;
    // The rooms that can be played in
    Struct_80009A94<int> unk38;
    // The objects being updated
    Struct_80009A94<Struct_80021F3C*> unk48;
    Struct_8001ED98* unk58;
    Struct_80062440* unk5C;
    Struct_8002EE6C* unk60;
    Struct_800489D8* unk64;
    Struct_80009A94<Struct_80026CAC> unk68;
    // The objects
    Struct_80068FE4 unk78;
    Struct_80061900 unk80;
    // Each pack's resources, and the level's own
    Struct_80009A94<Struct_8006477C*> unk8C;
    Struct_8006477C unk9C;
    Struct_80068FE4 unkD8;
    Struct_8005DF84_Pending unkE0;
    Struct_80009A94<Struct_8006440C*> unkE8;
    // The groups of objects
    Struct_80068FE4 unkF8;
    // The objects to free
    Struct_80009A94<Struct_80026CAC> unk100;
    // The parts being updated, of each kind
    Struct_80068FE4 unk110;
    Struct_80068FE4 unk118;
    Struct_80068FE4 unk120;
    Struct_80068FE4 unk128;
    // The time (in milliseconds) and what's left of a millisecond
    unsigned int unk130;
    float unk134;
    // The objects whose models are shown
    Struct_80009A94<Struct_80026CAC> unk138;
    Struct_80061688 unk148;
    // The fog blend: how far it's got and how long it takes, the room blended to and from
    float unk154;
    float unk158;
    Struct_8006E550* unk15C;
    Struct_8006E550* unk160;
    // The fog
    float unk164;
    int unk168;
    unsigned int unk16C;
};

// The world (0 if none), and whether the boot script has been loaded
extern Struct_8005DF84* lbl_804E67C8;
extern bool lbl_804E67CC;

struct Struct_80024768;

#endif
