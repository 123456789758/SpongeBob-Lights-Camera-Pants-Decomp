#ifndef ENGINE_AVLTREE_H
#define ENGINE_AVLTREE_H

// The file name is made up (the original's isn't known).
// A balanced (AVL) tree of any type, built on the nodes and rotations of Clock.h. The names
// are made up; unknown things keep their address names.

#include "engine/util/Clock.h"

// A balanced tree of T, ordered by T's difference
template <class T>
class AvlTree {
public:
    struct Node : public AvlNode {
        Node() {
            m_right = 0;
            m_left = 0;
            m_balance = AVL_EVEN;
        }
        Node* Left() const { return static_cast<Node*>(m_left); }
        Node* Right() const { return static_cast<Node*>(m_right); }

        /* 0x0C */ T m_value;  // the value
    };

    // 0x80030048
    AvlTree();
    // 0x80030064
    virtual ~AvlTree();

    // Puts the node in (if an equal one is in already, returns the root and leaves the tree)
    Node* Insert(Node* a_node);
    // Takes out the node equal to a_node; returns it (NULL if none)
    Node* Remove(Node* a_node);
    // The node holding a_key (NULL if none)
    Node* Find(const T& a_key);
    // The recursive parts, both giving the new root. a_grown: whether the tree got taller (-1: an
    // equal node is in already); a_shrunk: whether it got shorter.
    static Node* InsertNode(Node* a_root, Node* a_node, int* a_grown);
    static Node* RemoveNode(Node** a_root, Node* a_node, int* a_shrunk);

    /* 0x04 */ Node* m_root;
    /* 0x08 */ int m_count;
};

// 0x80030048
template <class T>
AvlTree<T>::AvlTree() {
    m_root = 0;
    m_count = 0;
}
// 0x80030064
template <class T>
AvlTree<T>::~AvlTree() {}

// 0x800300AC
template <class T>
typename AvlTree<T>::Node* AvlTree<T>::Insert(Node* a_node) {
    int grown = 0;
    Node* root = InsertNode(m_root, a_node, &grown);
    if (grown == -1) {
        return root;
    }
    m_root = root;
    m_count++;
    return 0;
}
// 0x8003010C
template <class T>
typename AvlTree<T>::Node* AvlTree<T>::Remove(Node* a_node) {
    int shrunk = 0;
    Node* removed = RemoveNode(&m_root, a_node, &shrunk);
    if (removed != 0) {
        m_count--;
    }
    return removed;
}
// 0x8003015C
template <class T>
typename AvlTree<T>::Node* AvlTree<T>::Find(const T& a_key) {
    for (Node* node = m_root; node != 0;) {
        int difference = node->m_value - a_key;
        if (difference == 0) {
            return node;
        }
        if (difference < 0) {
            node = node->Right();
        } else {
            node = node->Left();
        }
    }
    return 0;
}

// 0x800301B0
template <class T>
typename AvlTree<T>::Node* AvlTree<T>::InsertNode(Node* a_root, Node* a_node,
                                                  int* a_grown) {
    if (a_root == 0) {
        a_node->m_right = 0;
        a_node->m_left = 0;
        a_node->m_balance = AVL_EVEN;
        *a_grown = 1;
        return a_node;
    }
    int difference = a_node->m_value - a_root->m_value;
    if (difference == 0) {
        *a_grown = -1;
        return a_root;
    }
    if (difference < 0) {
        a_root->m_left = InsertNode(a_root->Left(), a_node, a_grown);
        if (*a_grown > 0) {
            switch (a_root->m_balance) {
            case AVL_LEFT_HEAVY:
                a_root = static_cast<Node*>(AvlRebalanceLeftGrown(a_root, a_grown));
                break;
            case AVL_EVEN:
                a_root->m_balance = AVL_LEFT_HEAVY;
                break;
            case AVL_RIGHT_HEAVY:
                a_root->m_balance = AVL_EVEN;
                *a_grown = 0;
                break;
            }
        }
    } else {
        a_root->m_right = InsertNode(a_root->Right(), a_node, a_grown);
        if (*a_grown > 0) {
            switch (a_root->m_balance) {
            case AVL_RIGHT_HEAVY:
                a_root = static_cast<Node*>(AvlRebalanceRightGrown(a_root, a_grown));
                break;
            case AVL_EVEN:
                a_root->m_balance = AVL_RIGHT_HEAVY;
                break;
            case AVL_LEFT_HEAVY:
                a_root->m_balance = AVL_EVEN;
                *a_grown = 0;
                break;
            }
        }
    }
    return a_root;
}

// 0x80030328
template <class T>
typename AvlTree<T>::Node* AvlTree<T>::RemoveNode(Node** a_root, Node* a_node,
                                                  int* a_shrunk) {
    *a_shrunk = 1;
    Node* node = *a_root;
    if (node == 0) {
        *a_shrunk = 0;
        return 0;
    }
    int difference = a_node->m_value - node->m_value;
    if (difference < 0) {
        Node* found = RemoveNode((Node**)&node->m_left, a_node, a_shrunk);
        if (*a_shrunk == 1) {
            *a_root = static_cast<Node*>(AvlRebalanceLeftShrunk(*a_root, a_shrunk));
        }
        return found;
    } else if (difference == 0) {
        // Takes it out, putting the nearest node on one side in its place
        AvlNode** left = &node->m_left;
        if (node->m_left != 0 && AvlReplaceWithLast((AvlNode**)a_root, left, a_shrunk)) {
            (*a_root)->m_left = node->m_left;
            if (*a_shrunk == 1) {
                *a_root = static_cast<Node*>(AvlRebalanceLeftShrunk(*a_root, a_shrunk));
            }
            return node;
        } else if ((*a_root)->m_right != 0 &&
                   AvlReplaceWithFirst((AvlNode**)a_root, &(*a_root)->m_right, a_shrunk)) {
            (*a_root)->m_right = node->m_right;
            if (*a_shrunk == 1) {
                *a_root = static_cast<Node*>(AvlRebalanceRightShrunk(*a_root, a_shrunk));
            }
            return node;
        } else {
            *a_root = 0;
        }
    } else {
        node = RemoveNode((Node**)&node->m_right, a_node, a_shrunk);
        if (*a_shrunk == 1) {
            *a_root = static_cast<Node*>(AvlRebalanceRightShrunk(*a_root, a_shrunk));
        }
    }
    return node;
}

// Walks a tree in order, keeping the way down on a stack, each node with how far it has got
template <class T>
struct AvlTreeIterator {
    typedef typename AvlTree<T>::Node Node;

    // What's next for a node on the stack
    enum { GO_LEFT, VISIT, GO_RIGHT, DONE };

    AvlTreeIterator() : m_depth(0) {}
    AvlTreeIterator(const AvlTree<T>* a_tree) : m_depth(0) {
        Begin(a_tree);
    }
    // Starts at the first node
    void Begin(const AvlTree<T>* a_tree) {
        m_depth = 0;
        if (a_tree->m_root != 0) {
            m_stack[m_depth].m_node = a_tree->m_root;
            m_stack[m_depth].m_state = GO_LEFT;
            m_depth++;
            Next();
        }
    }
    bool IsValid() const { return m_depth > 0; }
    Node* Get() const {
        if (m_depth > 0) {
            return m_stack[m_depth - 1].m_node;
        }
        return 0;
    }
    void Next() {
        for (;;) {
            if (m_depth == 0) {
                break;
            }
            m_depth--;
            Node* node = m_stack[m_depth].m_node;
            int state = m_stack[m_depth].m_state;
            if (state == GO_LEFT) {
                while (node != 0) {
                    m_stack[m_depth].m_node = node;
                    node = node->Left();
                    m_stack[m_depth].m_state = VISIT;
                    m_depth++;
                }
            } else if (state == VISIT) {
                m_stack[m_depth].m_node = node;
                m_stack[m_depth].m_state = GO_RIGHT;
                m_depth++;
                return;
            } else if (state == GO_RIGHT) {
                Node* child = node->Right();
                if (child != 0) {
                    m_stack[m_depth].m_node = node;
                    m_stack[m_depth].m_state = DONE;
                    m_depth++;
                    while (child != 0) {
                        m_stack[m_depth].m_node = child;
                        child = child->Left();
                        m_stack[m_depth].m_state = VISIT;
                        m_depth++;
                    }
                }
            }
        }
    }

    /* 0x00 */ struct {
        /* 0x00 */ Node* m_node;
        /* 0x04 */ int m_state;
    } m_stack[32];
    /* 0x100 */ int m_depth;
};

#endif
