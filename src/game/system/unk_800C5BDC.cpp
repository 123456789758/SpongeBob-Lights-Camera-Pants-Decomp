// The file name is made up (the original's isn't known).
// The game's start-up and its top level state: the tables of mini-games, characters, characters'
// cut scenes and interface sounds, the sets of screens and switching between them, loading the
// common files and a level's, the game's data (made, shut down, saved and loaded), the menus'
// navigation from the pads, and the makers for each type of object (registered here, each one makes
// its own type from a handle). The names are made up.
// NON-MATCHING: 4 functions
#include "game/system/unk_800C5BDC.h"
#include "game/players/unk_800B608C.h"
#include "game/players/unk_800B71D4.h"
#include "game/objects/unk_800B768C.h"
#include "game/system/unk_800CB2A0.h"
#include "game/system/unk_800D1A88.h"
#include "game/menus/unk_800D1ED8.h"
#include "game/system/unk_800D3630.h"
#include "game/system/unk_800D4714.h"
#include "game/ui/unk_800D4A20.h"
#include "game/system/unk_800D5EF0.h"
#include "game/menus/unk_80179FA4.h"
#include "game/ui/unk_801F65A4.h"
#include "game/menus/unk_801F8B5C.h"
#include "game/menus/unk_802B4950.h"
#include "game/movies/unk_8028AE88.h"
#include "game/menus/unk_802BA06C.h"
#include "game/system/unk_800DAB78.h"
#include "game/minigames/bonus/tetheredandweathered/unk_801257B8.h"
#include "game/system/unk_800FD4DC.h"
#include "game/minigames/boatingschool/pedalofhonor/unk_801D1B5C.h"
#include "game/rendering/unk_8010BC20.h"
#include "game/objects/unk_800B81F8.h"
#include "game/objects/unk_800B852C.h"
#include "game/objects/unk_800B962C.h"
#include "game/objects/unk_800BA4D4.h"
#include "game/minigames/jellyfishfields/thetidepiper/unk_800DC068.h"
#include "game/objects/unk_800DF2A8.h"
#include "game/minigames/chumbucket/charge/unk_800E3840.h"
#include "game/minigames/jellyfishfields/thetidepiper/unk_800E39AC.h"
#include "game/minigames/downtown/blisteringbarnacles/unk_800EEFB8.h"
#include "game/minigames/downtown/blisteringbarnacles/unk_800F4EB0.h"
#include "game/minigames/chumbucket/charge/unk_800F5918.h"
#include "game/minigames/bonus/tetheredandweathered/unk_800F5B18.h"
#include "game/minigames/bonus/tetheredandweathered/unk_800FCFA0.h"
#include "game/minigames/krustykrab/flippinout/unk_80104A9C.h"
#include "game/minigames/krustykrab/flippinout/unk_80104C34.h"
#include "game/minigames/bonus/tetheredandweathered/unk_8011780C.h"
#include "game/minigames/jail/rubblerabble/unk_8011B588.h"
#include "game/minigames/jail/rubblerabble/unk_80120C44.h"
#include "game/minigames/chumbucket/machinemeltdown/unk_80125664.h"
#include "game/minigames/bonus/tetheredandweathered/unk_80126AE0.h"
#include "game/objects/unk_80127590.h"
#include "game/minigames/chumbucket/surfacetension/unk_8012773C.h"
#include "game/minigames/chumbucket/surfacetension/unk_80138BB8.h"
#include "game/minigames/downtown/flinginandswingin/unk_80138D50.h"
#include "game/minigames/downtown/flinginandswingin/unk_8013A068.h"
#include "game/minigames/downtown/flinginandswingin/unk_8013A2E0.h"
#include "game/minigames/downtown/flinginandswingin/unk_8014A890.h"
#include "game/minigames/boatingschool/gooladiators/unk_8014DA88.h"
#include "game/minigames/boatingschool/gooladiators/unk_8014DBDC.h"
#include "game/minigames/boatingschool/gooladiators/unk_8015053C.h"
#include "game/minigames/chumbucket/machinemeltdown/unk_8015C41C.h"
#include "game/minigames/boatingschool/gooladiators/unk_8015CA78.h"
#include "game/minigames/krustykrab/orderup/unk_80161B84.h"
#include "game/minigames/krustykrab/orderup/unk_80161D1C.h"
#include "game/minigames/krustykrab/orderup/unk_80161E70.h"
#include "game/minigames/chumbucket/machinemeltdown/unk_8016B314.h"
#include "game/minigames/boatingschool/gooladiators/unk_8016CE00.h"
#include "game/minigames/krustykrab/orderup/unk_80175A30.h"
#include "game/minigames/jellyfishfields/jellyfishjamboree/unk_8017B4CC.h"
#include "game/minigames/jellyfishfields/jellyfishjamboree/unk_8017BA64.h"
#include "game/minigames/jellyfishfields/jellyfishjamboree/unk_8017BBC0.h"
#include "game/minigames/jellyfishfields/jellyfishjamboree/unk_8018C3A0.h"
#include "game/minigames/downtown/ropeburn/unk_8018D284.h"
#include "game/minigames/downtown/ropeburn/unk_80190D20.h"
#include "game/minigames/jellyfishfields/jellyfishjamboree/unk_801935E8.h"
#include "game/minigames/sandstadium/rockbottom/unk_80195774.h"
#include "game/minigames/sandstadium/rockbottom/unk_801958F8.h"
#include "game/minigames/goolagoon/weightandsea/unk_8019D4A4.h"
#include "game/minigames/goolagoon/weightandsea/unk_8019D5F8.h"
#include "game/minigames/goolagoon/weightandsea/unk_8019D790.h"
#include "game/minigames/downtown/ropeburn/unk_801B2488.h"
#include "game/minigames/downtown/ropeburn/unk_801B54B8.h"
#include "game/minigames/goolagoon/inflatablepants/unk_801B88D0.h"
#include "game/minigames/goolagoon/inflatablepants/unk_801B8A2C.h"
#include "game/camera/unk_801CDD44.h"
#include "game/minigames/boatingschool/pedalofhonor/unk_801D1CF4.h"
#include "game/minigames/krustykrab/thebouncers/unk_801D7978.h"
#include "game/minigames/krustykrab/thebouncers/unk_801D7BC4.h"
#include "game/minigames/krustykrab/thebouncers/unk_801D8218.h"
#include "game/minigames/krustykrab/thebouncers/unk_801DFD70.h"
#include "game/ui/unk_801F85F0.h"
#include "game/minigames/boatingschool/floorit/unk_80201508.h"
#include "game/minigames/sandstadium/beatsme/unk_80208D18.h"
#include "game/minigames/sandstadium/beatsme/unk_80209A88.h"
#include "game/minigames/boatingschool/floorit/unk_802101E0.h"
#include "game/minigames/goolagoon/surfrescgoo/unk_802137A4.h"
#include "game/minigames/goolagoon/surfrescgoo/unk_8021877C.h"
#include "game/minigames/tiebreakers/rockpaperscissors/unk_8021AC88.h"
#include "game/minigames/tiebreakers/rockpaperscissors/unk_8021ADE4.h"
#include "game/minigames/jail/breakinout/unk_802256E0.h"
#include "game/minigames/jail/breakinout/unk_8022586C.h"
#include "game/minigames/jail/breakinout/unk_80225A94.h"
#include "game/minigames/jail/breakinout/unk_80225C48.h"
#include "game/minigames/jail/breakinout/unk_802263E0.h"
#include "game/minigames/jail/breakinout/unk_80226574.h"
#include "game/minigames/bonus/motherofpearl/unk_80243F34.h"
#include "game/minigames/jellyfishfields/jellyfishswish/unk_80248828.h"
#include "game/minigames/jellyfishfields/jellyfishswish/unk_802489C0.h"
#include "game/minigames/bonus/motherofpearl/unk_8024E2E4.h"
#include "game/minigames/sandstadium/jigonthebrig/unk_80253858.h"
#include "game/minigames/sandstadium/jigonthebrig/unk_802539AC.h"
#include "game/minigames/bonus/lootscootin/unk_802695B0.h"
#include "game/minigames/tiebreakers/twoup/unk_80269F9C.h"
#include "game/minigames/tiebreakers/twoup/unk_8026DA14.h"
#include "game/minigames/bonus/hooklineandcheddar/unk_802765C8.h"
#include "game/minigames/bonus/hooklineandcheddar/unk_802769A0.h"
#include "game/minigames/bonus/hooklineandcheddar/unk_80276CE4.h"
#include "game/minigames/bonus/lootscootin/unk_8028B908.h"
#include "game/minigames/bonus/lootscootin/unk_8028FAF4.h"
#include "game/minigames/jail/seahorsestampede/unk_8029A528.h"
#include "game/minigames/jail/seahorsestampede/unk_8029A67C.h"
#include "game/menus/unk_802A6E24.h"
#include "game/menus/unk_802AA500.h"
#include "game/ui/unk_802B08FC.h"
#include "game/menus/unk_802B0A50.h"
#include "game/minigames/bonus/hooklineandcheddar/unk_802B4030.h"
#include "game/minigames/chumbucket/charge/unk_802B6858.h"
#include "game/minigames/chumbucket/charge/unk_802B69A8.h"
#include "game/minigames/chumbucket/charge/unk_802B78E8.h"
#include "game/minigames/jellyfishfields/thetidepiper/unk_802B9E6C.h"
#include "game/unk_ids.h"
#include "engine/system/unk_80020014.h"
#include "engine/objects/unk_80021BB0.h"
#include "engine/camera/unk_80023FF8.h"
#include "engine/camera/unk_8004CF80.h"
#include "engine/input/unk_80029550.h"
#include "engine/objects/parts/unk_8002A6E8.h"
#include "engine/world/unk_8005C3B0.h"
#include "engine/rendering/unk_80062F18.h"
#include "engine/scripts/unk_8006D004.h"
#include "engine/input/unk_8006FB30.h"
#include "engine/files/unk_80097604.h"
#include "engine/files/unk_80098F50.h"
#include "engine/memory/unk_8009597C.h"
#include "engine/util/unk_8009A140.h"
#include <new>
#include <stdlib.h>
#include <string.h>

// What the game keeps: which screen is current, the interface object, the common files, the level's
// files and its sounds, whether the game is idle and for how long, and the level being loaded
Struct_800D1BE8* lbl_804E69A0;
Struct_80096234* lbl_804E69A4;
Struct_80096234* lbl_804E69A8;
Struct_80097A70* lbl_804E69AC;
bool lbl_804E69B0;
bool lbl_804E69B1;
float lbl_804E69B4;
const char* lbl_804E69C4;

// What the menus' navigation keeps: what's been pressed, how long the stick's been held, how long
// it's been since a button was pressed, which pad it reads (-1 for any), what the stick was last
// held in, and which pads it reads
Struct_800C7EFC_Nav lbl_804C30D8;

// The mini-games: their names and what they're called, each one's picture and what it's for
Struct_80397438 lbl_80397438[0x23] = {
    {"mg_1000", "999-14", "999-5", "999-5", "999-5", "tex_missing", 0, 1, 0.5f, 0, ""},
    {"mg_0045", "999-26", "999-5", "999-5", "999-527", "tex_hud_0045", 0, 1, 0.5f, 2, "lss_seahorses"},
    {"mg_0003", "999-31", "999-5", "999-5", "999-524", "tex_hud_0003", 0, 1, 0.5f, 4, "lss_motherpearl"},
    {"mg_0033", "999-32", "999-5", "999-5", "999-512", "tex_hud_0033", 0, 1, 0.5f, 4, "lss_shantypants"},
    {"mg_0026", "999-33", "999-5", "999-5", "999-526", "tex_hud_0026", 0, 1, 0.5f, 4, "lss_surfresgoo"},
    {"mg_0046", "999-34", "999-5", "999-5", "999-513", "tex_hud_0046", 0, 1, 0.5f, 4, "lss_lootscootin"},
    {"mg_0028", "999-27", "999-5", "999-5", "999-529", "tex_hud_0028", 1, 1, 0.5f, 4, "lss_floorit"},
    {"mg_0012", "999-28", "999-5", "999-5", "999-528", "tex_hud_0012", 1, 1, 0.0f, 4, "lss_breakinout"},
    {"mg_0036", "999-29", "999-5", "999-5", "999-514", "tex_hud_0036", 1, 1, 0.5f, 4, "lss_beatsme"},
    {"mg_0044", "999-30", "999-5", "999-5", "999-515", "tex_hud_0044", 0, 1, 0.0f, 4, "lss_highdive"},
    {"mg_0005", "999-20", "999-5", "999-5", "999-504", "tex_hud_0005", 1, 1, 0.5f, 4, "lss_inflatablep"},
    {"mg_0013", "999-21", "999-5", "999-5", "999-502", "tex_hud_0013", 1, 1, 0.0f, 4, "lss_rockbottom"},
    {"mg_0032", "999-22", "999-5", "999-5", "999-517", "tex_hud_0032", 1, 1, 0.5f, 4, "lss_pedalhonor"},
    {"mg_0035", "999-23", "999-5", "999-5", "999-518", "tex_hud_0035", 1, 1, 0.0f, 2, "lss_weightsea"},
    {"mg_0043", "999-24", "999-5", "999-5", "999-505", "tex_hud_0043", 1, 1, 0.0f, 2, "lss_bouncers"},
    {"mg_0019", "999-16", "999-5", "999-5", "999-520", "tex_hud_0019", 1, 1, 0.0f, 4, "lss_jellyjam"},
    {"mg_0042", "999-17", "999-5", "999-5", "999-506", "tex_hud_0042", 1, 1, 0.0f, 2, "lss_rabbler"},
    {"mg_0010", "999-18", "999-5", "999-5", "999-507", "tex_hud_0010", 1, 1, 0.0f, 2, "lss_flingins"},
    {"mg_0006", "999-19", "999-5", "999-5", "999-516", "tex_hud_0006", 1, 1, 0.0f, 2, "lss_ropeburn"},
    {"mg_0018", "999-15", "999-5", "999-5", "999-521", "tex_hud_0018", 1, 1, 0.5f, 2, "lss_fastfood"},
    {"mg_0002", "999-10", "999-5", "999-5", "999-508", "tex_hud_0002", 1, 1, 0.5f, 2, "lss_machinem"},
    {"mg_0008", "999-11", "999-5", "999-5", "999-509", "tex_hud_0008", 1, 1, 0.5f, 2, "lss_tetheredw"},
    {"mg_0027", "999-12", "999-5", "999-5", "999-501", "tex_hud_0027", 1, 1, 0.5f, 4, "lss_gooladiators"},
    {"mg_0017", "999-13", "999-5", "999-5", "999-510", "tex_hud_0017", 1, 1, 0.5f, 4, "lss_surfacet"},
    {"mg_0004", "999-0", "999-5", "999-5", "999-522", "tex_hud_0004", 1, 1, 0.5f, 4, "lss_charge"},
    {"mg_0011", "999-1", "999-5", "999-5", "999-500", "tex_hud_0011", 1, 1, 0.5f, 2, "lss_blistering"},
    {"mg_0015", "999-2", "999-5", "999-5", "999-523", "tex_hud_0015", 1, 1, 0.5f, 2, "lss_tidepiper"},
    {"mg_0097", "999-3", "999-5", "999-5", "999-511", "tex_hud_0007", 0, 1, 0.5f, 4, "lss_hooklinec"},
    {"mg_0001", "999-4", "999-5", "999-5", "999-503", "tex_hud_0001", 1, 1, 0.5f, 2, "lss_flippin"},
    {"mg_0098", "999-35", "999-5", "999-5", "999-525", "tex_hud_0098", 0, 1, 0.5f, 0, "lss_twoup"},
    {"mg_0099", "999-25", "999-5", "999-5", "999-519", "tex_hud_0099", 1, 1, 0.5f, 0, "lss_rockpaper"},
    {"mg_1004", "999-36", "", "", "", "tex_missing", 0, 0, 0.5f, 0, ""},
    {"mg_1005", "999-37", "", "", "", "tex_missing", 0, 0, 0.5f, 0, ""},
    {"mg_1006", "999-38", "", "", "", "tex_missing", 0, 0, 0.5f, 0, ""},
    {"mg_1008", "999-40", "", "", "", "tex_missing", 0, 0, 0.5f, 0, ""},
};

// The characters the players pick
Struct_80399968 lbl_80399968[6] = {
    {"SpongeBob", "999-700", "css_spongebob"},
    {"Squidward", "999-701", "css_squidward"},
    {"Sandy", "999-702", "css_sandy"},
    {"Plankton", "999-703", "css_plankton"},
    {"Patrick", "999-704", "css_patrick"},
    {"Krabs", "999-705", "css_krabs"},
};

// The characters in the cut scenes: their names and what they say in each
Struct_80399C68 lbl_80399C68[8] = {
    {"waiter", "999-800", "999-820", "999-840", "CutScene05"},
    {"lookout", "999-801", "999-821", "999-841", "CutScene04"},
    {"police", "999-802", "999-822", "999-842", "CutScene02"},
    {"maestro", "999-803", "999-823", "999-843", "CutScene01"},
    {"captive", "999-804", "999-824", "999-844", "CutScene06"},
    {"hunter", "999-805", "999-825", "999-845", "CutScene07"},
    {"prison", "999-806", "999-826", "999-846", "CutScene03"},
    {"stunt", "999-807", "999-827", "999-847"},
};

// The interface's sounds: what they're called, how loud, and whether they restore and wait
struct Struct_8039A368 {
    /* 0x00 */ char unk0[0x20];
    /* 0x20 */ float unk20;
    /* 0x24 */ bool unk24;
    /* 0x25 */ bool unk25;
};
Struct_8039A368 lbl_8039A368[4] = {
    {"ui_accept"},
    {"ui_cancel"},
    {"ui_denied"},
    {"ui_change"},
};

// The makers: each makes the object of its type from its handle
class Struct_800C8D9C : public Struct_80021628 {
public:
    // 0x800C8D9C
    // Makes the object of the type from its handle
    Struct_80021F3C* fn_vt08(const Struct_80026CAC& h) {
        return new Struct_8029A528(h);
    }
};

class Struct_800C8DE4 : public Struct_80021628 {
public:
    // 0x800C8DE4
    // Makes the object of the type from its handle
    Struct_80021F3C* fn_vt08(const Struct_80026CAC& h) {
        return new Struct_8029A67C(h);
    }
};

class Struct_800C8E2C : public Struct_80021628 {
public:
    // 0x800C8E2C
    // Makes the object of the type from its handle
    Struct_80021F3C* fn_vt08(const Struct_80026CAC& h) {
        return new Struct_802938FC(h);
    }
};

class Struct_800C8E74 : public Struct_80021628 {
public:
    // 0x800C8E74
    // Makes the object of the type from its handle
    Struct_80021F3C* fn_vt08(const Struct_80026CAC& h) {
        return new Struct_8028B908(h);
    }
};

class Struct_800C8EBC : public Struct_80021628 {
public:
    // 0x800C8EBC
    // Makes the object of the type from its handle
    Struct_80021F3C* fn_vt08(const Struct_80026CAC& h) {
        return new Struct_802695B0(h);
    }
};

class Struct_800C8F04 : public Struct_80021628 {
public:
    // 0x800C8F04
    // Makes the object of the type from its handle
    Struct_80021F3C* fn_vt08(const Struct_80026CAC& h) {
        return new Struct_80248828(h);
    }
};

class Struct_800C8F4C : public Struct_80021628 {
public:
    // 0x800C8F4C
    // Makes the object of the type from its handle
    Struct_80021F3C* fn_vt08(const Struct_80026CAC& h) {
        return new Struct_802489C0(h);
    }
};

class Struct_800C8F94 : public Struct_80021628 {
public:
    // 0x800C8F94
    // Makes the object of the type from its handle
    Struct_80021F3C* fn_vt08(const Struct_80026CAC& h) {
        return new Struct_802B08FC(h);
    }
};

class Struct_800C8FDC : public Struct_80021628 {
public:
    // 0x800C8FDC
    // Makes the object of the type from its handle
    Struct_80021F3C* fn_vt08(const Struct_80026CAC& h) {
        return new Struct_802A6E24(h);
    }
};

class Struct_800C9024 : public Struct_80021628 {
public:
    // 0x800C9024
    // Makes the object of the type from its handle
    Struct_80021F3C* fn_vt08(const Struct_80026CAC& h) {
        return new Struct_802AA500(h);
    }
};

class Struct_800C906C : public Struct_80021628 {
public:
    // 0x800C906C
    // Makes the object of the type from its handle
    Struct_80021F3C* fn_vt08(const Struct_80026CAC& h) {
        return new Struct_8024E2E4(h, 0);
    }
};

class Struct_800C90B8 : public Struct_80021628 {
public:
    // 0x800C90B8
    // Makes the object of the type from its handle
    Struct_80021F3C* fn_vt08(const Struct_80026CAC& h) {
        return new Struct_80243F34(h);
    }
};

class Struct_800C9100 : public Struct_80021628 {
public:
    // 0x800C9100
    // Makes the object of the type from its handle
    Struct_80021F3C* fn_vt08(const Struct_80026CAC& h) {
        return new Struct_802101E0(h);
    }
};

class Struct_800C9148 : public Struct_80021628 {
public:
    // 0x800C9148
    // Makes the object of the type from its handle
    Struct_80021F3C* fn_vt08(const Struct_80026CAC& h) {
        return new Struct_80201508(h);
    }
};

class Struct_800C9190 : public Struct_80021628 {
public:
    // 0x800C9190
    // Makes the object of the type from its handle
    Struct_80021F3C* fn_vt08(const Struct_80026CAC& h) {
        return new Struct_801CED34(h);
    }
};

class Struct_800C91D8 : public Struct_80021628 {
public:
    // 0x800C91D8
    // Makes the object of the type from its handle
    Struct_80021F3C* fn_vt08(const Struct_80026CAC& h) {
        return new Struct_802B0A50(h);
    }
};

class Struct_800C9220 : public Struct_80021628 {
public:
    // 0x800C9220
    // Makes the object of the type from its handle
    Struct_80021F3C* fn_vt08(const Struct_80026CAC& h) {
        return new Struct_801F85F0(h);
    }
};

class Struct_800C9268 : public Struct_80021628 {
public:
    // 0x800C9268
    // Makes the object of the type from its handle
    Struct_80021F3C* fn_vt08(const Struct_80026CAC& h) {
        return new Struct_80253858(h);
    }
};

class Struct_800C92B0 : public Struct_80021628 {
public:
    // 0x800C92B0
    // Makes the object of the type from its handle
    Struct_80021F3C* fn_vt08(const Struct_80026CAC& h) {
        return new Struct_802539AC(h);
    }
};

class Struct_800C92F8 : public Struct_80021628 {
public:
    // 0x800C92F8
    // Makes the object of the type from its handle
    Struct_80021F3C* fn_vt08(const Struct_80026CAC& h) {
        return new Struct_80218B80(h);
    }
};

class Struct_800C9340 : public Struct_80021628 {
public:
    // 0x800C9340
    // Makes the object of the type from its handle
    Struct_80021F3C* fn_vt08(const Struct_80026CAC& h) {
        return new Struct_802137A4(h);
    }
};

class Struct_800C9388 : public Struct_80021628 {
public:
    // 0x800C9388
    // Makes the object of the type from its handle
    Struct_80021F3C* fn_vt08(const Struct_80026CAC& h) {
        return new Struct_802256E0(h);
    }
};

class Struct_800C93D0 : public Struct_80021628 {
public:
    // 0x800C93D0
    // Makes the object of the type from its handle
    Struct_80021F3C* fn_vt08(const Struct_80026CAC& h) {
        return new Struct_80226574(h);
    }
};

class Struct_800C9418 : public Struct_80021628 {
public:
    // 0x800C9418
    // Makes the object of the type from its handle
    Struct_80021F3C* fn_vt08(const Struct_80026CAC& h) {
        return new Struct_80225A94(h);
    }
};

class Struct_800C9460 : public Struct_80021628 {
public:
    // 0x800C9460
    // Makes the object of the type from its handle
    Struct_80021F3C* fn_vt08(const Struct_80026CAC& h) {
        return new Struct_8022586C(h);
    }
};

class Struct_800C94A8 : public Struct_80021628 {
public:
    // 0x800C94A8
    // Makes the object of the type from its handle
    Struct_80021F3C* fn_vt08(const Struct_80026CAC& h) {
        return new Struct_80225C48(h);
    }
};

class Struct_800C94F0 : public Struct_80021628 {
public:
    // 0x800C94F0
    // Makes the object of the type from its handle
    Struct_80021F3C* fn_vt08(const Struct_80026CAC& h) {
        return new Struct_802263E0(h);
    }
};

class Struct_800C9538 : public Struct_80021628 {
public:
    // 0x800C9538
    // Makes the object of the type from its handle
    Struct_80021F3C* fn_vt08(const Struct_80026CAC& h) {
        return new Struct_80208D18(h);
    }
};

class Struct_800C9580 : public Struct_80021628 {
public:
    // 0x800C9580
    // Makes the object of the type from its handle
    Struct_80021F3C* fn_vt08(const Struct_80026CAC& h) {
        return new Struct_80209A88(h);
    }
};

class Struct_800C95C8 : public Struct_80021628 {
public:
    // 0x800C95C8
    // Makes the object of the type from its handle
    Struct_80021F3C* fn_vt08(const Struct_80026CAC& h) {
        return new Struct_801B88D0(h);
    }
};

class Struct_800C9610 : public Struct_80021628 {
public:
    // 0x800C9610
    // Makes the object of the type from its handle
    Struct_80021F3C* fn_vt08(const Struct_80026CAC& h) {
        return new Struct_801B8A2C(h);
    }
};

class Struct_800C9658 : public Struct_80021628 {
public:
    // 0x800C9658
    // Makes the object of the type from its handle
    Struct_80021F3C* fn_vt08(const Struct_80026CAC& h) {
        return new Struct_801D1B5C(h);
    }
};

class Struct_800C96A0 : public Struct_80021628 {
public:
    // 0x800C96A0
    // Makes the object of the type from its handle
    Struct_80021F3C* fn_vt08(const Struct_80026CAC& h) {
        return new Struct_801D1CF4(h);
    }
};

class Struct_800C96E8 : public Struct_80021628 {
public:
    // 0x800C96E8
    // Makes the object of the type from its handle
    Struct_80021F3C* fn_vt08(const Struct_80026CAC& h) {
        return new Struct_8019D5F8(h);
    }
};

class Struct_800C9730 : public Struct_80021628 {
public:
    // 0x800C9730
    // Makes the object of the type from its handle
    Struct_80021F3C* fn_vt08(const Struct_80026CAC& h) {
        return new Struct_8019D4A4(h);
    }
};

class Struct_800C9778 : public Struct_80021628 {
public:
    // 0x800C9778
    // Makes the object of the type from its handle
    Struct_80021F3C* fn_vt08(const Struct_80026CAC& h) {
        return new Struct_8019D790(h);
    }
};

class Struct_800C97C0 : public Struct_80021628 {
public:
    // 0x800C97C0
    // Makes the object of the type from its handle
    Struct_80021F3C* fn_vt08(const Struct_80026CAC& h) {
        return new Struct_80195774(h);
    }
};

class Struct_800C9808 : public Struct_80021628 {
public:
    // 0x800C9808
    // Makes the object of the type from its handle
    Struct_80021F3C* fn_vt08(const Struct_80026CAC& h) {
        return new Struct_801958F8(h);
    }
};

class Struct_800C9850 : public Struct_80021628 {
public:
    // 0x800C9850
    // Makes the object of the type from its handle
    Struct_80021F3C* fn_vt08(const Struct_80026CAC& h) {
        return new Struct_801B54B8(h);
    }
};

class Struct_800C9898 : public Struct_80021628 {
public:
    // 0x800C9898
    // Makes the object of the type from its handle
    Struct_80021F3C* fn_vt08(const Struct_80026CAC& h) {
        return new Struct_8018D558(h);
    }
};

class Struct_800C98E0 : public Struct_80021628 {
public:
    // 0x800C98E0
    // Makes the object of the type from its handle
    Struct_80021F3C* fn_vt08(const Struct_80026CAC& h) {
        return new Struct_801B2488(h);
    }
};

class Struct_800C9928 : public Struct_80021628 {
public:
    // 0x800C9928
    // Makes the object of the type from its handle
    Struct_80021F3C* fn_vt08(const Struct_80026CAC& h) {
        return new Struct_80190D20(h);
    }
};

class Struct_800C9970 : public Struct_80021628 {
public:
    // 0x800C9970
    // Makes the object of the type from its handle
    Struct_80021F3C* fn_vt08(const Struct_80026CAC& h) {
        return new Struct_801935E8(h);
    }
};

class Struct_800C99B8 : public Struct_80021628 {
public:
    // 0x800C99B8
    // Makes the object of the type from its handle
    Struct_80021F3C* fn_vt08(const Struct_80026CAC& h) {
        return new Struct_8017B4CC(h);
    }
};

class Struct_800C9A00 : public Struct_80021628 {
public:
    // 0x800C9A00
    // Makes the object of the type from its handle
    Struct_80021F3C* fn_vt08(const Struct_80026CAC& h) {
        return new Struct_8018C3A0(h);
    }
};

class Struct_800C9A48 : public Struct_80021628 {
public:
    // 0x800C9A48
    // Makes the object of the type from its handle
    Struct_80021F3C* fn_vt08(const Struct_80026CAC& h) {
        return new Struct_8017BA64(h);
    }
};

class Struct_800C9A90 : public Struct_80021628 {
public:
    // 0x800C9A90
    // Makes the object of the type from its handle
    Struct_80021F3C* fn_vt08(const Struct_80026CAC& h) {
        return new Struct_8017BBC0(h);
    }
};

class Struct_800C9AD8 : public Struct_80021628 {
public:
    // 0x800C9AD8
    // Makes the object of the type from its handle
    Struct_80021F3C* fn_vt08(const Struct_80026CAC& h) {
        return new Struct_80175A30(h);
    }
};

class Struct_800C9B20 : public Struct_80021628 {
public:
    // 0x800C9B20
    // Makes the object of the type from its handle
    Struct_80021F3C* fn_vt08(const Struct_80026CAC& h) {
        return new Struct_80161B84(h);
    }
};

class Struct_800C9B68 : public Struct_80021628 {
public:
    // 0x800C9B68
    // Makes the object of the type from its handle
    Struct_80021F3C* fn_vt08(const Struct_80026CAC& h) {
        return new Struct_80161D1C(h);
    }
};

class Struct_800C9BB0 : public Struct_80021628 {
public:
    // 0x800C9BB0
    // Makes the object of the type from its handle
    Struct_80021F3C* fn_vt08(const Struct_80026CAC& h) {
        return new Struct_80161E70(h);
    }
};

class Struct_800C9BF8 : public Struct_80021628 {
public:
    // 0x800C9BF8
    // Makes the object of the type from its handle
    Struct_80021F3C* fn_vt08(const Struct_80026CAC& h) {
        return new Struct_8016CE00(h, 0);
    }
};

class Struct_800C9C44 : public Struct_80021628 {
public:
    // 0x800C9C44
    // Makes the object of the type from its handle
    Struct_80021F3C* fn_vt08(const Struct_80026CAC& h) {
        return new Struct_8015CA78(h);
    }
};

class Struct_800C9C8C : public Struct_80021628 {
public:
    // 0x800C9C8C
    // Makes the object of the type from its handle
    Struct_80021F3C* fn_vt08(const Struct_80026CAC& h) {
        return new Struct_8015053C(h);
    }
};

class Struct_800C9CD4 : public Struct_80021628 {
public:
    // 0x800C9CD4
    // Makes the object of the type from its handle
    Struct_80021F3C* fn_vt08(const Struct_80026CAC& h) {
        return new Struct_8014DA88(h);
    }
};

class Struct_800C9D1C : public Struct_80021628 {
public:
    // 0x800C9D1C
    // Makes the object of the type from its handle
    Struct_80021F3C* fn_vt08(const Struct_80026CAC& h) {
        return new Struct_8014DBDC(h);
    }
};

class Struct_800C9D64 : public Struct_80021628 {
public:
    // 0x800C9D64
    // Makes the object of the type from its handle
    Struct_80021F3C* fn_vt08(const Struct_80026CAC& h) {
        return new Struct_8016B314(h);
    }
};

class Struct_800C9DAC : public Struct_80021628 {
public:
    // 0x800C9DAC
    // Makes the object of the type from its handle
    Struct_80021F3C* fn_vt08(const Struct_80026CAC& h) {
        return new Struct_8015C41C(h, 0);
    }
};

class Struct_800C9DF8 : public Struct_80021628 {
public:
    // 0x800C9DF8
    // Makes the object of the type from its handle
    Struct_80021F3C* fn_vt08(const Struct_80026CAC& h) {
        return new Struct_80125664(h);
    }
};

class Struct_800C9E40 : public Struct_80021628 {
public:
    // 0x800C9E40
    // Makes the object of the type from its handle
    Struct_80021F3C* fn_vt08(const Struct_80026CAC& h) {
        return new Struct_80120C44(h);
    }
};

class Struct_800C9E88 : public Struct_80021628 {
public:
    // 0x800C9E88
    // Makes the object of the type from its handle
    Struct_80021F3C* fn_vt08(const Struct_80026CAC& h) {
        return new Struct_8011B588(h);
    }
};

class Struct_800C9ED0 : public Struct_80021628 {
public:
    // 0x800C9ED0
    // Makes the object of the type from its handle
    Struct_80021F3C* fn_vt08(const Struct_80026CAC& h) {
        return new Struct_800F4EB0(h);
    }
};

class Struct_800C9F18 : public Struct_80021628 {
public:
    // 0x800C9F18
    // Makes the object of the type from its handle
    Struct_80021F3C* fn_vt08(const Struct_80026CAC& h) {
        return new Struct_800EEFB8(h);
    }
};

class Struct_800C9F60 : public Struct_80021628 {
public:
    // 0x800C9F60
    // Makes the object of the type from its handle
    Struct_80021F3C* fn_vt08(const Struct_80026CAC& h) {
        return new Struct_80126AE0(h, 0);
    }
};

class Struct_800C9FAC : public Struct_80021628 {
public:
    // 0x800C9FAC
    // Makes the object of the type from its handle
    Struct_80021F3C* fn_vt08(const Struct_80026CAC& h) {
        return new Struct_8011780C(h);
    }
};

class Struct_800C9FF4 : public Struct_80021628 {
public:
    // 0x800C9FF4
    // Makes the object of the type from its handle
    Struct_80021F3C* fn_vt08(const Struct_80026CAC& h) {
        return new Struct_800F5B18(h);
    }
};

class Struct_800CA03C : public Struct_80021628 {
public:
    // 0x800CA03C
    // Makes the object of the type from its handle
    Struct_80021F3C* fn_vt08(const Struct_80026CAC& h) {
        return new Struct_800FCFFC(h);
    }
};

class Struct_800CA084 : public Struct_80021628 {
public:
    // 0x800CA084
    // Makes the object of the type from its handle
    Struct_80021F3C* fn_vt08(const Struct_80026CAC& h) {
        return new Struct_802B9E6C(h, 0);
    }
};

class Struct_800CA0D0 : public Struct_80021628 {
public:
    // 0x800CA0D0
    // Makes the object of the type from its handle
    Struct_80021F3C* fn_vt08(const Struct_80026CAC& h) {
        return new Struct_800E39AC(h);
    }
};

class Struct_800CA118 : public Struct_80021628 {
public:
    // 0x800CA118
    // Makes the object of the type from its handle
    Struct_80021F3C* fn_vt08(const Struct_80026CAC& h) {
        return new Struct_80104A9C(h);
    }
};

class Struct_800CA160 : public Struct_80021628 {
public:
    // 0x800CA160
    // Makes the object of the type from its handle
    Struct_80021F3C* fn_vt08(const Struct_80026CAC& h) {
        return new Struct_80104C34(h);
    }
};

class Struct_800CA1A8 : public Struct_80021628 {
public:
    // 0x800CA1A8
    // Makes the object of the type from its handle
    Struct_80021F3C* fn_vt08(const Struct_80026CAC& h) {
        return new Struct_80138BB8(h);
    }
};

class Struct_800CA1F0 : public Struct_80021628 {
public:
    // 0x800CA1F0
    // Makes the object of the type from its handle
    Struct_80021F3C* fn_vt08(const Struct_80026CAC& h) {
        return new Struct_8012773C(h);
    }
};

class Struct_800CA238 : public Struct_80021628 {
public:
    // 0x800CA238
    // Makes the object of the type from its handle
    Struct_80021F3C* fn_vt08(const Struct_80026CAC& h) {
        return new Struct_802765C8(h);
    }
};

class Struct_800CA280 : public Struct_80021628 {
public:
    // 0x800CA280
    // Makes the object of the type from its handle
    Struct_80021F3C* fn_vt08(const Struct_80026CAC& h) {
        return new Struct_802B4030(h);
    }
};

class Struct_800CA2C8 : public Struct_80021628 {
public:
    // 0x800CA2C8
    // Makes the object of the type from its handle
    Struct_80021F3C* fn_vt08(const Struct_80026CAC& h) {
        return new Struct_80276CE4(h);
    }
};

class Struct_800CA310 : public Struct_80021628 {
public:
    // 0x800CA310
    // Makes the object of the type from its handle
    Struct_80021F3C* fn_vt08(const Struct_80026CAC& h) {
        return new Struct_802769A0(h);
    }
};

class Struct_800CA358 : public Struct_80021628 {
public:
    // 0x800CA358
    // Makes the object of the type from its handle
    Struct_80021F3C* fn_vt08(const Struct_80026CAC& h) {
        return new Struct_80269F9C(h);
    }
};

class Struct_800CA3A0 : public Struct_80021628 {
public:
    // 0x800CA3A0
    // Makes the object of the type from its handle
    Struct_80021F3C* fn_vt08(const Struct_80026CAC& h) {
        return new Struct_8026DA14(h);
    }
};

class Struct_800CA3E8 : public Struct_80021628 {
public:
    // 0x800CA3E8
    // Makes the object of the type from its handle
    Struct_80021F3C* fn_vt08(const Struct_80026CAC& h) {
        return new Struct_8021ADE4(h);
    }
};

class Struct_800CA430 : public Struct_80021628 {
public:
    // 0x800CA430
    // Makes the object of the type from its handle
    Struct_80021F3C* fn_vt08(const Struct_80026CAC& h) {
        return new Struct_8021AC88(h);
    }
};

class Struct_800CA478 : public Struct_80021628 {
public:
    // 0x800CA478
    // Makes the object of the type from its handle
    Struct_80021F3C* fn_vt08(const Struct_80026CAC& h) {
        return new Struct_801DFD70(h);
    }
};

class Struct_800CA4C0 : public Struct_80021628 {
public:
    // 0x800CA4C0
    // Makes the object of the type from its handle
    Struct_80021F3C* fn_vt08(const Struct_80026CAC& h) {
        return new Struct_801D8218(h);
    }
};

class Struct_800CA508 : public Struct_80021628 {
public:
    // 0x800CA508
    // Makes the object of the type from its handle
    Struct_80021F3C* fn_vt08(const Struct_80026CAC& h) {
        return new Struct_801D7BC4(h);
    }
};

class Struct_800CA550 : public Struct_80021628 {
public:
    // 0x800CA550
    // Makes the object of the type from its handle
    Struct_80021F3C* fn_vt08(const Struct_80026CAC& h) {
        return new Struct_801D7978(h);
    }
};

class Struct_800CA598 : public Struct_80021628 {
public:
    // 0x800CA598
    // Makes the object of the type from its handle
    Struct_80021F3C* fn_vt08(const Struct_80026CAC& h) {
        return new Struct_8013A2E0(h);
    }
};

class Struct_800CA5E0 : public Struct_80021628 {
public:
    // 0x800CA5E0
    // Makes the object of the type from its handle
    Struct_80021F3C* fn_vt08(const Struct_80026CAC& h) {
        return new Struct_8013A068(h);
    }
};

class Struct_800CA628 : public Struct_80021628 {
public:
    // 0x800CA628
    // Makes the object of the type from its handle
    Struct_80021F3C* fn_vt08(const Struct_80026CAC& h) {
        return new Struct_80138D74(h);
    }
};

class Struct_800CA670 : public Struct_80021628 {
public:
    // 0x800CA670
    // Makes the object of the type from its handle
    Struct_80021F3C* fn_vt08(const Struct_80026CAC& h) {
        return new Struct_8014A890(h);
    }
};

class Struct_800CA6B8 : public Struct_80021628 {
public:
    // 0x800CA6B8
    // Makes the object of the type from its handle
    Struct_80021F3C* fn_vt08(const Struct_80026CAC& h) {
        return new Struct_802B78E8(h);
    }
};

class Struct_800CA700 : public Struct_80021628 {
public:
    // 0x800CA700
    // Makes the object of the type from its handle
    Struct_80021F3C* fn_vt08(const Struct_80026CAC& h) {
        return new Struct_802B6858(h, 0);
    }
};

class Struct_800CA74C : public Struct_80021628 {
public:
    // 0x800CA74C
    // Makes the object of the type from its handle
    Struct_80021F3C* fn_vt08(const Struct_80026CAC& h) {
        return new Struct_802B69A8(h);
    }
};

class Struct_800CA794 : public Struct_80021628 {
public:
    // 0x800CA794
    // Makes the object of the type from its handle
    Struct_80021F3C* fn_vt08(const Struct_80026CAC& h) {
        return new Struct_800F5918(h, 0);
    }
};

class Struct_800CA7E0 : public Struct_80021628 {
public:
    // 0x800CA7E0
    // Makes the object of the type from its handle
    Struct_80021F3C* fn_vt08(const Struct_80026CAC& h) {
        return new Struct_800E3840(h);
    }
};

class Struct_800CA828 : public Struct_80021628 {
public:
    // 0x800CA828
    // Makes the object of the type from its handle
    Struct_80021F3C* fn_vt08(const Struct_80026CAC& h) {
        return new Struct_80127590(h, 0);
    }
};

class Struct_800CA874 : public Struct_80021628 {
public:
    // 0x800CA874
    // Makes the object of the type from its handle
    Struct_80021F3C* fn_vt08(const Struct_80026CAC& h) {
        return new Struct_800DC068(h);
    }
};

class Struct_800CA8BC : public Struct_80021628 {
public:
    // 0x800CA8BC
    // Makes the object of the type from its handle
    Struct_80021F3C* fn_vt08(const Struct_80026CAC& h) {
        return new Struct_800DF2A8(h);
    }
};

class Struct_800CA904 : public Struct_80021628 {
public:
    // 0x800CA904
    // Makes the object of the type from its handle
    Struct_80021F3C* fn_vt08(const Struct_80026CAC& h) {
        return new Struct_800B854C(h);
    }
};

class Struct_800CA94C : public Struct_80021628 {
public:
    // 0x800CA94C
    // Makes the object of the type from its handle
    Struct_80021F3C* fn_vt08(const Struct_80026CAC& h) {
        return new Struct_800B7D34(h);
    }
};

class Struct_800CA994 : public Struct_80021628 {
public:
    // 0x800CA994
    // Makes the object of the type from its handle
    Struct_80021F3C* fn_vt08(const Struct_80026CAC& h) {
        return new Struct_800B962C(h, 0);
    }
};

class Struct_800CA9E0 : public Struct_80021628 {
public:
    // 0x800CA9E0
    // Makes the object of the type from its handle
    Struct_80021F3C* fn_vt08(const Struct_80026CAC& h) {
        return new Struct_800BA4D4(h);
    }
};

class Struct_800CAA28 : public Struct_80021628 {
public:
    // 0x800CAA28
    // Makes the object of the type from its handle
    Struct_80021F3C* fn_vt08(const Struct_80026CAC& h) {
        return new Struct_800B71D4(h);
    }
};

class Struct_800CAA70 : public Struct_80021628 {
public:
    // 0x800CAA70
    // Makes the object of the type from its handle
    Struct_80021F3C* fn_vt08(const Struct_80026CAC& h) {
        return new Struct_800B81F8(h);
    }
};

class Struct_800CAAB8 : public Struct_80021628 {
public:
    // 0x800CAAB8
    // Makes the object of the type from its handle
    Struct_80021F3C* fn_vt08(const Struct_80026CAC& h) {
        return new Struct_800B73C8(h, 0);
    }
};

// The cookie jar's type, and the game data's
Struct_80102F18* lbl_804E69C0;

// The names the game compares a mini-game's name to, the ids of their texts (not used), and what
// the loading does
const char* lbl_804E5768 = "mg_0003";
const char* lbl_804E576C = "mg_0097";
const char* lbl_804E5770 = "mg_0008";
const char* lbl_804E5774 = "mg_0046";
bool lbl_804E5778 = true;
float lbl_804E577C = 0.033333335f;

// 0x800C5BDC
// The mini-game at i
Struct_80397438* fn_800C5BDC(int i) {
    return &lbl_80397438[i];
}

// 0x800C5BF0
// Which mini-game has the name (-1 if none)
int fn_800C5BF0(const char* name) {
    for (int i = 0; i < 0x23; i++) {
        if (stricmp(lbl_80397438[i].unk0, name) == 0) {
            return i;
        }
    }
    return -1;
}

// 0x800C5C64
// How many mini-games there are to pick from
int fn_800C5C64() {
    return 0x1F;
}

// 0x800C5C6C
// The character at i
Struct_80399968* fn_800C5C6C(int i) {
    return &lbl_80399968[i];
}

// 0x800C5C80
// How many characters there are
int fn_800C5C80() {
    return 6;
}

// 0x800C5C88
// Which character has the name (-1 if none)
int fn_800C5C88(const char* name) {
    for (int i = 0; i < 6; i++) {
        if (stricmp(lbl_80399968[i].unk0, name) == 0) {
            return i;
        }
    }
    return -1;
}

// 0x800C5CFC
// The cut scene character at i
Struct_80399C68* fn_800C5CFC(int i) {
    return &lbl_80399C68[i];
}

// 0x800C5D10
// How many cut scene characters there are
int fn_800C5D10() {
    return 8;
}

// Which interface sound has the name (-1 if none)
inline int fn_findSound(const char* name) {
    // NON-MATCHING: first draft
    for (int i = 0; i < 4; i++) {
        if (stricmp(lbl_8039A368[i].unk0, name) == 0) {
            return i;
        }
    }
    return -1;
}

// 0x800C5D18
// Plays the interface sound with the name
void fn_800C5D18(const char* name) {
    fn_800C5D90(fn_findSound(name));
}

// 0x800C5D90
// Plays the i'th interface sound
void fn_800C5D90(int i) {
    if (lbl_804E67C8 != 0 && i >= 0 && i < 4) {
        Struct_8039A368* s = &lbl_8039A368[i];
        if (s != 0) {
            static_cast<Struct_800CB2A0*>(lbl_804E67C8)->fn_800CBA54(s->unk20, s->unk0, s->unk24, s->unk25);
        }
    }
}

// 0x800C5DF0
// Starts the game up: makes its data and reads it in, and registers each type's maker
bool fn_800C5DF0() {
    // NON-MATCHING: first draft
    lbl_804E69A0 = 0;
    lbl_804E69C0 = new Struct_80102F18;
    lbl_804E69C0->fn_800FE4CC();
    lbl_804E69C0->unk8CC.fn_801013F8();
    Struct_800D49D8* save = fn_800D47F0();
    Struct_80098CF0* stream = &save->unk8;
    if (stream->fn_vt14() != 0) {
        stream->fn_vtC(0, 0);
        Struct_80098734 buf(stream, false, 0, 0);
        lbl_804E69C0->fn_800FE608(&buf);
    }
    fn_80026C30(0x22, new Struct_800CAAB8);
    fn_80026C30(0x26, new Struct_800CAA70);
    fn_80026C30(0x23, new Struct_800CAA28);
    fn_80026C30(0x29, new Struct_800CA9E0);
    fn_80026C30(0x27, new Struct_800CA994);
    fn_80026C30(0x25, new Struct_800CA94C);
    fn_80026C30(0x24, new Struct_800CA904);
    fn_80026C30(0x2C, new Struct_800CA8BC);
    fn_80026C30(0x2D, new Struct_800CA874);
    fn_80026C30(0x40, new Struct_800CA828);
    fn_80026C30(0x30, new Struct_800CA7E0);
    fn_80026C30(0x37, new Struct_800CA794);
    fn_80026C30(0x8F, new Struct_800CA74C);
    fn_80026C30(0x90, new Struct_800CA700);
    fn_80026C30(0x91, new Struct_800CA6B8);
    fn_80026C30(0x42, new Struct_800CA670);
    fn_80026C30(0x43, new Struct_800CA628);
    fn_80026C30(0x44, new Struct_800CA5E0);
    fn_80026C30(0x45, new Struct_800CA598);
    fn_80026C30(0x65, new Struct_800CA550);
    fn_80026C30(0x66, new Struct_800CA508);
    fn_80026C30(0x67, new Struct_800CA4C0);
    fn_80026C30(0x68, new Struct_800CA478);
    fn_80026C30(0x78, new Struct_800CA430);
    fn_80026C30(0x79, new Struct_800CA3E8);
    fn_80026C30(0x7A, new Struct_800CA3A0);
    fn_80026C30(0x7B, new Struct_800CA358);
    fn_80026C30(0x85, new Struct_800CA310);
    fn_80026C30(0x86, new Struct_800CA2C8);
    fn_80026C30(0x8E, new Struct_800CA280);
    fn_80026C30(0x87, new Struct_800CA238);
    fn_80026C30(0x2E, new Struct_800CA1F0);
    fn_80026C30(0x2F, new Struct_800CA1A8);
    fn_80026C30(0x38, new Struct_800CA160);
    fn_80026C30(0x39, new Struct_800CA118);
    fn_80026C30(0x33, new Struct_800CA0D0);
    fn_80026C30(0x92, new Struct_800CA084);
    fn_80026C30(0x3A, new Struct_800CA03C);
    fn_80026C30(0x3B, new Struct_800C9FF4);
    fn_80026C30(0x3C, new Struct_800C9FAC);
    fn_80026C30(0x41, new Struct_800C9F60);
    fn_80026C30(0x34, new Struct_800C9F18);
    fn_80026C30(0x35, new Struct_800C9ED0);
    fn_80026C30(0x3D, new Struct_800C9E88);
    fn_80026C30(0x3E, new Struct_800C9E40);
    fn_80026C30(0x3F, new Struct_800C9DF8);
    fn_80026C30(0x47, new Struct_800C9DAC);
    fn_80026C30(0x4F, new Struct_800C9D64);
    fn_80026C30(0x48, new Struct_800C9D1C);
    fn_80026C30(0x49, new Struct_800C9CD4);
    fn_80026C30(0x4A, new Struct_800C9C8C);
    fn_80026C30(0x4B, new Struct_800C9C44);
    fn_80026C30(0x4E, new Struct_800C9BF8);
    fn_80026C30(0x46, new Struct_800C9BB0);
    fn_80026C30(0x4C, new Struct_800C9B68);
    fn_80026C30(0x4D, new Struct_800C9B20);
    fn_80026C30(0x50, new Struct_800C9AD8);
    fn_80026C30(0x52, new Struct_800C9A90);
    fn_80026C30(0x55, new Struct_800C9A48);
    fn_80026C30(0x53, new Struct_800C9A00);
    fn_80026C30(0x54, new Struct_800C99B8);
    fn_80026C30(0x56, new Struct_800C9970);
    fn_80026C30(0x57, new Struct_800C9928);
    fn_80026C30(0x58, new Struct_800C98E0);
    fn_80026C30(0x59, new Struct_800C9898);
    fn_80026C30(0x5A, new Struct_800C9850);
    fn_80026C30(0x5B, new Struct_800C9808);
    fn_80026C30(0x5C, new Struct_800C97C0);
    fn_80026C30(0x5D, new Struct_800C9778);
    fn_80026C30(0x5E, new Struct_800C9730);
    fn_80026C30(0x5F, new Struct_800C96E8);
    fn_80026C30(0x62, new Struct_800C96A0);
    fn_80026C30(0x63, new Struct_800C9658);
    fn_80026C30(0x61, new Struct_800C9610);
    fn_80026C30(0x60, new Struct_800C95C8);
    fn_80026C30(0x6A, new Struct_800C9580);
    fn_80026C30(0x6B, new Struct_800C9538);
    fn_80026C30(0x71, new Struct_800C94F0);
    fn_80026C30(0x72, new Struct_800C94A8);
    fn_80026C30(0x74, new Struct_800C9460);
    fn_80026C30(0x75, new Struct_800C9418);
    fn_80026C30(0x73, new Struct_800C93D0);
    fn_80026C30(0x76, new Struct_800C9388);
    fn_80026C30(0x6C, new Struct_800C9340);
    fn_80026C30(0x77, new Struct_800C92F8);
    fn_80026C30(0x80, new Struct_800C92B0);
    fn_80026C30(0x81, new Struct_800C9268);
    fn_80026C30(0x51, new Struct_800C9220);
    fn_80026C30(0x8D, new Struct_800C91D8);
    fn_80026C30(0x64, new Struct_800C9190);
    fn_80026C30(0x69, new Struct_800C9148);
    fn_80026C30(0x6D, new Struct_800C9100);
    fn_80026C30(0x7E, new Struct_800C90B8);
    fn_80026C30(0x7F, new Struct_800C906C);
    fn_80026C30(0x88, new Struct_800C9024);
    fn_80026C30(0x8B, new Struct_800C8FDC);
    fn_80026C30(0x8C, new Struct_800C8F94);
    fn_80026C30(0x7C, new Struct_800C8F4C);
    fn_80026C30(0x7D, new Struct_800C8F04);
    fn_80026C30(0x82, new Struct_800C8EBC);
    fn_80026C30(0x83, new Struct_800C8E74);
    fn_80026C30(0x84, new Struct_800C8E2C);
    fn_80026C30(0x8A, new Struct_800C8DE4);
    fn_80026C30(0x89, new Struct_800C8D9C);
    fn_800D4B98();
    fn_800213D0(3, 0);
    fn_800213D0(4, 0);
    fn_800213D0(5, 0);
    fn_800213D0(1, 0);
    fn_800213D0(2, 0);
    Struct_8007490C* sound = lbl_804E6758;
    lbl_804E69A0 = fn_800D35A0();
    sound->fn_vt90(1.0f);
    sound->fn_vt94(6.0f);
    fn_800D5EF0();
    fn_8012592C();
    lbl_804E5778 = true;
    return true;
}

// 0x800C746C
// Steps the game on by dt
void fn_800C746C(float dt) {
    if (lbl_804E67C8 != 0 && static_cast<Struct_800CB2A0*>(lbl_804E67C8)->unk220 != 2) {
        dt = lbl_804E577C < dt ? lbl_804E577C : dt;
    }
    if (fn_800C8A34(false)) {
        bool pressed = false;
        lbl_804E69B4 += dt;
        for (int i = 0; i < 4; i++) {
            Struct_80029550* pad = lbl_804E675C->fn_vt0C(i, -1);
            if (pad != 0) {
                bool changed = false;
                if (pad->unk18 != 0 && pad->unk18 != pad->unk14) {
                    changed = true;
                }
                if (changed) {
                    pressed = true;
                    break;
                }
            }
        }
        if (lbl_804E69B4 > 30.0f || pressed || lbl_804E69B1) {
            lbl_804E69B0 = false;
            lbl_804E69B1 = false;
            lbl_804E69B4 = 0.0f;
            fn_800DAB80(0);
        }
    }
    fn_800C7EFC(&lbl_804C30D8, dt);
    lbl_804E69C0->unk24.fn_800FE8C4();
    fn_80020F50(dt);
}

// 0x800C75C4
// Shuts the game down
void fn_800C75C4() {
    Struct_800C8D3C* s = fn_800213F0(lbl_804E674C);
    if (s != 0) {
        s->fn_vt18();
        delete s;
        fn_800213D0(lbl_804E674C, 0);
    }
    fn_800C7CF4();
    lbl_804E69C0->fn_800FE540();
    if (lbl_804E69C0 != 0) {
        delete lbl_804E69C0;
        lbl_804E69C0 = 0;
    }
    lbl_804E69A0->fn_vt0C();
    fn_80125964();
}

// 0x800C76C8
// Switches to the screen in slot, making it first if it isn't there
bool fn_800C76C8(int slot) {
    // NON-MATCHING: first draft
    bool ok = false;
    if (slot == lbl_804E674C) {
        return true;
    }
    switch (slot) {
    case 3: {
        Struct_802B4950* s = new Struct_802B4950;
        ok = s->fn_vt0C();
        if (!ok) {
            delete s;
            return false;
        }
        fn_800213D0(3, s);
        break;
    }
    case 4: {
        Struct_8028AE88* s = new Struct_8028AE88;
        ok = s->fn_vt0C();
        if (!ok) {
            delete s;
            return false;
        }
        fn_800213D0(4, s);
        break;
    }
    case 5:
        fn_800C7CF4();
        ok = true;
        break;
    case 2: {
        Struct_800C8CCC* loading = static_cast<Struct_800C8CCC*>(fn_800213F0(6));
        Struct_801F65A4* hud = loading->fn_801FD1B8();
        lbl_804E6A7C = hud;
        Struct_80179FA4* s = new Struct_80179FA4(hud);
        ok = s->fn_vt0C();
        if (!ok) {
            delete s;
            lbl_804E6A7C = 0;
            return false;
        }
        if (loading != 0) {
            Struct_8002A6E8* system = loading->fn_801FD16C();
            s->fn_800620CC(system, Struct_8009A2A8("SBLoadingModule"));
            loading->fn_vt18();
            delete loading;
            fn_800213D0(6, 0);
        }
        s->unkC = true;
        fn_800213D0(2, s);
        lbl_804E675C->fn_80041FE8(4);
        lbl_804E6A7C = 0;
        break;
    }
    case 1: {
        Struct_800C8CCC* loading = static_cast<Struct_800C8CCC*>(fn_800213F0(6));
        Struct_801F65A4* hud = 0;
        if (loading != 0) {
            hud = loading->fn_801FD1B8();
        }
        lbl_804E6A7C = hud;
        Struct_800D3630* s = new Struct_800D3630(hud);
        ok = s->fn_vt0C();
        if (!ok) {
            delete s;
            lbl_804E6A7C = 0;
            return false;
        }
        if (loading != 0) {
            Struct_8002A6E8* system = loading->fn_801FD16C();
            if (system != 0 && s != 0) {
                s->fn_800620CC(system, Struct_8009A2A8("SBLoadingModule"));
            }
            loading->fn_vt18();
            delete loading;
            fn_800213D0(6, 0);
        }
        s->unkC = true;
        fn_800213D0(1, s);
        lbl_804E675C->fn_80041FE8(4);
        lbl_804E6A7C = 0;
        break;
    }
    case 6: {
        Struct_800C8CCC* s = new Struct_800C8CCC;
        if (!s->fn_vt0C()) {
            delete s;
            return false;
        }
        fn_800213D0(6, s);
        lbl_804E675C->fn_80041FE8(0x02000000);
        ok = true;
        break;
    }
    case 8: {
        Struct_802BA06C* s = new Struct_802BA06C;
        ok = s->fn_vt0C();
        if (!ok) {
            delete s;
            return false;
        }
        fn_800213D0(8, s);
        break;
    }
    }
    fn_800213BC(slot);
    return ok;
}

// 0x800C7B8C
// Loads the common files and the level's (false if they can't be)
bool fn_800C7B8C(int level) {
    fn_800C7CF4();
    lbl_804E69A8 = fn_80099558("Data\\common.pak");
    if (lbl_804E69A8 == 0) {
        return false;
    }
    fn_8006DDC0("common.str");
    {
        Struct_80099910 file;
        if (!file.fn_800999C8("Data\\common.rad", 1)) {
            return false;
        }
        lbl_804E69AC = fn_80097680(&file, "Data\\common.rad");
        if (lbl_804E69AC == 0) {
            return false;
        }
        file.fn_80099B60();
    }
    fn_800977BC(lbl_804E69AC);
    if (level >= 0) {
        Struct_8009A2A8 path;
        path.fn_8009B4D8("data\\%s.pak", lbl_80397438[level].unk0);
        lbl_804E69A4 = fn_80099558(path.fn_80069074());
        if (lbl_804E69A4 == 0) {
            return false;
        }
    }
    return true;
}

// 0x800C7CF4
// Lets go of the common files and the level's
bool fn_800C7CF4() {
    if (lbl_804E69A4 != 0) {
        fn_80099614(lbl_804E69A4);
        lbl_804E69A4 = 0;
    }
    if (lbl_804E69AC != 0) {
        fn_80097724(lbl_804E69AC);
        lbl_804E69AC = 0;
    }
    if (lbl_804E69A8 != 0) {
        fn_8006DF34("common.str");
        fn_80099614(lbl_804E69A8);
        lbl_804E69A8 = 0;
    }
    return true;
}

// 0x800C7D70
// Has the current screen load the level's data (false if it can't)
bool fn_800C7D70(int level) {
    Struct_8017990C* s = static_cast<Struct_8017990C*>(fn_800213F0(lbl_804E674C));
    if (s != 0) {
        Struct_8009A2A8 path;
        path.fn_8009B4D8("data\\%s.rad", lbl_80397438[level].unk0);
        if (!s->fn_vt24(path.fn_80069074(), level)) {
            return false;
        }
        if (lbl_804E69B0) {
            lbl_804E69B4 = 0.0f;
            for (int i = 0; i < 4; i++) {
                Struct_800FF250* player = lbl_804E69C0->fn_profile()->fn_player(i);
                player->unkA8 = -1;
            }
        }
        return true;
    }
    return false;
}

// Whether a button (its bit) went down this frame
inline unsigned char fn_newlyDown(Struct_80029550* pad, unsigned int bit) {
    // NON-MATCHING: first draft
    return (pad->unk18 & bit) != 0 && (pad->unk14 & bit) == 0;
}

// Whether a button (through the pad's button map) went down this frame
inline unsigned char fn_newlyPressed(Struct_80029550* pad, unsigned char button) {
    // NON-MATCHING: first draft
    unsigned char mapped = pad->unkC != 0 ? pad->unkC[button] : button;
    bool down = (pad->unk18 & (1 << mapped)) != 0;
    if (down) {
        down = (pad->unk14 & (1 << mapped)) == 0;
    }
    return down;
}

// 0x800C7EFC
// Moves the menus' navigation on by dt: reads the pads' sticks and buttons into what's been
// pressed (a direction is pressed again while it's held)
bool fn_800C7EFC(Struct_800C7EFC_Nav* nav, float dt) {
    nav->unk0 = 0;
    float x = 0.0f;
    float y = 0.0f;
    bool accept = false;
    bool cancel = false;
    bool start = false;
    bool other = false;
    bool cameraBlending = false;
    Struct_8010BFDC* view = lbl_804E6A20->unk18;
    if (view != 0) {
        Struct_80023FF8* camera = view->fn_8010C1A0();
        if (camera != 0) {
            cameraBlending = camera->fn_mode()->unk2C < 1.0f;
        }
    }
    if ((!cameraBlending || nav->unk16) && lbl_804E5778) {
        for (int i = 0; i < 4; i++) {
            if (nav->unk11[i]) {
                Struct_80029550* pad = lbl_804E675C->fn_vt0C(i, nav->unkC);
                if (pad != 0) {
                    float px = pad->fn_80029FFC(0) / 127.0f;
                    float py = pad->fn_80029FFC(1) / 127.0f;
                    if (py >= 0.0f && y >= 0.0f) {
                        if (py > y) {
                            y = py;
                        }
                    } else if (py < 0.0f) {
                        if (y <= 0.0f && py < y) {
                            y = py;
                        }
                    }
                    if (px >= 0.0f && x >= 0.0f) {
                        if (px > x) {
                            x = px;
                        }
                    } else if (px < 0.0f) {
                        if (x <= 0.0f && px < x) {
                            x = px;
                        }
                    }
                    if ((nav->unk8 += dt) >= 0.02f) {
                        accept |= fn_newlyPressed(pad, 0xD);
                        cancel |= fn_newlyPressed(pad, 0x10);
                        start |= fn_newlyDown(pad, 0x40);
                        other |= fn_newlyPressed(pad, 0x11);
                    }
                    if (accept || cancel || start || other) {
                        nav->unk8 = 0.0f;
                    }
                }
            }
        }
        switch (nav->unk10) {
        case 0:
            if (y <= -0.2f) {
                nav->unk0 |= 1;
                nav->unk10 = 1;
                nav->unk4 = 0.0f;
            } else if (y >= 0.2f) {
                nav->unk0 |= 2;
                nav->unk10 = 2;
                nav->unk4 = 0.0f;
            }
            if (x <= -0.2f) {
                nav->unk0 |= 4;
                nav->unk10 = 3;
                nav->unk4 = 0.0f;
            } else if (x >= 0.2f) {
                nav->unk0 |= 8;
                nav->unk10 = 4;
                nav->unk4 = 0.0f;
            } else if (accept) {
                nav->unk0 |= 0x2000;
            } else if (cancel) {
                nav->unk0 |= 0x10000;
            } else if (start) {
                nav->unk0 |= 0x400;
            } else if (other) {
                nav->unk0 |= 0x20000;
            }
            break;
        case 1:
            if (y <= -0.2f) {
                if ((nav->unk4 += dt) >= 0.25f) {
                    nav->unk0 |= 1;
                    nav->unk4 = 0.0f;
                }
            } else {
                nav->unk10 = 0;
            }
            break;
        case 2:
            if (y >= 0.2f) {
                if ((nav->unk4 += dt) >= 0.25f) {
                    nav->unk0 |= 2;
                    nav->unk4 = 0.0f;
                }
            } else {
                nav->unk10 = 0;
            }
            break;
        case 3:
            if (x <= -0.2f) {
                if ((nav->unk4 += dt) >= 0.25f) {
                    nav->unk0 |= 4;
                    nav->unk4 = 0.0f;
                }
            } else {
                nav->unk10 = 0;
            }
            break;
        case 4:
            if (x >= 0.2f) {
                if ((nav->unk4 += dt) >= 0.25f) {
                    nav->unk0 |= 8;
                    nav->unk4 = 0.0f;
                }
            } else {
                nav->unk10 = 0;
            }
            break;
        }
    }
    return true;
}

// 0x800C8548
// Saves the game's data (all of it)
bool fn_800C8548() {
    Struct_800D49D8* save = fn_800D47F0();
    Struct_80098CF0* stream = &save->unk8;
    stream->unk10 = 0;
    stream->unk14 = 0;
    Struct_80098734 buf(stream, true, 0, 0);
    lbl_804E69C0->unk8CC.fn_80101328();
    lbl_804E69C0->unk8CC.fn_801013F8();
    lbl_804E69C0->fn_800FE608(&buf);
    buf.fn_80098844();
    return true;
}

// 0x800C85C8
// Loads the game's data
bool fn_800C85C8() {
    Struct_800D49D8* save = fn_800D47F0();
    Struct_80098CF0* stream = &save->unk8;
    stream->fn_vtC(0, 0);
    Struct_80098734 buf(stream, false, 0, 0);
    lbl_804E69C0->unk20 = 1;
    lbl_804E69C0->fn_800FE608(&buf);
    lbl_804E69C0->unk20 = 0;
    lbl_804E69C0->unk24.fn_800FE928();
    return true;
}

// 0x800C8668
// Saves the game's data as it is
bool fn_800C8668() {
    Struct_800D49D8* save = fn_800D47F0();
    Struct_80098CF0* stream = &save->unk8;
    stream->unk10 = 0;
    stream->unk14 = 0;
    Struct_80098734 buf(stream, true, 0, 0);
    lbl_804E69C0->fn_800FE608(&buf);
    buf.fn_80098844();
    return true;
}

// 0x800C86D0
// Sets what the interface object shows for the mini-game (or for none): the pads' picks, the
// mini-game's name and what the profile's on
void fn_800C86D0(int game) {
    // NON-MATCHING: first draft
    Struct_8009A2A8 s;
    if (game >= 0) {
        char codes[6] = {'#', '_', '%', '~', '<', '>'};
        char names[5] = {'^', '^', '^', '^', 0};
        Struct_800FFF6C* profile = &lbl_804E69C0->unk38[0];
        if (profile->fn_80100E3C()) {
            for (unsigned int i = 0; i < 4; i++) {
                Struct_800FF250* const player = profile->fn_player(i);
                if (player != 0 && player->unk0 != 0) {
                    for (unsigned int j = 0; j < fn_800C5C80(); j++) {
                        if (stricmp(fn_800C5C6C(j)->unk0, player->unk0) == 0) {
                            names[i] = codes[j];
                        }
                    }
                }
            }
        }
        Struct_8009A2A8 title = "";
        title = fn_8006E210(lbl_80397438[game].unk20);
        s.fn_8009B4D8("%s%s", names, title.fn_80069074());
    } else {
        Struct_8009A2A8 title = fn_8006E210("999-316");
        s.fn_8009B4D8("%s", title.fn_80069074());
    }
    switch (lbl_804E69C0->unk8CC.unk80) {
    case 0:
        s += " " + fn_8006E210("999-317");
        break;
    case 1:
        s += " " + fn_8006E210("999-318");
        break;
    case 2:
        s += " " + fn_8006E210("999-319");
        break;
    }
    lbl_804E69A0->unk4 = s.fn_80069074();
}

// 0x800C89F4
// Shows the interface object for the save game
void fn_800C89F4(int game) {
    fn_800C86D0(game);
    lbl_804E69A0->fn_vt14("S_SAVEGAME");
}

// 0x800C8A34
// Whether the game's idle (all = whether to count it even if the screen's the loading one)
bool fn_800C8A34(bool all) {
    if (all) {
        return lbl_804E69B0;
    }
    if (lbl_804E674C == 0) {
        return false;
    }
    if (fn_800213F0(lbl_804E674C)->fn_8006202C("SBLoadingModule")) {
        return false;
    }
    return lbl_804E674C == 1 ? lbl_804E69B0 : false;
}

// 0x800C8AB4
// Copies the text with the name's key into out (as single bytes)
void fn_800C8AB4(const char* name, char* out) {
    int found = -1;
    for (int i = 0; i < 6; i++) {
        if (stricmp(name, lbl_80399968[i].unk0) == 0) {
            found = i;
        }
    }
    const unsigned short* text = 0;
    if (found == -1 || !fn_8006E018(lbl_80399968[found].unk40, &text, 0)) {
        *out = 0;
        return;
    }
    int n = 0;
    while (text[n] != 0) {
        out[n] = (char)text[n];
        n++;
    }
    out[n] = 0;
}

// 0x800C8B94
// The string of id 997-1 read from the boot file, and sets it
const char* fn_800C8B94() {
    return lbl_804E69C4;
}

// 0x800C8B9C
void fn_800C8B9C(const char* code) {
    lbl_804E69C4 = code;
}

// 0x800C8BA4
// Whether the mini-game has one of the four names the game is picky about
bool fn_800C8BA4(const char* name) {
    if (stricmp(name, lbl_804E5768) == 0 || stricmp(name, lbl_804E576C) == 0 ||
        stricmp(name, lbl_804E5770) == 0 || stricmp(name, lbl_804E5774) == 0) {
        return true;
    }
    return false;
}

// 0x800C8C24
// Whether the mini-game is one of the two last ones
bool fn_800C8C24(const char* name) {
    if (stricmp(name, "mg_0098") == 0 || stricmp(name, "mg_0099") == 0) {
        return true;
    }
    return false;
}
