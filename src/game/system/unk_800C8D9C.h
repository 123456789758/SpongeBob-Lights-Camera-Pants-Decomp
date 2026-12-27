#ifndef GAME_UNK_800C8D9C_H
#define GAME_UNK_800C8D9C_H

// The makers of the game's objects (unk_800C5BDC.cpp registers them): one for each type, which makes
// an object of the type from its handle. Placeholder names throughout.

#include "engine/objects/unk_80021BB0.h"
#include "game/players/unk_800B608C.h"
#include "game/players/unk_800B71D4.h"
#include "game/objects/unk_800B768C.h"
#include "game/minigames/boatingschool/pedalofhonor/unk_801D1B5C.h"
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
#include "game/minigames/bonus/lootscootin/unk_802938FC.h"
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

class Struct_800C8D9C : public Struct_80021628 {
public:
    // 0x800C8D9C
    Struct_80021F3C* fn_vt08(const Struct_80026CAC& h) {
        return new Struct_8029A528(h);
    }
};

class Struct_800C8DE4 : public Struct_80021628 {
public:
    // 0x800C8DE4
    Struct_80021F3C* fn_vt08(const Struct_80026CAC& h) {
        return new Struct_8029A67C(h);
    }
};

class Struct_800C8E2C : public Struct_80021628 {
public:
    // 0x800C8E2C
    Struct_80021F3C* fn_vt08(const Struct_80026CAC& h) {
        return new Struct_802938FC(h);
    }
};

class Struct_800C8E74 : public Struct_80021628 {
public:
    // 0x800C8E74
    Struct_80021F3C* fn_vt08(const Struct_80026CAC& h) {
        return new Struct_8028B908(h);
    }
};

class Struct_800C8EBC : public Struct_80021628 {
public:
    // 0x800C8EBC
    Struct_80021F3C* fn_vt08(const Struct_80026CAC& h) {
        return new Struct_802695B0(h);
    }
};

class Struct_800C8F04 : public Struct_80021628 {
public:
    // 0x800C8F04
    Struct_80021F3C* fn_vt08(const Struct_80026CAC& h) {
        return new Struct_80248828(h);
    }
};

class Struct_800C8F4C : public Struct_80021628 {
public:
    // 0x800C8F4C
    Struct_80021F3C* fn_vt08(const Struct_80026CAC& h) {
        return new Struct_802489C0(h);
    }
};

class Struct_800C8F94 : public Struct_80021628 {
public:
    // 0x800C8F94
    Struct_80021F3C* fn_vt08(const Struct_80026CAC& h) {
        return new Struct_802B08FC(h);
    }
};

class Struct_800C8FDC : public Struct_80021628 {
public:
    // 0x800C8FDC
    Struct_80021F3C* fn_vt08(const Struct_80026CAC& h) {
        return new Struct_802A6E24(h);
    }
};

class Struct_800C9024 : public Struct_80021628 {
public:
    // 0x800C9024
    Struct_80021F3C* fn_vt08(const Struct_80026CAC& h) {
        return new Struct_802AA500(h);
    }
};

class Struct_800C906C : public Struct_80021628 {
public:
    // 0x800C906C
    Struct_80021F3C* fn_vt08(const Struct_80026CAC& h) {
        return new Struct_8024E2E4(h, 0);
    }
};

class Struct_800C90B8 : public Struct_80021628 {
public:
    // 0x800C90B8
    Struct_80021F3C* fn_vt08(const Struct_80026CAC& h) {
        return new Struct_80243F34(h);
    }
};

class Struct_800C9100 : public Struct_80021628 {
public:
    // 0x800C9100
    Struct_80021F3C* fn_vt08(const Struct_80026CAC& h) {
        return new Struct_802101E0(h);
    }
};

class Struct_800C9148 : public Struct_80021628 {
public:
    // 0x800C9148
    Struct_80021F3C* fn_vt08(const Struct_80026CAC& h) {
        return new Struct_80201508(h);
    }
};

class Struct_800C9190 : public Struct_80021628 {
public:
    // 0x800C9190
    Struct_80021F3C* fn_vt08(const Struct_80026CAC& h) {
        return new Struct_801CED34(h);
    }
};

class Struct_800C91D8 : public Struct_80021628 {
public:
    // 0x800C91D8
    Struct_80021F3C* fn_vt08(const Struct_80026CAC& h) {
        return new Struct_802B0A50(h);
    }
};

class Struct_800C9220 : public Struct_80021628 {
public:
    // 0x800C9220
    Struct_80021F3C* fn_vt08(const Struct_80026CAC& h) {
        return new Struct_801F85F0(h);
    }
};

class Struct_800C9268 : public Struct_80021628 {
public:
    // 0x800C9268
    Struct_80021F3C* fn_vt08(const Struct_80026CAC& h) {
        return new Struct_80253858(h);
    }
};

class Struct_800C92B0 : public Struct_80021628 {
public:
    // 0x800C92B0
    Struct_80021F3C* fn_vt08(const Struct_80026CAC& h) {
        return new Struct_802539AC(h);
    }
};

class Struct_800C92F8 : public Struct_80021628 {
public:
    // 0x800C92F8
    Struct_80021F3C* fn_vt08(const Struct_80026CAC& h) {
        return new Struct_80218B80(h);
    }
};

class Struct_800C9340 : public Struct_80021628 {
public:
    // 0x800C9340
    Struct_80021F3C* fn_vt08(const Struct_80026CAC& h) {
        return new Struct_802137A4(h);
    }
};

class Struct_800C9388 : public Struct_80021628 {
public:
    // 0x800C9388
    Struct_80021F3C* fn_vt08(const Struct_80026CAC& h) {
        return new Struct_802256E0(h);
    }
};

class Struct_800C93D0 : public Struct_80021628 {
public:
    // 0x800C93D0
    Struct_80021F3C* fn_vt08(const Struct_80026CAC& h) {
        return new Struct_80226574(h);
    }
};

class Struct_800C9418 : public Struct_80021628 {
public:
    // 0x800C9418
    Struct_80021F3C* fn_vt08(const Struct_80026CAC& h) {
        return new Struct_80225A94(h);
    }
};

class Struct_800C9460 : public Struct_80021628 {
public:
    // 0x800C9460
    Struct_80021F3C* fn_vt08(const Struct_80026CAC& h) {
        return new Struct_8022586C(h);
    }
};

class Struct_800C94A8 : public Struct_80021628 {
public:
    // 0x800C94A8
    Struct_80021F3C* fn_vt08(const Struct_80026CAC& h) {
        return new Struct_80225C48(h);
    }
};

class Struct_800C94F0 : public Struct_80021628 {
public:
    // 0x800C94F0
    Struct_80021F3C* fn_vt08(const Struct_80026CAC& h) {
        return new Struct_802263E0(h);
    }
};

class Struct_800C9538 : public Struct_80021628 {
public:
    // 0x800C9538
    Struct_80021F3C* fn_vt08(const Struct_80026CAC& h) {
        return new Struct_80208D18(h);
    }
};

class Struct_800C9580 : public Struct_80021628 {
public:
    // 0x800C9580
    Struct_80021F3C* fn_vt08(const Struct_80026CAC& h) {
        return new Struct_80209A88(h);
    }
};

class Struct_800C95C8 : public Struct_80021628 {
public:
    // 0x800C95C8
    Struct_80021F3C* fn_vt08(const Struct_80026CAC& h) {
        return new Struct_801B88D0(h);
    }
};

class Struct_800C9610 : public Struct_80021628 {
public:
    // 0x800C9610
    Struct_80021F3C* fn_vt08(const Struct_80026CAC& h) {
        return new Struct_801B8A2C(h);
    }
};

class Struct_800C9658 : public Struct_80021628 {
public:
    // 0x800C9658
    Struct_80021F3C* fn_vt08(const Struct_80026CAC& h) {
        return new Struct_801D1B5C(h);
    }
};

class Struct_800C96A0 : public Struct_80021628 {
public:
    // 0x800C96A0
    Struct_80021F3C* fn_vt08(const Struct_80026CAC& h) {
        return new Struct_801D1CF4(h);
    }
};

class Struct_800C96E8 : public Struct_80021628 {
public:
    // 0x800C96E8
    Struct_80021F3C* fn_vt08(const Struct_80026CAC& h) {
        return new Struct_8019D5F8(h);
    }
};

class Struct_800C9730 : public Struct_80021628 {
public:
    // 0x800C9730
    Struct_80021F3C* fn_vt08(const Struct_80026CAC& h) {
        return new Struct_8019D4A4(h);
    }
};

class Struct_800C9778 : public Struct_80021628 {
public:
    // 0x800C9778
    Struct_80021F3C* fn_vt08(const Struct_80026CAC& h) {
        return new Struct_8019D790(h);
    }
};

class Struct_800C97C0 : public Struct_80021628 {
public:
    // 0x800C97C0
    Struct_80021F3C* fn_vt08(const Struct_80026CAC& h) {
        return new Struct_80195774(h);
    }
};

class Struct_800C9808 : public Struct_80021628 {
public:
    // 0x800C9808
    Struct_80021F3C* fn_vt08(const Struct_80026CAC& h) {
        return new Struct_801958F8(h);
    }
};

class Struct_800C9850 : public Struct_80021628 {
public:
    // 0x800C9850
    Struct_80021F3C* fn_vt08(const Struct_80026CAC& h) {
        return new Struct_801B54B8(h);
    }
};

class Struct_800C9898 : public Struct_80021628 {
public:
    // 0x800C9898
    Struct_80021F3C* fn_vt08(const Struct_80026CAC& h) {
        return new Struct_8018D558(h);
    }
};

class Struct_800C98E0 : public Struct_80021628 {
public:
    // 0x800C98E0
    Struct_80021F3C* fn_vt08(const Struct_80026CAC& h) {
        return new Struct_801B2488(h);
    }
};

class Struct_800C9928 : public Struct_80021628 {
public:
    // 0x800C9928
    Struct_80021F3C* fn_vt08(const Struct_80026CAC& h) {
        return new Struct_80190D20(h);
    }
};

class Struct_800C9970 : public Struct_80021628 {
public:
    // 0x800C9970
    Struct_80021F3C* fn_vt08(const Struct_80026CAC& h) {
        return new Struct_801935E8(h);
    }
};

class Struct_800C99B8 : public Struct_80021628 {
public:
    // 0x800C99B8
    Struct_80021F3C* fn_vt08(const Struct_80026CAC& h) {
        return new Struct_8017B4CC(h);
    }
};

class Struct_800C9A00 : public Struct_80021628 {
public:
    // 0x800C9A00
    Struct_80021F3C* fn_vt08(const Struct_80026CAC& h) {
        return new Struct_8018C3A0(h);
    }
};

class Struct_800C9A48 : public Struct_80021628 {
public:
    // 0x800C9A48
    Struct_80021F3C* fn_vt08(const Struct_80026CAC& h) {
        return new Struct_8017BA64(h);
    }
};

class Struct_800C9A90 : public Struct_80021628 {
public:
    // 0x800C9A90
    Struct_80021F3C* fn_vt08(const Struct_80026CAC& h) {
        return new Struct_8017BBC0(h);
    }
};

class Struct_800C9AD8 : public Struct_80021628 {
public:
    // 0x800C9AD8
    Struct_80021F3C* fn_vt08(const Struct_80026CAC& h) {
        return new Struct_80175A30(h);
    }
};

class Struct_800C9B20 : public Struct_80021628 {
public:
    // 0x800C9B20
    Struct_80021F3C* fn_vt08(const Struct_80026CAC& h) {
        return new Struct_80161B84(h);
    }
};

class Struct_800C9B68 : public Struct_80021628 {
public:
    // 0x800C9B68
    Struct_80021F3C* fn_vt08(const Struct_80026CAC& h) {
        return new Struct_80161D1C(h);
    }
};

class Struct_800C9BB0 : public Struct_80021628 {
public:
    // 0x800C9BB0
    Struct_80021F3C* fn_vt08(const Struct_80026CAC& h) {
        return new Struct_80161E70(h);
    }
};

class Struct_800C9BF8 : public Struct_80021628 {
public:
    // 0x800C9BF8
    Struct_80021F3C* fn_vt08(const Struct_80026CAC& h) {
        return new Struct_8016CE00(h, 0);
    }
};

class Struct_800C9C44 : public Struct_80021628 {
public:
    // 0x800C9C44
    Struct_80021F3C* fn_vt08(const Struct_80026CAC& h) {
        return new Struct_8015CA78(h);
    }
};

class Struct_800C9C8C : public Struct_80021628 {
public:
    // 0x800C9C8C
    Struct_80021F3C* fn_vt08(const Struct_80026CAC& h) {
        return new Struct_8015053C(h);
    }
};

class Struct_800C9CD4 : public Struct_80021628 {
public:
    // 0x800C9CD4
    Struct_80021F3C* fn_vt08(const Struct_80026CAC& h) {
        return new Struct_8014DA88(h);
    }
};

class Struct_800C9D1C : public Struct_80021628 {
public:
    // 0x800C9D1C
    Struct_80021F3C* fn_vt08(const Struct_80026CAC& h) {
        return new Struct_8014DBDC(h);
    }
};

class Struct_800C9D64 : public Struct_80021628 {
public:
    // 0x800C9D64
    Struct_80021F3C* fn_vt08(const Struct_80026CAC& h) {
        return new Struct_8016B314(h);
    }
};

class Struct_800C9DAC : public Struct_80021628 {
public:
    // 0x800C9DAC
    Struct_80021F3C* fn_vt08(const Struct_80026CAC& h) {
        return new Struct_8015C41C(h, 0);
    }
};

class Struct_800C9DF8 : public Struct_80021628 {
public:
    // 0x800C9DF8
    Struct_80021F3C* fn_vt08(const Struct_80026CAC& h) {
        return new Struct_80125664(h);
    }
};

class Struct_800C9E40 : public Struct_80021628 {
public:
    // 0x800C9E40
    Struct_80021F3C* fn_vt08(const Struct_80026CAC& h) {
        return new Struct_80120C44(h);
    }
};

class Struct_800C9E88 : public Struct_80021628 {
public:
    // 0x800C9E88
    Struct_80021F3C* fn_vt08(const Struct_80026CAC& h) {
        return new Struct_8011B588(h);
    }
};

class Struct_800C9ED0 : public Struct_80021628 {
public:
    // 0x800C9ED0
    Struct_80021F3C* fn_vt08(const Struct_80026CAC& h) {
        return new Struct_800F4EB0(h);
    }
};

class Struct_800C9F18 : public Struct_80021628 {
public:
    // 0x800C9F18
    Struct_80021F3C* fn_vt08(const Struct_80026CAC& h) {
        return new Struct_800EEFB8(h);
    }
};

class Struct_800C9F60 : public Struct_80021628 {
public:
    // 0x800C9F60
    Struct_80021F3C* fn_vt08(const Struct_80026CAC& h) {
        return new Struct_80126AE0(h, 0);
    }
};

class Struct_800C9FAC : public Struct_80021628 {
public:
    // 0x800C9FAC
    Struct_80021F3C* fn_vt08(const Struct_80026CAC& h) {
        return new Struct_8011780C(h);
    }
};

class Struct_800C9FF4 : public Struct_80021628 {
public:
    // 0x800C9FF4
    Struct_80021F3C* fn_vt08(const Struct_80026CAC& h) {
        return new Struct_800F5B18(h);
    }
};

class Struct_800CA03C : public Struct_80021628 {
public:
    // 0x800CA03C
    Struct_80021F3C* fn_vt08(const Struct_80026CAC& h) {
        return new Struct_800FCFFC(h);
    }
};

class Struct_800CA084 : public Struct_80021628 {
public:
    // 0x800CA084
    Struct_80021F3C* fn_vt08(const Struct_80026CAC& h) {
        return new Struct_802B9E6C(h, 0);
    }
};

class Struct_800CA0D0 : public Struct_80021628 {
public:
    // 0x800CA0D0
    Struct_80021F3C* fn_vt08(const Struct_80026CAC& h) {
        return new Struct_800E39AC(h);
    }
};

class Struct_800CA118 : public Struct_80021628 {
public:
    // 0x800CA118
    Struct_80021F3C* fn_vt08(const Struct_80026CAC& h) {
        return new Struct_80104A9C(h);
    }
};

class Struct_800CA160 : public Struct_80021628 {
public:
    // 0x800CA160
    Struct_80021F3C* fn_vt08(const Struct_80026CAC& h) {
        return new Struct_80104C34(h);
    }
};

class Struct_800CA1A8 : public Struct_80021628 {
public:
    // 0x800CA1A8
    Struct_80021F3C* fn_vt08(const Struct_80026CAC& h) {
        return new Struct_80138BB8(h);
    }
};

class Struct_800CA1F0 : public Struct_80021628 {
public:
    // 0x800CA1F0
    Struct_80021F3C* fn_vt08(const Struct_80026CAC& h) {
        return new Struct_8012773C(h);
    }
};

class Struct_800CA238 : public Struct_80021628 {
public:
    // 0x800CA238
    Struct_80021F3C* fn_vt08(const Struct_80026CAC& h) {
        return new Struct_802765C8(h);
    }
};

class Struct_800CA280 : public Struct_80021628 {
public:
    // 0x800CA280
    Struct_80021F3C* fn_vt08(const Struct_80026CAC& h) {
        return new Struct_802B4030(h);
    }
};

class Struct_800CA2C8 : public Struct_80021628 {
public:
    // 0x800CA2C8
    Struct_80021F3C* fn_vt08(const Struct_80026CAC& h) {
        return new Struct_80276CE4(h);
    }
};

class Struct_800CA310 : public Struct_80021628 {
public:
    // 0x800CA310
    Struct_80021F3C* fn_vt08(const Struct_80026CAC& h) {
        return new Struct_802769A0(h);
    }
};

class Struct_800CA358 : public Struct_80021628 {
public:
    // 0x800CA358
    Struct_80021F3C* fn_vt08(const Struct_80026CAC& h) {
        return new Struct_80269F9C(h);
    }
};

class Struct_800CA3A0 : public Struct_80021628 {
public:
    // 0x800CA3A0
    Struct_80021F3C* fn_vt08(const Struct_80026CAC& h) {
        return new Struct_8026DA14(h);
    }
};

class Struct_800CA3E8 : public Struct_80021628 {
public:
    // 0x800CA3E8
    Struct_80021F3C* fn_vt08(const Struct_80026CAC& h) {
        return new Struct_8021ADE4(h);
    }
};

class Struct_800CA430 : public Struct_80021628 {
public:
    // 0x800CA430
    Struct_80021F3C* fn_vt08(const Struct_80026CAC& h) {
        return new Struct_8021AC88(h);
    }
};

class Struct_800CA478 : public Struct_80021628 {
public:
    // 0x800CA478
    Struct_80021F3C* fn_vt08(const Struct_80026CAC& h) {
        return new Struct_801DFD70(h);
    }
};

class Struct_800CA4C0 : public Struct_80021628 {
public:
    // 0x800CA4C0
    Struct_80021F3C* fn_vt08(const Struct_80026CAC& h) {
        return new Struct_801D8218(h);
    }
};

class Struct_800CA508 : public Struct_80021628 {
public:
    // 0x800CA508
    Struct_80021F3C* fn_vt08(const Struct_80026CAC& h) {
        return new Struct_801D7BC4(h);
    }
};

class Struct_800CA550 : public Struct_80021628 {
public:
    // 0x800CA550
    Struct_80021F3C* fn_vt08(const Struct_80026CAC& h) {
        return new Struct_801D7978(h);
    }
};

class Struct_800CA598 : public Struct_80021628 {
public:
    // 0x800CA598
    Struct_80021F3C* fn_vt08(const Struct_80026CAC& h) {
        return new Struct_8013A2E0(h);
    }
};

class Struct_800CA5E0 : public Struct_80021628 {
public:
    // 0x800CA5E0
    Struct_80021F3C* fn_vt08(const Struct_80026CAC& h) {
        return new Struct_8013A068(h);
    }
};

class Struct_800CA628 : public Struct_80021628 {
public:
    // 0x800CA628
    Struct_80021F3C* fn_vt08(const Struct_80026CAC& h) {
        return new Struct_80138D74(h);
    }
};

class Struct_800CA670 : public Struct_80021628 {
public:
    // 0x800CA670
    Struct_80021F3C* fn_vt08(const Struct_80026CAC& h) {
        return new Struct_8014A890(h);
    }
};

class Struct_800CA6B8 : public Struct_80021628 {
public:
    // 0x800CA6B8
    Struct_80021F3C* fn_vt08(const Struct_80026CAC& h) {
        return new Struct_802B78E8(h);
    }
};

class Struct_800CA700 : public Struct_80021628 {
public:
    // 0x800CA700
    Struct_80021F3C* fn_vt08(const Struct_80026CAC& h) {
        return new Struct_802B6858(h, 0);
    }
};

class Struct_800CA74C : public Struct_80021628 {
public:
    // 0x800CA74C
    Struct_80021F3C* fn_vt08(const Struct_80026CAC& h) {
        return new Struct_802B69A8(h);
    }
};

class Struct_800CA794 : public Struct_80021628 {
public:
    // 0x800CA794
    Struct_80021F3C* fn_vt08(const Struct_80026CAC& h) {
        return new Struct_800F5918(h, 0);
    }
};

class Struct_800CA7E0 : public Struct_80021628 {
public:
    // 0x800CA7E0
    Struct_80021F3C* fn_vt08(const Struct_80026CAC& h) {
        return new Struct_800E3840(h);
    }
};

class Struct_800CA828 : public Struct_80021628 {
public:
    // 0x800CA828
    Struct_80021F3C* fn_vt08(const Struct_80026CAC& h) {
        return new Struct_80127590(h, 0);
    }
};

class Struct_800CA874 : public Struct_80021628 {
public:
    // 0x800CA874
    Struct_80021F3C* fn_vt08(const Struct_80026CAC& h) {
        return new Struct_800DC068(h);
    }
};

class Struct_800CA8BC : public Struct_80021628 {
public:
    // 0x800CA8BC
    Struct_80021F3C* fn_vt08(const Struct_80026CAC& h) {
        return new Struct_800DF2A8(h);
    }
};

class Struct_800CA904 : public Struct_80021628 {
public:
    // 0x800CA904
    Struct_80021F3C* fn_vt08(const Struct_80026CAC& h) {
        return new Struct_800B854C(h);
    }
};

class Struct_800CA94C : public Struct_80021628 {
public:
    // 0x800CA94C
    Struct_80021F3C* fn_vt08(const Struct_80026CAC& h) {
        return new Struct_800B7D34(h);
    }
};

class Struct_800CA994 : public Struct_80021628 {
public:
    // 0x800CA994
    Struct_80021F3C* fn_vt08(const Struct_80026CAC& h) {
        return new Struct_800B962C(h, 0);
    }
};

class Struct_800CA9E0 : public Struct_80021628 {
public:
    // 0x800CA9E0
    Struct_80021F3C* fn_vt08(const Struct_80026CAC& h) {
        return new Struct_800BA4D4(h);
    }
};

class Struct_800CAA28 : public Struct_80021628 {
public:
    // 0x800CAA28
    Struct_80021F3C* fn_vt08(const Struct_80026CAC& h) {
        return new Struct_800B71D4(h);
    }
};

class Struct_800CAA70 : public Struct_80021628 {
public:
    // 0x800CAA70
    Struct_80021F3C* fn_vt08(const Struct_80026CAC& h) {
        return new Struct_800B81F8(h);
    }
};

class Struct_800CAAB8 : public Struct_80021628 {
public:
    // 0x800CAAB8
    Struct_80021F3C* fn_vt08(const Struct_80026CAC& h) {
        return new Struct_800B73C8(h, 0);
    }
};

#endif
