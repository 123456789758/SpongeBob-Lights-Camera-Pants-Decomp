// The file name is made up (the original's isn't known).
// An XML reader: it takes the text a piece at a time, follows it with a state machine and calls
// back for each start tag, end tag and run of text. The names are made up.
#include "engine/files/unk_8009D3C0.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// A growable run of bytes
struct Struct_8009D594_Bytes {
    /* 0x00 */ char* unk0;
    /* 0x04 */ unsigned int unk4;
    /* 0x08 */ unsigned int unk8;

    void fn_push(int c) {
        if (unk4 >= unk8) {
            unsigned int room = unk8 >= 0x40 ? unk8 * 2 : 0x40;
            char* p = (char*)malloc(room);
            memcpy(p, unk0, unk4);
            if (unk0 != 0) {
                free(unk0);
            }
            unk0 = p;
            unk8 = room;
        }
        unk0[unk4++] = c;
    }
    void fn_free() {
        if (unk0 != 0) {
            free(unk0);
        }
        memset(this, 0, sizeof(*this));
    }
};

// An attribute: its name and its value
struct Struct_8009D594_Attribute {
    /* 0x00 */ Struct_8009D594_Bytes unk0;
    /* 0x0C */ Struct_8009D594_Bytes unkC;

    // Empties the name and the value
    void fn_clear() {
        unk0.unk4 = 0;
        unkC.unk4 = 0;
    }
    void fn_free() {
        unk0.fn_free();
        unkC.fn_free();
    }
};

// The reader's state
struct Struct_8009D594 {
    // The reader it belongs to
    /* 0x00 */ Struct_8009D3C0* unk0;
    // The open tags (a hash of each one's name), last in is at the end
    /* 0x04 */ unsigned int* unk4;
    /* 0x08 */ unsigned int unk8;
    /* 0x0C */ unsigned int unkC;
    // The text it is reading, and where it is in it
    /* 0x10 */ const char* unk10;
    /* 0x14 */ unsigned int unk14;
    /* 0x18 */ unsigned int unk18;
    // Where it is in the document (line, column) and which state it is in
    /* 0x1C */ unsigned int unk1C;
    /* 0x20 */ unsigned int unk20;
    /* 0x24 */ int unk24;
    // The text between tags, and the tag name
    /* 0x28 */ Struct_8009D594_Bytes unk28;
    /* 0x34 */ Struct_8009D594_Bytes unk34;
    // Set once the first tag has been closed
    /* 0x40 */ int unk40;
    // The attributes (and their names and values, as an array for the callback), how many and how
    // many there is room for
    /* 0x44 */ Struct_8009D594_Attribute* unk44;
    /* 0x48 */ const char** unk48;
    /* 0x4C */ unsigned int unk4C;
    /* 0x50 */ unsigned int unk50;
    // The message for an error
    /* 0x54 */ char unk54[0x80];

    // Opens a tag
    // Reads the next character into c (1 if there is none)
    int fn_next(unsigned int& c) {
        if (unk14 >= unk18) {
            return 1;
        }
        c = unk10[unk14++];
        if (c == 10) {
            unk1C++;
            unk20 = 0;
        } else {
            unk20++;
        }
        return 0;
    }
    void fn_pushTag() {
        if (unk8 >= unkC) {
            unsigned int room = unkC + 16;
            unsigned int* p = (unsigned int*)malloc(room * sizeof(unsigned int));
            memcpy(p, unk4, unk8 * sizeof(unsigned int));
            if (unk4 != 0) {
                free(unk4);
            }
            unk4 = p;
            unkC = room;
        }
        unk8++;
    }
    unsigned int* fn_topTag() {
        if (unk8 != 0) {
            return &unk4[unk8 - 1];
        }
        return 0;
    }
    // Takes the last open tag off
    unsigned int* fn_popTag() {
        if (unk8 > 1) {
            return &unk4[--unk8];
        }
        if (unk8 != 0) {
            unk40 = 1;
            return &unk4[--unk8];
        }
        return 0;
    }
    // Frees everything it holds, and itself
    void fn_destroy() {
        if (unk4 != 0) {
            free(unk4);
        }
        unk28.fn_free();
        unk34.fn_free();
        for (unsigned int i = 0; i < unk50; i++) {
            unk44[i].fn_free();
        }
        if (unk44 != 0) {
            free(unk44);
        }
        if (unk48 != 0) {
            free(unk48);
        }
        free(this);
    }
    Struct_8009D594_Attribute* fn_topAttribute() {
        return unk4C != 0 ? &unk44[unk4C - 1] : 0;
    }
    // Starts a new attribute
    Struct_8009D594_Attribute* fn_newAttribute() {
        if (unk4C >= unk50) {
            unsigned int room = unk50 + 8;
            Struct_8009D594_Attribute* p = (Struct_8009D594_Attribute*)malloc(room * sizeof(Struct_8009D594_Attribute));
            memcpy(p, unk44, unk4C * sizeof(Struct_8009D594_Attribute));
            for (unsigned int i = unk4C; i < room; i++) {
                memset(&p[i].unk0, 0, sizeof(p[i].unk0));
                memset(&p[i].unkC, 0, sizeof(p[i].unkC));
            }
            if (unk44 != 0) {
                free(unk44);
            }
            unk44 = p;
            unk50 = room;
            if (unk48 != 0) {
                free(unk48);
            }
            unk48 = (const char**)malloc((room * 2 + 1) * sizeof(char*));
        }
        unk44[unk4C].fn_clear();
        return &unk44[unk4C++];
    }
};

// The characters in a name, and white space
#define IS_SPACE(c) ((c) == ' ' || (c) == '\r' || (unsigned char)((c) - 9) <= 1)
#define IS_NAME_START(c) (((c) >= 'a' && (c) <= 'z') || ((c) >= 'A' && (c) <= 'Z') || (c) == '_' || (c) == ':')
#define IS_NAME_CHAR(c) (((c) >= 'a' && (c) <= 'z') || ((c) >= 'A' && (c) <= 'Z') || ((c) >= '0' && (c) <= '9') || (c) == '_' || (c) == '-' || (c) == ':' || (c) == '.')

// A name's hash (case does not matter)
static inline unsigned int fn_hash(const char* s) {
    const unsigned char* p = (const unsigned char*)s;
    unsigned int h = 0;
    for (; *p != 0; p++) {
        unsigned int c = *p;
        h = (unsigned char)(c - (c & (c >> 1) & 0x20)) + h * 0x83;
    }
    return h;
}

// 0x8009D3C0
Struct_8009D3C0* fn_8009D3C0() {
    Struct_8009D3C0* reader = (Struct_8009D3C0*)malloc(sizeof(Struct_8009D3C0));
    Struct_8009D594* s = (Struct_8009D594*)malloc(sizeof(Struct_8009D594));
    memset(s, 0, sizeof(*s));
    memset(&s->unk28, 0, sizeof(s->unk28));
    memset(&s->unk34, 0, sizeof(s->unk34));
    s->unk1C = 1;
    s->unk20 = 0;
    s->unk24 = 0;
    s->unk48 = (const char**)malloc(sizeof(char*));
    s->unk4C = 0;
    memset(reader, 0, sizeof(*reader));
    s->unk0 = reader;
    reader->unk10 = s;
    return reader;
}

// 0x8009D478
void fn_8009D478(Struct_8009D3C0* reader) {
    Struct_8009D594* s = reader->unk10;
    if (s != 0) {
        s->fn_destroy();
    }
    free(reader);
}

// Whether there is nothing but white space
static inline int fn_isBlank(const char* p) {
    int blank = 1;
    for (; *p != 0; p++) {
        if (!IS_SPACE(*p)) {
            blank = 0;
            break;
        }
    }
    return blank;
}

// A start tag's name is read: its hash is kept with the open tag
static inline void fn_endName(Struct_8009D594* s) {
    s->unk34.fn_push(0);
    *s->fn_topTag() = fn_hash(s->unk34.unk0);
    s->unk24 = 5;
}

// Calls back for a start tag
static inline void fn_startTag(Struct_8009D594* s) {
    if (s->unk0->unk0 != 0) {
        unsigned int i = 0;
        unsigned int n = 0;
        for (; i < s->unk4C; i++) {
            s->unk48[n++] = s->unk44[i].unk0.unk0;
            s->unk48[n++] = s->unk44[i].unkC.unk0;
        }
        s->unk48[n] = 0;
        s->unk0->unk0(s->unk0->unkC, s->unk34.unk0, s->unk48);
    }
}

// Where to go after a tag is closed: the text after it, or the end of the document
static inline void fn_afterTag(Struct_8009D594* s, unsigned int* top) {
    if (top != 0) {
        s->unk28.unk4 = 0;
        s->unk24 = 0xB;
    } else {
        s->unk24 = 0;
    }
}

// 0x8009D594
int fn_8009D594(Struct_8009D3C0* reader, const char* text, unsigned int size, int last) {
    Struct_8009D594* s = reader->unk10;
    Struct_8009D594_Attribute* attr = s->fn_topAttribute();
    unsigned int c;
    int next = true;
    s->unk10 = text;
    s->unk18 = size;
    s->unk14 = 0;
    while (s->unk24 != 0x17) {
        if (next) {
            if (s->fn_next(c)) {
                if (last) {
                    if (s->unk40 != 0) {
                        return 0;
                    }
                    sprintf(s->unk54, "expecting '<' line %d, col %d", s->unk1C, s->unk20);
                    return 2;
                }
                return 1;
            }
        }
        next = true;
        switch (s->unk24) {
        case 0:
            if (c == '<') {
                s->unk24 = 3;
            } else if (c == 0xEF && s->unk1C == 1 && s->unk20 == 1) {
                s->unk24 = 1;
            } else if (!IS_SPACE(c)) {
                sprintf(s->unk54, "expecting '<' line %d, col %d", s->unk1C, s->unk20);
                return 2;
            }
            break;
        case 1:
            if (c != 0xBB) {
                sprintf(s->unk54, "bad utf8 header");
                return 2;
            }
            s->unk24 = 2;
            break;
        case 2:
            if (c != 0xBF) {
                sprintf(s->unk54, "bad utf8 header");
                return 2;
            }
            s->unk24 = 0;
            break;
        case 3:
            s->unk34.unk4 = 0;
            s->unk4C = 0;
            if (IS_NAME_START(c)) {
                s->fn_pushTag();
                s->unk34.fn_push(c);
                s->unk24 = 4;
            } else if (c == '?') {
                if (s->fn_topTag() != 0) {
                    sprintf(s->unk54, "unexpected '?' line %d, col %d", s->unk1C, s->unk20);
                    return 2;
                }
                s->unk24 = 0x15;
            } else if (c == '!') {
                s->unk24 = 0x10;
            } else {
                sprintf(s->unk54, "invalid name start '%c' line %d, col %d", c, s->unk1C, s->unk20);
                return 2;
            }
            break;
        case 4:
            if (IS_NAME_CHAR(c)) {
                s->unk34.fn_push(c);
            } else if (c == ' ' || c == '\r' || c == '\n' || c == '\t') {
                fn_endName(s);
            } else if (c == '/' || c == '>') {
                next = false;
                fn_endName(s);
            } else {
                sprintf(s->unk54, "unexpected character '%c' line %d, col %d", c, s->unk1C, s->unk20);
                return 2;
            }
            break;
        case 5:
            if (c == '>') {
                fn_startTag(s);
                s->unk28.unk4 = 0;
                s->unk24 = 0xB;
            } else if (c == '/') {
                s->unk24 = 6;
            } else if (IS_NAME_START(c)) {
                attr = s->fn_newAttribute();
                attr->unk0.fn_push(c);
                s->unk24 = 7;
            } else if (!IS_SPACE(c)) {
                sprintf(s->unk54, "unexpected character '%c' line %d, col %d", c, s->unk1C, s->unk20);
                return 2;
            }
            break;
        case 6:
            if (c == '>') {
                fn_startTag(s);
                if (s->unk0->unk4 != 0) {
                    s->unk0->unk4(s->unk0->unkC, s->unk34.unk0);
                }
                fn_afterTag(s, s->fn_popTag());
            } else {
                sprintf(s->unk54, "expecting '>' line %d, col %d", s->unk1C, s->unk20);
                return 2;
            }
            break;
        case 0xB:
            if (c == '<') {
                s->unk28.fn_push(0);
                if (s->unk0->unk8 != 0) {
                    if (!fn_isBlank(s->unk28.unk0)) {
                        s->unk0->unk8(s->unk0->unkC, s->unk28.unk0, s->unk28.unk4 - 1);
                    }
                }
                s->unk24 = 0xC;
            } else {
                s->unk28.fn_push(c);
            }
            break;
        case 0xC:
            if (c == '/') {
                s->unk24 = 0xD;
            } else {
                next = false;
                s->unk24 = 3;
            }
            break;
        case 7:
            if (IS_NAME_CHAR(c)) {
                attr->unk0.fn_push(c);
            } else if (c == ' ' || c == '\r' || c == '\n' || c == '\t') {
                attr->unk0.fn_push(0);
                s->unk24 = 8;
            } else if (c == '=') {
                attr->unk0.fn_push(0);
                s->unk24 = 9;
            } else {
                sprintf(s->unk54, "expecting '=' line %d, col %d", s->unk1C, s->unk20);
                return 2;
            }
            break;
        case 8:
            if (c == '=') {
                s->unk24 = 9;
            } else if (!IS_SPACE(c)) {
                sprintf(s->unk54, "expecting '=' line %d, col %d", s->unk1C, s->unk20);
                return 2;
            }
            break;
        case 9:
            if (c == '"') {
                s->unk24 = 10;
            } else if (!IS_SPACE(c)) {
                sprintf(s->unk54, "expecting '\"' line %d, col %d", s->unk1C, s->unk20);
                return 2;
            }
            break;
        case 10:
            if (c == '"') {
                attr->unkC.fn_push(0);
                s->unk24 = 5;
            } else {
                attr->unkC.fn_push(c);
            }
            break;
        case 0xD:
            s->unk34.unk4 = 0;
            if (IS_NAME_START(c)) {
                s->unk34.fn_push(c);
                s->unk24 = 0xE;
            } else {
                sprintf(s->unk54, "unexpected char '%c' line %d, col %d", c, s->unk1C, s->unk20);
                return 2;
            }
            break;
        case 0xE:
            if (IS_NAME_CHAR(c)) {
                s->unk34.fn_push(c);
                break;
            }
            s->unk34.fn_push(0);
            next = false;
            {
                unsigned int* top = s->fn_topTag();
                if (top == 0 || *top != fn_hash(s->unk34.unk0)) {
                    sprintf(s->unk54, "end tag %s does not match start tag, line %d, col %d", s->unk34.unk0, s->unk1C, s->unk20);
                    return 2;
                }
            }
            s->unk24 = 0xF;
            break;
        case 0xF:
            if (c == '>') {
                if (s->unk0->unk4 != 0) {
                    s->unk0->unk4(s->unk0->unkC, s->unk34.unk0);
                }
                fn_afterTag(s, s->fn_popTag());
            } else if (!IS_SPACE(c)) {
                sprintf(s->unk54, "unexpected char '%c' line %d, col %d", c, s->unk1C, s->unk20);
                return 2;
            }
            break;
        case 0x10:
            if (c != '-') {
                sprintf(s->unk54, "expecting '-' line %d, col %d", s->unk1C, s->unk20);
                return 2;
            }
            s->unk24 = 0x11;
            break;
        case 0x11:
            if (c != '-') {
                sprintf(s->unk54, "expecting '-' line %d, col %d", s->unk1C, s->unk20);
                return 2;
            }
            s->unk24 = 0x12;
            break;
        case 0x12:
            if (c == '-') {
                s->unk24 = 0x13;
            }
            break;
        case 0x13:
            if (c == '-') {
                s->unk24 = 0x14;
            } else {
                s->unk24 = 0x12;
            }
            break;
        case 0x14:
            if (c == '>') {
                fn_afterTag(s, s->fn_topTag());
            } else {
                s->unk24 = 0x12;
            }
            break;
        case 0x15:
            if (c == '?') {
                s->unk24 = 0x16;
            }
            break;
        case 0x16:
            if (c == '>') {
                s->unk24 = 0;
            } else {
                s->unk24 = 0x15;
            }
            break;
        default:
            sprintf(s->unk54, "internal error");
            return 2;
        }
    }
    return 2;
}
