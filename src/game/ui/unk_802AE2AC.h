#ifndef GAME_UNK_802AE2AC_H
#define GAME_UNK_802AE2AC_H

#include "engine/objects/unk_80021BB0.h"
#include "engine/physics/unk_80007BC8.h"
#include "engine/memory/unk_8009597C.h"

// The mini map part (unk_802AE2AC.cpp). The names are made up.

class gmMachine;
class Struct_801F4F98;
struct Struct_801F_Size;

// A hash table of the game's: a power-of-two number of buckets, each a chain of nodes from the
// engine heap kept in key order (the engine's Struct_8001B084, but its nodes are constructed)
template <class K, class V>
struct Struct_802B05DC {
    struct Node {
        Node() : unk0(0) {
            // NON-MATCHING: first draft
        }

        /* 0x00 */ K unk0;
        /* 0x10 */ V unk10;
        /* 0x40 */ Node* unk40;
    };

    // Goes through every node
    struct Iterator {
        // NON-MATCHING: first draft
        Iterator(Struct_802B05DC* t) : unk0(t), unk4(0), unk8(0) { fn_skip(); }
        // NON-MATCHING: first draft
        void fn_skip() {
            while (unk4 == 0 && unk8 < unk0->unk8) {
                unk4 = unk0->unk0[unk8++];
            }
        }
        // NON-MATCHING: first draft
        void fn_next() {
            if (unk4 != 0) {
                unk4 = unk4->unk40;
            }
            fn_skip();
        }

        /* 0x00 */ Struct_802B05DC* unk0;
        /* 0x04 */ Node* unk4;
        /* 0x08 */ unsigned int unk8;
    };

    Struct_802B05DC(unsigned int size);
    ~Struct_802B05DC();
    // The value stored under key (0 if none)
    V* fn_802B06A4(const K& key);
    // Adds a node for key (false if there is one already)
    bool fn_802B0700(const K& key, const V& value);
    // Frees every node
    void fn_802B0860();

    /* 0x00 */ Node** unk0;
    /* 0x04 */ unsigned int unk4;  // how many nodes there are
    /* 0x08 */ unsigned int unk8;  // how many buckets
};

// Four texture coordinates
struct Struct_802AE2AC_UV {
    Struct_802AE2AC_UV() { unk0 = unk4 = unk8 = unkC = 0.0f; }
    Struct_802AE2AC_UV(float u0, float v0, float u1, float v1)
        : unk0(u0), unk4(v0), unk8(u1), unkC(v1) {}
    Struct_802AE2AC_UV(const Struct_802AE2AC_UV& uv)
        : unk0(uv.unk0), unk4(uv.unk4), unk8(uv.unk8), unkC(uv.unkC) {}
    // NON-MATCHING: first draft
    Struct_802AE2AC_UV& operator=(const Struct_802AE2AC_UV& uv) {
        unk0 = uv.unk0;
        unk4 = uv.unk4;
        unk8 = uv.unk8;
        unkC = uv.unkC;
        return *this;
    }

    /* 0x00 */ float unk0;
    /* 0x04 */ float unk4;
    /* 0x08 */ float unk8;
    /* 0x0C */ float unkC;
} __attribute__((aligned(16)));

// A width and height
struct Struct_802AE2AC_Size {
    // NON-MATCHING: first draft
    Struct_802AE2AC_Size() { unk0 = unk4 = 0.0f; }
    // NON-MATCHING: first draft
    Struct_802AE2AC_Size& operator=(const Struct_802AE2AC_Size& s) {
        unk0 = s.unk0;
        unk4 = s.unk4;
        return *this;
    }

    /* 0x00 */ float unk0;
    /* 0x04 */ float unk4;
};

// An object shown on the map
struct Struct_802AE2AC_Item {
    Struct_802AE2AC_Item() : unk24(0), unk28(0.0f), unk2C(false), unk2D(true) {}

    /* 0x00 */ Struct_802AE2AC_Size unk0;  // its size on the map
    /* 0x10 */ Struct_802AE2AC_UV unk10;
    /* 0x20 */ Struct_80026CAC unk20;    // the object
    /* 0x24 */ Struct_801F4F98* unk24;  // its widget
    /* 0x28 */ float unk28;             // its place in the drawing order
    /* 0x2C */ bool unk2C;              // whether it turns with the object
    /* 0x2D */ bool unk2D;              // whether it's cut off at the edge of the map
};

// The map's settings, copied from the data it's made from
struct Struct_802AE2AC_Params {
    /* 0x00 */ Struct_80007C74 unk0;   // the corners of the part of the world it shows
    /* 0x0C */ Struct_80007C74 unkC;
    /* 0x18 */ Struct_80007C74 unk18;  // its up and normal
    /* 0x24 */ Struct_80007C74 unk24;
    /* 0x30 */ float unk30;  // where it is on screen
    /* 0x34 */ float unk34;
    /* 0x38 */ float unk38;  // and its size
    /* 0x3C */ float unk3C;
    /* 0x40 */ const char* unk40;  // its texture
};

// The data it's made from (only the parts used)
struct Struct_802AE46C_Data {
    /* 0x00 */ char unk0[0x78];
    /* 0x78 */ Struct_802AE2AC_Params unk78;
};

// The camera over the map: starts as the identity
struct Struct_802AE2AC_Camera : public Struct_80007BC8 {
    // NON-MATCHING: first draft
    Struct_802AE2AC_Camera() {
        // Column by column
        unk0.x = 1.0f;
        unk10.x = 0.0f;
        unk20.x = 0.0f;
        unk30.x = 0.0f;
        unk0.y = 0.0f;
        unk10.y = 1.0f;
        unk20.y = 0.0f;
        unk30.y = 0.0f;
        unk0.z = 0.0f;
        unk10.z = 0.0f;
        unk20.z = 1.0f;
        unk30.z = 0.0f;
        unkC = 0;
        unk1C = 0;
        unk2C = 0;
        unk3C = 0;
    }
};

// Its inverse (only its flags are set)
struct Struct_802AE2AC_Inverse : public Struct_80007BC8 {
    // NON-MATCHING: first draft
    Struct_802AE2AC_Inverse() { unkC = 0; }
};

// A direction that may not be set
struct Struct_802AE2AC_Axis {
    // NON-MATCHING: first draft
    Struct_802AE2AC_Axis() : unkC(false) {}

    /* 0x00 */ RwV3d unk0;
    /* 0x0C */ bool unkC;
};

// A mini map: shows a part of the world from above, and objects on it
class Struct_802AE2AC : public Struct_8002CE84 {
public:
    typedef Struct_802B05DC<unsigned int, Struct_802AE2AC_Item> Table;

    Struct_802AE2AC();
    virtual ~Struct_802AE2AC();
    virtual void fn_vt2C(float dt);
    virtual bool fn_vt14();
    virtual void fn_vt0C();
    virtual void fn_vt18();

    // Lays out the widgets in their drawing order
    void fn_802AE700();
    // Puts an item's widget where its object is
    void fn_802AE89C(const float* screen, const Struct_802AE2AC_Item* item);
    // Cuts a part of a picture to the range lo to hi
    void fn_802AEC34(float lo, float hi, float* center, float* size, float* t0, float* t1,
                     bool force);
    // Where a point of the world is on screen
    Struct_801F_Size fn_802AECE4(const Struct_80007C74& pos);
    // Makes the widgets and places the camera
    void fn_802AF5C8();
    // Places the camera over the map
    void fn_802AED8C();
    // Places the map's picture
    void fn_802AF318();
    // Changes the part of its texture o's widget shows (false if o isn't on the map)
    bool fn_setUV(Struct_80021F3C* o, float u0, float v0, float u1, float v1) {
        Struct_802AE2AC_Item* item = unk120.fn_802B06A4(o->unk58.unk0);
        if (item == 0) {
            return false;
        }
        item->unk10.unk0 = u0;
        item->unk10.unk4 = v0;
        item->unk10.unk8 = u1;
        item->unk10.unkC = v1;
        return true;
    }
    // Adds an object to the map
    void fn_802AF5FC(const Struct_80021F3C* o, const Struct_8009A2A8& texture, float width, float height,
                     bool turns, const Struct_802AE2AC_UV& uv, bool clip);
    // Makes a widget with the given texture
    Struct_801F4F98* fn_802AF7BC(const Struct_8009A2A8& texture);
    // Makes the widget of the map's picture
    void fn_802AF85C();

    /* 0x28 */ Struct_802AE2AC_Params unk28;
    /* 0x70 */ Struct_802AE2AC_Camera unk70;  // the camera
    /* 0xB0 */ Struct_802AE2AC_Inverse unkB0;  // and its inverse
    /* 0xF0 */ float unkF0;            // the size of the part of the world shown
    /* 0xF4 */ float unkF4;
    /* 0xF8 */ float unkF8;            // the zoom
    /* 0xFC */ bool unkFC;             // whether it's shown
    /* 0x100 */ Struct_802AE2AC_Axis unk100;  // the items are sorted by how far along
    /* 0x110 */ Struct_802AE2AC_Axis unk110;  // unk110 from unk100 they are
    /* 0x120 */ Table unk120;                 // the items, by their object
    /* 0x12C */ Struct_80009A94<Struct_802AE2AC_Item*> unk12C;  // the sorted items
    /* 0x13C */ Struct_80009A94<Struct_801F4F98*> unk13C;       // their widgets, back to front
    /* 0x14C */ Struct_8009A2A8 unk14C;  // the texture of the items that are sorted
    /* 0x150 */ Struct_80026CAC unk150;  // the object it follows
    /* 0x154 */ Struct_801F4F98* unk154;  // the map's picture
};

// Makes a mini map for o from data
Struct_802AE2AC* fn_802AE46C(Struct_80021F3C* o, Struct_802AE46C_Data* data);
// Registers the scripts' functions
void fn_802B04A4(gmMachine* a_machine);

#endif
