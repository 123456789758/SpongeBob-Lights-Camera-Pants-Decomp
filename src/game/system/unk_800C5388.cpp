// The file name is made up (the original's isn't known).
// The cookies the scripts keep: a number for each name, kept by a hash of the name, with the
// scripts' type for them (cookies.name, cookies["name"]) and the global "cookies". The names are
// made up.
// NON-MATCHING: 5 functions
#include "game/system/unk_800C5388.h"
#include "game/objects/unk_800B768C.h"
#include "game/system/unk_800D1A88.h"
#include "game/system/unk_800FD4DC.h"
#include "engine/system/unk_80020014.h"
#include "engine/objects/unk_80021BB0.h"
#include "engine/camera/unk_8004CF80.h"
#include "engine/rendering/unk_80062F18.h"
#include "engine/files/unk_80097604.h"
#include "gmThread.h"
#include <new>
#include <stdlib.h>
#include <string.h>

// The scripts' type for the cookies
int lbl_804E699C;

// The hash of a cookie's name
inline int fn_cookieHash(const char* name) {
    int h = 0;
    for (const unsigned char* s = (const unsigned char*)name; *s != 0; s++) {
        unsigned int c = *s;
        h = (unsigned char)(c - (c & (c >> 1) & 0x20)) + h * 0x83;
    }
    return h;
}

// 0x800C5388
// The cookies
Struct_800C53E0& fn_800C5388() {
    static Struct_800C53E0 jar;
    return jar;
}

// 0x800C53E0
Struct_800C53E0::Struct_800C53E0() {
    unk400 = 0;
}

// 0x800C53EC
Struct_800C53E0::~Struct_800C53E0() {
}

// 0x800C5428
void Struct_800C53E0::fn_800C5428() {
    unk400 = 0;
}

// 0x800C5434
// Gives the cookie its number (making it if there isn't one; false if there's no room)
bool Struct_800C53E0::fn_800C5434(const char* name, int value) {
    // NON-MATCHING: first draft
    int* p = fn_800C54F4(name);
    if (p != 0) {
        *p = value;
        return true;
    }
    if (unk400 < 0x80) {
        Entry* e = &unk0[unk400++];
        e->unk0 = fn_cookieHash(name);
        e->unk4 = value;
        return true;
    }
    return false;
}

// 0x800C54F4
// The cookie's number (0 if there isn't one)
int* Struct_800C53E0::fn_800C54F4(const char* name) {
    int i = fn_800C553C(name);
    if (i >= 0) {
        return &unk0[i].unk4;
    }
    return 0;
}

// 0x800C553C
// Where the cookie is (-1 if it isn't)
int Struct_800C53E0::fn_800C553C(const char* name) {
    int h = fn_cookieHash(name);
    for (int i = 0; i < unk400; i++) {
        if (unk0[i].unk0 == h) {
            return i;
        }
    }
    return -1;
}

// Takes the cookie out: the last one goes in its place
inline void Struct_800C53E0::fn_remove(const char* name) {
    int i = fn_800C553C(name);
    if (i >= 0) {
        unk0[i] = unk0[--unk400];
    }
}

// 0x800C55AC
// The scripts' operators for the cookies: cookies.name, cookies.name = number, cookies["name"],
// cookies["name"] = number (setting it to anything else takes the cookie out)
static void fn_800C55AC(gmThread* a_thread, gmVariable* a_operands) {
    Struct_800C53E0* jar = (Struct_800C53E0*)((gmUserObject*)GM_OBJECT(a_operands[0].m_value.m_ref))->m_user;
    const char* name = ((gmStringObject*)GM_OBJECT(a_operands[1].m_value.m_ref))->GetString();
    int* p = jar->fn_800C54F4(name);
    if (p != 0) {
        a_operands[0].SetInt(*p);
        return;
    }
    a_operands[0].Nullify();
}

// 0x800C5670
static void fn_800C5670(gmThread* a_thread, gmVariable* a_operands) {
    // NON-MATCHING: first draft
    Struct_800C53E0* jar = (Struct_800C53E0*)((gmUserObject*)GM_OBJECT(a_operands[0].m_value.m_ref))->m_user;
    const char* name = ((gmStringObject*)GM_OBJECT(a_operands[2].m_value.m_ref))->GetString();
    if (a_operands[1].m_type == GM_INT) {
        jar->fn_800C5434(name, a_operands[1].m_value.m_int);
    } else {
        jar->fn_remove(name);
    }
}

// 0x800C582C
static void fn_800C582C(gmThread* a_thread, gmVariable* a_operands) {
    // NON-MATCHING: first draft
    Struct_800C53E0* jar = (Struct_800C53E0*)((gmUserObject*)GM_OBJECT(a_operands[0].m_value.m_ref))->m_user;
    a_operands[0].Nullify();
    if (a_operands[1].m_type == GM_STRING) {
        const char* name = ((gmStringObject*)GM_OBJECT(a_operands[1].m_value.m_ref))->GetString();
        int* p = jar->fn_800C54F4(name);
        if (p != 0) {
            a_operands[0].SetInt(*p);
        }
    }
}

// 0x800C58F4
static void fn_800C58F4(gmThread* a_thread, gmVariable* a_operands) {
    // NON-MATCHING: first draft
    Struct_800C53E0* jar = (Struct_800C53E0*)((gmUserObject*)GM_OBJECT(a_operands[0].m_value.m_ref))->m_user;
    if (a_operands[1].m_type == GM_STRING) {
        const char* name = ((gmStringObject*)GM_OBJECT(a_operands[1].m_value.m_ref))->GetString();
        if (a_operands[2].m_type == GM_INT) {
            jar->fn_800C5434(name, a_operands[2].m_value.m_int);
        } else {
            jar->fn_remove(name);
        }
    }
}

// 0x800C5ABC
// Makes the scripts' type for the cookies and the global "cookies" for it
void fn_800C5ABC(gmMachine* a_machine) {
    // NON-MATCHING: first draft
    lbl_804E699C = a_machine->CreateUserType("cookie jar");
    a_machine->RegisterTypeOperator(lbl_804E699C, O_GETDOT, 0, fn_800C55AC);
    a_machine->RegisterTypeOperator(lbl_804E699C, O_SETDOT, 0, fn_800C5670);
    a_machine->RegisterTypeOperator(lbl_804E699C, O_GETIND, 0, fn_800C582C);
    a_machine->RegisterTypeOperator(lbl_804E699C, O_SETIND, 0, fn_800C58F4);
    gmVariable v;
    v.SetUser(a_machine->AllocUserObject(&fn_800C5388(), lbl_804E699C));
    a_machine->GetGlobals()->Set(a_machine, "cookies", v);
}
