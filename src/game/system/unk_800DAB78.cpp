// The file name is made up (the original's isn't known).
// The game's entry point: main starts the engine, then loops over the game's states (a level, the
// menus, the minigames), loading each one and running its frames until it ends; and which state to
// run next. The names are made up.
#include "game/system/unk_800DA9D0.h"
#include "game/system/unk_800DAB78.h"
#include "engine/text/unk_80020014.h"
#include "engine/system/unk_8002096C.h"
#include "engine/math/unk_80093884.h"
#include "engine/memory/unk_8009597C.h"
#include "engine/util/unk_8009C08C.h"
#include "engine/scripts/unk_8006D004.h"
#include "engine/text/unk_800A14C0.h"
#include "game/system/unk_800C5388.h"
#include "game/system/unk_800D4714.h"
#include "game/system/unk_800B04CC.h"
#include "game/system/unk_800C5BDC.h"
#include "game/system/unk_800FD4DC.h"
#include "game/menus/unk_801F8B5C.h"
#include "game/unk_ids.h"
#include "game/system/unk_800D5EF0.h"
#include "gmMachine.h"
#include "dolphin/os.h"
#include <stdlib.h>
#include <string.h>

// unk_800A0260.cpp, unk_80054EDC.cpp and unk_80065254.cpp: the engine's other
// start-up and per-frame functions
void fn_800A0260();
void fn_800A0294();
void fn_80054EDC(void* mem, int size);
void fn_80054EE8();
void fn_800687B8();
bool fn_80067D4C();

// RenderWare (only the parts used)
extern "C" {
RwMatrixTag* RwMatrixOptimize(RwMatrixTag* m, const void* tolerance);
RwCamera* RwCameraClear(RwCamera* camera, RwRGBA* colour, int clearMode);
RwCamera* RwCameraShowRaster(RwCamera* camera, void* dev, unsigned int flags);
}
// The camera (unk_8002096C.cpp)
extern RwCamera* lbl_804E6754;

// Registers the libraries (unk_8006933C.cpp)
extern void (*lbl_804E6808)(gmMachine*);

// The seconds the last frame took, whether the state to run changed, which level to run and which
// kind of state it is (0 a level, 1 and 2 menus, 5 the boot movie)
float lbl_804E69F0;
bool lbl_804E69F4;
int lbl_804E69F8;
int lbl_804E69FC;

// The button assignments for the four pads
const unsigned char lbl_80387560[0x7C] = {
    0x09, 0x0A, 0x0B, 0x0C, 0x00, 0x04, 0x03, 0x01, 0x0D, 0x0E, 0x06, 0x05, 0x06, 0x00, 0x04, 0x06,
    0x03, 0x01, 0x00, 0x03, 0x04, 0x01, 0x01, 0x04, 0x03, 0x00, 0x0D, 0x0E, 0x00, 0x03, 0x01, 0x00,
    0x00, 0x03, 0x01, 0x0D, 0x0E, 0x00, 0x04, 0x03, 0x00, 0x00, 0x01, 0x00, 0x01, 0x00, 0x00, 0x00,
    0x0D, 0x0D, 0x0E, 0x0E, 0x00, 0x03, 0x01, 0x00, 0x03, 0x00, 0x03, 0x01, 0x01, 0x04, 0x00, 0x03,
    0x00, 0x03, 0x01, 0x00, 0x03, 0x03, 0x01, 0x01, 0x04, 0x00, 0x03, 0x01, 0x04, 0x00, 0x00, 0x03,
    0x01, 0x00, 0x03, 0x01, 0x00, 0x01, 0x03, 0x00, 0x00, 0x03, 0x01, 0x04, 0x03, 0x00, 0x01, 0x04,
    0x00, 0x03, 0x01, 0x00, 0x03, 0x01, 0x00, 0x00, 0x00, 0x03, 0x01, 0x00, 0x03, 0x01, 0x09, 0x0A,
    0x0B, 0x0C, 0x00, 0x03, 0x01, 0x04, 0x00, 0x01, 0x03, 0x00, 0x01, 0x03,
};

// 0x800DAB78
// The level to run
int fn_800DAB78() {
    return lbl_804E69F8;
}

// 0x800DAB80
// Runs a level next
void fn_800DAB80(int level) {
    lbl_804E69FC = 0;
    lbl_804E69F8 = level;
    lbl_804E69F4 = true;
}

// 0x800DAB98
// Runs another kind of state next
void fn_800DAB98(int state) {
    lbl_804E69F8 = 0;
    lbl_804E69F4 = true;
    lbl_804E69FC = state;
}

// The files of the PlayStation 2's modules, and the arguments they're started with. Nothing uses
// it here, but its strings are still in the game. Only the strings are known: the table they're
// written as is a guess
struct Struct_800DABB0_Module {
    /* 0x00 */ const char* unk0;
    /* 0x04 */ const char* unk4;
};
static const Struct_800DABB0_Module lbl_modules[] = {
    {"libsd.irx", ""},
    {"his.irx", ""},
    {"sio2man.irx", ""},
    {"mtapman.irx", ""},
    {"padman.irx", "thpri=50,56"},
    {"mcman.irx", ""},
    {"mcserv.irx", ""},
};

// A seed for the random numbers from a date and time: the sum of its six numbers
static inline unsigned int fn_seed(const Struct_8009C120& d) {
    const int* p = (const int*)&d;
    unsigned int seed = 0;
    for (int i = 0; i < 6; i++) {
        seed += p[i];
    }
    return seed;
}

// Clears the screen to black
static inline void fn_clearScreen() {
    if (lbl_804E6754 != 0) {
        RwCamera* camera = lbl_804E6754;
        RwRGBA clear = {0, 0, 0, 0};
        clear.alpha = 0xFF;
        for (unsigned int i = 0; i < 3; i++) {
            RwCameraClear(camera, &clear, 1);
            RwCameraShowRaster(camera, 0, 0);
        }
    }
}

// 0x800DABB0
// Starts everything up, runs the game's states one after another until one asks to quit, and shuts
// everything down
int main() {
    char product[16] = "";
    fn_800B05AC();
    lbl_804E6808 = fn_800DA6FC;
    bool first = true;
    lbl_804E69F8 = 0;
    int bytes = lbl_804E6A10 * 4 + lbl_804E6A0C * ((lbl_804E6A08 << 5) + 0x24);
    // The room for each of the save's streams: three times the above (and 0x2C0), 0xAE00 more, and
    // sizeof(int) - 1 to round up to the words counted below
    bytes = (bytes + 0x2C0) * 3 + 0xAE00 + sizeof(int) - 1;
    fn_800D47F0()->fn_800D4714((bytes / 4 + 1) * 4 + 0xF00);
    fn_80020014();

    while (true) {
        if (!first && lbl_804E69F8 == -1) {
            break;
        }
        fn_800A0260();
        fn_8002096C();
        fn_801FC7F0(3);
        if (first) {
            first = false;
            lbl_804E69FC = 1;
            OSCalendarTime t;
            OSTicksToCalendarTime(OSGetTime(), &t);
            Struct_8009C120 now(t.year, t.mon, t.mday, t.hour, t.min, t.sec);
            srand(fn_seed(now));
            lbl_804E69FC = 1;
        }
        // The minigame level gets a block of memory to itself
        void* block = 0;
        if (lbl_804E69F8 >= 0) {
            if (strcmp((const char*)fn_800C5BDC(lbl_804E69F8), "mg_1008") == 0) {
                block = malloc(0x300020);
                if (block != 0) {
                    fn_80054EDC((void*)(((unsigned int)block + 0x1F) & ~0x1F), 0x300000);
                }
            }
        }
        lbl_804E675C->fn_vt18(0, lbl_80387560, 0);
        lbl_804E675C->fn_vt18(1, lbl_80387560, 0);
        lbl_804E675C->fn_vt18(2, lbl_80387560, 0);
        lbl_804E675C->fn_vt18(3, lbl_80387560, 0);
        lbl_804E675C->fn_vt10(0, true);
        lbl_804E675C->fn_vt10(1, true);
        lbl_804E675C->fn_vt10(2, true);
        lbl_804E675C->fn_vt10(3, true);
        Struct_8009C0AC timer;
        timer.fn_restart();
        if (fn_80099558("Data\\boot.pak") != 0) {
            fn_8006DDC0("boot.str");
            if (fn_800C8B94() == 0) {
                Struct_8009A2A8 name = fn_8006E210("997-1");
                if (name.fn_length() > 0 && name.fn_length() < 16 &&
                    strcmp(name.fn_80069074(), "997-1") != 0) {
                    strcpy(product, name.fn_80069074());
                    fn_800C8B9C(product);
                }
            }
            fn_801FC7F0(3);
        }
        fn_800C5DF0();

        // Runs the state's frames until it's over, or waits for the state to load
        bool started = false;
        bool waiting = true;
        while (true) {
            if (!waiting) {
                lbl_804E69F0 = timer.fn_lap();
                fn_800C746C(lbl_804E69F0);
                if (lbl_804E69F4) {
                    lbl_804E69F4 = false;
                    if (!started) {
                        started = true;
                        fn_800687B8();
                    }
                }
                if (started) {
                    waiting = !fn_80067D4C();
                }
            } else if (!started) {
                bool failed = true;
                if (lbl_804E69FC != 0) {
                    switch (lbl_804E69FC) {
                    case 2:
                        if (fn_800C7B8C(-1) && fn_800C76C8(4)) {
                            waiting = false;
                        }
                        break;
                    case 1:
                        if (fn_800C7B8C(-1) && fn_800C76C8(3)) {
                            waiting = false;
                        }
                        break;
                    case 5:
                        if (fn_800C7B8C(-1) && fn_800C76C8(8)) {
                            waiting = false;
                        }
                        break;
                    }
                } else {
                    if (fn_800C7B8C(lbl_804E69F8) && fn_800C76C8(6)) {
                        Struct_800C8CCC* menus = (Struct_800C8CCC*)fn_800213F0(6);
                        if (menus->fn_801FD0E4(lbl_804E69F8)) {
                            failed = false;
                            waiting = false;
                        }
                    }
                    if (failed) {
                        // No such level: back to the first one, or quit if it's the first
                        started = true;
                        lbl_804E69F8 = (lbl_804E69F8 == 0) ? -1 : 0;
                    }
                }
            } else {
                break;
            }
        }

        if (block != 0) {
            fn_80054EE8();
            free(block);
        }
        fn_clearScreen();
        fn_800C5388().fn_800C5428();
        fn_800C75C4();
        fn_8006DF34("boot.str");
        fn_80095A4C();
        lbl_804E6770->fn_8007CD1C();
        fn_80020030();
        fn_80020D74();
        fn_800A0294();
    }
    fn_800D47F0()->fn_800D4788();
    fn_801FC9DC();
    fn_800200B0();
    fn_800B0630();
    return 0;
}
