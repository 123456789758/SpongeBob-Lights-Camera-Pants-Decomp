#ifndef ENGINE_XMLDOCUMENT_H
#define ENGINE_XMLDOCUMENT_H

// The file name is made up (the original's isn't known).
// XML documents, their elements and attributes (XmlDocument.cpp). The names are made up; the
// functions not named yet keep their address names.

#include "engine/memory/EngineHeap.h"
#include "engine/util/SharedString.h"
#include "engine/files/Streams.h"
#include "engine/util/ListHead.h"

class XmlDocument;

// An element's attribute: a link in its list, and its name and value
struct XmlAttribute : public ListLink {
    XmlAttribute() {
        m_name = 0;
        m_value = 0;
    }
    /* 0x08 */ char* m_name;
    /* 0x0C */ char* m_value;
};

// An XML element's attributes: the document whose memory they are in, and the list
class XmlAttributes {
public:
    XmlAttributes() {
        m_document = 0;
    }
    // Frees them all
    void Clear();
    // The value of the attribute with the given name
    const char* Get(const char* a_name);
    // Sets the attribute with the given name
    void Set(const char* a_name, const char* a_value);

    // The first attribute and the one after another (NULL at the end)
    XmlAttribute* FirstAttribute() {
        return m_list.IsEmpty() ? 0 : static_cast<XmlAttribute*>(m_list.GetFirst());
    }
    XmlAttribute* NextAttribute(XmlAttribute* a_attribute) {
        return m_list.m_prev == a_attribute ? 0 : static_cast<XmlAttribute*>(a_attribute->m_next);
    }

    /* 0x00 */ XmlDocument* m_document;
    /* 0x04 */ ListHead m_list;
};

// A string made from the document's memory
struct XmlElementText {
    /* 0x00 */ char* m_chars;
};

// An XML element: a link in its parent's list of children, its attributes, name, text, parent, its
// children and the document it is in
class XmlElement : public ListLink {
public:
    // Frees it and everything in it
    void Destroy();
    // Names it
    void SetName(const char* a_name);
    // The first of its children that has the given name (NULL if none)
    XmlElement* FindChild(const char* a_name);
    // The next element (NULL at the end) and an element made a child of this one
    XmlElement* NextSibling();
    XmlElement* AddChild();
    // Takes a child out of its list (if it is this one's) and takes it out of its parent
    bool RemoveChild(XmlElement* a_child);
    void Unlink();
    // Gives it a copy of a text in place of the one it has
    void SetText(const char* a_text);
    // Adds a text to the end of the one it has
    void AddText(const char* a_text);
    // Makes an element the last of its children
    void AppendChild(XmlElement* a_child) {
        a_child->m_prev = m_children.m_prev;
        a_child->m_next = &m_children;
        m_children.m_prev->m_next = a_child;
        m_children.m_prev = a_child;
        a_child->m_parent = this;
    }
    // 0x800A0220
    // The first child (NULL if none)
    XmlElement* FirstChild() {
        return m_children.IsEmpty() ? 0 : static_cast<XmlElement*>(m_children.GetFirst());
    }

    /* 0x08 */ XmlAttributes m_attributes;
    /* 0x14 */ XmlElementText m_name;
    /* 0x18 */ char* m_text;
    /* 0x1C */ XmlElement* m_parent;
    /* 0x20 */ ListHead m_children;
    /* 0x28 */ XmlDocument* m_document;
};

// An XML document: its root element, and the memory all of it is in
class XmlDocument {
public:
    XmlDocument();
    ~XmlDocument();
    // Empties it
    void Clear();
    // Gets memory
    void* Alloc(int a_size) {
        return m_allocator.Alloc(a_size);
    }
    // 0x800A023C
    // Gives memory back
    void Free(void* a_memory) {
        m_allocator.Free(a_memory);
    }
    // Makes an element
    XmlElement* NewElement();
    // Reads it from a file, and writes it to one
    bool Load(ArchiveFile* a_file);
    bool Save(FileStream* a_file);

    /* 0x00 */ XmlElement* m_root;
    /* 0x04 */ PoolAllocator m_allocator;
};

#endif
