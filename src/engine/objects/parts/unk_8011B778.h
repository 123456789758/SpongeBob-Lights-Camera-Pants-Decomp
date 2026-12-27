#ifndef ENGINE_UNK_8011B778_H
#define ENGINE_UNK_8011B778_H

#include "engine/objects/parts/unk_80042014.h"

// The game's model part (its code is in the game's units; only the parts used). Placeholder names
// throughout.

struct RpClump;

// An object's model part: a render part drawing a model, loaded from the object's resources
class Struct_8011B778 : public Struct_80042090 {
public:
    Struct_8011B778(Struct_80021F3C* o, int type);
    virtual ~Struct_8011B778();
    // Switches it on
    virtual bool fn_vt14();
    // Releases it
    virtual void fn_vt0C();
    // 0x8011BEB4
    // Its type
    virtual int fn_vt40() { return 1; }
    virtual bool fn_vt44();
    virtual bool fn_vt48(Struct_80042090_Sphere* s);
    virtual void fn_vt4C(bool on, unsigned char* rgba);
    // Makes its model from its data
    virtual bool fn_vt54(void* data);
    // 0x80043184
    virtual RpClump* fn_vt58() { return unk44; }
    virtual void fn_vt18();
    // Unloads its model
    virtual void fn_vt64();

    // Sets it up for o from data
    bool fn_8011B87C(Struct_80021F3C* o, Struct_80024768* data);
    // Moves its model by offset
    void fn_8011BCC4(const Struct_80007C74* offset);
    // Its model's resource name (0 if none)
    const char* fn_8011BD78() const;

    // Whether the model has a frame of its own, and whether it's lit
    /* 0x3C:0 */ signed char unk3C_80 : 1;
    /* 0x3C:1 */ signed char unk3C_40 : 1;
    /* 0x40 */ int unk40;
    // Its model's clump (0 until it's loaded)
    /* 0x44 */ RpClump* unk44;
};

#endif
