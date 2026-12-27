// The file name is made up (the original's isn't known).
// The movie player: it takes an HVQM4 movie apart, decodes its frames into a ring of buffers and hands
// them out in order. The names are made up.
#include "game/movies/unk_800B3784.h"
#include "engine/animation/unk_8001C9D4.h"
#include "dolphin/os.h"
#include "dolphin/vi.h"
#include <stdlib.h>
#include <string.h>

extern "C" char HVQM4Version[];

// How long a frame of the movie is shown, in microseconds (NTSC or PAL)
int lbl_804E56E8 = 0x412B;

// Whether the movies are to stop
int lbl_804E6970;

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
    unsigned int samples = unk94.h_samp * unk94.v_samp;
    unsigned int pixels = unk94.frame_width * unk94.frame_height;
    unk43C = pixels * (samples + 2) / samples;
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
        HVQM4DecodeIpic(&unk94, data + 1, unk444->unkC);
        unk444->unk0 = 1;
        unk444->unk4 = 1;
        unk444->unk8 = frame;
        break;
    case 0x20:
        HVQM4DecodePpic(&unk94, data + 1, unk444->unkC, unk440->unkC);
        unk444->unk0 = 1;
        unk444->unk4 = 1;
        unk444->unk8 = frame;
        break;
    case 0x30:
        HVQM4DecodeBpic(&unk94, data + 1, unk444->unkC, unk440->unkC, unk448->unkC);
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
    unsigned int* data;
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
        if (unk0.fn_800B33B8(&rec, sizeof(rec)) < sizeof(rec)) {
            return 0;
        }
        unsigned int size = rec.unk4;
        if (size > unk3CC) {
            return 0;
        }
        data = unk3D0;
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
int Struct_800B3894::fn_800B4A40() {
    return unk3FC != 0 ? 0 : 1;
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
