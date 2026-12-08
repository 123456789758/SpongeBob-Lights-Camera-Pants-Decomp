#ifndef ENGINE_UNK_8002EAFC_H
#define ENGINE_UNK_8002EAFC_H

#include "engine/unk_80021BB0.h"
#include "engine/unk_8009597C.h"
#include "engine/unk_8009C08C.h"

// Awareness (unk_8002EAFC.cpp and unk_8002FCF8.cpp): objects' parts that publish themselves in some
// of 32 groups and look for the objects published in others (within a range and a view cone), and
// the manager keeping the groups. Placeholder names throughout.

class Struct_8002EB70;

// The groups' balanced trees are built on unk_8009C08C.h's AVL nodes and rotations

// A balanced tree of T, ordered by T's difference
template <class T>
class Struct_80030048 {
public:
    struct Node : public Struct_8009C980 {
        Node() {
            unk8 = 0;
            unk4 = 0;
            unk0 = 1;
        }
        Node* fn_left() const { return static_cast<Node*>(unk4); }
        Node* fn_right() const { return static_cast<Node*>(unk8); }

        T unkC;
    };

    Struct_80030048() {
        unk4 = 0;
        unk8 = 0;
    }
    virtual ~Struct_80030048() {}

    // Puts n in (giving back the root if one like it is in already), and takes it out
    Node* fn_800300AC(Node* n);
    void fn_8003010C(Node* n);
    // The node holding key (0 if none)
    Node* fn_8003015C(const T& key);
    // Puts n in under root (grown: whether the tree got taller, -1 if one like it is in), and takes
    // n out from under *root (shrunk: whether it got shorter); both give the new root
    static Node* fn_800301B0(Node* root, Node* n, int* grown);
    static Node* fn_80030328(Node** root, Node* n, int* shrunk);

    Node* unk4;
    int unk8;
};

template <class T>
typename Struct_80030048<T>::Node* Struct_80030048<T>::fn_800300AC(Node* n) {
    int grown = 0;
    Node* root = fn_800301B0(unk4, n, &grown);
    if (grown == -1) {
        return root;
    }
    unk4 = root;
    unk8++;
    return 0;
}
template <class T>
void Struct_80030048<T>::fn_8003010C(Node* n) {
    // NON-MATCHING: register allocation
    int shrunk = 0;
    if (fn_80030328(&unk4, n, &shrunk) != 0) {
        unk8--;
    }
}
template <class T>
typename Struct_80030048<T>::Node* Struct_80030048<T>::fn_8003015C(const T& key) {
    for (Node* n = unk4; n != 0;) {
        int d = n->unkC - key;
        if (d == 0) {
            return n;
        }
        if (d < 0) {
            n = n->fn_right();
        } else {
            n = n->fn_left();
        }
    }
    return 0;
}

template <class T>
typename Struct_80030048<T>::Node* Struct_80030048<T>::fn_800301B0(Node* root, Node* n, int* grown) {
    if (root == 0) {
        n->unk8 = 0;
        n->unk4 = 0;
        n->unk0 = 1;
        *grown = 1;
        return n;
    }
    int d = n->unkC - root->unkC;
    if (d == 0) {
        *grown = -1;
        return root;
    }
    if (d < 0) {
        root->unk4 = fn_800301B0(root->fn_left(), n, grown);
        if (*grown > 0) {
            switch (root->unk0) {
            case 0:
                root = static_cast<Node*>(fn_8009C980(root, grown));
                break;
            case 1:
                root->unk0 = 0;
                break;
            case 2:
                root->unk0 = 1;
                *grown = 0;
                break;
            }
        }
    } else {
        root->unk8 = fn_800301B0(root->fn_right(), n, grown);
        if (*grown > 0) {
            switch (root->unk0) {
            case 2:
                root = static_cast<Node*>(fn_8009CA74(root, grown));
                break;
            case 1:
                root->unk0 = 2;
                break;
            case 0:
                root->unk0 = 1;
                *grown = 0;
                break;
            }
        }
    }
    return root;
}

template <class T>
typename Struct_80030048<T>::Node* Struct_80030048<T>::fn_80030328(Node** root, Node* n, int* shrunk) {
    // NON-MATCHING: instruction order
    *shrunk = 1;
    Node* r = *root;
    if (r == 0) {
        *shrunk = 0;
        return 0;
    }
    int d = n->unkC - r->unkC;
    if (d < 0) {
        Node* found = fn_80030328((Node**)&r->unk4, n, shrunk);
        if (*shrunk == 1) {
            *root = static_cast<Node*>(fn_8009CB60(*root, shrunk));
        }
        return found;
    } else if (d == 0) {
        // Takes it out, putting the nearest node on one side in its place
        if (r->unk4 != 0 && fn_8009CDCC((Struct_8009C980**)root, &r->unk4, shrunk)) {
            (*root)->unk4 = r->unk4;
            if (*shrunk == 1) {
                *root = static_cast<Node*>(fn_8009CB60(*root, shrunk));
            }
            return r;
        } else if ((*root)->unk8 != 0 &&
                   fn_8009D0B0((Struct_8009C980**)root, &(*root)->unk8, shrunk)) {
            (*root)->unk8 = r->unk8;
            if (*shrunk == 1) {
                *root = static_cast<Node*>(fn_8009CC9C(*root, shrunk));
            }
            return r;
        } else {
            *root = 0;
        }
    } else {
        r = fn_80030328((Node**)&r->unk8, n, shrunk);
        if (*shrunk == 1) {
            *root = static_cast<Node*>(fn_8009CC9C(*root, shrunk));
        }
    }
    return r;
}

// Walks a tree in order, keeping the way down on a stack of nodes and how far along each is
template <class T>
struct Struct_80030048_Iter {
    typedef typename Struct_80030048<T>::Node Node;

    Struct_80030048_Iter(const Struct_80030048<T>* tree) : unk100(0) {
        unk100 = 0;
        if (tree->unk4 != 0) {
            unk0[unk100].unk0 = tree->unk4;
            unk0[unk100].unk4 = 0;
            unk100++;
            fn_next();
        }
    }
    // Whether it's at a node, and the node
    bool fn_valid() const { return unk100 > 0; }
    Node* fn_get() const { return unk100 > 0 ? unk0[unk100 - 1].unk0 : 0; }
    // Goes on to the next node
    void fn_next() {
        for (;;) {
            if (unk100 == 0) {
                break;
            }
            unk100--;
            Node* n = unk0[unk100].unk0;
            int state = unk0[unk100].unk4;
            if (state == 0) {
                while (n != 0) {
                    unk0[unk100].unk0 = n;
                    n = n->fn_left();
                    unk0[unk100].unk4 = 1;
                    unk100++;
                }
            } else if (state == 1) {
                unk0[unk100].unk0 = n;
                unk0[unk100].unk4 = 2;
                unk100++;
                return;
            } else if (state == 2) {
                Node* r = n->fn_right();
                if (r != 0) {
                    unk0[unk100].unk0 = n;
                    unk0[unk100].unk4 = 3;
                    unk100++;
                    while (r != 0) {
                        unk0[unk100].unk0 = r;
                        r = r->fn_left();
                        unk0[unk100].unk4 = 1;
                        unk100++;
                    }
                }
            }
        }
    }

    struct {
        Node* unk0;
        int unk4;
    } unk0[32];
    int unk100;
};

// An object seen: the object, the group it's in (as a bit), how far it is, and how far it's off
// the way the looker faces (the cosine)
struct Struct_8002F3E8 {
    Struct_80026CAC unk0;
    unsigned int unk4;
    float unk8;
    float unkC;
};

// What a part saw last (they're kept on the manager's free list between looks)
struct Struct_8002FBB4 {
    Struct_8002FBB4() { unk10 = 0; }
    ~Struct_8002FBB4() {}

    Struct_80009A94<Struct_8002F3E8> unk0;
    Struct_8002FBB4* unk10;
};

// A free list over a pool of blocks of T
template <class T>
struct Struct_8002EE6C_Pool {
    Struct_8002EE6C_Pool(int count) : unk4(sizeof(T), count) { unk0 = 0; }
    ~Struct_8002EE6C_Pool() {
        unk0 = 0;
        unk4.fn_80095B54();
    }
    T* fn_alloc() {
        T* p = unk0;
        if (p != 0) {
            unk0 = *(T**)p;
        } else {
            p = (T*)unk4.fn_80095BC8();
        }
        return p;
    }
    void fn_free(T* p) {
        if (p == 0) {
            return;
        }
        *(T**)p = unk0;
        unk0 = p;
    }

    T* unk0;
    Struct_80095A70 unk4;
};

typedef Struct_80030048<Struct_8002EB70*> Struct_8002EE6C_Tree;

// A list's head: empty, it points at itself
struct Struct_8002EE6C_List : public Struct_80008A8C {
    Struct_8002EE6C_List() {
        unk0 = this;
        unk4 = this;
    }
};

// The awareness manager: the 32 groups (a tree of the parts published in each), and the parts
// waiting to look (a couple from unk38 each frame, all of unk40)
class Struct_8002EE6C {
public:
    Struct_8002EE6C();
    virtual ~Struct_8002EE6C();

    // Lets each waiting part look
    void fn_8002F1D4();
    // Publishes p in its groups, and takes it out of them
    void fn_8002F2D4(Struct_8002EB70* p);
    void fn_8002F354(Struct_8002EB70* p);
    // Finds what p sees
    void fn_8002F3E8(Struct_8002EB70* p);
    // Takes p out of everything
    void fn_8002FAC4(Struct_8002EB70* p);
    // Gets and frees a list of what's seen
    Struct_8002FBB4* fn_8002FBB4();
    void fn_8002FC60(Struct_8002FBB4* r);
    // Gets and frees a node for p
    Struct_8002EE6C_Tree::Node* fn_8002FC70(Struct_8002EB70* p);
    void fn_8002FCE0(Struct_8002EE6C_Tree::Node* n);

    Struct_8002EE6C_Pool<Struct_8002EE6C_Tree::Node> unk4;
    Struct_8002EE6C_Pool<Struct_8002FBB4> unk1C;
    Struct_8002FBB4* unk34;
    Struct_8002EE6C_List unk38;
    Struct_8002EE6C_List unk40;
    Struct_8002EE6C_Tree unk48[32];
    int unk1C8;
    int unk1CC;
};

// An object's awareness part: the groups it's published in (unk18) and the ones it looks in
// (unk1C), how far it sees, and its view cone (unk14) and the cone it's seen in (unk16), in degrees
class Struct_8002EB70 : public Struct_80023F8C, public Struct_80008A8C {
public:
    Struct_8002EB70() {
        Struct_80008A8C::unk4 = 0;
        Struct_80008A8C::unk0 = 0;
        unk20 = 0;
        unk24 = 0;
        unk18 = 0;
        unk1C = 0;
        unk14 = 360;
        unk16 = 360;
        unk10 = 1.0f;
        unk28 = false;
    }
    virtual ~Struct_8002EB70();
    virtual void fn_vt0C();
    // Published (shown) or not
    virtual void fn_vt1C(bool show);

    // Waits to look (with every frame's or with the few each frame)
    void fn_8002EDA4(bool every);
    // Looks now
    void fn_8002EE3C();
    // Puts it at the end of list
    void fn_pushBack(Struct_80008A8C* list) {
        Struct_80008A8C::unk4 = list->unk4;
        Struct_80008A8C::unk0 = list;
        list->unk4->unk0 = this;
        list->unk4 = this;
    }

    float unk10;
    short unk14;
    short unk16;
    unsigned int unk18;
    unsigned int unk1C;
    Struct_8002EE6C* unk20;
    Struct_8002FBB4* unk24;
    bool unk28;
};

#endif
