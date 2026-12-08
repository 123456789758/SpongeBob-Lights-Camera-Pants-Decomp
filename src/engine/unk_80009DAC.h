#ifndef ENGINE_UNK_80009DAC_H
#define ENGINE_UNK_80009DAC_H

#include "engine/unk_types.h"

// A RenderWare stream
struct RwStream;

// The collidable objects (unk_80009DAC.cpp and the files after it): a base class with a box (center
// and half extents), masks, a parent and children, and virtual tests against points, segments,
// boxes and oriented boxes. Placeholder names throughout.

// The collision world that owns objects (unk_80013D40.h)
class Struct_800146B8;
// A trigger (unk_8000BE94.h)
class Struct_8000BE94;
// A spatial index of objects (unk_80008514.h)
class Struct_80008514;
// A polygon of a mesh (unk_8000C478.h)
struct Struct_8000DBA0;

// A hit: the surface normal, the point, how far along (0-1), and what was hit (filled by the
// segment and sweep tests)
struct Struct_8000A870 {
    Struct_80007C74 unk0;
    Struct_80007C74 unkC;
    float unk18;
    int unk1C;
    int unk20;
    struct Struct_80009DAC* unk24;
};

// A contact an object collects each frame: the hit, the other object, and the next contact
struct Struct_8000A0B4 {
    Struct_8000A870 unk0;
    struct Struct_80009DAC* unk28;
    Struct_8000A0B4* unk2C;
};

// A collidable object. Kept in its owner's lists through the link it starts with; unk48 is its kind
// (6 for this base, 1 for boxes, 3 for meshes).
class Struct_80009DAC : public Struct_80008A8C {
public:
    Struct_80009DAC();
    virtual ~Struct_80009DAC();
    // Puts the object at p (only while it has no owner)
    virtual bool fn_80009ECC(const Struct_80007C74* p);
    // Moves the object to p (only while it has an owner, which is told)
    virtual bool fn_80009F0C(const Struct_80007C74* p);
    // The box covering the object and the way it moved
    virtual void fn_80009F64(Struct_80007C74* center, Struct_80007C74* extent);
    // Tests against a segment, a point (with a radius), a box and an oriented box
    virtual bool fn_8000A59C(const Struct_80007C74* p0, const Struct_80007C74* p1, void* out);
    virtual bool fn_8000A5A4(float* point, void* out, float radius);
    virtual bool fn_8000A5AC(const Struct_80007C74* center, const Struct_80007C74* extent,
                             void* out);
    virtual bool fn_8000A5B4(const Struct_80007C78* box, void* out);
    // Segment and sweep tests that fill in a hit
    virtual bool fn_8000A5BC(const Struct_80007C74* p0, const Struct_80007C74* p1,
                             Struct_8000A870* hit);
    virtual bool fn_8000A5C4(const Struct_80007C74* p0, const Struct_80007C74* p1,
                             Struct_8000A870* hit, float radius);
    virtual bool fn_8000A5CC(const Struct_80007C74* p0, const Struct_80007C74* p1,
                             const Struct_80007C74* extent, Struct_8000A870* hit);
    // Its i'th polygon (false if it has none)
    virtual bool fn_8000A5D4(int i, Struct_8000DBA0* poly) const;
    virtual void fn_8000A5DC(void* arg);
    virtual void fn_8000A2B8();
    // Puts the object's center at p
    virtual void fn_8000A2BC(const Struct_80007C74* p);
    // Lets go of everything attached to the object, and of its parent
    virtual void fn_8000A2D8();

    // What the object collected this frame
    Struct_8000A0B4* fn_8000A0B4();
    // Attaches the object to parent p (0 for none) as its idx'th part, offset by offset (if given)
    void fn_8000A0E0(Struct_80009DAC* p, short idx, const Struct_80007C74* offset);
    // Whether this is o's parent
    bool fn_8000A16C(Struct_80009DAC* o);
    // Adds o to (add true) or takes it out of the six-slot list
    bool fn_8000A180(Struct_80009DAC* o, bool add);
    // Frees the six-slot list
    void fn_8000A278();
    // Adds t to and takes it out of the triggers the object is in
    void fn_8000A458(class Struct_8000BE94* t);
    void fn_8000A500(class Struct_8000BE94* t);
    // Adds p to what the object collected this frame
    void fn_8000A55C(Struct_8000A0B4* p);

    // The object's center and half extents
    const Struct_80007C74* fn_center() const { return &unk30; }
    const Struct_80007C74* fn_extent() const { return &unk3C; }
    // Whether the object collides with o, and whether it's stopped by o (by their masks)
    bool fn_touches(const Struct_80009DAC* o) const { return (o->unk60 & unk58) > 0; }
    bool fn_blockedBy(const Struct_80009DAC* o) const { return (o->unk5C & unk58) > 0; }
    // Whether o is the object itself or in its six-slot list
    bool fn_isPart(const Struct_80009DAC* o) const {
        if (o == this) {
            return true;
        }
        if (unk88 != 0) {
            for (int i = 0; i < 6; i++) {
                if (unk88[i] == o) {
                    return true;
                }
            }
        }
        return false;
    }
    // Whether the object is in trigger t
    bool fn_inTrigger(const class Struct_8000BE94* t) const {
        for (int i = 0; i < unk8C; i++) {
            if (t == unk64[i]) {
                return true;
            }
        }
        return false;
    }

    void fn_setParent(Struct_80009DAC* p) {
        if (unk78 != p) {
            if (Struct_80008A8C::unk0 != 0) {
                Struct_80008A8C::unk0->unk4 = Struct_80008A8C::unk4;
                Struct_80008A8C::unk4->unk0 = Struct_80008A8C::unk0;
                Struct_80008A8C::unk4 = 0;
                Struct_80008A8C::unk0 = 0;
            }
            unk78 = p;
            if (unk78 != 0) {
                Struct_80008A8C* head = &unk78->unk70;
                Struct_80008A8C::unk4 = head;
                Struct_80008A8C::unk0 = head->unk0;
                head->unk0->unk4 = this;
                head->unk0 = this;
            }
        }
    }

    // The game object it belongs to
    class Struct_80030D80* unkC;
    int unk10;
    // Called when the object touches (or is crushed by) another: the object, the other, whether
    // it was a touch, and the hit (0 when crushed)
    void (*unk14)(Struct_80009DAC* self, Struct_80009DAC* other, int touch, const Struct_8000A870* hit);
    Struct_80007C74 unk18;
    Struct_80007C74 unk24;
    Struct_80007C74 unk30;
    Struct_80007C74 unk3C;
    int unk48;
    Struct_800146B8* unk4C;
    int unk50;
    unsigned int unk54;
    int unk58;
    int unk5C;
    int unk60;
    class Struct_8000BE94** unk64;
    // The indexes the object is in (unk90 of them)
    Struct_80008514* unk68[2];
    Struct_80008A8C unk70;
    Struct_80009DAC* unk78;
    Struct_80007C74 unk7C;
    Struct_80009DAC** unk88;
    short unk8C;
    short unk8E;
    short unk90;
    short unk92;
    Struct_8000A0B4* unk94;
    unsigned int unk98;
    int unk9C;
};

#endif
