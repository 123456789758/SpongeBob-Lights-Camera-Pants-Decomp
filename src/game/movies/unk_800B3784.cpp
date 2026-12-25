// The file name is made up (the original's isn't known).
// The movie player (takes an HVQM4 movie apart, decodes its frames into a ring of buffers and hands
// them out in order), the text drawn straight into a frame buffer, and the memory manager (pools of
// fixed-size slots, and the heap that holds them). The names are made up.
// NON-MATCHING: 7 functions
#include "game/movies/unk_800B3784.h"
#include "engine/system/unk_80020014.h"
#include "engine/animation/unk_8001C9D4.h"
#include "dolphin/os.h"
#include "dolphin/vi.h"
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

extern "C" char HVQM4Version[];

// The text's colours (as Y, U and V), and the characters' shapes (8 words each, a nibble a pixel,
// from the space on)
struct Struct_800B4BD4_Colour {
    /* 0x00 */ int unk0;
    /* 0x04 */ int unk4;
    /* 0x08 */ int unk8;
};
extern const Struct_800B4BD4_Colour lbl_80396DC0[8];
extern const unsigned int lbl_803961C0[0xC00 / 4];

// Draws text at a place (in characters) in the text colour
void fn_800B4C64(const unsigned short& x, const unsigned short& y, const char* text, const unsigned int* font);

// How long a frame of the movie is shown, in microseconds (NTSC or PAL)
int lbl_804E56E8 = 0x412B;

// Whether the movies are to stop, the colours text is drawn in, the frame buffer it's drawn into
// (and its width and size), and whether the heap is in use
int lbl_804E6970;
unsigned short lbl_804E6978;
unsigned short lbl_804E697A;
int lbl_804E697C;
unsigned char* lbl_804E6980;
int lbl_804E6984;
char lbl_804E6988;

// 0x800B3784
// Makes a ring of 4 frame buffers of the given size (0 if there's no memory)
Struct_800B3784* fn_800B3784(unsigned int size) {
    unsigned int step = (size + 0x3F) & ~0x3F;
    char* mem = (char*)malloc(step * 4 + 0xC0);
    if (mem == 0) {
        OSReport("HVQM4 bufv alloc error !\n");
        return 0;
    }
    Struct_800B3784_Node* nodes = (Struct_800B3784_Node*)(mem + 0x20);
    unsigned char* buf = (unsigned char*)(((unsigned int)nodes + 0x9F) & ~0x3F);
    for (int i = 0; i < 4; i++) {
        if (i == 0) {
            nodes[i].unk4 = &nodes[3];
            nodes[i].unk0 = &nodes[i + 1];
        } else if (i == 3) {
            nodes[i].unk4 = &nodes[i - 1];
            nodes[i].unk0 = &nodes[0];
        } else {
            nodes[i].unk4 = &nodes[i - 1];
            nodes[i].unk0 = &nodes[i + 1];
        }
        nodes[i].unk8 = 0;
        nodes[i].unk14 = 0;
        nodes[i].unkC = size;
        nodes[i].unk10 = buf;
        buf += size;
        buf = (unsigned char*)(((unsigned int)buf + 0x3F) & ~0x3F);
    }
    Struct_800B3784* pool = (Struct_800B3784*)mem;
    pool->unk0 = nodes;
    pool->unk4 = 0;
    pool->unk8 = 0;
    return pool;
}

// 0x800B3894
// Makes the frame buffers: one for each of the three frames the decoder keeps
int Struct_800B3894::fn_800B3894(int* error) {
    // NON-MATCHING: first draft
    unsigned int samples = unk94.h_samp * unk94.v_samp;
    unk43C = unk94.frame_width * unk94.frame_height * (samples + 2) / samples;
    unkA8 = fn_800B3784(unk43C);
    if (unkA8 == 0) {
        *error = 9;
        return 0;
    }
    if ((unk44C[0].unk10 = unkA8->fn_takeFree()) == 0) {
        OSPanic("HVQM4PlayerEx.cpp", 312, "decv_open(), buff[0].bufv set error !\n");
        *error = 9;
        return 0;
    }
    if ((unk44C[1].unk10 = unkA8->fn_takeFree()) == 0) {
        OSPanic("HVQM4PlayerEx.cpp", 317, "decv_open(), buff[1].bufv set error !\n");
        *error = 9;
        return 0;
    }
    if ((unk44C[2].unk10 = unkA8->fn_takeFree()) == 0) {
        OSPanic("HVQM4PlayerEx.cpp", 322, "decv_open(), buff[2].bufv set error !\n");
        *error = 9;
        return 0;
    }
    unk44C[0].unk0 = 0;
    unk44C[0].unk4 = -1;
    unk44C[1].unk0 = 0;
    unk44C[1].unk4 = -1;
    unk44C[2].unk0 = 0;
    unk44C[2].unk4 = -1;
    unk44C[0].unkC = unk44C[0].unk10->unk10;
    unk44C[1].unkC = unk44C[1].unk10->unk10;
    unk44C[2].unkC = unk44C[2].unk10->unk10;
    unk440 = &unk44C[0];
    unk444 = &unk44C[1];
    unk448 = &unk44C[2];
    return 1;
}

// 0x800B3B90
// Decodes a frame (an I, P or B picture) into the next frame buffer
int Struct_800B3894::fn_800B3B90(unsigned short type, unsigned int* data) {
    unsigned int frame = data[0];
    if (type != 0x30) {
        Struct_800B3B90_Frame* t = unk440;
        unk440 = unk448;
        unk448 = t;
        unk448->unk0 = 0;
    }
    if ((type == 0x20 && unk440->unk0 == 0) || (type == 0x30 && unk440->unk0 == 0 && unk448->unk0 == 0)) {
        return 0;
    }
    switch (type) {
    case 0x10:
        HVQM4DecodeIpic(&unk94, (void*)(data + 1), unk444->unkC);
        unk444->unk0 = 1;
        unk444->unk4 = 1;
        unk444->unk8 = frame;
        break;
    case 0x20:
        HVQM4DecodePpic(&unk94, (void*)(data + 1), unk444->unkC, unk440->unkC);
        unk444->unk0 = 1;
        unk444->unk4 = 1;
        unk444->unk8 = frame;
        break;
    case 0x30:
        HVQM4DecodeBpic(&unk94, (void*)(data + 1), unk444->unkC, unk440->unkC, unk448->unkC);
        unk444->unk0 = 1;
        unk444->unk4 = 1;
        unk444->unk8 = frame;
        break;
    default:
        return 0;
    }
    if (type != 0x30) {
        Struct_800B3B90_Frame* t = unk444;
        unk444 = unk448;
        unk448 = t;
    }
    return 1;
}

// 0x800B3D4C
// Reads the next record of the block: a frame is decoded and queued, a sound is skipped
int Struct_800B3894::fn_800B3D4C() {
    // NON-MATCHING: first draft
    if (unk410 != 0) {
        unk404 = 1;
    }
    if (unk3FC == 4) {
        unk404 = 1;
    } else if (unk3FC == 3) {
        unk404 = 1;
    } else if (unk3FC == 2) {
        unk404 = 1;
    } else {
        unk404 = 0;
    }
    unsigned int records = unk3D8.unk8 + unk3D8.unkC;
    while ((unsigned int)unk3EC < records) {
        unk3EC++;
        if (lbl_804E6970 != 0) {
            return 0;
        }
        // What starts a record: whether it's a frame, the frame's type and its size
        struct {
            /* 0x00 */ unsigned short unk0;
            /* 0x02 */ unsigned short unk2;
            /* 0x04 */ unsigned int unk4;
        } rec;
        if (unk0.fn_800B33B8(&rec, 8) < 8U) {
            return 0;
        }
        unsigned int size = rec.unk4;
        if (size > unk3CC) {
            return 0;
        }
        unsigned int* data = unk3D0;
        if (unk0.fn_800B33B8(data, size) < size || size < 1) {
            return 0;
        }
        unsigned short type = rec.unk2;
        if (rec.unk0 == 1) {
            // Waits for a free buffer
            Struct_800B3784_Node* node;
            while ((node = unkA8->fn_takeFree()) == 0) {
                unk3F8 = 0;
                if (unk3F4 != 0 && unk420 == 0) {
                    unk420 = 1;
                    unk3F0 = 1;
                    if (unk434 != 0) {
                        unk434(this, unk438);
                    }
                }
            }
            unkA8->fn_giveFree(unk444->unk10);
            unk444->unk10 = node;
            unk444->unkC = node->unk10;
            if (!fn_800B3B90(type, data)) {
                return 0;
            }
            fn_queueDecoded();
            return 1;
        }
        if (unk3EC >= 4 && (unk3EC & 1) == 0 && unk404 != 0) {
            return 1;
        }
        if ((unk3EC & 1) == 0) {
            if (unk400 == 0 && unk3FC == 1) {
                unk408++;
                for (;;) {
                    if (unk408 <= 0) {
                        break;
                    }
                    if (lbl_804E6970 != 0 || unk410 != 0) {
                        unk408 = 0;
                        break;
                    }
                }
            }
            unk400 = 0;
        }
    }
    return 1;
}

// 0x800B4184
// Moves the movie on: reads the next block's start when it's done with one, then its next record;
// at the end it queues what's left and waits for it to be shown
void Struct_800B3894::fn_800B4184() {
    unsigned int blocks = unk50.unk18;
    unk430 = unk50.unk24;
    unk420 = 0;
    unk428 = 0;
    if (unk3D4 >= blocks || unk410 != 0 || lbl_804E6970 != 0) {
        if (unk3F4 != 0) {
            fn_queueDecoded();
            int n = 0;
            for (Struct_800B3784_Node* p = unkA8->unk4; p != 0; p = p->unk8) {
                n++;
            }
            unk488 = n;
            unk3F8 = 0;
            if (unk3F0 != 0) {
                while (unkA8->unk4 != 0) {
                }
            }
            unk3F0 = 0;
            unk3F4 = 0;
        }
    } else {
        if (unk3EC < 0) {
            if (unk0.fn_800B33B8(&unk3D8, 0x14) <= 0) {
                unk3D4 = blocks;
                return;
            }
            unk3EC = 0;
        }
        if (!fn_800B3D4C()) {
            unk3EC = -1;
            unk3D4 = blocks;
            return;
        }
        if ((unsigned int)unk3EC >= unk3D8.unk8 + unk3D8.unkC) {
            unk3EC = -1;
            unk3D4++;
        }
    }
}

// Frees a player (and its frame buffers)
static inline void fn_destroyPlayer(Struct_800B3894* p) {
    if (p != 0) {
        p->unk0.fn_800B333C();
        if (p->unkA8 != 0) {
            free(p->unkA8);
            p->unkA8 = 0;
        }
        delete p;
    }
}

// 0x800B43E0
// Makes a player for the movie in the given file: reads its header, checks its version, and sets up
// the decoder and the frame buffers (0 and an error code if any of it goes wrong)
Struct_800B3894* fn_800B43E0(const char* name, char* buffer, unsigned int size, int mode, int* error) {
    int err;
    if (error == 0) {
        error = &err;
    }
    lbl_804E6970 = 0;
    switch (VIGetTvFormat()) {
    case 0:
        lbl_804E56E8 = 0x412B;
        break;
    case 2:
        lbl_804E56E8 = 0x412B;
        break;
    case 1:
        lbl_804E56E8 = 0x4E20;
        break;
    }
    if (buffer == 0 || size < 0x100000) {
        *error = 0xE;
        return 0;
    }
    Struct_800B3894* p = new Struct_800B3894;
    if (p == 0) {
        *error = 1;
        return 0;
    }
    p->unkA8 = 0;
    p->unk3C8 = 0;
    p->unk3D0 = 0;
    p->unk434 = 0;
    p->unk438 = 0;
    p->unk3FC = 0;
    p->unk400 = 0;
    p->unk404 = 0;
    p->unk408 = 0;
    p->unk40C = 0;
    p->unk490 = 0;
    p->unk3D4 = 0;
    p->unk3EC = -1;
    if (!p->unk0.fn_800B31FC(name, buffer, 0x80000)) {
        fn_destroyPlayer(p);
        *error = 2;
        return 0;
    }
    buffer += 0x80000;
    size -= 0x80000;
    if (p->unk0.fn_800B33B8(&p->unk50, 0x44) <= 0) {
        fn_destroyPlayer(p);
        *error = 3;
        return 0;
    }
    if (strncmp(HVQM4Version, p->unk50.unk0, strlen(HVQM4Version)) != 0) {
        fn_destroyPlayer(p);
        *error = 4;
        return 0;
    }
    p->unk414 = 0;
    p->unk418 = 1;
    if (p->unk50.unk34.pad[0] & 3) {
        if ((VIGetTvFormat() == 0 || VIGetTvFormat() == 2) &&
            (p->unk50.unk24 == 0x8256 || p->unk50.unk24 == 0x8257)) {
            p->unk414 = 1;
        }
        if (VIGetTvFormat() == 1 && p->unk50.unk24 == 0x9C40) {
            p->unk414 = 1;
        }
    }
    if (p->unk414 == 1) {
        if (mode == -1) {
            p->unk418 = p->unk50.unk34.pad[0] & 1;
        } else {
            p->unk418 = mode;
        }
    }
    fn_80188758();
    HVQM4InitSeqObj(&p->unk94, &p->unk50.unk34);
    p->unkA0 = p->unk94.frame_width;
    p->unkA4 = p->unk94.frame_height;
    unsigned int work = (HVQM4BuffSize(&p->unk94) + 0x1F) & ~0x1F;
    if (work > size) {
        fn_destroyPlayer(p);
        *error = 5;
        return 0;
    }
    HVQM4SetBuffer(&p->unk94, buffer);
    buffer += work;
    size -= work;
    if (!p->fn_800B3894(error)) {
        fn_destroyPlayer(p);
        return 0;
    }
    p->unk3D0 = (unsigned int*)buffer;
    p->unk3CC = size;
    if (p->unk50.unk28 > size) {
        fn_destroyPlayer(p);
        *error = 7;
        return 0;
    }
    p->unk3F0 = 0;
    p->unk3F4 = 1;
    p->unk3F8 = 1;
    p->unk410 = 0;
    return p;
}

// 0x800B4878
// Ends a player (false, and an error code, if the movies were told to stop)
bool fn_800B4878(Struct_800B3894* player, int* error) {
    bool ok = true;
    fn_destroyPlayer(player);
    if (lbl_804E6970 != 0) {
        if (error != 0) {
            *error = 0xD;
        }
        ok = false;
    }
    return ok;
}

// 0x800B4918
// Always works
bool fn_800B4918(Struct_800B3894* player) {
    return true;
}

// 0x800B4920
// Whether it's playing, its frame's size and the size of a buffer
int Struct_800B3894::fn_800B4920() {
    return unk3F4;
}

// 0x800B4928
int Struct_800B3894::fn_800B4928() {
    return unkA0;
}

// 0x800B4930
int Struct_800B3894::fn_800B4930() {
    return unkA4;
}

// 0x800B4938
// Its memory
unsigned char* Struct_800B3784_Node::fn_800B4938() {
    return unk10;
}

// 0x800B4940
// The next decoded frame to show (0 if there's none yet); while it's catching up it takes the
// newest one
Struct_800B3784_Node* Struct_800B3894::fn_800B4940() {
    Struct_800B3784_Node* n;
    if (lbl_804E6970 != 0) {
        while ((n = unkA8->fn_dequeue()) != 0) {
        }
    } else {
        n = unkA8->fn_dequeue();
        if (n != 0 && unk40C != 0) {
            Struct_800B3784_Node* newer;
            while ((newer = unkA8->fn_dequeue()) != 0) {
                n = newer;
            }
        }
        if (n == 0) {
            unk490++;
        }
    }
    return n;
}

// 0x800B4A40
// Whether it's stopped
bool Struct_800B3894::fn_800B4A40() {
    return unk3FC == 0;
}

// 0x800B4A50
// Stops it: drops the frames waiting
bool Struct_800B3894::fn_800B4A50() {
    if (unk3FC != 0) {
        while (unkA8->fn_dequeue() != 0) {
        }
        unk3F8 = 1;
    }
    unk3FC = 0;
    unk40C = 0;
    if (unk408 > 0) {
        unk408--;
    }
    return true;
}

// 0x800B4AC8
// Starts it playing
bool Struct_800B3894::fn_800B4AC8() {
    unk3FC = 1;
    unk400 = 1;
    unk40C = 0;
    if (unk408 > 0) {
        unk408--;
    }
    return true;
}

// 0x800B4AF8
// Tells it to end
bool Struct_800B3894::fn_800B4AF8() {
    unk410 = 1;
    unk404 = 1;
    return true;
}

// 0x800B4B0C
// Sets the frame buffer's width and its size in bytes
void fn_800B4B0C(int width, int size) {
    lbl_804E697C = width;
    lbl_804E6984 = size;
}

// 0x800B4B18
// Sets the frame buffer text is drawn into
void fn_800B4B18(unsigned char* buffer) {
    lbl_804E6980 = buffer;
}

// 0x800B4B20
// Draws formatted text at a place
void fn_800B4B20(unsigned short x, unsigned short y, const char* format, ...) {
    char buffer[256];
    va_list args;
    va_start(args, format);
    vsprintf(buffer, format, args);
    va_end(args);
    fn_800B4C64(x, y, buffer, lbl_803961C0);
}

// 0x800B4BD4
// Sets the colour text is drawn in
void fn_800B4BD4(int colour) {
    int y = lbl_80396DC0[colour].unk0 << 8;
    lbl_804E697A = y + lbl_80396DC0[colour].unk4;
    lbl_804E6978 = y + lbl_80396DC0[colour].unk8;
}

// 0x800B4C08
// Fills the frame buffer with a colour
void fn_800B4C08(int colour) {
    int y = lbl_80396DC0[colour].unk0;
    int u = lbl_80396DC0[colour].unk4;
    int v = lbl_80396DC0[colour].unk8;
    unsigned int pixel = (y << 24) + (u << 16) + (y << 8) + v;
    for (unsigned int* p = (unsigned int*)lbl_804E6980; p < (unsigned int*)(lbl_804E6980 + lbl_804E6984); p++) {
        *p = pixel;
    }
}

// 0x800B4C64
// Draws text into the frame buffer: each character is 8 by 8 pixels of the font, each drawn as 2 by
// 2 on the screen.
// The original looks hand-written in assembly, so it's left as C++ here: it saves r14 to r31 with
// stmw but only uses r14 to r16 of them, stores its arguments on the stack and reads one of them
// back, addresses the small-data variables with lis/@ha, and counts with li 1 and subf.
void fn_800B4C64(const unsigned short& x, const unsigned short& y, const char* text, const unsigned int* font) {
    // NON-MATCHING: first draft
    unsigned int colour = (lbl_804E697A & 0xFFFF) | (lbl_804E697A << 16);
    unsigned int* cell = (unsigned int*)lbl_804E6980 + (x << 3) + (y << 3) * lbl_804E697C;
    for (const char* c = text; *c != 0; c++) {
        const unsigned int* glyph = font + (*c - 0x20) * 8;
        unsigned int* line = cell;
        for (int row = 0; row < 8; row++) {
            unsigned int bits = glyph[row];
            for (int col = 0; col < 8; col++) {
                if ((int)bits < 0) {
                    line[col] = colour;
                    line[col + lbl_804E697C / 2] = colour;
                }
                bits <<= 4;
            }
            line += lbl_804E697C;
        }
        cell += 8;
    }
}

// 0x800B4DA0
// The heap: its pools set up, with no regions yet
Struct_800B4DA0::Struct_800B4DA0() {
    unk0 = 0;
    fn_800B4F20();
}

// 0x800B4E3C
Struct_800B4E78::~Struct_800B4E78() {
}

// 0x800B4E78
// The pools: their rings and lists start out empty
Struct_800B4E78::Struct_800B4E78() {
    unk4.unk0 = &unk4;
    unk4.unk4 = &unk4;
}

// 0x800B4E88
// Frees its chunks
Struct_800B4DA0::~Struct_800B4DA0() {
    fn_800B4F20();
}

// 0x800B4F20
// Frees all the chunks and sets the pools up with their sizes
void Struct_800B4DA0::fn_800B4F20() {
    if (unk0 != 0) {
        for (int i = 0; i < unk8; i++) {
            free((void*)unk0[i].unk0);
        }
        free(unk0);
        unk0 = 0;
    }
    unk4 = 0;
    unk8 = 0;
    unk178[0].fn_init(8);
    unk178[1].fn_init(0x10);
    unk178[2].fn_init(0x20);
    unk178[3].fn_init(0x30);
    unk178[4].fn_init(0x40);
    unkD0[0].fn_800B5CA4(0x60);
    unkD0[1].fn_800B5CA4(0x80);
    unkD0[2].fn_800B5CA4(0xC0);
    unkD0[3].fn_800B5CA4(0x100);
    unkD0[4].fn_800B5CA4(0x180);
    unkD0[5].fn_800B5CA4(0x200);
    unkC[0].fn_800B5AD4(0x300);
    unkC[1].fn_800B5AD4(0x400);
    unkC[2].fn_800B5AD4(0x600);
    unkC[3].fn_800B5AD4(0x800);
    unkC[4].fn_800B5AD4(0xC00);
    unkC[5].fn_800B5AD4(0x1000);
    unkC[6].fn_800B5AD4(0x1800);
}

// 0x800B50C0
// Allocates size bytes from a heap: from the pool for the size, or (for big sizes, or when flags is
// 0 for the large sizes) from the system with a header in front
void* Struct_800B4DA0::fn_800B50C0(unsigned long size, int flags) {
    void* p;
    lbl_804E6988 = 1;
    if (size == 0) {
        size = 1;
    }
    int n = size - 1;
    if (n & ~0x3F) {
        if (n & ~0xFF) {
            if (n > 0x17F) {
                if (n & ~0x1FF) {
                    if (flags == 0 || n > 0x17FF) {
                        char* raw = (char*)malloc(size + 0x28);
                        char* aligned = (char*)(((unsigned int)raw + 0x27) & ~0x1F);
                        Struct_800B50C0* header = (Struct_800B50C0*)aligned - 1;
                        header->unk4 = raw;
                        header->unk0 = size;
                        p = aligned;
                    } else if (n > 0x7FF) {
                        if (n > 0xFFF) {
                            p = fn_takeLarge(&unkC[6]);
                        } else if (n > 0xBFF) {
                            p = fn_takeLarge(&unkC[5]);
                        } else {
                            p = fn_takeLarge(&unkC[4]);
                        }
                    } else if (n > 0x3FF) {
                        if (n > 0x5FF) {
                            p = fn_takeLarge(&unkC[3]);
                        } else {
                            p = fn_takeLarge(&unkC[2]);
                        }
                    } else if (n > 0x2FF) {
                        p = fn_takeLarge(&unkC[1]);
                    } else {
                        p = fn_takeLarge(&unkC[0]);
                    }
                } else {
                    p = fn_takeMedium(&unkD0[5]);
                }
            } else {
                p = fn_takeMedium(&unkD0[4]);
            }
        } else if (n & ~0x7F) {
            if (n > 0xBF) {
                p = fn_takeMedium(&unkD0[3]);
            } else {
                p = fn_takeMedium(&unkD0[2]);
            }
        } else if (n > 0x5F) {
            p = fn_takeMedium(&unkD0[1]);
        } else {
            p = fn_takeMedium(&unkD0[0]);
        }
    } else if (n & ~0x1F) {
        if (n > 0x2F) {
            p = fn_takeSmall(&unk178[4]);
        } else {
            p = fn_takeSmall(&unk178[3]);
        }
    } else if (n & ~0xF) {
        p = fn_takeSmall(&unk178[2]);
    } else if (n & ~0x7) {
        p = fn_takeSmall(&unk178[1]);
    } else {
        p = fn_takeSmall(&unk178[0]);
    }
    lbl_804E6988 = 0;
    return p;
}

// 0x800B576C
// Resizes a block: the same block if it still fits, otherwise a new one with the old contents (size
// 0 frees it)
void* Struct_800B4DA0::fn_800B576C(void* p, unsigned int newSize, int flags) {
    // NON-MATCHING: first draft
    int size = newSize;
    lbl_804E6988 = 1;
    Struct_800B5A34* region = fn_800B5A34((unsigned int)p);
    if (region != 0) {
        int kind = region->unkC;
        int capacity;
        if (kind == 0) {
            capacity = region->unk8_small->unkC->unk0;
        } else if (kind == 1) {
            capacity = region->unk8->unk10->unk0;
        } else {
            capacity = region->unk8->unk10->unk0;
        }
        if (size == 0) {
            if (kind == 0) {
                fn_800B5E74(region->unk8_small, p);
            } else if (kind == 1) {
                fn_800B5CD0(region->unk8, p);
            } else {
                fn_800B5B00(region->unk8, p);
            }
            lbl_804E6988 = 0;
            return 0;
        }
        if (size <= capacity) {
            lbl_804E6988 = 0;
            return p;
        }
        lbl_804E6988 = 0;
        void* q = fn_800B50C0(size, flags);
        lbl_804E6988 = 1;
        memcpy(q, p, capacity < size ? capacity : size);
        lbl_804E6988 = 0;
        fn_800B5974(p);
        return q;
    }
    // A block from the system
    int capacity = 0;
    char* raw = 0;
    if (p != 0) {
        raw = ((Struct_800B50C0*)p - 1)->unk4;
        capacity = ((Struct_800B50C0*)p - 1)->unk0;
    }
    if (size == 0) {
        if (raw != 0) {
            free(raw);
        }
        lbl_804E6988 = 0;
        return 0;
    }
    if (size <= capacity) {
        lbl_804E6988 = 0;
        return p;
    }
    lbl_804E6988 = 0;
    void* q = fn_800B50C0(size, flags);
    lbl_804E6988 = 1;
    memcpy(q, p, capacity < size ? capacity : size);
    if (raw != 0) {
        free(raw);
    }
    lbl_804E6988 = 0;
    return q;
}

// 0x800B5974
// Frees a block
void Struct_800B4DA0::fn_800B5974(void* p) {
    if (p == 0) {
        return;
    }
    lbl_804E6988 = 1;
    Struct_800B5A34* region = fn_800B5A34((unsigned int)p);
    if (region != 0) {
        if (region->unkC == 0) {
            fn_800B5E74(region->unk8_small, p);
        } else if (region->unkC == 1) {
            fn_800B5CD0(region->unk8, p);
        } else {
            fn_800B5B00(region->unk8, p);
        }
    } else {
        free(((Struct_800B50C0*)p - 1)->unk4);
    }
    lbl_804E6988 = 0;
}

// 0x800B5A20
// Checks the heap (nothing to check)
void Struct_800B4DA0::fn_800B5A20() {
}

// 0x800B5A24
// Compares two regions by where they start
static int fn_800B5A24(const void* a, const void* b) {
    return *(const int*)a - *(const int*)b;
}

// 0x800B5A34
// The region an address is in, by a binary search of the table
Struct_800B5A34* Struct_800B4DA0::fn_800B5A34(unsigned int p) {
    int lo = 0;
    int hi = unk8 - 1;
    if (unk8 == 0) {
        return 0;
    }
    if (p < unk0[0].unk0) {
        return 0;
    }
    if (p >= unk0[hi].unk4) {
        return 0;
    }
    while (hi >= lo) {
        int mid = (lo + hi) >> 1;
        Struct_800B5A34* r = &unk0[mid];
        if (p >= r->unk0 && p < r->unk4) {
            return r;
        }
        if (p < r->unk0) {
            hi = mid - 1;
        } else {
            lo = mid + 1;
        }
    }
    return 0;
}

// 0x800B5AD4
// Sets a large pool's slot size
void Struct_800B6070::fn_800B5AD4(int size) {
    unk0 = size;
    unk4.unk0 = &unk4;
    unk4.unk4 = &unk4;
    unk18 = 0x6000 / size;
    unkC.unk0 = &unkC;
    unkC.unk4 = &unkC;
}

// 0x800B5B00
// Gives a slot back to its large pool
void Struct_800B4DA0::fn_800B5B00(Struct_800B5B34* chunk, void* p) {
    Struct_800B5B34_Slot* slot = (Struct_800B5B34_Slot*)p;
    Struct_800B5B00* pool = chunk->unk10;
    slot->unk8 = chunk;
    slot->unk4 = pool->unkC.unk4;
    slot->unk0 = &pool->unkC;
    pool->unkC.unk4->unk0 = slot;
    pool->unkC.unk4 = slot;
    chunk->unkC--;
}

// Adds a region to the table (making room for 0x80 more when it's full), and keeps it in order
inline void Struct_800B4DA0::fn_addRegion(Struct_800B5A34 r) {
    if (unk8 >= unk4) {
        int capacity = unk4 + 0x80;
        Struct_800B5A34* grown = (Struct_800B5A34*)malloc(capacity * sizeof(Struct_800B5A34));
        memcpy(grown, unk0, unk4 * sizeof(Struct_800B5A34));
        unk4 = capacity;
        if (unk0 != 0) {
            free(unk0);
        }
        unk0 = grown;
    }
    unk0[unk8++] = r;
    if (unk8 > 1) {
        qsort(unk0, unk8, sizeof(Struct_800B5A34), fn_800B5A24);
    }
}

// 0x800B5B34
// Gets a chunk for a large pool and puts its slots in the pool's ring of free ones
void Struct_800B4DA0::fn_800B5B34(Struct_800B6070* pool) {
    // NON-MATCHING: first draft
    char* mem = (char*)malloc(0x6033);
    Struct_800B5B34* chunk = (Struct_800B5B34*)mem;
    chunk->unk8 = (char*)(((unsigned int)mem + 0x33) & ~0x1F);
    chunk->unk0.unk4 = pool->unk4.unk4;
    chunk->unk0.unk0 = &pool->unk4;
    pool->unk4.unk4->unk0 = &chunk->unk0;
    pool->unk4.unk4 = &chunk->unk0;
    chunk->unk10 = pool;
    chunk->unkC = 0;
    for (int i = 0; i < 0x6000; i += pool->unk0) {
        Struct_800B5B34_Slot* slot = (Struct_800B5B34_Slot*)(chunk->unk8 + i);
        slot->unk8 = chunk;
        slot->unk4 = pool->unkC.unk4;
        slot->unk0 = &pool->unkC;
        pool->unkC.unk4->unk0 = slot;
        pool->unkC.unk4 = slot;
    }
    Struct_800B5A34 region;
    region.unk0 = (unsigned int)mem;
    region.unk4 = (unsigned int)mem + 0x6033;
    region.unkC = 2;
    region.unk8 = chunk;
    fn_addRegion(region);
}

// 0x800B5CA4
// Sets a medium pool's slot size
void Struct_800B6018::fn_800B5CA4(int size) {
    unk0 = size;
    unk4.unk0 = &unk4;
    unk4.unk4 = &unk4;
    unk18 = 0x3000 / size;
    unkC.unk0 = &unkC;
    unkC.unk4 = &unkC;
}

// 0x800B5CD0
// Gives a slot back to its medium pool
void Struct_800B4DA0::fn_800B5CD0(Struct_800B5B34* chunk, void* p) {
    Struct_800B5B34_Slot* slot = (Struct_800B5B34_Slot*)p;
    Struct_800B5B00* pool = chunk->unk10;
    slot->unk8 = chunk;
    slot->unk4 = pool->unkC.unk4;
    slot->unk0 = &pool->unkC;
    pool->unkC.unk4->unk0 = slot;
    pool->unkC.unk4 = slot;
    chunk->unkC--;
}

// 0x800B5D04
// Gets a chunk for a medium pool and puts its slots in the pool's ring of free ones
void Struct_800B4DA0::fn_800B5D04(Struct_800B6018* pool) {
    // NON-MATCHING: first draft
    char* mem = (char*)malloc(0x3033);
    Struct_800B5B34* chunk = (Struct_800B5B34*)mem;
    chunk->unk8 = (char*)(((unsigned int)mem + 0x33) & ~0x1F);
    chunk->unk0.unk4 = pool->unk4.unk4;
    chunk->unk0.unk0 = &pool->unk4;
    pool->unk4.unk4->unk0 = &chunk->unk0;
    pool->unk4.unk4 = &chunk->unk0;
    chunk->unk10 = pool;
    chunk->unkC = 0;
    for (int i = 0; i < 0x3000; i += pool->unk0) {
        Struct_800B5B34_Slot* slot = (Struct_800B5B34_Slot*)(chunk->unk8 + i);
        slot->unk8 = chunk;
        slot->unk4 = pool->unkC.unk4;
        slot->unk0 = &pool->unkC;
        pool->unkC.unk4->unk0 = slot;
        pool->unkC.unk4 = slot;
    }
    Struct_800B5A34 region;
    region.unk0 = (unsigned int)mem;
    region.unk4 = (unsigned int)mem + 0x3033;
    region.unkC = 1;
    region.unk8 = chunk;
    fn_addRegion(region);
}

// 0x800B5E74
// Gives a slot back to its small pool
void Struct_800B4DA0::fn_800B5E74(Struct_800B5E88* chunk, void* p) {
    Struct_800B4E78* pool = chunk->unkC;
    *static_cast<void**>(p) = pool->unkC;
    pool->unkC = p;
}

// 0x800B5E88
// Gets a chunk for a small pool and puts its slots in the pool's list of free ones
void Struct_800B4DA0::fn_800B5E88(Struct_800B4E78* pool) {
    // NON-MATCHING: first draft
    char* mem = (char*)malloc(0x182F);
    Struct_800B5E88* chunk = (Struct_800B5E88*)mem;
    chunk->unk8 = (char*)(((unsigned int)mem + 0x2F) & ~0x1F);
    chunk->unk0.unk4 = pool->unk4.unk4;
    chunk->unk0.unk0 = &pool->unk4;
    pool->unk4.unk4->unk0 = &chunk->unk0;
    pool->unk4.unk4 = &chunk->unk0;
    chunk->unkC = pool;
    for (int i = 0; i < 0x1800; i += pool->unk0) {
        void** slot = (void**)(chunk->unk8 + i);
        *slot = pool->unkC;
        pool->unkC = slot;
    }
    Struct_800B5A34 region;
    region.unk0 = (unsigned int)mem;
    region.unk4 = (unsigned int)mem + 0x182F;
    region.unkC = 0;
    region.unk8_small = chunk;
    fn_addRegion(region);
}

// 0x800B5FDC
Struct_800B6018::~Struct_800B6018() {
}

// 0x800B6018
Struct_800B6018::Struct_800B6018() {
    unk4.unk0 = &unk4;
    unk4.unk4 = &unk4;
    unkC.unk0 = &unkC;
    unkC.unk4 = &unkC;
}

// 0x800B6034
Struct_800B6070::~Struct_800B6070() {
}

// 0x800B6070
Struct_800B6070::Struct_800B6070() {
    unk4.unk0 = &unk4;
    unk4.unk4 = &unk4;
    unkC.unk0 = &unkC;
    unkC.unk4 = &unkC;
}
