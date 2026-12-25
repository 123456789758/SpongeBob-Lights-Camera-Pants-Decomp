#ifndef ENGINE_UNK_80063AFC_H
#define ENGINE_UNK_80063AFC_H

#include "engine/unk_types.h"
#include "engine/util/unk_8009A140.h"

// The resources (unk_80063DE8.cpp): files loaded by name, through the loaders registered for their
// types, the sets of them objects take, and the objects' handles in the scripts. Placeholder names
// throughout.

class gmUserObject;
class gmMachine;
struct Struct_80065730;

// A list of links (the head is a link too, pointing at itself when empty)
struct Struct_80068FE4 : public Struct_80008A8C {
    Struct_80068FE4() {
        unk0 = this;
        unk4 = this;
    }
    // Whether it's empty
    bool fn_80069018() const { return unk0 == this; }
    // Takes the last link off (0 if there isn't one)
    Struct_80008A8C* fn_80068FE4();
    // Takes the first link off (0 if there isn't one)
    Struct_80008A8C* fn_popFront();
    // Puts n at the front, and at the back
    void fn_pushFront(Struct_80008A8C* n) {
        n->unk4 = this;
        n->unk0 = unk0;
        unk0->unk4 = n;
        unk0 = n;
    }
    void fn_pushBack(Struct_80008A8C* n) {
        n->unk4 = unk4;
        n->unk0 = this;
        unk4->unk0 = n;
        unk4 = n;
    }
};

// Takes n off its list
inline void fn_80068FC8(Struct_80008A8C* n) {
    n->unk0->unk4 = n->unk4;
    n->unk4->unk0 = n->unk0;
}

inline Struct_80008A8C* Struct_80068FE4::fn_80068FE4() {
    Struct_80008A8C* n = unk4;
    if (n == this) {
        return 0;
    }
    fn_80068FC8(n);
    return n;
}

inline Struct_80008A8C* Struct_80068FE4::fn_popFront() {
    Struct_80008A8C* n = unk0;
    if (n == this) {
        return 0;
    }
    fn_80068FC8(n);
    n->unk4 = 0;
    n->unk0 = 0;
    return n;
}

// A resource: one file, loaded once however many take it, and freed (when its type needs the
// memory) once nobody does
struct Struct_8006784C : public Struct_80008A8C {
    void* operator new(size_t size);
    ~Struct_8006784C() {
        if (unk24 != 0) {
            delete[] unk24;
        }
    }
    // Destroys it (without freeing it)
    void fn_8006902C() { this->~Struct_8006784C(); }

    // Lets go of it
    bool fn_80067BCC();
    // Its data
    void* fn_80067BF0();
    // Why it failed to load (0 if it loaded, 1 while it's loading, 2 if it failed)
    int fn_80067BF8();
    // Waits for it to load
    void fn_80067C00();
    // Takes it (it's put back on its type's list of those in use)
    void fn_addRef();

    // The next in its hash bucket
    Struct_8006784C* unk8;
    // Its type
    Struct_80065730* unkC;
    // How many have taken it
    unsigned int unk10;
    void* unk14;
    // How much memory it takes
    int unk18;
    Struct_8009A2A8 unk1C;
    int unk20;
    // The whole file, while it's read in one go
    char* unk24;
    int unk28;
    // What's passed on to its loader
    int unk2C;
    // How much of the file is left to read, its size, the pieces read, and where its loader's
    // reading it from
    unsigned int unk30;
    unsigned int unk34;
    int unk38;
    unsigned int unk3C;
    // The piece being loaded
    int unk40;
    // How many have taken it for a moment
    int unk44;
    int unk48;
    // Where it is on the disc (they're read in that order)
    unsigned int unk4C;
    // Whether it's been cancelled, and whether it's read in pieces
    bool unk50;
    bool unk51;
};

// What loads a type's files (returns the data, and its size in size) and frees them
typedef void* (*Struct_80067424_Load)(void* x, void* y, int fileSize, const char* name, int* size);
typedef bool (*Struct_80067424_Free)(void* data);

// A type of resource: the extensions of its files, its loaders, and the memory its resources may
// take (the unused ones are freed, oldest first, past it)
struct Struct_80065730 {
    Struct_80065730();
    ~Struct_80065730();
    // Frees every resource
    void fn_80066018();
    // Frees the oldest unused resource (false if there are no more)
    bool fn_800662A8();
    // Frees r
    bool fn_80065ECC(Struct_8006784C* r);
    // Puts r on the list of those being loaded
    void fn_80066448(Struct_8006784C* r);
    // r's done loading
    void fn_80066498(Struct_8006784C* r);
    // Frees unused resources while they take more memory than they may
    void fn_makeRoom();

    Struct_8009A2A8 unk0;
    Struct_8009A2A8 unk4;
    // Loads a file at once (returning its data), and frees one
    void* (*unk8)(const char* name, int x, int* size);
    void (*unkC)(const char* name, void* data, int size);
    Struct_80067424_Load unk10;
    bool (*unk14)(void* data, int size);
    // The order the types are freed in
    int unk18;
    // Whether its files are read in pieces
    bool unk1C;
    // The memory the resources in use take, all of them take, and they may take
    unsigned int unk20;
    unsigned int unk24;
    unsigned int unk28;
    // The resources in use, the unused ones (newest first), and those loading or failed
    Struct_80068FE4 unk2C;
    Struct_80068FE4 unk34;
    Struct_80068FE4 unk3C;
};

// The resources by name
struct Struct_8006907C {
    Struct_8006907C(int size);
    ~Struct_8006907C();
    // Adds r (returning the one already there, if there is one)
    Struct_8006784C* fn_80069140(Struct_8006784C* r);
    // Takes r out
    Struct_8006784C* fn_80069210(Struct_8006784C* r);
    // The one with the given name (0 if none)
    Struct_8006784C* fn_80069290(const Struct_8009A2A8& name);

    Struct_8006784C** unk0;
    int unk4;
    unsigned int unk8;
};

// Where a piece of a file is read to
struct Struct_800654BC_Slot {
    Struct_8006784C* unk0;
    unsigned int unk4;
    // Where it starts and ends in the file
    unsigned int unk8;
    unsigned int unkC;
    // The order it was read in
    unsigned int unk10;
    char* unk14;
    // Whether it's been read
    bool unk18;
};

// Registers the loader for the files with the given type and extension
Struct_80065730* fn_80067424(const char* type, const char* ext, int x, int y,
                             Struct_80067424_Load load, Struct_80067424_Free free, int size);
// The type with the given name, and id
Struct_80065730* fn_800674C8(const char* type);
Struct_80065730* fn_80067554(int id);
// Starts the resource with the given name loading (0 if there's no such file)
Struct_8006784C* fn_80067588(const char* name, int x);
Struct_8006784C* fn_80067744(const char* name, Struct_80065730* type, int x);
// Frees the unused resources
void fn_800679DC(int x);
// Reads the next size bytes of the file being loaded to dest
unsigned int fn_8006801C(int size, void* dest);
// Waits for the resources being loaded while set
void fn_80068914(bool b);
// The animation resource with the given name (0 if none)
Struct_8006784C* fn_8006784C(const char* name);
// Takes the resource with the given name for a moment (0 if it isn't loaded), and lets go of it
Struct_8006784C* fn_800678BC(const char* name);
void fn_800679A8(Struct_8006784C* r);

// What a set of resources is made of: its name (a pack in the level's data), and the names of its
// files and their types
struct Struct_8006477C_Item {
    const char* unk0;
    int unk4;
};
struct Struct_8006477C_Desc {
    const char* unk0;
    unsigned int unk4;
    Struct_8006477C_Item* unk8;
};

// A resource of a set, and whether it failed to load
struct Struct_8006477C_Entry {
    Struct_8006784C* unk0;
    bool unk4;
};

class Struct_8006440C;

// A set of attachments a Struct_8006440C can take
struct Struct_8006477C : public Struct_80008A8C {
    Struct_8006477C();
    Struct_8006477C(Struct_8006477C_Desc* desc);
    ~Struct_8006477C();
    // Sets what it's made of (false if something has it)
    bool fn_80064964(void* x);
    // Moves it on while it's loading (true while it is)
    int fn_80064AA8();
    // Lets go of its resources
    bool fn_80064C40();
    // u takes it, lets go of it, starts it loading and stops
    bool fn_80064D00(Struct_8006440C* u);
    void fn_80064D30(Struct_8006440C* u);
    void fn_80064E40(Struct_8006440C* u);
    void fn_8006500C(Struct_8006440C* u);
    // The data of its i'th resource (0 if none)
    void* fn_80065128(int i);

    // The list it's on while it's loading
    Struct_80068FE4* unk8;
    // What takes it: idle, waiting for it to load and with it loaded
    Struct_80068FE4 unkC;
    Struct_80068FE4 unk14;
    Struct_80068FE4 unk1C;
    Struct_80009A94<Struct_8006477C_Entry> unk24;
    Struct_8006477C_Desc* unk34;
    // Whether it's been started loading, and whether it's loaded
    bool unk38;
    bool unk39;
};

// Something that takes a set of resources (the game objects and the animation controller): told
// when they've loaded and when they're let go of
class Struct_8006440C : public Struct_80008A8C {
public:
    Struct_8006440C();
    virtual ~Struct_8006440C();
    virtual void fn_vt0C();
    virtual void fn_vt10() {}
    // Starts them loading, and lets go of them
    void fn_80064490(Struct_8006477C* r);
    void fn_800644D4();
    bool fn_80064504();
    bool fn_8006454C();
    // Tells it they've loaded, if it's waiting
    void fn_80064594();
    // The index of the resource with the given name (-1 if none), and the name of the i'th
    int fn_80064600(const char* name);
    const char* fn_80064694(int i);
    // The data of the i'th resource, and of the one with the given name
    void* fn_800646AC(int i);
    void* fn_800646D0(const char* name);

    Struct_8006477C* unkC;
    // Whether they've loaded
    bool unk10;
    bool unk11;
};

// A resource the scripts loaded
class Struct_80068920 {
public:
    void* operator new(size_t size);
    void operator delete(void* p);
    Struct_80068920() {
        unk8 = 0;
        unk4 = "";
    }
    ~Struct_80068920() {}
    // Frees it
    virtual void fn_vt08();

    Struct_8009A2A8 unk4;
    gmUserObject* unk8;
};

// An object's handle in the scripts : made into a user object when first needed
class Struct_8006C9A0 {
public:
    Struct_8006C9A0() {
        unk4 = 0;
        unkC = "unknown";
    }
    ~Struct_8006C9A0();
    // Its name
    virtual const char* fn_8001E374() { return unkC.unk0; }
    // The user object (made the first time)
    gmUserObject* fn_8006CA14();
    // Signals the scripts waiting on it
    void fn_8006CA64(const char* signal);
    // Forgets the user object
    void fn_8006CB34();

    gmUserObject* unk4;
    int unk8;
    // Why it last signalled
    Struct_8009A2A8 unkC;
};

// The script machine: made (with every binding), freed, and the scripts' loader registered
gmMachine* fn_8006CCA4(int x, int size);
void fn_8006CF7C(gmMachine* machine);
void fn_8006CFB8();

#endif
