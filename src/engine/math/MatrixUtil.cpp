// The file name is made up (the original's isn't known).
// A hash table that keeps its chains in its own entries, and the transform helpers: from a
// quaternion, looking at a point, inverting, taking out the scale and multiplying. Then the
// identity and zero transforms. The names are made up; unknown things keep their address names.
#include "engine/math/MatrixUtil.h"
#include "engine/math/Vector3Normalize.h"
#include "engine/objects/parts/IMoveFrame.h"
#include <math.h>

inline Vector3::Vector3() {}

// a_out = a_left x a_right
static inline void Cross(Vector3* a_out, const Vector3* a_left, const Vector3* a_right) {
    a_out->x = a_left->y * a_right->z - a_left->z * a_right->y;
    a_out->y = a_left->z * a_right->x - a_left->x * a_right->z;
    a_out->z = a_left->x * a_right->y - a_left->y * a_right->x;
}

// 0x80093884
HashTable::HashTable(unsigned int a_minCount, unsigned int (*a_hash)(const void* a_key),
                     int (*a_compare)(const void* a_left, const void* a_right)) {
    if (a_minCount < 4) {
        a_minCount = 4;
    }
    m_entries = 0;
    m_freeEntry = 0;
    m_capacity = 0;
    m_minCount = a_minCount;
    m_count = 0;
    m_hash = a_hash;
    m_compare = a_compare;
}

// 0x800938B4
HashTable::~HashTable() {
    if (m_entries != 0) {
        delete[] m_entries;
    }
}

// 0x80093910
void HashTable::Clear() {
    if (m_capacity == 0) {
        return;
    }
    HashTableEntry* entry = m_entries;
    for (unsigned int i = m_capacity; i != 0; i--, entry++) {
        entry->m_flags = 0;
        entry->m_next = 0;
    }
    m_count = 0;
    m_freeEntry = &m_entries[m_capacity - 1];
}

// 0x800939BC
void* HashTable::Insert(void* a_key, void* a_value, bool a_replace) {
    if (m_count >= m_capacity * 3 / 4) {
        Resize(1);
    }
    HashTableEntry* home;
    HashTableEntry* entry;
    unsigned int index = m_hash(a_key) & (m_capacity - 1);
    home = entry = &m_entries[index];
    for (; entry != 0 && (entry->m_flags & HASH_ENTRY_USED); entry = entry->m_next) {
        if (m_compare(a_key, entry->m_key) == 0) {
            if (a_replace) {
                void* oldValue = entry->m_value;
                entry->m_value = a_value;
                return oldValue;
            }
            return a_value;
        }
    }
    if (home != entry) {
        // Its home entry is in use: chain a free entry after it if it holds the same chain,
        // else move what it holds out to the free entry
        unsigned int homeIndex = m_hash(home->m_key) & (m_capacity - 1);
        if (homeIndex == index) {
            m_freeEntry->m_next = home->m_next;
            home->m_next = m_freeEntry;
            home = m_freeEntry;
        } else {
            HashTableEntry* previous = &m_entries[homeIndex];
            while (previous->m_next != home) {
                previous = previous->m_next;
            }
            previous->m_next = m_freeEntry;
            *m_freeEntry = *home;
            home->m_next = 0;
        }
    }
    home->m_key = a_key;
    home->m_value = a_value;
    home->m_flags |= HASH_ENTRY_USED;
    m_count++;
    // On to the next free entry
    while (m_freeEntry->m_flags & HASH_ENTRY_USED) {
        if (m_freeEntry == m_entries) {
            m_freeEntry = &m_entries[m_capacity - 1];
        } else {
            m_freeEntry--;
        }
    }
    return 0;
}

// 0x80093B94
void* HashTable::Find(const void* a_key) {
    if (m_capacity != 0) {
        unsigned int index = m_hash(a_key) & (m_capacity - 1);
        for (HashTableEntry* entry = &m_entries[index]; entry != 0 && (entry->m_flags & HASH_ENTRY_USED);
             entry = entry->m_next) {
            if (m_compare(a_key, entry->m_key) == 0) {
                return entry->m_value;
            }
        }
    }
    return 0;
}

// 0x80093C48
bool HashTable::Resize(int a_grow) {
    unsigned int left = m_capacity;
    unsigned int capacity;
    if (a_grow) {
        capacity = m_capacity << 1;
        if (capacity < m_minCount) {
            capacity = m_minCount;
        }
    } else {
        capacity = m_capacity >> 1;
        if (capacity <= m_minCount) {
            return false;
        }
    }
    HashTableEntry* oldEntries = m_entries;
    HashTableEntry* entry = oldEntries;
    m_entries = new HashTableEntry[capacity];
    m_capacity = capacity;
    HashTableEntry* fresh = m_entries;
    for (unsigned int i = capacity; i != 0; i--, fresh++) {
        fresh->m_key = 0;
        fresh->m_value = 0;
        fresh->m_flags = 0;
        fresh->m_next = 0;
    }
    m_freeEntry = &m_entries[m_capacity - 1];
    m_count = 0;
    // Everything back in
    while (left-- != 0) {
        if (entry->m_flags & HASH_ENTRY_USED) {
            Insert(entry->m_key, entry->m_value, false);
        }
        entry++;
    }
    if (oldEntries != 0) {
        delete[] oldEntries;
    }
    return true;
}

// 0x80093DFC
extern "C" void MatrixFromQuat(RwMatrixTag* a_matrix, const RtQuat* a_rotation) {
    float x2 = 2.0f * a_rotation->imag.x;
    float y2 = 2.0f * a_rotation->imag.y;
    float z2 = 2.0f * a_rotation->imag.z;
    float xw = x2 * a_rotation->real;
    float yw = y2 * a_rotation->real;
    float zw = z2 * a_rotation->real;
    float xx = x2 * a_rotation->imag.x;
    float xy = y2 * a_rotation->imag.x;
    float xz = z2 * a_rotation->imag.x;
    float yy = y2 * a_rotation->imag.y;
    float yz = z2 * a_rotation->imag.y;
    float zz = z2 * a_rotation->imag.z;
    a_matrix->right.x = 1.0f - (yy + zz);
    a_matrix->up.x = xy - zw;
    a_matrix->at.x = xz + yw;
    a_matrix->right.y = xy + zw;
    a_matrix->up.y = 1.0f - (xx + zz);
    a_matrix->at.y = yz - xw;
    a_matrix->right.z = xz - yw;
    a_matrix->up.z = yz + xw;
    a_matrix->at.z = 1.0f - (xx + yy);
    a_matrix->pos.z = 0.0f;
    a_matrix->pos.y = 0.0f;
    a_matrix->pos.x = 0.0f;
}

// 0x80093ED4
void MatrixLookAt(RwMatrixTag* a_matrix, const Vector3* a_eye, const Vector3* a_target,
                  const Vector3* a_up) {
    Vector3 at = *a_target - *a_eye;
    Normalize(at);
    Vector3 right;
    Cross(&right, &at, a_up);
    Normalize(right);
    a_matrix->up.x = at.x;
    a_matrix->up.y = at.y;
    a_matrix->up.z = at.z;
    a_matrix->right.x = right.x;
    a_matrix->right.y = right.y;
    a_matrix->right.z = right.z;
    a_matrix->at.x = right.y * at.z - right.z * at.y;
    a_matrix->at.y = right.z * at.x - right.x * at.z;
    a_matrix->at.z = right.x * at.y - right.y * at.x;
    a_matrix->pos.x = a_eye->x;
    a_matrix->pos.y = a_eye->y;
    a_matrix->pos.z = a_eye->z;
}

// 0x800941A4
void TransformLookAt(Transform* a_matrix, const Vector3* a_eye, const Vector3* a_target,
                     const Vector3* a_up) {
    Vector3 at = *a_target - *a_eye;
    Normalize(at);
    Vector3 right;
    Cross(&right, &at, a_up);
    Normalize(right);
    a_matrix->m_up.x = right.y * at.z - right.z * at.y;
    a_matrix->m_up.y = right.z * at.x - right.x * at.z;
    a_matrix->m_up.z = right.x * at.y - right.y * at.x;
    a_matrix->m_right.x = -right.x;
    a_matrix->m_right.y = -right.y;
    a_matrix->m_right.z = -right.z;
    a_matrix->m_at.x = at.x;
    a_matrix->m_at.y = at.y;
    a_matrix->m_at.z = at.z;
    a_matrix->m_pos.x = a_eye->x;
    a_matrix->m_pos.y = a_eye->y;
    a_matrix->m_pos.z = a_eye->z;
}

// 0x80094480
void MatrixLookAtAxes(RwMatrixTag* a_matrix, const Vector3* a_eye, const Vector3* a_target,
                      const Vector3* a_up, int a_upAxis, int a_atAxis) {
    Matrix look;
    look.flags = 0;
    // The axes picked by number (0-2, or 3-5 for the opposite ways)
    Vector3 upAxis;
    Vector3 atAxis;
    upAxis.x = upAxis.y = upAxis.z = 0.0f;
    atAxis.x = atAxis.y = atAxis.z = 0.0f;
    if (a_upAxis > 2) {
        upAxis[a_upAxis - 3] = -1.0f;
    } else {
        upAxis[a_upAxis] = 1.0f;
    }
    if (a_atAxis > 2) {
        atAxis[a_atAxis - 3] = -1.0f;
    } else {
        atAxis[a_atAxis] = 1.0f;
    }
    Vector3 right;
    Cross(&right, &upAxis, &atAxis);
    a_matrix->up.x = upAxis.x;
    a_matrix->up.y = upAxis.y;
    a_matrix->up.z = upAxis.z;
    a_matrix->right.x = right.x;
    a_matrix->right.y = right.y;
    a_matrix->right.z = right.z;
    a_matrix->at.x = atAxis.x;
    a_matrix->at.y = atAxis.y;
    a_matrix->at.z = atAxis.z;
    a_matrix->pos.x = 0.0f;
    a_matrix->pos.y = 0.0f;
    a_matrix->pos.z = 0.0f;
    MatrixLookAt(&look, a_eye, a_target, a_up);
    MatrixAppend(a_matrix, &look);
}

// 0x800945B8
void MatrixRotate(RwMatrixTag* a_matrix, const RtQuat* a_rotation) {
    Matrix rotation;
    rotation.flags = 0;
    MatrixFromQuat(&rotation, a_rotation);
    MatrixAppend(a_matrix, &rotation);
}

// 0x800946A0
void MatrixPreRotate(RwMatrixTag* a_matrix, const RtQuat* a_rotation) {
    Matrix rotation;
    rotation.flags = 0;
    MatrixFromQuat(&rotation, a_rotation);
    MatrixPrepend(a_matrix, &rotation);
}

// 0x80094788
void TransformInvertRigid(Transform* a_matrix) {
    // The axes are at right angles: the turn's inverse is its transpose
    float swapped = a_matrix->m_right.y;
    a_matrix->m_right.y = a_matrix->m_up.x;
    a_matrix->m_up.x = swapped;
    swapped = a_matrix->m_right.z;
    a_matrix->m_right.z = a_matrix->m_at.x;
    a_matrix->m_at.x = swapped;
    swapped = a_matrix->m_up.z;
    a_matrix->m_up.z = a_matrix->m_at.y;
    a_matrix->m_at.y = swapped;
    a_matrix->m_pos.x = -a_matrix->m_pos.x;
    a_matrix->m_pos.y = -a_matrix->m_pos.y;
    a_matrix->m_pos.z = -a_matrix->m_pos.z;
    float posX = a_matrix->m_right.x * a_matrix->m_pos.x + a_matrix->m_up.x * a_matrix->m_pos.y +
                 a_matrix->m_at.x * a_matrix->m_pos.z;
    float posY = a_matrix->m_right.y * a_matrix->m_pos.x + a_matrix->m_up.y * a_matrix->m_pos.y +
                 a_matrix->m_at.y * a_matrix->m_pos.z;
    float posZ = a_matrix->m_right.z * a_matrix->m_pos.x + a_matrix->m_up.z * a_matrix->m_pos.y +
                 a_matrix->m_at.z * a_matrix->m_pos.z;
    a_matrix->m_pos.x = posX;
    a_matrix->m_pos.y = posY;
    a_matrix->m_pos.z = posZ;
}

// 0x80094840
void MatrixInvert(RwMatrixTag* a_matrix) {
    Matrix copy = *a_matrix;
    TransformInvert((Transform*)a_matrix, (Transform*)&copy);
}

// 0x800948F4
void TransformInvert(Transform* a_out, const Transform* a_in) {
    // The 2x2 determinants of the y and z columns: of the axes, and of each with the position
    float c0a = a_in->m_up.y * a_in->m_at.z;
    float c0b = a_in->m_at.y * a_in->m_up.z;
    float c0 = c0a - c0b;
    float c1a = a_in->m_right.y * a_in->m_at.z;
    float c1b = a_in->m_at.y * a_in->m_right.z;
    float c1 = c1a - c1b;
    float c2a = a_in->m_right.y * a_in->m_up.z;
    float c2b = a_in->m_up.y * a_in->m_right.z;
    float c2 = c2a - c2b;
    float d0a = a_in->m_up.y * a_in->m_pos.z;
    float d0b = a_in->m_pos.y * a_in->m_up.z;
    float d0 = d0a - d0b;
    float d1a = a_in->m_right.y * a_in->m_pos.z;
    float d1b = a_in->m_pos.y * a_in->m_right.z;
    float d1 = d1a - d1b;
    float d2a = a_in->m_at.y * a_in->m_pos.z;
    float d2b = a_in->m_pos.y * a_in->m_at.z;
    float d2 = d2a - d2b;
    float invDet = 1.0f / (a_in->m_right.x * c0 - a_in->m_up.x * c1 + a_in->m_at.x * c2);
    a_out->m_right.x = c0 * invDet;
    a_out->m_right.y = -c1 * invDet;
    a_out->m_right.z = c2 * invDet;
    a_out->m_up.x = invDet * -(a_in->m_up.x * a_in->m_at.z - a_in->m_at.x * a_in->m_up.z);
    a_out->m_up.y = invDet * (a_in->m_right.x * a_in->m_at.z - a_in->m_at.x * a_in->m_right.z);
    a_out->m_up.z = invDet * -(a_in->m_right.x * a_in->m_up.z - a_in->m_up.x * a_in->m_right.z);
    a_out->m_at.y = invDet * -(a_in->m_right.x * a_in->m_at.y - a_in->m_at.x * a_in->m_right.y);
    a_out->m_at.z = invDet * (a_in->m_right.x * a_in->m_up.y - a_in->m_up.x * a_in->m_right.y);
    a_out->m_at.x = invDet * (a_in->m_up.x * a_in->m_at.y - a_in->m_at.x * a_in->m_up.y);
    a_out->m_pos.x = invDet * -(a_in->m_up.x * d2 - a_in->m_at.x * d0 + a_in->m_pos.x * c0);
    a_out->m_pos.y = invDet * (a_in->m_right.x * d2 - a_in->m_at.x * d1 + a_in->m_pos.x * c1);
    a_out->m_pos.z = invDet * -(a_in->m_right.x * d0 - a_in->m_up.x * d1 + a_in->m_pos.x * c2);
}

// 0x80094AF4
void TransformInvertMultiply(Transform* a_out, const Transform* a_first, const Transform* a_second) {
    Transform inverse;
    inverse.m_flags = 0;
    TransformInvert(&inverse, a_first);
    TransformMultiply(a_out, a_second, &inverse);
}

// 0x80094B58
void TransformRemoveScale(Transform* a_matrix, Vector3* a_scale) {
    Vector3 right(a_matrix->m_right.x, a_matrix->m_right.y, a_matrix->m_right.z);
    Vector3 up(a_matrix->m_up.x, a_matrix->m_up.y, a_matrix->m_up.z);
    Vector3 at(a_matrix->m_at.x, a_matrix->m_at.y, a_matrix->m_at.z);
    float scaleX = Normalize(right);
    float scaleY = Normalize(up);
    float scaleZ = Normalize(at);
    if (a_scale != 0) {
        a_scale->x = scaleX;
        a_scale->y = scaleY;
        a_scale->z = scaleZ;
    }
    a_matrix->m_right.x = right.x;
    a_matrix->m_right.y = right.y;
    a_matrix->m_right.z = right.z;
    a_matrix->m_up.x = up.x;
    a_matrix->m_up.y = up.y;
    a_matrix->m_up.z = up.z;
    a_matrix->m_at.x = at.x;
    a_matrix->m_at.y = at.y;
    a_matrix->m_at.z = at.z;
}

// 0x80094F10
void MatrixGetScale(const RwMatrixTag* a_matrix, Vector3* a_scale) {
    Vector3 right(a_matrix->right.x, a_matrix->right.y, a_matrix->right.z);
    Vector3 up(a_matrix->up.x, a_matrix->up.y, a_matrix->up.z);
    Vector3 at(a_matrix->at.x, a_matrix->at.y, a_matrix->at.z);
    a_scale->x = Length(right);
    a_scale->y = Length(up);
    a_scale->z = Length(at);
}

// 0x800951F8
void MatrixAppend(RwMatrixTag* a_matrix, const RwMatrixTag* a_other) {
    RwMatrixTag result;
    result.right.x = a_other->right.x * a_matrix->right.x + a_other->up.x * a_matrix->right.y +
        a_other->at.x * a_matrix->right.z;
    result.up.x = a_other->right.x * a_matrix->up.x + a_other->up.x * a_matrix->up.y +
        a_other->at.x * a_matrix->up.z;
    result.at.x = a_other->right.x * a_matrix->at.x + a_other->up.x * a_matrix->at.y +
        a_other->at.x * a_matrix->at.z;
    result.pos.x = a_other->right.x * a_matrix->pos.x + a_other->up.x * a_matrix->pos.y +
        a_other->at.x * a_matrix->pos.z + a_other->pos.x;
    result.right.y = a_other->right.y * a_matrix->right.x + a_other->up.y * a_matrix->right.y +
        a_other->at.y * a_matrix->right.z;
    result.up.y = a_other->right.y * a_matrix->up.x + a_other->up.y * a_matrix->up.y +
        a_other->at.y * a_matrix->up.z;
    result.at.y = a_other->right.y * a_matrix->at.x + a_other->up.y * a_matrix->at.y +
        a_other->at.y * a_matrix->at.z;
    result.pos.y = a_other->right.y * a_matrix->pos.x + a_other->up.y * a_matrix->pos.y +
        a_other->at.y * a_matrix->pos.z + a_other->pos.y;
    result.right.z = a_other->right.z * a_matrix->right.x + a_other->up.z * a_matrix->right.y +
        a_other->at.z * a_matrix->right.z;
    result.up.z = a_other->right.z * a_matrix->up.x + a_other->up.z * a_matrix->up.y +
        a_other->at.z * a_matrix->up.z;
    result.at.z = a_other->right.z * a_matrix->at.x + a_other->up.z * a_matrix->at.y +
        a_other->at.z * a_matrix->at.z;
    result.pos.z = a_other->right.z * a_matrix->pos.x + a_other->up.z * a_matrix->pos.y +
        a_other->at.z * a_matrix->pos.z + a_other->pos.z;
    a_matrix->right.x = result.right.x;
    a_matrix->up.x = result.up.x;
    a_matrix->at.x = result.at.x;
    a_matrix->pos.x = result.pos.x;
    a_matrix->right.y = result.right.y;
    a_matrix->up.y = result.up.y;
    a_matrix->at.y = result.at.y;
    a_matrix->pos.y = result.pos.y;
    a_matrix->right.z = result.right.z;
    a_matrix->up.z = result.up.z;
    a_matrix->at.z = result.at.z;
    a_matrix->pos.z = result.pos.z;
}

// 0x800953D0
void MatrixPrepend(RwMatrixTag* a_matrix, const RwMatrixTag* a_other) {
    RwMatrixTag result;
    result.right.x = a_matrix->right.x * a_other->right.x + a_matrix->up.x * a_other->right.y +
        a_matrix->at.x * a_other->right.z;
    result.up.x = a_matrix->right.x * a_other->up.x + a_matrix->up.x * a_other->up.y +
        a_matrix->at.x * a_other->up.z;
    result.at.x = a_matrix->right.x * a_other->at.x + a_matrix->up.x * a_other->at.y +
        a_matrix->at.x * a_other->at.z;
    result.pos.x = a_matrix->right.x * a_other->pos.x + a_matrix->up.x * a_other->pos.y +
        a_matrix->at.x * a_other->pos.z + a_matrix->pos.x;
    result.right.y = a_matrix->right.y * a_other->right.x + a_matrix->up.y * a_other->right.y +
        a_matrix->at.y * a_other->right.z;
    result.up.y = a_matrix->right.y * a_other->up.x + a_matrix->up.y * a_other->up.y +
        a_matrix->at.y * a_other->up.z;
    result.at.y = a_matrix->right.y * a_other->at.x + a_matrix->up.y * a_other->at.y +
        a_matrix->at.y * a_other->at.z;
    result.pos.y = a_matrix->right.y * a_other->pos.x + a_matrix->up.y * a_other->pos.y +
        a_matrix->at.y * a_other->pos.z + a_matrix->pos.y;
    result.right.z = a_matrix->right.z * a_other->right.x + a_matrix->up.z * a_other->right.y +
        a_matrix->at.z * a_other->right.z;
    result.up.z = a_matrix->right.z * a_other->up.x + a_matrix->up.z * a_other->up.y +
        a_matrix->at.z * a_other->up.z;
    result.at.z = a_matrix->right.z * a_other->at.x + a_matrix->up.z * a_other->at.y +
        a_matrix->at.z * a_other->at.z;
    result.pos.z = a_matrix->right.z * a_other->pos.x + a_matrix->up.z * a_other->pos.y +
        a_matrix->at.z * a_other->pos.z + a_matrix->pos.z;
    a_matrix->right.x = result.right.x;
    a_matrix->up.x = result.up.x;
    a_matrix->at.x = result.at.x;
    a_matrix->pos.x = result.pos.x;
    a_matrix->right.y = result.right.y;
    a_matrix->up.y = result.up.y;
    a_matrix->at.y = result.at.y;
    a_matrix->pos.y = result.pos.y;
    a_matrix->right.z = result.right.z;
    a_matrix->up.z = result.up.z;
    a_matrix->at.z = result.at.z;
    a_matrix->pos.z = result.pos.z;
}

// 0x80095608
void TransformMultiply(Transform* a_out, const Transform* a_first, const Transform* a_second) {
    a_out->m_right.x = a_first->m_right.x * a_second->m_right.x +
        a_first->m_up.x * a_second->m_right.y +
        a_first->m_at.x * a_second->m_right.z;
    a_out->m_up.x = a_first->m_right.x * a_second->m_up.x + a_first->m_up.x * a_second->m_up.y +
        a_first->m_at.x * a_second->m_up.z;
    a_out->m_at.x = a_first->m_right.x * a_second->m_at.x + a_first->m_up.x * a_second->m_at.y +
        a_first->m_at.x * a_second->m_at.z;
    a_out->m_pos.x = a_first->m_right.x * a_second->m_pos.x + a_first->m_up.x * a_second->m_pos.y +
        a_first->m_at.x * a_second->m_pos.z + a_first->m_pos.x;
    a_out->m_right.y = a_first->m_right.y * a_second->m_right.x +
        a_first->m_up.y * a_second->m_right.y +
        a_first->m_at.y * a_second->m_right.z;
    a_out->m_up.y = a_first->m_right.y * a_second->m_up.x + a_first->m_up.y * a_second->m_up.y +
        a_first->m_at.y * a_second->m_up.z;
    a_out->m_at.y = a_first->m_right.y * a_second->m_at.x + a_first->m_up.y * a_second->m_at.y +
        a_first->m_at.y * a_second->m_at.z;
    a_out->m_pos.y = a_first->m_right.y * a_second->m_pos.x + a_first->m_up.y * a_second->m_pos.y +
        a_first->m_at.y * a_second->m_pos.z + a_first->m_pos.y;
    a_out->m_right.z = a_first->m_right.z * a_second->m_right.x +
        a_first->m_up.z * a_second->m_right.y +
        a_first->m_at.z * a_second->m_right.z;
    a_out->m_up.z = a_first->m_right.z * a_second->m_up.x + a_first->m_up.z * a_second->m_up.y +
        a_first->m_at.z * a_second->m_up.z;
    a_out->m_at.z = a_first->m_right.z * a_second->m_at.x + a_first->m_up.z * a_second->m_at.y +
        a_first->m_at.z * a_second->m_at.z;
    a_out->m_pos.z = a_first->m_right.z * a_second->m_pos.x + a_first->m_up.z * a_second->m_pos.y +
        a_first->m_at.z * a_second->m_pos.z + a_first->m_pos.z;
}

Matrix g_identityMatrix = Matrix(1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f,
                                 0.0f, 1.0f, 0.0f);
Matrix g_zeroMatrix = Matrix(0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
                             0.0f, 0.0f, 0.0f);
