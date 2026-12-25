#ifndef ENGINE_UNK_80071310_H
#define ENGINE_UNK_80071310_H

#include "engine/sound/unk_8007490C.h"
#include "engine/math/unk_80093884.h"
#include "engine/util/unk_8009A140.h"
#include "dolphin/ax.h"
#include "dolphin/ar.h"
#include "dolphin/dvd.h"

// The sound system (unk_80071310.cpp), and starting RenderWare up and its memory. Placeholder names
// throughout.

class Struct_80071684;

// A sound in the loaded sounds: where it is in sound memory, its size, flags (1 streamed, 2 a pair
// with the next, 8 looped, 0x400 the second of a pair), its rate, and its ADPCM state
struct Struct_80071684_Sound {
    unsigned int unk0;
    unsigned int unk4;
    unsigned int unk8;
    unsigned int unkC;
    unsigned int unk10;
    AXPBADPCM unk14;
    AXPBADPCMLOOP unk3C;
    unsigned short unk42;
};

// A name for a sound: the sound, its flags, its volume and pitch, and its distances
struct Struct_80071684_Name {
    const char* unk0;
    unsigned int unk4;
    unsigned int unk8;
    float unkC;
    float unk10;
    float unk14;
    float unk18;
};

struct Struct_80071684_Voice;
struct Struct_80071684_Stream;

// A sound playing on a voice (a ring of them for a pair)
struct Struct_80071684_Handle {
    Struct_80071684_Handle(Struct_80071684_Sound* sound, Struct_80071684_Stream* stream,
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

    Struct_80071684_Sound* unk0;
    Struct_80071684_Stream* unk4;
    Struct_80071684_Voice* unk8;
    Struct_80071684_Handle* unkC;
};

// A voice: what's happening to it (1 start, 2 playing, 3 playing and watched, 4 stopped, 5 free it,
// 6 pause, 7 paused, 8 resume), the voice and its handle
struct Struct_80071684_Voice {
    unsigned int unk0;
    AXVPB* unk4;
    Struct_80071684_Handle* unk8;
};

// A buffer of a stream being read from disc
struct Struct_80071684_Buffer {
    unsigned int unk0;
    DVDFileInfo unk4;
    bool unk40;
};

// A sound streamed from disc through two buffers
struct Struct_80071684_Stream {
    // Stops it
    void fn_800738EC();
    // Moves it on: reads its next buffer, or copies a read one to sound memory
    void fn_80073704();

    int unk0;
    int unk4;
    int unk8;
    int unkC;
    ARQRequest unk10;
    unsigned int unk30;
    unsigned int unk34;
    Struct_80071684_Sound* unk38;
    Struct_80071684_Handle* unk3C;
    Struct_80071684_Playing* unk40;
    Struct_80071684_Buffer unk44[2];
    int unkCC[2];
};

// A sound being played
struct Struct_80071684_Playing {
    Struct_80071684_Playing* unk0;
    Struct_80071684_Handle* unk4;
    Struct_80071684_Callback unk8;
    void* unkC;
    Struct_80007C74 unk10;
    const Struct_80007C74* unk1C;
    Struct_80007C74 unk20;
    const Struct_80007C74* unk2C;
    float unk30;
    float unk34;
    float unk38;
    float unk3C;
    float unk40;
    float unk44;
    float unk48;
    float unk4C;
    float unk50;
    float unk54;
    unsigned short unk58;
    bool unk5A;
    bool unk5B;
    bool unk5C;
    bool unk5D;
    bool unk5E;
    bool unk5F;
    bool unk60;
    bool unk61;
    bool unk62;
    bool unk63;
    bool unk64;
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
    Struct_80071684_Handle* fn_800739E8(float v, Struct_80071684_Sound* sound, bool pair);
    // Moves the voices on (from the DSP's callback)
    void fn_800744F8();

    // The music's and the sound effects' volumes, and more of its values
    float unk4;
    float unk8;
    float unkC;
    float unk10;
    float unk14;
    bool unk18;
    // The sounds playing
    Struct_80071684_Playing* unk1C;
    Struct_80071684_Voice unk20[64];
    // The listener: where it is (or what it follows), how fast it moves, and how it's turned
    Struct_80007C74 unk320;
    const RwV3d* unk32C;
    Struct_80007C74 unk330;
    const RwV3d* unk33C;
    Struct_80007BC8 unk340;
    const Struct_80007BC8* unk380;
    int unk384[3];
    Struct_8009A2A8 unk390;
    // The loaded sounds (and their memory) and their names
    void* unk394;
    unsigned int unk398;
    Struct_80071684_Sound* unk39C;
    unsigned int unk3A0;
    Struct_80071684_Name* unk3A4;
    Struct_80093884 unk3A8;
    // Where sound memory's silence is
    unsigned int unk3C4;
    // The file the streamed sounds are in
    int unk3C8;
    void* unk3CC;
    Struct_80071684_Stream unk3D0[6];
};

// The screen's size
extern unsigned int lbl_804E5628;
extern unsigned int lbl_804E562C;

// The memory RenderWare uses
extern "C" {
void* fn_80071568(unsigned int size);
void fn_80071594(void* p);
void* fn_800715BC(void* p, unsigned int size);
void* fn_800715F0(unsigned int n, unsigned int size);
}

// Starts RenderWare up (attaching its plugins), and shuts it down
bool fn_80071310();
void fn_8007153C();

#endif
