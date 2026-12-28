#ifndef ENGINE_TREENODE_H
#define ENGINE_TREENODE_H

// The file name is made up (the original's isn't known).
// Linked trees: a node knows its parent, its siblings and, if it can have any, its children. The
// names are made up; unknown things keep their address names.

template <class T>
struct TreeNode;

// A node that can be a child
template <class T>
struct TreeChild {
    TreeChild() {
        m_parent = 0;
        m_next = 0;
        m_prev = 0;
    }
    // 0x80023FAC
    // The next sibling (NULL at the end)
    T* GetNextSibling() { return static_cast<T*>(m_next); }
    // Takes it off its parent
    void Detach() {
        if (m_parent != 0) {
            if (m_prev != 0) {
                m_prev->m_next = m_next;
            }
            if (m_next != 0) {
                m_next->m_prev = m_prev;
            }
            if (static_cast<TreeNode<T>*>(m_parent)->m_firstChild == this) {
                static_cast<TreeNode<T>*>(m_parent)->m_firstChild = m_next;
            }
            if (static_cast<TreeNode<T>*>(m_parent)->m_lastChild == this) {
                static_cast<TreeNode<T>*>(m_parent)->m_lastChild = m_prev;
            }
        }
        m_next = 0;
        m_prev = 0;
        m_parent = 0;
    }

    /* 0x00 */ TreeChild* m_parent;    // the parent
    /* 0x04 */ TreeChild* m_next;
    /* 0x08 */ TreeChild* m_prev;
};

// A node that can have children too
template <class T>
struct TreeNode : public TreeChild<T> {
    TreeNode() {
        m_firstChild = 0;
        m_lastChild = 0;
    }
    // Moves a_child to the end of this node's children
    void AppendChild(TreeChild<T>* a_child) {
        if (a_child->m_parent != 0) {
            a_child->Detach();
        }
        a_child->m_prev = m_lastChild;
        a_child->m_next = 0;
        if (a_child->m_prev != 0) {
            a_child->m_prev->m_next = a_child;
        } else {
            m_firstChild = a_child;
        }
        m_lastChild = a_child;
        a_child->m_parent = this;
    }
    // 0x80023FC0
    // The first child (NULL if none)
    T* GetFirstChild() { return static_cast<T*>(m_firstChild); }

    /* 0x0C */ TreeChild<T>* m_firstChild;
    /* 0x10 */ TreeChild<T>* m_lastChild;
};

#endif
