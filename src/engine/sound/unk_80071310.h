#ifndef ENGINE_UNK_80071310_H
#define ENGINE_UNK_80071310_H

#include "engine/sound/unk_8007490C.h"
#include "engine/math/unk_80093884.h"
#include "engine/util/unk_8009A140.h"
#include "dolphin/ax.h"
#include "dolphin/ar.h"
#include "dolphin/dvd.h"

// The sound system (unk_8007164C.cpp), and starting RenderWare up and its memory
// (unk_80071310.cpp). Placeholder names throughout.

class Struct_80071684;

// A sound in the loaded sounds: where it is in sound memory, its size, flags (1 streamed, 2 a pair
// with the next, 8 looped, 0x400 the second of a pair), its rate, and its ADPCM state
struct Struct_80071684_Sound {
    /* 0x00 */ unsigned int unk0;
    /* 0x04 */ unsigned int unk4;
    /* 0x08 */ unsigned int unk8;
    /* 0x0C */ unsigned int unkC;
    /* 0x10 */ unsigned int unk10;
    /* 0x14 */ AXPBADPCM unk14;
    /* 0x3C */ AXPBADPCMLOOP unk3C;
    /* 0x42 */ unsigned short unk42;
};

// A name for a sound: the sound, its flags, its volume and pitch, and its distances
struct Struct_80071684_Name {
    /* 0x00 */ const char* unk0;
    /* 0x04 */ unsigned int unk4;
    /* 0x08 */ unsigned int unk8;
    /* 0x0C */ float unkC;
    /* 0x10 */ float unk10;
    /* 0x14 */ float unk14;
    /* 0x18 */ float unk18;
};

struct Struct_80071684_Voice;
struct Struct_80071684_Stream;

// A sound playing on a voice (a ring of them for a pair)
struct Struct_80071684_Handle {
    // Sets it up (with another handle, it joins that one's ring)
    void fn_80073F0C(Struct_80071684_Sound* sound, Struct_80071684_Stream* stream,
                     Struct_80071684_Voice* voice, Struct_80071684_Handle* with);

    // Stops the voices (and frees the ring), pauses them and resumes them
    void fn_80073F38();
    void fn_80074020();
    void fn_80074074();
    // Sets their pan (or pans them by their flags), volume and pitch
    void fn_800740C8(float pan);
    void fn_80074168();
    void fn_800741F4(float v);
    void fn_800742C8(float pitch);
    // Whether their streams have read enough to start
    bool fn_80074370();
    // Its stream
    Struct_80071684_Stream* fn_stream() { return unk4; }

    /* 0x00 */ Struct_80071684_Sound* unk0;
    /* 0x04 */ Struct_80071684_Stream* unk4;
    /* 0x08 */ Struct_80071684_Voice* unk8;
    /* 0x0C */ Struct_80071684_Handle* unkC;
};

// A transform whose flags start cleared
struct Struct_80071684_Matrix : public Struct_80007BC8 {
    Struct_80071684_Matrix() { unkC = 0; }
};

// The table of the sounds' names
struct Struct_80071684_Names : public Struct_80093884 {
    Struct_80071684_Names(unsigned int min, unsigned int (*hash)(const void* key),
                          int (*compare)(const void* a, const void* b))
        : Struct_80093884(min, hash, compare) {}
};

// A voice: what's happening to it (1 start, 2 playing, 3 playing and watched, 4 stopped, 5 free it,
// 6 pause, 7 paused, 8 resume), the voice and its handle
struct Struct_80071684_Voice {
    /* 0x00 */ unsigned int unk0;
    /* 0x04 */ AXVPB* unk4;
    /* 0x08 */ Struct_80071684_Handle* unk8;
};

// A buffer of a stream being read from disc
struct Struct_80071684_Buffer {
    /* 0x00 */ unsigned int unk0;
    /* 0x04 */ DVDFileInfo unk4;
    /* 0x40 */ bool unk40;
};

// A sound streamed from disc through two buffers
struct Struct_80071684_Stream {
    // Stops it
    void fn_800738EC();
    // Moves it on: reads its next buffer, or copies a read one to sound memory
    void fn_80073704();

    /* 0x00 */ int unk0;
    /* 0x04 */ int unk4;
    /* 0x08 */ int unk8;
    /* 0x0C */ int unkC;
    /* 0x10 */ ARQRequest unk10;
    /* 0x30 */ unsigned int unk30;
    /* 0x34 */ unsigned int unk34;
    /* 0x38 */ Struct_80071684_Sound* unk38;
    /* 0x3C */ Struct_80071684_Handle* unk3C;
    /* 0x40 */ Struct_80071684_Playing* unk40;
    /* 0x44 */ Struct_80071684_Buffer unk44[2];
    /* 0xCC */ int unkCC[2];
};

// A sound being played
struct Struct_80071684_Playing {
    /* 0x00 */ Struct_80071684_Playing* unk0;
    /* 0x04 */ Struct_80071684_Handle* unk4;
    /* 0x08 */ Struct_80071684_Callback unk8;
    /* 0x0C */ void* unkC;
    /* 0x10 */ Struct_80007C74 unk10;
    /* 0x1C */ const Struct_80007C74* unk1C;
    /* 0x20 */ Struct_80007C74 unk20;
    /* 0x2C */ const Struct_80007C74* unk2C;
    /* 0x30 */ float unk30;
    /* 0x34 */ float unk34;
    /* 0x38 */ float unk38;
    /* 0x3C */ float unk3C;
    /* 0x40 */ float unk40;
    /* 0x44 */ float unk44;
    /* 0x48 */ float unk48;
    /* 0x4C */ float unk4C;
    /* 0x50 */ float unk50;
    /* 0x54 */ float unk54;
    /* 0x58 */ unsigned short unk58;
    /* 0x5A */ bool unk5A;
    /* 0x5B */ bool unk5B;
    /* 0x5C */ bool unk5C;
    /* 0x5D */ bool unk5D;
    /* 0x5E */ bool unk5E;
    /* 0x5F */ bool unk5F;
    /* 0x60 */ bool unk60;
    /* 0x61 */ bool unk61;
    /* 0x62 */ bool unk62;
    /* 0x63 */ bool unk63;
    /* 0x64 */ bool unk64;
};

// The sound system: sounds loaded into sound memory (or streamed from disc), played on the DSP's
// voices, placed around the listener
class Struct_80071684 : public Struct_8007490C {
public:
    Struct_80071684();
    virtual ~Struct_80071684();
    virtual bool fn_vt0C(const char* name);
    virtual void fn_vt10();
    virtual bool fn_vt14(const char* name, unsigned int* flags, float* min, float* max,
                         float* length, float* volume, float* pitch);
    virtual Struct_80071684_Playing* fn_vt18(const char* name, Struct_80071684_Callback cb,
                                             void* data, float fade);
    virtual void fn_vt1C(Struct_80071684_Playing* s, float fade);
    virtual void fn_vt20(Struct_80071684_Playing* s);
    virtual void fn_vt24(Struct_80071684_Playing* s);
    virtual void fn_vt28(Struct_80071684_Playing* s);
    virtual void fn_vt2C(Struct_80071684_Playing* s, float v);
    virtual void fn_vt30(Struct_80071684_Playing* s, float v);
    virtual void fn_vt34(Struct_80071684_Playing* s, float v);
    virtual void fn_vt38(Struct_80071684_Playing* s, const Struct_80007C74* p);
    virtual void fn_vt3C(Struct_80071684_Playing* s, const Struct_80007C74* p);
    virtual void fn_vt40(Struct_80071684_Playing* s);
    virtual bool fn_vt44(Struct_80071684_Playing* s);
    virtual void fn_vt48(Struct_80071684_Playing* s, const Struct_80007C74* v);
    virtual void fn_vt4C(Struct_80071684_Playing* s, const Struct_80007C74* v);
    virtual void fn_vt50(Struct_80071684_Playing* s);
    virtual bool fn_vt54(Struct_80071684_Playing* s);
    virtual void fn_vt58(Struct_80071684_Playing* s, int x, float a, float b, float c);
    virtual bool fn_vt5C(Struct_80071684_Playing* s);
    virtual void fn_vt60(const RwV3d* p);
    virtual void fn_vt64(const RwV3d* p);
    virtual void fn_vt68(const RwV3d* v);
    virtual void fn_vt6C(const RwV3d* v);
    virtual void fn_vt70(const Struct_80007BC8* m);
    virtual void fn_vt74(const Struct_80007BC8* m);
    virtual void fn_vt78();
    virtual void fn_vt7C(float dt);
    virtual void fn_vt80(float v);
    virtual void fn_vt84(float v);
    virtual float fn_vt88();
    virtual float fn_vt8C();
    virtual void fn_vt90(float v);
    virtual void fn_vt94(float v);
    virtual void fn_vt98();
    virtual void fn_vt9C();
    virtual void fn_vtA0(bool wait);
    virtual void fn_vtA4(float v);
    virtual bool fn_vtA8();
    virtual void fn_vtAC(bool stereo);

    // Clears sound memory's first block
    void fn_800719A0();
    // Sets the streams' buffers up, and moves them on
    void fn_80073454();
    void fn_80073530();
    // How many streams are playing
    int fn_8007397C();
    // Starts sound playing on a voice (with its pair), at volume v
    Struct_80071684_Handle* fn_800739E8(float v, Struct_80071684_Sound* sound, unsigned char positional);
    // Moves the voices on (from the DSP's callback)
    void fn_800744F8();

    // The music's and the sound effects' volumes, and more of its values
    /* 0x04 */ float unk4;
    /* 0x08 */ float unk8;
    /* 0x0C */ float unkC;
    /* 0x10 */ float unk10;
    /* 0x14 */ float unk14;
    /* 0x18 */ bool unk18;
    // The sounds playing
    /* 0x1C */ Struct_80071684_Playing* unk1C;
    /* 0x20 */ Struct_80071684_Voice unk20[64];
    // The listener: where it is (or what it follows), how fast it moves, and how it's turned
    /* 0x320 */ Struct_80007C74 unk320;
    /* 0x32C */ const RwV3d* unk32C;
    /* 0x330 */ Struct_80007C74 unk330;
    /* 0x33C */ const RwV3d* unk33C;
    /* 0x340 */ Struct_80071684_Matrix unk340;
    /* 0x380 */ const Struct_80007BC8* unk380;
    /* 0x384 */ int unk384[3];
    /* 0x390 */ Struct_8009A2A8 unk390;
    // The loaded sounds (and their memory) and their names
    /* 0x394 */ void* unk394;
    /* 0x398 */ unsigned int unk398;
    /* 0x39C */ Struct_80071684_Sound* unk39C;
    /* 0x3A0 */ unsigned int unk3A0;
    /* 0x3A4 */ Struct_80071684_Name* unk3A4;
    /* 0x3A8 */ Struct_80071684_Names unk3A8;
    // Where sound memory's silence is
    /* 0x3C4 */ unsigned int unk3C4;
    // The file the streamed sounds are in
    /* 0x3C8 */ int unk3C8;
    /* 0x3CC */ void* unk3CC;
    /* 0x3D0 */ Struct_80071684_Stream unk3D0[6];
};

// The screen's size
extern unsigned int lbl_804E5628;
extern unsigned int lbl_804E562C;

// The memory RenderWare uses
extern "C" {
void* fn_80071568(unsigned int size, unsigned int hint);
void fn_80071594(void* p);
void* fn_800715BC(void* p, unsigned int size, unsigned int hint);
void* fn_800715F0(unsigned int n, unsigned int size, unsigned int hint);
}

// Starts RenderWare up (attaching its plugins), and shuts it down
bool fn_80071310();
void fn_8007153C();

#endif
