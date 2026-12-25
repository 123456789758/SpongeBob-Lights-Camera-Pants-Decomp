// The file name is made up (the original's isn't known).
// The engine's string: its characters live in a buffer shared (and counted) by the strings that copy
// each other, copied before one of them changes it. Building, assigning and adding strings, parts of
// them, trimming, finding and replacing characters, formatting, the file-name parts of a path, and
// handing out its buffer to be written. The names are made up.
// NON-MATCHING: 13 of 52 functions still differ slightly (registers numbered differently where
// strings are added or trimmed), and .rodata's literals sit one byte earlier than the target's (the
// target has an empty string first and a lone backslash last, which nothing here uses).
#include "engine/util/unk_8009A140.h"
#include "engine/sound/unk_8004C728.h"
#include "engine/memory/unk_8009597C.h"
#include <ctype.h>
#include <stdio.h>
#include <string.h>

extern "C" {
void fn_8009A140() {}

void fn_8009A144() {}
}

Struct_8009A2A8::Struct_8009A2A8(const Struct_8009A2A8& s) {
    unk0 = s.unk0;
    fn_header()->unk0++;
}

Struct_8009A2A8::Struct_8009A2A8(char c, int n) {
    fn_8009BC6C(n);
    if (n > 0) {
        memset(unk0, c, n);
    }
}

Struct_8009A2A8::Struct_8009A2A8(const char* s) {
    int n = s == 0 ? 0 : strlen(s);
    fn_8009BC6C(n);
    if (n > 0) {
        memcpy(unk0, s, n);
    }
}

Struct_8009A2A8::Struct_8009A2A8(const char* s, int n) {
    fn_8009BC6C(n);
    if (n > 0) {
        memcpy(unk0, s, n);
    }
}

Struct_8009A2A8::~Struct_8009A2A8() {
    fn_8009BCF0(0);
}

void Struct_8009A2A8::fn_8009A2FC() {
    if (fn_header()->unk4 != 0) {
        if (fn_header()->unk0 > 1) {
            fn_8009BCF0(0);
            unk0 = lbl_804E68E8;
            fn_header()->unk0++;
        } else {
            unk0[0] = '\0';
            fn_header()->unk4 = 0;
        }
    }
}

void Struct_8009A2A8::fn_8009A374(Struct_8004C728* out, char c, bool trim) const {
    out->fn_8004C8C4(0);
    int start = 0;
    int i = fn_8009B318(c);
    while (i >= 0) {
        Struct_8009A2A8 part(fn_8009AB68(start, i - start));
        if (trim) {
            part.fn_8009AEF0();
        }
        out->fn_add(part);
        start = i + 1;
        i = fn_8009B33C(c, start);
    }
    Struct_8009A2A8 part(fn_8009AB30(start));
    if (trim) {
        part.fn_8009AEF0();
    }
    out->fn_add(part);
}

Struct_8009A2A8& Struct_8009A2A8::operator=(const Struct_8009A2A8& s) {
    if (unk0 != s.unk0) {
        fn_8009BCF0(0);
        unk0 = s.unk0;
        fn_header()->unk0++;
    }
    return *this;
}

Struct_8009A2A8& Struct_8009A2A8::operator=(char c) {
    fn_8009BF3C(1);
    memcpy(unk0, &c, 1);
    return *this;
}

Struct_8009A2A8& Struct_8009A2A8::operator=(const char* s) {
    int n = s == 0 ? 0 : strlen(s);
    fn_8009BF3C(n);
    if (n > 0) {
        memcpy(unk0, s, n);
    }
    return *this;
}

// a's n characters followed by b's m
static inline void fn_concat(Struct_8009A2A8& r, const char* a, int n, const char* b, int m) {
    if (n + m > 0) {
        r.fn_8009BCF0(0);
        r.fn_8009BC6C(n + m);
        memcpy(r.unk0, a, n);
        memcpy(r.unk0 + n, b, m);
    }
}

Struct_8009A2A8 operator+(const Struct_8009A2A8& a, const Struct_8009A2A8& b) {
    // NON-MATCHING: register allocation
    Struct_8009A2A8 r;
    fn_concat(r, a.unk0, a.fn_size(), b.unk0, b.fn_size());
    return r;
}

Struct_8009A2A8 operator+(const Struct_8009A2A8& a, const char* b) {
    // NON-MATCHING: register allocation
    Struct_8009A2A8 r;
    int m = b == 0 ? 0 : strlen(b);
    fn_concat(r, a.unk0, a.fn_size(), b, m);
    return r;
}

Struct_8009A2A8 operator+(const char* a, const Struct_8009A2A8& b) {
    // NON-MATCHING: register moves; register allocation (1 more instruction than the original)
    Struct_8009A2A8 r;
    int m = b.fn_size();
    const char* s = b.unk0;
    int n = a == 0 ? 0 : strlen(a);
    fn_concat(r, a, n, s, m);
    return r;
}

Struct_8009A2A8& Struct_8009A2A8::operator+=(const Struct_8009A2A8& s) {
    // NON-MATCHING: instruction order; register allocation
    int n = s.fn_size();
    if (n != 0) {
        fn_append(s.unk0, n);
    }
    return *this;
}

Struct_8009A2A8& Struct_8009A2A8::operator+=(char c) {
    fn_append(&c, 1);
    return *this;
}

Struct_8009A2A8& Struct_8009A2A8::operator+=(const char* s) {
    // NON-MATCHING: register allocation
    int n = s == 0 ? 0 : strlen(s);
    if (n != 0) {
        fn_append(s, n);
    }
    return *this;
}

Struct_8009A2A8 Struct_8009A2A8::fn_8009AB30(int i) const {
    return fn_8009AB68(i, fn_size() - i);
}

Struct_8009A2A8 Struct_8009A2A8::fn_8009AB68(int i, int n) const {
    // NON-MATCHING: integer arithmetic; register allocation (1 fewer instruction than the original)
    int len = fn_size();
    if (i < 0) {
        i = 0;
    }
    if (n <= 0) {
        return Struct_8009A2A8();
    }
    if (i >= len) {
        return Struct_8009A2A8();
    }
    if (i + n > len) {
        n = len - i;
    }
    if (i == 0 && n == len) {
        return *this;
    }
    return Struct_8009A2A8(unk0 + i, n);
}

Struct_8009A2A8 Struct_8009A2A8::fn_8009AC64(int n) const {
    if (n <= 0) {
        return Struct_8009A2A8();
    }
    if (n >= fn_size()) {
        return *this;
    }
    return Struct_8009A2A8(unk0, n);
}

Struct_8009A2A8 Struct_8009A2A8::fn_8009AD08(int n) const {
    if (n <= 0) {
        return Struct_8009A2A8();
    }
    int len = fn_size();
    if (n >= len) {
        return *this;
    }
    return Struct_8009A2A8(unk0 + len - n, n);
}

Struct_8009A2A8 Struct_8009A2A8::fn_8009ADB4(int i) const {
    if (i <= 0) {
        return *this;
    }
    if (i >= fn_size()) {
        Struct_8009A2A8();
    }
    return Struct_8009A2A8(unk0 + i);
}

void Struct_8009A2A8::fn_8009AE88() {
    fn_8009BD3C();
    for (char* p = unk0; *p != '\0'; p++) {
        *p = _tolower(*p);
    }
}

void Struct_8009A2A8::fn_8009AEF0() {
    fn_8009AF24();
    fn_8009AFB8();
}

void Struct_8009A2A8::fn_8009AF24() {
    // NON-MATCHING: integer arithmetic; register allocation (1 more instruction than the original)
    int len = fn_header()->unk4;
    if (len != 0) {
        fn_8009BD3C();
        char* end = unk0 + len;
        while (--end >= unk0 && isspace(*end)) {
        }
        end++;
        if (end - unk0 < fn_header()->unk4) {
            *end = '\0';
            fn_header()->unk4 = end - unk0;
        }
    }
}

void Struct_8009A2A8::fn_8009AFB8() {
    // NON-MATCHING: branch layout (1 fewer instruction than the original)
    if (fn_header()->unk4 != 0 && isspace(unk0[0])) {
        fn_8009BD3C();
        char* p = unk0;
        while (isspace(*++p)) {
        }
        fn_header()->unk4 -= p - unk0;
        memmove(unk0, p, fn_header()->unk4 + 1);
    }
}

void Struct_8009A2A8::fn_8009B050(char c) {
    // NON-MATCHING: branch layout (1 fewer instruction than the original)
    if (fn_header()->unk4 != 0 && c == unk0[0]) {
        fn_8009BD3C();
        char* p = unk0;
        while (c == *++p) {
        }
        fn_header()->unk4 -= p - unk0;
        memmove(unk0, p, fn_header()->unk4 + 1);
    }
}

void Struct_8009A2A8::fn_8009B0E4(const char* chars) {
    // NON-MATCHING: branch layout (1 fewer instruction than the original)
    int n = chars == 0 ? 0 : strlen(chars);
    if (n != 0 && fn_header()->unk4 != 0 && strchr(chars, (unsigned char)unk0[0]) != 0) {
        fn_8009BD3C();
        char* p = unk0;
        while (*p != '\0' && strchr(chars, (unsigned char)*++p) != 0) {
        }
        fn_header()->unk4 -= p - unk0;
        memmove(unk0, p, fn_header()->unk4 + 1);
    }
}

int Struct_8009A2A8::fn_8009B1B8(char from, char to) {
    if (from == to || unk0[0] == '\0') {
        return 0;
    }
    fn_8009BD3C();
    char* p = unk0;
    int n = 0;
    do {
        if (*p == from) {
            *p = to;
            n++;
        }
        p++;
    } while (*p != '\0');
    return n;
}

int Struct_8009A2A8::fn_8009B250(int i, int count) {
    if (i < 0) {
        i = 0;
    }
    if (count < 0 || i + count > fn_header()->unk4) {
        count = fn_header()->unk4 - i;
    }
    if (count > 0 && i < fn_header()->unk4) {
        fn_8009BD3C();
        char* p = unk0 + i;
        memmove(p, p + count, fn_header()->unk4 - (i + count) + 1);
        fn_header()->unk4 -= count;
    }
    return fn_header()->unk4;
}

int Struct_8009A2A8::fn_8009B318(char c) const {
    return fn_8009B33C(c, 0);
}

int Struct_8009A2A8::fn_8009B33C(char c, int start) const {
    if (start >= fn_size()) {
        return -1;
    }
    const char* p = strchr(unk0 + start, c);
    return p == 0 ? -1 : p - unk0;
}

int Struct_8009A2A8::fn_8009B3A0(const char* chars, int start) const {
    if (start < 0 || start >= fn_size()) {
        return -1;
    }
    const char* p = strpbrk(unk0 + start, chars);
    return p == 0 ? -1 : p - unk0;
}

int Struct_8009A2A8::fn_8009B408(const char* s) const {
    return fn_8009B42C(s, 0);
}

int Struct_8009A2A8::fn_8009B42C(const char* s, int start) const {
    int n = s == 0 ? 0 : strlen(s);
    if (n == 0 || n > fn_size()) {
        return -1;
    }
    if (start > fn_size() - n) {
        return -1;
    }
    const char* p = strstr(unk0 + start, s);
    return p == 0 ? -1 : p - unk0;
}

void Struct_8009A2A8::fn_8009B4D8(const char* format, ...) {
    va_list args;
    va_start(args, format);
    fn_8009B564(format, args);
}

// What fn_8009B564 formats into
static char lbl_804BFF60[0x1000];

void Struct_8009A2A8::fn_8009B564(const char* format, va_list args) {
    vsnprintf(lbl_804BFF60, sizeof(lbl_804BFF60), format, args);
    int n = strlen(lbl_804BFF60);
    fn_8009BF3C(n);
    memcpy(unk0, lbl_804BFF60, n);
}

void Struct_8009A2A8::fn_8009B5E0(bool lower) {
    fn_8009BD3C();
    if (unk0[0] != '\0') {
        fn_8009BD3C();
        char* p = unk0;
        do {
            if (*p == '/') {
                *p = '\\';
            }
            p++;
        } while (*p != '\0');
    }
    if (lower) {
        fn_8009AE88();
    }
}

Struct_8009A2A8 Struct_8009A2A8::fn_8009B6A0() const {
    // NON-MATCHING: register moves, integer arithmetic; register allocation (1 more instruction than the original)
    Struct_8009A2A8 path(*this);
    int len = path.fn_header()->unk4;
    if (len != 0) {
        path.fn_8009BD3C();
        char* end = path.unk0 + len;
        while (--end >= path.unk0 && strchr("/\\", (unsigned char)*end) != 0) {
        }
        end++;
        if (end - path.unk0 < path.fn_header()->unk4) {
            *end = '\0';
            path.fn_header()->unk4 = end - path.unk0;
        }
    }
    char* p = path.unk0 + path.fn_header()->unk4 - 1;
    while (p >= path.unk0 && strchr("/\\", (unsigned char)*p) == 0) {
        p--;
    }
    int i = p < path.unk0 ? -1 : p - path.unk0;
    if (i >= 0) {
        return path.fn_8009ADB4(i + 1);
    }
    return path;
}

Struct_8009A2A8 Struct_8009A2A8::fn_8009B800() const {
    Struct_8009A2A8 name(fn_8009B6A0());
    name.fn_8009B90C(0);
    return name;
}

Struct_8009A2A8 Struct_8009A2A8::fn_8009B880() const {
    const char* dot = strrchr(unk0, '.');
    int i = dot == 0 ? -1 : dot - unk0;
    if (i >= 0) {
        return fn_8009ADB4(i + 1);
    }
    return Struct_8009A2A8();
}

void Struct_8009A2A8::fn_8009B90C(const char* ext) {
    // NON-MATCHING: register moves, comparisons, the original makes a call that ours inlines, branch layout; register allocation (4 fewer instructions than the original)
    const char* dot = strrchr(unk0, '.');
    int i = dot == 0 ? -1 : dot - unk0;
    if (i >= 0) {
        *this = fn_8009AC64(i);
    }
    if (ext != 0) {
        while (*ext == '.') {
            ext++;
        }
        int n = strlen(ext);
        if (n != 0) {
            fn_append(".", 1);
            fn_append(ext, n);
        }
    }
}

char* Struct_8009A2A8::fn_8009BB1C(int n) {
    if (n <= 0) {
        return 0;
    }
    if (fn_header()->unk0 < 0) {
        return 0;
    }
    fn_8009BE20(n);
    fn_header()->unk0 = -1;
    return unk0;
}

char* Struct_8009A2A8::fn_8009BB80(int n) {
    // NON-MATCHING: branch layout (1 fewer instruction than the original)
    if (fn_header()->unk0 < 0) {
        return 0;
    }
    if (n <= 0) {
        return 0;
    }
    if (fn_header()->unk0 >= 0) {
        fn_8009BE20(n);
        fn_header()->unk0 = -1;
    }
    fn_header()->unk4 = n;
    unk0[n] = '\0';
    return unk0;
}

void Struct_8009A2A8::fn_8009BC10(int n) {
    if (n == -1) {
        n = strlen(unk0);
    }
    fn_header()->unk4 = n;
    unk0[n] = '\0';
    fn_header()->unk0 = 1;
}

void Struct_8009A2A8::fn_8009BC6C(int n) {
    if (n == 0) {
        unk0 = lbl_804E68E8;
        fn_header()->unk0++;
    } else {
        Header* h = (Header*)fn_800959F4(n + sizeof(Header) + 1, 0);
        h->unk8 = n;
        h->unk0 = 1;
        ((char*)(h + 1))[n] = '\0';
        h->unk4 = n;
        unk0 = (char*)(h + 1);
    }
}

void Struct_8009A2A8::fn_8009BCF0(Header* h) {
    if (h == 0) {
        h = fn_header();
    }
    h->unk0--;
    if (h->unk0 <= 0) {
        fn_80095A24(h);
    }
}

void Struct_8009A2A8::fn_8009BD3C() {
    Header* h = fn_header();
    if (h->unk0 > 1) {
        fn_8009BC6C(h->unk4);
        memcpy(unk0, h + 1, h->unk4);
        fn_8009BCF0(h);
    }
}

void Struct_8009A2A8::fn_8009BE20(int n) {
    Header* h = fn_header();
    if (n < h->unk4) {
        n = h->unk4;
    }
    if (h->unk0 > 1 || n > h->unk8) {
        fn_8009BC6C(n);
        memcpy(unk0, h + 1, h->unk4);
        unk0[h->unk4] = '\0';
        fn_header()->unk4 = h->unk4;
        fn_8009BCF0(h);
    }
}

void Struct_8009A2A8::fn_8009BF3C(int n) {
    if (n == 0) {
        fn_8009A2FC();
    } else if (fn_header()->unk0 > 1 || n > fn_header()->unk8) {
        fn_8009BCF0(0);
        fn_8009BC6C(n);
    } else {
        fn_header()->unk4 = n;
        unk0[n] = '\0';
    }
}

// The empty strings' buffer: its header (shared by them all, so never freed) and its character
static int lbl_80395E80[4] = {1, 0, 0, 0};
static Struct_8009A2A8::Header* lbl_804E5698 = (Struct_8009A2A8::Header*)lbl_80395E80;

char* Struct_8009A2A8::lbl_804E68E8 = (char*)(lbl_804E5698 + 1);
