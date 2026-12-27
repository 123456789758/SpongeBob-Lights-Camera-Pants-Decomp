#ifndef ENGINE_UNK_8005C3B0_H
#define ENGINE_UNK_8005C3B0_H

#include "engine/unk_types.h"
#include "engine/physics/unk_8001EBCC.h"
#include "engine/util/unk_8009A140.h"
#include "engine/files/unk_80063AFC.h"
#include "engine/util/unk_80061900.h"
#include "engine/util/unk_80061688.h"
#include "engine/util/unk_80207C28_List.h"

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
struct RwMatrixTag;

// A group of rooms shown together: its name, and its rooms
struct Struct_8005DF84_Group {
    /* 0x00 */ const char* unk0;
    /* 0x04 */ unsigned int unk4;
    /* 0x08 */ unsigned int* unk8;
};

// The level's data (a chunk of type 0xA0001)
struct Struct_8005DF84_Data {
    // The chunk of the given type (0 if there isn't one)
    Struct_80022270_Chunk* fn_findChunk(unsigned int type);
    // The index of the pack with the given name (-1 if none)
    int fn_8005D164(const char* name) const;

    /* 0x00 */ unsigned int unk0;
    /* 0x04 */ Struct_80022270_Chunk* unk4;
    // Its version (0x32)
    /* 0x08 */ unsigned int unk8;
    /* 0x0C */ char* unkC;
    /* 0x10 */ unsigned int unk10;
    /* 0x14 */ Struct_8006477C_Desc* unk14;
    // The rooms' data
    /* 0x18 */ unsigned int unk18;
    /* 0x1C */ Struct_80022270_Chunk** unk1C;
    // The room to start in
    /* 0x20 */ const char* unk20;
    // The camera to start with, the script and the music
    /* 0x24 */ const char* unk24;
    /* 0x28 */ const char* unk28;
    /* 0x2C */ const char* unk2C;
    // The objects' data
    /* 0x30 */ unsigned int unk30;
    /* 0x34 */ Struct_80022270** unk34;
    /* 0x38 */ unsigned int unk38;
    /* 0x3C */ Struct_8005DF84_Group* unk3C;
};

// The pack with the given name in the level's data (0 if none)
void* fn_8005D11C(void* data, const char* name);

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
    // 0x8005D0DC
    // Whether a button has been pressed
    virtual bool fn_vt70(int button, bool x) { return false; }
    // 0x80061680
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
    Struct_80022270* fn_8005EB00(const char* name) const;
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
    bool fn_8005F8B8(Struct_80021F3C* o, Struct_8006E550* room, RwMatrixTag* m);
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
    /* 0x04 */ bool unk4;
    // The frame drawn, and the one last updated
    /* 0x08 */ unsigned int unk8;
    /* 0x0C */ int unkC;
    // The level's code module
    /* 0x10 */ class Struct_80097A70* unk10;
    /* 0x14 */ Struct_8005DF84_Data* unk14;
    /* 0x18 */ Struct_8009A2A8 unk18;
    // The rooms
    /* 0x1C */ unsigned int unk1C;
    /* 0x20 */ Struct_8006E550** unk20;
    // The camera's room, and how many times it changed
    /* 0x24 */ Struct_8006E550* unk24;
    /* 0x28 */ int unk28;
    // Whether the groups shown are being picked, and which are
    /* 0x2C */ bool unk2C;
    /* 0x30 */ int* unk30;
    /* 0x34 */ int unk34;
    // The rooms that can be played in
    /* 0x38 */ Struct_80009A94<int> unk38;
    // The objects being updated
    /* 0x48 */ Struct_80009A94<Struct_80021F3C*> unk48;
    /* 0x58 */ Struct_8001ED98* unk58;
    /* 0x5C */ Struct_80062440* unk5C;
    /* 0x60 */ Struct_8002EE6C* unk60;
    /* 0x64 */ Struct_800489D8* unk64;
    /* 0x68 */ Struct_80009A94<Struct_80026CAC> unk68;
    // The objects, and by name
    /* 0x78 */ Struct_80068FE4 unk78;
    /* 0x80 */ Struct_80061900<Struct_80021F3C> unk80;
    // Each pack's resources, and the level's own
    /* 0x8C */ Struct_80009A94<Struct_8006477C*> unk8C;
    /* 0x9C */ Struct_8006477C unk9C;
    /* 0xD8 */ Struct_80068FE4 unkD8;
    // The objects' data waiting to be made from
    /* 0xE0 */ Struct_80207C28_List<Struct_80022270*> unkE0;
    /* 0xE8 */ Struct_80009A94<Struct_8006440C*> unkE8;
    // The groups of objects
    /* 0xF8 */ Struct_80068FE4 unkF8;
    // The objects to free
    /* 0x100 */ Struct_80009A94<Struct_80026CAC> unk100;
    // The parts being updated, of each kind
    /* 0x110 */ Struct_80068FE4 unk110;
    /* 0x118 */ Struct_80068FE4 unk118;
    /* 0x120 */ Struct_80068FE4 unk120;
    /* 0x128 */ Struct_80068FE4 unk128;
    // The time (in milliseconds) and what's left of a millisecond
    /* 0x130 */ unsigned int unk130;
    /* 0x134 */ float unk134;
    // The objects whose models are shown
    /* 0x138 */ Struct_80009A94<Struct_80026CAC> unk138;
    // The parts updated this frame, and what they were updated with
    /* 0x148 */ Struct_80061688<Struct_8002CE84*, const int*> unk148;
    // The fog blend: how far it's got and how long it takes, the room blended to and from
    /* 0x154 */ float unk154;
    /* 0x158 */ float unk158;
    /* 0x15C */ Struct_8006E550* unk15C;
    /* 0x160 */ Struct_8006E550* unk160;
    // The fog
    /* 0x164 */ float unk164;
    /* 0x168 */ int unk168;
    /* 0x16C */ unsigned int unk16C;
};

// The world (0 if none), and whether the boot script has been loaded
extern Struct_8005DF84* lbl_804E67C8;
extern bool lbl_804E67CC;

struct Struct_80024768;

#endif
