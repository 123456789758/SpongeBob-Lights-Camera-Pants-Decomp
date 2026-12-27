// Tethered & Weathered: The part that moves the wind meter by how hard the tumbleweed manager's
// wind blows to either side. The file name and the names in it are made up.
#include "game/minigames/bonus/tetheredandweathered/unk_801257B8.h"
#include "game/minigames/bonus/tetheredandweathered/unk_8011154C.h"
#include "game/objects/unk_80126BF0.h"
#include "engine/objects/parts/unk_80042014.h"
#include "engine/memory/unk_8009597C.h"
#include "engine/world/unk_8005C3B0.h"
#include <new>

// The meter's part: a blend of three animations
inline Struct_80126838::Struct_80126838() {
    unk1A0 = 0.0f;
}

// 0x80126838
Struct_80126838::~Struct_80126838() {
}

// 0x801268A0
// Makes the meter's part for o from its data
Struct_80126838* fn_801268A0(Struct_80021F3C* o, Struct_80022270* data) {
    Struct_80126838* p = new (fn_800959F4(sizeof(Struct_80126838), 0)) Struct_80126838;
    p->fn_vt10(o);
    fn_80126E24(p, data);
    return p;
}

// 0x80126938
// Releases it
void Struct_80126838::fn_vt0C() {
    this->~Struct_80126838();
    fn_80095A24(this);
}

// 0x8012697C
// Steps it on by dt: works out how hard the manager's wind is blowing, gusts included (negative one
// way, positive the other), and blends the animations for it
void Struct_80126838::fn_vt2C(float dt) {
    Struct_80042090* model = Struct_80023F8C::unk4->unk38;
    if (model != 0) {
        // Only a model that blends its animations by weight can show it
        switch (model->fn_vt40()) {
        case 2: {
            Struct_8011154C* manager = static_cast<Struct_8011154C*>(Struct_80023F8C::unk4->unk50->fn_8005E4E0("MAN_manager")->unk34);
            float wind;
            if (manager->unk154 < 0.0f) {
                wind = -(manager->unk16C * manager->unk164 - manager->unk154);
            } else {
                wind = manager->unk16C * manager->unk164 + manager->unk154;
            }
            if (wind != unk1A0) {
                unk34.fn_8001CE00(Struct_80023F8C::unk4->unk30);
                float limit = 1.0f + manager->unk10;
                if (wind > 0.0f) {
                    if (wind >= limit) {
                        unk10C[0].unkC = -1.0f;
                    } else {
                        unk10C[0].unkC = limit - wind;
                    }
                    unk10C[1].unkC = wind;
                } else {
                    if (wind <= -limit) {
                        unk10C[0].unkC = -1.0f;
                    } else {
                        unk10C[0].unkC = limit + wind;
                    }
                    unk10C[2].unkC = -wind;
                }
                unk34.fn_8001CE54();
            }
            unk1A0 = wind;
            break;
        }
        }
    }
}
