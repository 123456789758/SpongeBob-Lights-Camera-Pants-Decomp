// The file name is made up (the original's isn't known).
// An archive's table of contents: read from the archive's header, it's a hash table from the names
// of the files in it to where they are and how big. The names are made up.
#include "engine/memory/unk_8009597C.h"
#include "engine/files/unk_80098F50.h"
#include <stdlib.h>
#include <string.h>
#include <new>

// 0x80096234
Struct_80096234::Struct_80096234() : unk4(0x80) {}

// 0x80096284
Struct_80096234::~Struct_80096234() {
    unk4.fn_800966B8();
}

// The archive's header, and each file's entry in it
struct Struct_800962F0_Header {
    /* 0x00 */ int unk0;
    /* 0x04 */ int unk4;
    // The size of the header and table
    /* 0x08 */ int unk8;
    /* 0x0C */ int unkC;
    // Where the names start, and how many files there are
    /* 0x10 */ int unk10;
    /* 0x14 */ unsigned int unk14;
};

struct Struct_800962F0_Entry {
    /* 0x00 */ int unk0;
    /* 0x04 */ int unk4;
    /* 0x08 */ int unk8;
};

Struct_8009A2A8 fn_800996DC(const char* name);

// 0x800962F0
bool Struct_80096234::fn_800962F0(const char* name) {
    Struct_80099910 file;
    if (file.fn_800999C8(name, true)) {
        unsigned int base = file.unk14;
        Struct_800962F0_Header header;
        if (file.fn_vt18(&header, sizeof(header)) != sizeof(header)) {
            return false;
        }
        Struct_800962F0_Entry* e;
        Struct_800962F0_Entry* entries;
        unsigned int size = header.unk8 - sizeof(header);
        entries = (Struct_800962F0_Entry*)malloc(size);
        if (size != file.fn_vt18(entries, size)) {
            free(entries);
            return false;
        }
        e = entries;
        const char* names = (const char*)entries + (header.unk10 - sizeof(header));
        unk10 = 0;
        for (unsigned int i = 0; i < header.unk14; e++, i++) {
            Struct_8009A2A8 key;
            Struct_800962F0 v;
            v.unk0 = base + e->unk4;
            v.unk4 = e->unk8;
            key = names + e->unk0;
            unk4.fn_800965AC(key, v);
            unk10 += v.unk4;
        }
        free(entries);
        unk0 = base != 0 ? fn_800996DC(name) : Struct_8009A2A8(name);
        return true;
    }
    return false;
}

// 0x800964E4
Struct_800964E4::Struct_800964E4(int size) {
    unk8 = size;
    unk0 = new Node*[size];
    for (int i = unk8; i-- != 0;) {
        unk0[i] = 0;
    }
    unk4 = 0;
}

// 0x80096554
Struct_800964E4::~Struct_800964E4() {
    fn_800966B8();
    delete[] unk0;
}

// 0x800965AC
bool Struct_800964E4::fn_800965AC(const Struct_8009A2A8& name, const Struct_800962F0& v) {
    unsigned int h = fn_hash(name.unk0);
    Node** link;
    for (link = &unk0[(unk8 - 1) & h]; *link != 0; link = &(*link)->unkC) {
        int d = strcmp(name.unk0, (*link)->unk0.unk0);
        if (d == 0) {
            return false;
        }
        if (d < 0) {
            break;
        }
    }
    Node* n = new (fn_800959F4(sizeof(Node), 0)) Node;
    n->unk0 = name;
    n->unk4 = v;
    n->unkC = *link;
    *link = n;
    unk4++;
    return true;
}

// 0x800966B8
void Struct_800964E4::fn_800966B8() {
    for (int i = unk8; i-- != 0;) {
        Node* n = unk0[i];
        while (n != 0) {
            Node* next = n->unkC;
            n->~Node();
            fn_80095A24(n);
            n = next;
        }
        unk0[i] = 0;
    }
    unk4 = 0;
}
