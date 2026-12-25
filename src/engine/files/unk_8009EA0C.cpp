// The file name is made up (the original's isn't known).
// An XML document: its elements (with their attributes, names, text and children, all in the
// document's own memory), reading one from a file through the XML reader and writing one to a file.
// The names are made up.
// NON-MATCHING: fn_8009ECC4, fn_8009F294, fn_8009F3E8, fn_8009F740 and fn_8009F884 differ in register numbers only.
#include "engine/files/unk_8009EB0C.h"
#include "engine/files/unk_8009D3C0.h"
#include <string.h>

void Struct_8009EB0C::fn_8009EA0C() {
    if (unk0 != 0) {
        Struct_8009EB0C_Attribute* a = (Struct_8009EB0C_Attribute*)unk4.fn_800A01EC();
        while (a != 0) {
            if (a->unk8 != 0) {
                unk0->fn_800A023C(a->unk8);
            }
            if (a->unkC != 0) {
                unk0->fn_800A023C(a->unkC);
            }
            unk0->fn_800A023C(a);
            a = (Struct_8009EB0C_Attribute*)unk4.fn_800A01EC();
        }
        unk0 = 0;
    }
}

const char* Struct_8009EB0C::fn_8009EB0C(const char* name) {
    for (Struct_8009EB0C_Attribute* a = (Struct_8009EB0C_Attribute*)unk4.unk0; a != (void*)&unk4;
         a = (Struct_8009EB0C_Attribute*)a->unk0) {
        if (strcmp(name, a->unk8) == 0) {
            return a->unkC;
        }
    }
    return 0;
}

void Struct_8009EB0C::fn_8009EB7C(const char* name, const char* value) {
    Struct_8009EB0C_Attribute* a;
    for (a = (Struct_8009EB0C_Attribute*)unk4.unk0; a != (void*)&unk4; a = (Struct_8009EB0C_Attribute*)a->unk0) {
        if (strcmp(name, a->unk8) == 0) {
            if (a->unkC != 0) {
                unk0->unk4.fn_80096170(a->unkC);
            }
            int size = strlen(value) + 1;
            a->unkC = (char*)unk0->unk4.fn_80096020(size);
            memcpy(a->unkC, value, size);
            return;
        }
    }
    a = new (unk0->unk4.fn_80096020(sizeof(Struct_8009EB0C_Attribute))) Struct_8009EB0C_Attribute;
    a->unk4 = unk4.unk4;
    a->unk0 = &unk4;
    unk4.unk4->unk0 = a;
    unk4.unk4 = a;
    int nameSize = strlen(name) + 1;
    a->unk8 = (char*)unk0->unk4.fn_80096020(nameSize);
    memcpy(a->unk8, name, nameSize);
    int valueSize = strlen(value) + 1;
    a->unkC = (char*)unk0->unk4.fn_80096020(valueSize);
    memcpy(a->unkC, value, valueSize);
}

// Frees an element, its attributes and everything under it
void Struct_8009F0C0::fn_8009ECC4() {
    // NON-MATCHING: register allocation
    if (unk18 != 0) {
        unk28->fn_800A023C(unk18);
        unk18 = 0;
    }
    if (unk14.unk0 != 0) {
        unk28->fn_800A023C(unk14.unk0);
        unk14.unk0 = 0;
    }
    unk8.fn_8009EA0C();
    Struct_8009F0C0* child;
    while ((child = fn_800A0220()) != 0) {
        child->fn_8009ECC4();
    }
    if (unk1C != 0) {
        unk1C->fn_8009F108(this);
    }
    unk28->fn_800A023C(this);
}

void Struct_8009F0C0::fn_8009EFA8(const char* name) {
    if (unk14.unk0 != 0) {
        unk28->unk4.fn_80096170(unk14.unk0);
    }
    if (name != 0) {
        int size = strlen(name) + 1;
        unk14.unk0 = (char*)unk28->unk4.fn_80096020(size);
        memcpy(unk14.unk0, name, size);
    } else {
        unk14.unk0 = 0;
    }
}

Struct_8009F0C0* Struct_8009F0C0::fn_8009F040(const char* name) {
    Struct_8009F0C0* c = fn_800A0220();
    while (c != 0) {
        if (strcmp(c->unk14.unk0, name) == 0) {
            return c;
        }
        c = c->fn_8009F0C0();
    }
    return 0;
}

Struct_8009F0C0* Struct_8009F0C0::fn_8009F0C0() {
    Struct_8009F0C0* parent = unk1C;
    if (parent != 0) {
        Struct_80008A8C* last = parent->unk20.unk0 == &parent->unk20 ? 0 : parent->unk20.unk4;
        if (last == this) {
            return 0;
        }
        return static_cast<Struct_8009F0C0*>(unk0);
    }
    return 0;
}

bool Struct_8009F0C0::fn_8009F108(Struct_8009F0C0* child) {
    if (child->unk1C == this) {
        child->fn_8009F194();
        return true;
    }
    return false;
}

Struct_8009F0C0* Struct_8009F0C0::fn_8009F144() {
    Struct_8009F0C0* c = unk28->fn_8009F294();
    fn_addChild(c);
    return c;
}

void Struct_8009F0C0::fn_8009F194() {
    if (unk0 != 0) {
        unk0->unk4 = unk4;
        unk4->unk0 = unk0;
    }
    unk1C = 0;
}

Struct_8009F1C0::Struct_8009F1C0() {
    unk0 = fn_8009F294();
}

Struct_8009F1C0::~Struct_8009F1C0() {
}

void Struct_8009F1C0::fn_8009F258() {
    unk4.fn_800961B4();
    unk0 = fn_8009F294();
}

// Makes an element with nothing in it
Struct_8009F0C0* Struct_8009F1C0::fn_8009F294() {
    // NON-MATCHING: register allocation
    Struct_8009F0C0* e = (Struct_8009F0C0*)unk4.fn_80096020(sizeof(Struct_8009F0C0));
    new (e) Struct_8009F0C0;
    e->unk14.unk0 = 0;
    e->unk18 = 0;
    e->unk1C = 0;
    e->unk28 = this;
    e->unk4 = 0;
    e->unk0 = 0;
    e->unk8.fn_8009EA0C();
    e->unk8.unk0 = this;
    return e;
}

inline void Struct_8009F0C0::fn_setText(const char* text) {
    if (unk18 != 0) {
        unk28->unk4.fn_80096170(unk18);
    }
    if (text != 0) {
        int size = strlen(text) + 1;
        unk18 = (char*)unk28->unk4.fn_80096020(size);
        memcpy(unk18, text, size);
    } else {
        unk18 = 0;
    }
}

// What the reader's callbacks work on: the element being read and the document
struct Struct_8009F3E8 {
    Struct_8009F0C0* unk0;
    Struct_8009F1C0* unk4;
};

// A start tag: makes the element (the root is the document's own) and sets its name and attributes
void fn_8009F3E8(void* user, const char* name, const char** attributes) {
    // NON-MATCHING: integer arithmetic; register allocation (1 more instruction than the original)
    Struct_8009F3E8* f = (Struct_8009F3E8*)user;
    if (f->unk0 == 0) {
        f->unk0 = f->unk4->unk0;
    } else {
        Struct_8009F0C0* e = f->unk4->fn_8009F294();
        Struct_8009F0C0* parent = f->unk0;
        e->fn_8009F194();
        parent->fn_addChild(e);
        f->unk0 = e;
    }
    f->unk0->fn_8009EFA8(name);
    for (const char** a = attributes; a[0] != 0; a += 2) {
        f->unk0->unk8.fn_8009EB7C(a[0], a[1]);
    }
}

// An end tag: back up to the parent
void fn_8009F730(void* user, const char* name) {
    Struct_8009F3E8* f = (Struct_8009F3E8*)user;
    f->unk0 = f->unk0->unk1C;
}

// Text: added to the element's
void fn_8009F740(void* user, const char* text, int length) {
    // NON-MATCHING: register moves; register allocation (1 more instruction than the original)
    Struct_8009F3E8* f = (Struct_8009F3E8*)user;
    char* t = (char*)f->unk4->fn_alloc(length + 1);
    memcpy(t, text, length + 1);
    t[length] = 0;
    Struct_8009F0C0* e = f->unk0;
    if (e->unk18 == 0) {
        e->fn_setText(t);
    } else {
        int old = strlen(e->unk18);
        int add = strlen(t);
        char* joined = (char*)e->unk28->unk4.fn_80096020(old + add + 1);
        memcpy(joined, e->unk18, old);
        memcpy(joined + old, t, add);
        joined[old + add - 1] = 0;
        e->unk28->unk4.fn_80096170(e->unk18);
        e->unk18 = joined;
    }
    f->unk4->unk4.fn_80096170(t);
}

bool Struct_8009F1C0::fn_8009F884(Struct_80099910* file) {
    // NON-MATCHING: integer arithmetic; register allocation (1 more instruction than the original)
    Struct_8009D3C0* reader = fn_8009D3C0();
    Struct_8009F3E8 f;
    f.unk0 = 0;
    f.unk4 = this;
    reader->unkC = &f;
    reader->unk0 = fn_8009F3E8;
    reader->unk4 = fn_8009F730;
    reader->unk8 = fn_8009F740;
    char buf[0x2000];
    int last;
    do {
        unsigned int n = file->fn_vt18(buf, sizeof(buf));
        last = n < sizeof(buf);
        if (fn_8009D594(reader, buf, n, last) == 2) {
            fn_8009D478(reader);
            fn_8009F258();
            return false;
        }
    } while (last == 0);
    fn_8009D478(reader);
    return true;
}

// Writes bytes to a buffered stream
static inline void fn_put(Struct_80098734* out, const void* p, unsigned int n) {
    if ((unsigned int)out->unk8 + n <= (unsigned int)out->unk4) {
        memcpy(out->unk8, p, n);
        out->unk8 += n;
    } else {
        out->fn_80098BB4(p, n);
    }
}

// Writes an element and everything in it, indented by depth tabs
void fn_8009FA80(Struct_80098734* out, Struct_8009F0C0* e, int depth) {
    if (e == 0) {
        return;
    }
    Struct_8009A2A8 indent('\t', depth);
    int nameLength = strlen(e->unk14.unk0);
    fn_put(out, indent.unk0, indent.fn_length());
    fn_put(out, "<", 1);
    fn_put(out, e->unk14.unk0, nameLength);
    for (Struct_8009EB0C_Attribute* a = e->unk8.fn_firstAttribute(); a != 0; a = e->unk8.fn_nextAttribute(a)) {
        fn_put(out, " ", 1);
        fn_put(out, a->unk8, strlen(a->unk8));
        fn_put(out, "=\"", 2);
        fn_put(out, a->unkC, strlen(a->unkC));
        fn_put(out, "\"", 1);
    }
    if (e->unk18 != 0 || e->fn_800A0220() != 0) {
        bool inLine = false;
        if (e->unk18 != 0) {
            fn_put(out, ">", strlen(">"));
            fn_put(out, e->unk18, strlen(e->unk18));
            if (e->fn_800A0220() == 0) {
                inLine = true;
            }
        } else {
            fn_put(out, ">\n", strlen(">\n"));
        }
        for (Struct_8009F0C0* c = e->fn_800A0220(); c != 0; c = c->fn_8009F0C0()) {
            fn_8009FA80(out, c, depth + 1);
        }
        if (!inLine) {
            fn_put(out, indent.unk0, indent.fn_length());
        }
        fn_put(out, "</", 2);
        fn_put(out, e->unk14.unk0, nameLength);
        fn_put(out, ">\n", strlen(">\n"));
    } else {
        fn_put(out, "/>\n", strlen("/>\n"));
    }
}

bool Struct_8009F1C0::fn_800A0100(Struct_80098F50* file) {
    Struct_80098734 out(file, true, 0x10000, 0);
    const char* header = "<?xml version=\"1.0\" encoding=\"utf-8\" ?>\n";
    fn_put(&out, header, strlen(header));
    fn_8009FA80(&out, unk0, 0);
    out.fn_80098844();
    return true;
}
