// The file name is made up (the original's isn't known).
// Oriented box tests: a box's extents through a rotation, box vs box by separating axes, and sphere
// vs box; and the out-of-line constructor of the vector type Vector3. The names are made up;
// unknown things keep their address names.

#include <math.h>
#include "engine/EngineTypes.h"
#include "engine/macros.h"
#include "engine/physics/CollisionGeometry.h"

// 0x80007BC8
// The half extents along the world axes of a box with these half extents, rotated by a_matrix
void GetRotatedExtent(const Vector3Inline* a_extent, const float (*a_matrix)[4], Vector3Inline* a_out) {
    a_out->x = a_extent->x * fabsf(a_matrix[0][0]) + a_extent->y * fabsf(a_matrix[1][0]) +
               a_extent->z * fabsf(a_matrix[2][0]);
    a_out->y = a_extent->x * fabsf(a_matrix[0][1]) + a_extent->y * fabsf(a_matrix[1][1]) +
               a_extent->z * fabsf(a_matrix[2][1]);
    a_out->z = a_extent->x * fabsf(a_matrix[0][2]) + a_extent->y * fabsf(a_matrix[1][2]) +
               a_extent->z * fabsf(a_matrix[2][2]);
}

// 0x80007C74
Vector3::Vector3() {}

// This function isn't in the game. The linker stripped whatever used 0.0f here: what it did is
// unknown, and the name and the body are a guess
static float dummy() {
    return 0.0f;
}

// 0x80007C78
// By separating axes: each box's three axes, then the nine crosses of them (unless two axes are
// nearly parallel, when those tests are unreliable and the boxes count as touching)
bool OrientedBoxesOverlap(const OrientedBox* a_first, const OrientedBox* a_second) {
    float cosines[3][3];
    float absCosines[3][3];
    float along0;
    float along1;
    float along2;
    float distance;
    float firstRadius;
    float secondRadius;
    float reach;
    int i;
    const float cutoff = 0.999999f;
    bool parallel = false;
    Vector3Inline offset = a_second->m_center - a_first->m_center;

    for (i = 0; i < ARRAY_SIZE(a_second->m_axes); i++) {
        cosines[0][i] = Dot(a_first->m_axes[0], a_second->m_axes[i]);
        absCosines[0][i] = fabsf(cosines[0][i]);
        if (absCosines[0][i] > cutoff) {
            parallel = true;
        }
    }
    along0 = Dot(a_first->m_axes[0], offset);
    distance = fabsf(along0);
    secondRadius = a_second->m_halfExtents.x * absCosines[0][0] + a_second->m_halfExtents.y * absCosines[0][1] +
                   a_second->m_halfExtents.z * absCosines[0][2];
    reach = a_first->m_halfExtents.x + secondRadius;
    if (distance > reach) {
        return false;
    }

    for (i = 0; i < ARRAY_SIZE(a_second->m_axes); i++) {
        cosines[1][i] = Dot(a_first->m_axes[1], a_second->m_axes[i]);
        absCosines[1][i] = fabsf(cosines[1][i]);
        if (absCosines[1][i] > cutoff) {
            parallel = true;
        }
    }
    along1 = Dot(a_first->m_axes[1], offset);
    distance = fabsf(along1);
    secondRadius = a_second->m_halfExtents.x * absCosines[1][0] + a_second->m_halfExtents.y * absCosines[1][1] +
                   a_second->m_halfExtents.z * absCosines[1][2];
    reach = a_first->m_halfExtents.y + secondRadius;
    if (distance > reach) {
        return false;
    }

    for (i = 0; i < ARRAY_SIZE(a_second->m_axes); i++) {
        cosines[2][i] = Dot(a_first->m_axes[2], a_second->m_axes[i]);
        absCosines[2][i] = fabsf(cosines[2][i]);
        if (absCosines[2][i] > cutoff) {
            parallel = true;
        }
    }
    along2 = Dot(a_first->m_axes[2], offset);
    distance = fabsf(along2);
    secondRadius = a_second->m_halfExtents.x * absCosines[2][0] + a_second->m_halfExtents.y * absCosines[2][1] +
                   a_second->m_halfExtents.z * absCosines[2][2];
    reach = a_first->m_halfExtents.z + secondRadius;
    if (distance > reach) {
        return false;
    }

    distance = fabsf(Dot(a_second->m_axes[0], offset));
    firstRadius = a_first->m_halfExtents.x * absCosines[0][0] + a_first->m_halfExtents.y * absCosines[1][0] +
                  a_first->m_halfExtents.z * absCosines[2][0];
    reach = firstRadius + a_second->m_halfExtents.x;
    if (distance > reach) {
        return false;
    }

    distance = fabsf(Dot(a_second->m_axes[1], offset));
    firstRadius = a_first->m_halfExtents.x * absCosines[0][1] + a_first->m_halfExtents.y * absCosines[1][1] +
                  a_first->m_halfExtents.z * absCosines[2][1];
    reach = firstRadius + a_second->m_halfExtents.y;
    if (distance > reach) {
        return false;
    }

    distance = fabsf(Dot(a_second->m_axes[2], offset));
    firstRadius = a_first->m_halfExtents.x * absCosines[0][2] + a_first->m_halfExtents.y * absCosines[1][2] +
                  a_first->m_halfExtents.z * absCosines[2][2];
    reach = firstRadius + a_second->m_halfExtents.z;
    if (distance > reach) {
        return false;
    }

    if (parallel) {
        return true;
    }

    distance = fabsf(along2 * cosines[1][0] - along1 * cosines[2][0]);
    firstRadius = a_first->m_halfExtents.y * absCosines[2][0] + a_first->m_halfExtents.z * absCosines[1][0];
    secondRadius = a_second->m_halfExtents.y * absCosines[0][2] + a_second->m_halfExtents.z * absCosines[0][1];
    reach = firstRadius + secondRadius;
    if (distance > reach) {
        return false;
    }

    distance = fabsf(along2 * cosines[1][1] - along1 * cosines[2][1]);
    firstRadius = a_first->m_halfExtents.y * absCosines[2][1] + a_first->m_halfExtents.z * absCosines[1][1];
    secondRadius = a_second->m_halfExtents.x * absCosines[0][2] + a_second->m_halfExtents.z * absCosines[0][0];
    reach = firstRadius + secondRadius;
    if (distance > reach) {
        return false;
    }

    distance = fabsf(along2 * cosines[1][2] - along1 * cosines[2][2]);
    firstRadius = a_first->m_halfExtents.y * absCosines[2][2] + a_first->m_halfExtents.z * absCosines[1][2];
    secondRadius = a_second->m_halfExtents.x * absCosines[0][1] + a_second->m_halfExtents.y * absCosines[0][0];
    reach = firstRadius + secondRadius;
    if (distance > reach) {
        return false;
    }

    distance = fabsf(along0 * cosines[2][0] - along2 * cosines[0][0]);
    firstRadius = a_first->m_halfExtents.x * absCosines[2][0] + a_first->m_halfExtents.z * absCosines[0][0];
    secondRadius = a_second->m_halfExtents.y * absCosines[1][2] + a_second->m_halfExtents.z * absCosines[1][1];
    reach = firstRadius + secondRadius;
    if (distance > reach) {
        return false;
    }

    distance = fabsf(along0 * cosines[2][1] - along2 * cosines[0][1]);
    firstRadius = a_first->m_halfExtents.x * absCosines[2][1] + a_first->m_halfExtents.z * absCosines[0][1];
    secondRadius = a_second->m_halfExtents.x * absCosines[1][2] + a_second->m_halfExtents.z * absCosines[1][0];
    reach = firstRadius + secondRadius;
    if (distance > reach) {
        return false;
    }

    distance = fabsf(along0 * cosines[2][2] - along2 * cosines[0][2]);
    firstRadius = a_first->m_halfExtents.x * absCosines[2][2] + a_first->m_halfExtents.z * absCosines[0][2];
    secondRadius = a_second->m_halfExtents.x * absCosines[1][1] + a_second->m_halfExtents.y * absCosines[1][0];
    reach = firstRadius + secondRadius;
    if (distance > reach) {
        return false;
    }

    distance = fabsf(along1 * cosines[0][0] - along0 * cosines[1][0]);
    firstRadius = a_first->m_halfExtents.x * absCosines[1][0] + a_first->m_halfExtents.y * absCosines[0][0];
    secondRadius = a_second->m_halfExtents.y * absCosines[2][2] + a_second->m_halfExtents.z * absCosines[2][1];
    reach = firstRadius + secondRadius;
    if (distance > reach) {
        return false;
    }

    distance = fabsf(along1 * cosines[0][1] - along0 * cosines[1][1]);
    firstRadius = a_first->m_halfExtents.x * absCosines[1][1] + a_first->m_halfExtents.y * absCosines[0][1];
    secondRadius = a_second->m_halfExtents.x * absCosines[2][2] + a_second->m_halfExtents.z * absCosines[2][0];
    reach = firstRadius + secondRadius;
    if (distance > reach) {
        return false;
    }

    distance = fabsf(along1 * cosines[0][2] - along0 * cosines[1][2]);
    firstRadius = a_first->m_halfExtents.x * absCosines[1][2] + a_first->m_halfExtents.y * absCosines[0][2];
    secondRadius = a_second->m_halfExtents.x * absCosines[2][1] + a_second->m_halfExtents.y * absCosines[2][0];
    reach = firstRadius + secondRadius;
    if (distance > reach) {
        return false;
    }

    return true;
}

// 0x800083E4
// Sphere vs box: true when the box's nearest point is within the radius
//! @bug: turns the sphere's center by the box's axes instead of into the box's frame, so it is only
//! right for a box that isn't rotated. Nothing uses this: no sphere in the game meets a rotated
//! box trigger
bool SphereTouchesOrientedBox(float a_radius, const Vector3Inline* a_center, const OrientedBox* a_box) {
    Vector3Inline local;
#if FIX_BUGS
    // How far along each of the box's axes, from the box's center (where the loop below measures from)
    Vector3Inline offset = *a_center - a_box->m_center;
    local.x = a_box->m_center.x + Dot(a_box->m_axes[0], offset);
    local.y = a_box->m_center.y + Dot(a_box->m_axes[1], offset);
    local.z = a_box->m_center.z + Dot(a_box->m_axes[2], offset);
#else
    local.x = a_center->x * a_box->m_axes[0].x + a_center->y * a_box->m_axes[1].x + a_center->z * a_box->m_axes[2].x;
    local.y = a_center->x * a_box->m_axes[0].y + a_center->y * a_box->m_axes[1].y + a_center->z * a_box->m_axes[2].y;
    local.z = a_center->x * a_box->m_axes[0].z + a_center->y * a_box->m_axes[1].z + a_center->z * a_box->m_axes[2].z;
#endif
    float distanceSq = 0.0f;
    for (int i = 0; i < 3; i++) {
        float low = a_box->m_center[i] - a_box->m_halfExtents[i];
        if (local[i] < low) {
            float excess = local[i] - low;
            distanceSq += excess * excess;
        } else {
            float high = a_box->m_center[i] + a_box->m_halfExtents[i];
            if (local[i] > high) {
                float excess = local[i] - high;
                distanceSq += excess * excess;
            }
        }
    }
    return distanceSq <= a_radius * a_radius;
}
