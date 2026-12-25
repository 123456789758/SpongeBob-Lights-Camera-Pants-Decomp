#ifndef ENGINE_UNK_8009EB0C_H
#define ENGINE_UNK_8009EB0C_H

#include "engine/memory/unk_8009597C.h"
#include "engine/util/unk_8009A140.h"
#include "engine/files/unk_80098F50.h"

class Struct_8009F1C0;

// An element's attribute: a link in its list, and its name and value
struct Struct_8009EB0C_Attribute : public Struct_80008A8C {
    Struct_8009EB0C_Attribute() {
        unk8 = 0;
        unkC = 0;
    }
    char* unk8;
    char* unkC;
};

// The head of a list of links
struct Struct_800A01EC : public Struct_80008A8C {
    Struct_800A01EC() {
        unk0 = this;
        unk4 = this;
    }
    // The first link, and whether there are none
    Struct_80008A8C* fn_800A01D0() {
        return unk0;
    }
    bool fn_800A01D8() {
        return unk0 == this;
    }
    // Takes the first link off (0 if there are none)
    Struct_80008A8C* fn_800A01EC() {
        Struct_80008A8C* first = unk0;
        if (first == this) {
            return 0;
        }
        first->unk0->unk4 = first->unk4;
        first->unk4->unk0 = first->unk0;
        return first;
    }
};

// An XML element's attributes (unk_8009EA0C.cpp): the document whose memory they are in, and the list
class Struct_8009EB0C {
public:
    Struct_8009EB0C() {
        unk0 = 0;
    }
    // Frees them all
    void fn_8009EA0C();
    // The value of the attribute with the given name
    const char* fn_8009EB0C(const char* name);
    // Sets the attribute with the given name
    void fn_8009EB7C(const char* name, const char* value);

    // The first attribute and the one after another (0 at the end)
    Struct_8009EB0C_Attribute* fn_firstAttribute() {
        return unk4.fn_800A01D8() ? 0 : static_cast<Struct_8009EB0C_Attribute*>(unk4.fn_800A01D0());
    }
    Struct_8009EB0C_Attribute* fn_nextAttribute(Struct_8009EB0C_Attribute* a) {
        return unk4.unk4 == a ? 0 : static_cast<Struct_8009EB0C_Attribute*>(a->unk0);
    }

    Struct_8009F1C0* unk0;
    Struct_800A01EC unk4;
};

// A string made from the document's memory
struct Struct_8009F0C0_Text {
    char* unk0;
};

// An XML element: a link in its parent's list of children, its attributes, name, text, parent, its
// children and the document it is in
class Struct_8009F0C0 : public Struct_80008A8C {
public:
    // Frees it and everything in it
    void fn_8009ECC4();
    // Names it
    void fn_8009EFA8(const char* name);
    // The first of its children that has the given name (0 if none)
    Struct_8009F0C0* fn_8009F040(const char* name);
    // The next element (0 at the end) and an element made a child of this one
    Struct_8009F0C0* fn_8009F0C0();
    Struct_8009F0C0* fn_8009F144();
    // Takes a child out of its list (if it is this one's) and takes it out of its parent
    bool fn_8009F108(Struct_8009F0C0* child);
    void fn_8009F194();
    // Gives it a copy of a text in place of the one it has
    void fn_setText(const char* text);
    // Makes an element the last of its children
    void fn_addChild(Struct_8009F0C0* c) {
        c->unk4 = unk20.unk4;
        c->unk0 = &unk20;
        unk20.unk4->unk0 = c;
        unk20.unk4 = c;
        c->unk1C = this;
    }
    // The first child (0 if none)
    Struct_8009F0C0* fn_800A0220() {
        return unk20.fn_800A01D8() ? 0 : static_cast<Struct_8009F0C0*>(unk20.fn_800A01D0());
    }

    Struct_8009EB0C unk8;
    Struct_8009F0C0_Text unk14;
    char* unk18;
    Struct_8009F0C0* unk1C;
    Struct_800A01EC unk20;
    Struct_8009F1C0* unk28;
};

// An XML document (unk_8009EA0C.cpp): its root element, and the memory all of it is in
class Struct_8009F1C0 {
public:
    Struct_8009F1C0();
    ~Struct_8009F1C0();
    // Empties it
    void fn_8009F258();
    // Gets memory
    void* fn_alloc(int size) {
        return unk4.fn_80096020(size);
    }
    // Gives memory back
    void fn_800A023C(void* p) {
        unk4.fn_80096170(p);
    }
    // Makes an element
    Struct_8009F0C0* fn_8009F294();
    // Reads it from a file, and writes it to one
    bool fn_8009F884(Struct_80099910* file);
    bool fn_800A0100(Struct_80098F50* file);

    Struct_8009F0C0* unk0;
    Struct_80095F54 unk4;
};

#endif
