// Machine Meltdown: The repairing player's object (type 0x3F), which gets the part in
// unk_80120D98.cpp. The file name and the names in it are made up.
#include "game/minigames/chumbucket/machinemeltdown/unk_80125664.h"
#include "game/minigames/chumbucket/machinemeltdown/unk_80120D98.h"
#include "game/minigames/bonus/tetheredandweathered/unk_801257B8.h"
#include "engine/memory/unk_8009597C.h"

// 0x80125664
// The object of type 0x3F
Struct_80125664::Struct_80125664(const Struct_80026CAC& h) : Struct_800B73C8(h, 0) {
}

// 0x801256AC
Struct_80125664::~Struct_80125664() {
}

// 0x80125714
// Sets it up in world from data, and makes the player's part
bool Struct_80125664::fn_vt24(Struct_8005DF84* world, Struct_80022270* data) {
    Struct_800B608C::fn_vt24(world, data);
    unk34 = fn_80120E1C(this, data);
    return true;
}

// 0x80125760
bool Struct_80125664::fn_vt34() {
    return Struct_800B73C8::fn_vt34();
}

// 0x80125780
void Struct_80125664::fn_vt0C() {
    Struct_800B73C8::fn_vt0C();
}

// 0x80126020, 0x801261A0
template <class T>
Struct_80126020<T>::Struct_80126020(unsigned int buckets) {
    unk8 = buckets;
    unk0 = new Node*[buckets];
    for (int i = unk8; i-- != 0;) {
        unk0[i] = 0;
    }
    unk4 = 0;
}

// 0x80126090, 0x80126210
template <class T>
Struct_80126020<T>::~Struct_80126020() {
    fn_clear();
    delete[] unk0;
}

// 0x801267A4, 0x80126518
template <class T>
void Struct_80126020<T>::fn_clear() {
    for (int i = unk8; i-- != 0;) {
        Node* n = unk0[i];
        while (n != 0) {
            Node* next = n->unk8;
            n->~Node();
            fn_80095A24(n);
            n = next;
        }
        unk0[i] = 0;
    }
    unk4 = 0;
}
