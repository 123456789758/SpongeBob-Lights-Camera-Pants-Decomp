#ifndef GAME_UNK_801F4F98_H
#define GAME_UNK_801F4F98_H

#include "game/ui/widgets/unk_801EB138.h"

// The sprite widget (unk_801F4F98.cpp; its last functions are in unk_801F65A4.cpp's range).
// The names are made up.

struct RwTexture;

class Struct_801EB0E0;
extern "C" void fn_8026E824(Struct_801EB0E0* effect);  // stops an effect (unk_8026E824.cpp)
struct Struct_8006784C;

// A widget showing a texture
class Struct_801F4F98 : public Struct_801E8300 {
public:
    Struct_801F4F98(const Struct_8009A2A8& name);
    virtual ~Struct_801F4F98();
    virtual bool fn_vt0C(Struct_801E890C_Element* e);
    virtual bool fn_vt10();
    virtual bool fn_vt14(float dt);
    virtual bool fn_vt18(RwMatrixTag* m, unsigned int depth);
    virtual bool fn_vt1C();
    virtual bool fn_vt20(Struct_801E8300* dst);
    // Sets its size (and it's no longer sized from the dimensions)
    // 0x80198F18
    virtual void fn_vt24(const Struct_801F_Size* size) {
        unk98 = false;
        unk40 = *size;
    }
    // 0x801F659C
    virtual int fn_vt2C() {
        return 1;
    }
    // Whether its texture has loaded
    virtual bool fn_vt34();

    // Sets its texture (false if it can't)
    bool fn_801F5CB0(const Struct_8009A2A8& texture);
    // Changes its texture coordinates over time
    void fn_801F5DC8(float u0, float v0, float u1, float v1, float time, int mode);
    void fn_801F5FE0(float u0, float u1, float time, int mode);
    void fn_801F61D8(float* uv);
    // Sets its size
    bool fn_801F61FC(float width, float height);
    // Works out its drawn size from the texture's size
    bool fn_801F64B8();

    /* 0x74 */ Struct_8009A2A8 unk74;  // its texture's name
    /* 0x78 */ RwTexture* unk78;
    /* 0x7C */ Struct_8006784C* unk7C;
    /* 0x80 */ Struct_801F_Size unk80[2];  // texture coordinates
    /* 0x90 */ Struct_801F_Size unk90;  // dimensions
    /* 0x98 */ bool unk98;  // sized from the dimensions on the next update
    /* 0x9C */ int unk9C;  // address mode
    /* 0xA0 */ int unkA0;  // flip type
};

#endif
