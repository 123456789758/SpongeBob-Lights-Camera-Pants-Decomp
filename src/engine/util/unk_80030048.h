#ifndef ENGINE_UNK_80030048_H
#define ENGINE_UNK_80030048_H

#include "engine/util/unk_8009C08C.h"

// A balanced tree of any type, built on unk_8009C08C.h's AVL nodes and rotations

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

        /* 0x0C */ T unkC;
    };

    // 0x80030048
    Struct_80030048();
    // 0x80030064
    virtual ~Struct_80030048();

    // Puts n in (giving back the root if one like it is in already)
    Node* fn_800300AC(Node* n);
    // Takes n out, giving back what was taken (0 if nothing was)
    Node* fn_8003010C(Node* n);
    // The node holding key (0 if none)
    Node* fn_8003015C(const T& key);
    // Puts n in under root (grown: whether the tree got taller, -1 if one like it is in), and takes
    // n out from under *root (shrunk: whether it got shorter); both give the new root
    static Node* fn_800301B0(Node* root, Node* n, int* grown);
    static Node* fn_80030328(Node** root, Node* n, int* shrunk);

    /* 0x04 */ Node* unk4;
    /* 0x08 */ int unk8;
};

// 0x80030048
template <class T>
Struct_80030048<T>::Struct_80030048() {
    unk4 = 0;
    unk8 = 0;
}
// 0x80030064
template <class T>
Struct_80030048<T>::~Struct_80030048() {}

// 0x800300AC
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
// 0x8003010C
template <class T>
typename Struct_80030048<T>::Node* Struct_80030048<T>::fn_8003010C(Node* n) {
    int shrunk = 0;
    Node* removed = fn_80030328(&unk4, n, &shrunk);
    if (removed != 0) {
        unk8--;
    }
    return removed;
}
// 0x8003015C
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

// 0x800301B0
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

// 0x80030328
template <class T>
typename Struct_80030048<T>::Node* Struct_80030048<T>::fn_80030328(Node** root, Node* n, int* shrunk) {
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
        Struct_8009C980** left = &r->unk4;
        if (r->unk4 != 0 && fn_8009CDCC((Struct_8009C980**)root, left, shrunk)) {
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

    Struct_80030048_Iter() : unk100(0) {}
    Struct_80030048_Iter(const Struct_80030048<T>* tree) : unk100(0) {
        fn_begin(tree);
    }
    // Starts at tree's first node
    void fn_begin(const Struct_80030048<T>* tree) {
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
    Node* fn_get() const {
        if (unk100 > 0) {
            return unk0[unk100 - 1].unk0;
        }
        return 0;
    }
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

    /* 0x00 */ struct {
        /* 0x00 */ Node* unk0;
        /* 0x04 */ int unk4;
    } unk0[32];
    /* 0x100 */ int unk100;
};

#endif
