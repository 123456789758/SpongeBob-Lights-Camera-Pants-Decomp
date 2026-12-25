// The file name is made up (the original's isn't known).
// The mesh in world space (kind 2): a collidable that tests against collision mesh data as it is
// (unk_80009DAC.h). The names are made up.
// NON-MATCHING: all 12 functions match.
#include "engine/physics/unk_80009DAC.h"
#include "engine/physics/unk_8000C478.h"
#include "engine/physics/unk_8000B700.h"

Struct_8000B700::Struct_8000B700() {
    unk48 = 2;
    unkA0 = 0;
}

Struct_8000B700::~Struct_8000B700() {
    if (unkA0 != 0) {
        unkA0->fn_8000C524();
    }
}

bool Struct_8000B700::fn_8000B7C0(Struct_8000C478* data) {
    if (unk4C == 0) {
        if (unkA0 != 0) {
            unkA0->fn_8000C524();
        }
        unkA0 = data;
        if (unkA0 != 0) {
            unkA0->fn_8000C514();
            unk30 = unkA0->unk18;
            unk3C = unkA0->unk24;
        }
        return true;
    }
    return false;
}

bool Struct_8000B700::fn_8000A59C(const Struct_80007C74* p0, const Struct_80007C74* p1,
                                  void* out) {
    return unkA0->fn_8000CB28(p0, p1, out);
}

bool Struct_8000B700::fn_8000A5A4(float* point, void* out, float radius) {
    return unkA0->fn_8000CBEC(point, out, radius);
}

bool Struct_8000B700::fn_8000A5AC(const Struct_80007C74* center, const Struct_80007C74* extent,
                                  void* out) {
    return unkA0->fn_8000CCC4(center, extent, out);
}

bool Struct_8000B700::fn_8000A5BC(const Struct_80007C74* p0, const Struct_80007C74* p1,
                                  Struct_8000A870* hit) {
    hit->unk24 = this;
    return unkA0->fn_8000CF94(p0, p1, hit);
}

bool Struct_8000B700::fn_8000A5C4(const Struct_80007C74* p0, const Struct_80007C74* p1,
                                  Struct_8000A870* hit, float radius) {
    hit->unk24 = this;
    return unkA0->fn_8000D068(p0, p1, hit, radius);
}

bool Struct_8000B700::fn_8000A5CC(const Struct_80007C74* p0, const Struct_80007C74* p1,
                                  const Struct_80007C74* extent, Struct_8000A870* hit) {
    hit->unk24 = this;
    return unkA0->fn_8000D644(p0, p1, extent, hit);
}

bool Struct_8000B700::fn_8000A5D4(int i, Struct_8000DBA0* poly) const {
    return unkA0->fn_8000DBA0(i, poly);
}

void Struct_8000B700::fn_8000A5DC(void*) {}

bool Struct_8000B700::fn_80009F0C(const Struct_80007C74*) {
    return false;
}
