// The file name is made up (the original's isn't known).
// The scripts' cookies: a number for each name (kept by a hash of the name), with the script type
// "cookie jar" (cookies.name, cookies["name"]) and the global "cookies". The names are made up.
#include "game/system/CookieJar.h"
#include "game/objects/IThink_Line.h"
#include "game/system/SBLevelModule.h"
#include "game/system/SBGameGroup.h"
#include "engine/objects/GameObject.h"
#include "engine/camera/CameraMode.h"
#include "engine/rendering/RenderSystem.h"
#include "engine/files/CodeModule.h"
#include "engine/macros.h"
#include "gmThread.h"
#include <new>
#include <stdlib.h>
#include <string.h>

// Ignores case
inline int HashCookieName(const char* a_name) {
    const unsigned char* cursor = (const unsigned char*)a_name;
    int hash = 0;
    for (; *cursor != 0; cursor++) {
        unsigned int character = *cursor;
        hash = (unsigned char)(character - (character & (character >> 1) & 0x20)) + hash * 0x83;
    }
    return hash;
}

// 0x800C5388
CookieJar& GetCookieJar() {
    static CookieJar jar;
    return jar;
}

int GM_COOKIEJAR;

// 0x800C53E0
CookieJar::CookieJar() {
    m_count = 0;
}

// 0x800C53EC
CookieJar::~CookieJar() {
}

// 0x800C5428
void CookieJar::ClearCookies() {
    m_count = 0;
}

// 0x800C5434
// False if there's no room for a new one
bool CookieJar::SetCookie(const char* a_name, int a_value) {
    int* cookieValue = GetCookie(a_name);
    if (cookieValue != 0) {
        *cookieValue = a_value;
        return true;
    }
    if (m_count < ARRAY_SIZE(m_cookies)) {
        Cookie* cookie = &m_cookies[m_count++];
        cookie->m_hash = HashCookieName(a_name);
        cookie->m_value = a_value;
        return true;
    }
    return false;
}

// 0x800C54F4
// NULL if there's none
int* CookieJar::GetCookie(const char* a_name) {
    int index = FindCookie(a_name);
    if (index >= 0) {
        return &m_cookies[index].m_value;
    }
    return 0;
}

// 0x800C553C
int CookieJar::FindCookie(const char* a_name) {
    int hash = HashCookieName(a_name);
    for (int i = 0; i < m_count; i++) {
        if (m_cookies[i].m_hash == hash) {
            return i;
        }
    }
    return -1;
}

// The last one takes its place
inline void CookieJar::Remove(const char* a_name) {
    int index = FindCookie(a_name);
    if (index >= 0) {
        m_cookies[index] = m_cookies[--m_count];
    }
}

// 0x800C55AC
// cookies.name and cookies["name"]; setting anything but a number takes the cookie out
static void CookieJarGetDot(gmThread* a_thread, gmVariable* a_operands) {
    CookieJar* jar = (CookieJar*)((gmUserObject*)GM_OBJECT(a_operands[0].m_value.m_ref))->m_user;
    const char* name = ((gmStringObject*)GM_OBJECT(a_operands[1].m_value.m_ref))->GetString();
    int* cookieValue = jar->GetCookie(name);
    if (cookieValue != 0) {
        a_operands[0].SetInt(*cookieValue);
        return;
    }
    a_operands[0].Nullify();
}

// 0x800C5670
static void CookieJarSetDot(gmThread* a_thread, gmVariable* a_operands) {
    CookieJar* jar = (CookieJar*)((gmUserObject*)GM_OBJECT(a_operands[0].m_value.m_ref))->m_user;
    const char* name = ((gmStringObject*)GM_OBJECT(a_operands[2].m_value.m_ref))->GetString();
    if (a_operands[1].m_type == GM_INT) {
        jar->SetCookie(name, a_operands[1].m_value.m_int);
    } else {
        jar->Remove(name);
    }
}

// 0x800C582C
static void CookieJarGetInd(gmThread* a_thread, gmVariable* a_operands) {
    CookieJar* jar = (CookieJar*)((gmUserObject*)GM_OBJECT(a_operands[0].m_value.m_ref))->m_user;
    a_operands[0].Nullify();
    if (a_operands[1].m_type == GM_STRING) {
        const char* name = ((gmStringObject*)GM_OBJECT(a_operands[1].m_value.m_ref))->GetString();
        int* cookieValue = jar->GetCookie(name);
        if (cookieValue != 0) {
            a_operands[0].SetInt(*cookieValue);
        }
    }
}

// 0x800C58F4
static void CookieJarSetInd(gmThread* a_thread, gmVariable* a_operands) {
    CookieJar* jar = (CookieJar*)((gmUserObject*)GM_OBJECT(a_operands[0].m_value.m_ref))->m_user;
    if (a_operands[1].m_type == GM_STRING) {
        const char* name = ((gmStringObject*)GM_OBJECT(a_operands[1].m_value.m_ref))->GetString();
        if (a_operands[2].m_type == GM_INT) {
            jar->SetCookie(name, a_operands[2].m_value.m_int);
        } else {
            jar->Remove(name);
        }
    }
}

// 0x800C5ABC
void BindCookieLib(gmMachine* a_machine) {
    GM_COOKIEJAR = a_machine->CreateUserType("cookie jar");
    a_machine->RegisterTypeOperator(GM_COOKIEJAR, O_GETDOT, 0, CookieJarGetDot);
    a_machine->RegisterTypeOperator(GM_COOKIEJAR, O_SETDOT, 0, CookieJarSetDot);
    a_machine->RegisterTypeOperator(GM_COOKIEJAR, O_GETIND, 0, CookieJarGetInd);
    a_machine->RegisterTypeOperator(GM_COOKIEJAR, O_SETIND, 0, CookieJarSetInd);
    gmUserObject* object = a_machine->AllocUserObject(&GetCookieJar(), GM_COOKIEJAR);
    gmVariable variable;
    variable.SetUser(object);
    a_machine->GetGlobals()->Set(a_machine, "cookies", variable);
}
