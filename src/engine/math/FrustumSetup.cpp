// The file name is made up (the original's isn't known).
// Color blending, CRC-32, and setting up view frustums: perspective, orthographic, from planes and
// through a polygon (a portal). The names are made up; unknown things keep their address names.
#include "engine/math/FrustumSetup.h"
#include "engine/math/Vector3Normalize.h"
#include "engine/macros.h"
#include "engine/math/VectorOps.h"
#include <math.h>

inline Vector3::Vector3() {}

static inline float Dot(Vector3& a_left, Vector3& a_right) {
    return a_left.x * a_right.x + a_left.y * a_right.y + a_left.z * a_right.z;
}

// a_out = a_base + a_direction * a_scale
static inline void ScaleAdd(Vector3* a_out, Vector3& a_base, Vector3& a_direction,
                            float a_scale) {
    a_out->x = a_direction.x * a_scale + a_base.x;
    a_out->y = a_direction.y * a_scale + a_base.y;
    a_out->z = a_direction.z * a_scale + a_base.z;
}

// The plane through a_point with a_normal
static inline void SetPlane(Plane* a_plane, const Vector3& a_normal, Vector3& a_point) {
    a_plane->m_distance = Dot((Vector3&)a_normal, a_point);
    a_plane->m_normal = a_normal;
}

// Where the line a_origin + a_direction * t meets a_plane; false if it runs along it
static inline bool Intersect(float* a_distance, const Plane* a_plane, Vector3& a_origin,
                             Vector3& a_direction) {
    float along = Dot((Vector3&)a_plane->m_normal, a_direction);
    if (fabsf(along) < 1e-6f) {
        return false;
    }
    *a_distance = -((Dot((Vector3&)a_plane->m_normal, a_origin) - a_plane->m_distance) / along);
    return true;
}

// The same, with the point in a_out
static inline bool Intersect(Vector3* a_out, float* a_distance, const Plane* a_plane,
                             Vector3& a_origin, Vector3& a_direction) {
    if (Intersect(a_distance, a_plane, a_origin, a_direction)) {
        ScaleAdd(a_out, a_origin, a_direction, *a_distance);
        return true;
    }
    return false;
}

// The CRC-32 table (polynomial 0xEDB88320)
unsigned int g_crc32Table[256] = {
    0x00000000, 0x77073096, 0xEE0E612C, 0x990951BA, 0x076DC419, 0x706AF48F, 0xE963A535, 0x9E6495A3,
    0x0EDB8832, 0x79DCB8A4, 0xE0D5E91E, 0x97D2D988, 0x09B64C2B, 0x7EB17CBD, 0xE7B82D07, 0x90BF1D91,
    0x1DB71064, 0x6AB020F2, 0xF3B97148, 0x84BE41DE, 0x1ADAD47D, 0x6DDDE4EB, 0xF4D4B551, 0x83D385C7,
    0x136C9856, 0x646BA8C0, 0xFD62F97A, 0x8A65C9EC, 0x14015C4F, 0x63066CD9, 0xFA0F3D63, 0x8D080DF5,
    0x3B6E20C8, 0x4C69105E, 0xD56041E4, 0xA2677172, 0x3C03E4D1, 0x4B04D447, 0xD20D85FD, 0xA50AB56B,
    0x35B5A8FA, 0x42B2986C, 0xDBBBC9D6, 0xACBCF940, 0x32D86CE3, 0x45DF5C75, 0xDCD60DCF, 0xABD13D59,
    0x26D930AC, 0x51DE003A, 0xC8D75180, 0xBFD06116, 0x21B4F4B5, 0x56B3C423, 0xCFBA9599, 0xB8BDA50F,
    0x2802B89E, 0x5F058808, 0xC60CD9B2, 0xB10BE924, 0x2F6F7C87, 0x58684C11, 0xC1611DAB, 0xB6662D3D,
    0x76DC4190, 0x01DB7106, 0x98D220BC, 0xEFD5102A, 0x71B18589, 0x06B6B51F, 0x9FBFE4A5, 0xE8B8D433,
    0x7807C9A2, 0x0F00F934, 0x9609A88E, 0xE10E9818, 0x7F6A0DBB, 0x086D3D2D, 0x91646C97, 0xE6635C01,
    0x6B6B51F4, 0x1C6C6162, 0x856530D8, 0xF262004E, 0x6C0695ED, 0x1B01A57B, 0x8208F4C1, 0xF50FC457,
    0x65B0D9C6, 0x12B7E950, 0x8BBEB8EA, 0xFCB9887C, 0x62DD1DDF, 0x15DA2D49, 0x8CD37CF3, 0xFBD44C65,
    0x4DB26158, 0x3AB551CE, 0xA3BC0074, 0xD4BB30E2, 0x4ADFA541, 0x3DD895D7, 0xA4D1C46D, 0xD3D6F4FB,
    0x4369E96A, 0x346ED9FC, 0xAD678846, 0xDA60B8D0, 0x44042D73, 0x33031DE5, 0xAA0A4C5F, 0xDD0D7CC9,
    0x5005713C, 0x270241AA, 0xBE0B1010, 0xC90C2086, 0x5768B525, 0x206F85B3, 0xB966D409, 0xCE61E49F,
    0x5EDEF90E, 0x29D9C998, 0xB0D09822, 0xC7D7A8B4, 0x59B33D17, 0x2EB40D81, 0xB7BD5C3B, 0xC0BA6CAD,
    0xEDB88320, 0x9ABFB3B6, 0x03B6E20C, 0x74B1D29A, 0xEAD54739, 0x9DD277AF, 0x04DB2615, 0x73DC1683,
    0xE3630B12, 0x94643B84, 0x0D6D6A3E, 0x7A6A5AA8, 0xE40ECF0B, 0x9309FF9D, 0x0A00AE27, 0x7D079EB1,
    0xF00F9344, 0x8708A3D2, 0x1E01F268, 0x6906C2FE, 0xF762575D, 0x806567CB, 0x196C3671, 0x6E6B06E7,
    0xFED41B76, 0x89D32BE0, 0x10DA7A5A, 0x67DD4ACC, 0xF9B9DF6F, 0x8EBEEFF9, 0x17B7BE43, 0x60B08ED5,
    0xD6D6A3E8, 0xA1D1937E, 0x38D8C2C4, 0x4FDFF252, 0xD1BB67F1, 0xA6BC5767, 0x3FB506DD, 0x48B2364B,
    0xD80D2BDA, 0xAF0A1B4C, 0x36034AF6, 0x41047A60, 0xDF60EFC3, 0xA867DF55, 0x316E8EEF, 0x4669BE79,
    0xCB61B38C, 0xBC66831A, 0x256FD2A0, 0x5268E236, 0xCC0C7795, 0xBB0B4703, 0x220216B9, 0x5505262F,
    0xC5BA3BBE, 0xB2BD0B28, 0x2BB45A92, 0x5CB36A04, 0xC2D7FFA7, 0xB5D0CF31, 0x2CD99E8B, 0x5BDEAE1D,
    0x9B64C2B0, 0xEC63F226, 0x756AA39C, 0x026D930A, 0x9C0906A9, 0xEB0E363F, 0x72076785, 0x05005713,
    0x95BF4A82, 0xE2B87A14, 0x7BB12BAE, 0x0CB61B38, 0x92D28E9B, 0xE5D5BE0D, 0x7CDCEFB7, 0x0BDBDF21,
    0x86D3D2D4, 0xF1D4E242, 0x68DDB3F8, 0x1FDA836E, 0x81BE16CD, 0xF6B9265B, 0x6FB077E1, 0x18B74777,
    0x88085AE6, 0xFF0F6A70, 0x66063BCA, 0x11010B5C, 0x8F659EFF, 0xF862AE69, 0x616BFFD3, 0x166CCF45,
    0xA00AE278, 0xD70DD2EE, 0x4E048354, 0x3903B3C2, 0xA7672661, 0xD06016F7, 0x4969474D, 0x3E6E77DB,
    0xAED16A4A, 0xD9D65ADC, 0x40DF0B66, 0x37D83BF0, 0xA9BCAE53, 0xDEBB9EC5, 0x47B2CF7F, 0x30B5FFE9,
    0xBDBDF21C, 0xCABAC28A, 0x53B39330, 0x24B4A3A6, 0xBAD03605, 0xCDD70693, 0x54DE5729, 0x23D967BF,
    0xB3667A2E, 0xC4614AB8, 0x5D681B02, 0x2A6F2B94, 0xB40BBE37, 0xC30C8EA1, 0x5A05DF1B, 0x2D02EF8D,
};

// 0x80091848
void BlendColor(PackedColor* a_out, const PackedColor* a_from,
                const PackedColor* a_to, float a_fraction) {
    for (int i = 0; i < ARRAY_SIZE(a_out->m_bytes); i++) {
        a_out->m_bytes[i] =
            a_from->m_bytes[i] + (unsigned char)(int)(a_fraction * ((float)a_to->m_bytes[i] -
                                                                    (float)a_from->m_bytes[i]));
    }
}

// 0x80091984
unsigned int Crc32String(const char* a_name) {
    unsigned int crc = 0xFFFFFFFF;
    for (; *a_name != '\0'; a_name++) {
        crc = (crc >> 8) ^ g_crc32Table[(crc ^ *a_name) & 0xFF];
    }
    return ~crc;
}

// 0x800919C0
unsigned int Crc32(const void* a_data, int a_size) {
    const unsigned char* cursor = (const unsigned char*)a_data;
    unsigned int crc = 0xFFFFFFFF;
    while (a_size-- != 0) {
        crc = (crc >> 8) ^ g_crc32Table[(crc ^ *cursor++) & 0xFF];
    }
    return ~crc;
}

// 0x80091A7C
bool Frustum::SetPerspective(float a_fovX, float a_fovY, float a_near, float a_far,
                             const Vector3* a_origin, const Vector3* a_forward,
                             const Vector3* a_right, const Vector3* a_up) {
    float halfWidth = a_near * (float)tan(0.5f * a_fovX);
    float halfHeight = a_near * (float)tan(0.5f * a_fovY);
    m_origin = *a_origin;
    m_forward = *a_forward;
    m_right = *a_right;
    m_up = *a_up;
    m_near = a_near;
    m_far = a_far;

    // The near and far planes
    Vector3 center;
    ScaleAdd(&center, m_origin, (Vector3&)*a_forward, m_near);
    SetPlane(&m_planes[0], *a_forward, center);
    Vector3 point;
    ScaleAdd(&point, m_origin, (Vector3&)*a_forward, m_far);
    SetPlane(&m_planes[1], -*a_forward, point);

    // The sides, through the edges of the near plane's window
    Vector3 normal;
    ScaleAdd(&point, center, (Vector3&)*a_right, -halfWidth);
    {
        Vector3 toPoint(point.x - m_origin.x, point.y - m_origin.y, point.z - m_origin.z);
        VectorCross(&normal, toPoint, m_up);
    }
    Normalize(normal);
    SetPlane(&m_planes[2], normal, point);
    ScaleAdd(&point, center, (Vector3&)*a_right, halfWidth);
    {
        Vector3 toPoint(point.x - m_origin.x, point.y - m_origin.y, point.z - m_origin.z);
        VectorCross(&normal, m_up, toPoint);
    }
    Normalize(normal);
    SetPlane(&m_planes[3], normal, point);
    ScaleAdd(&point, center, (Vector3&)*a_up, halfHeight);
    {
        Vector3 toPoint(point.x - m_origin.x, point.y - m_origin.y, point.z - m_origin.z);
        VectorCross(&normal, toPoint, m_right);
    }
    Normalize(normal);
    SetPlane(&m_planes[4], normal, point);
    ScaleAdd(&point, center, (Vector3&)*a_up, -halfHeight);
    {
        Vector3 toPoint(point.x - m_origin.x, point.y - m_origin.y, point.z - m_origin.z);
        VectorCross(&normal, m_right, toPoint);
    }
    Normalize(normal);
    SetPlane(&m_planes[5], normal, point);
    return true;
}

// 0x80092254
bool Frustum::SetOrthographic(float a_halfWidth, float a_halfHeight, float a_near, float a_far,
                              const Vector3* a_origin, const Vector3* a_forward,
                              const Vector3* a_right, const Vector3* a_up) {
    m_origin = *a_origin;
    m_forward = *a_forward;
    m_right = *a_right;
    m_up = *a_up;
    m_near = a_near;
    m_far = a_far;

    // The near and far planes
    Vector3 center;
    ScaleAdd(&center, m_origin, (Vector3&)*a_forward, m_near);
    SetPlane(&m_planes[0], *a_forward, center);
    Vector3 point;
    ScaleAdd(&point, m_origin, (Vector3&)*a_forward, m_far);
    SetPlane(&m_planes[1], -*a_forward, point);

    // The sides, facing in
    ScaleAdd(&point, center, (Vector3&)*a_right, -a_halfWidth);
    SetPlane(&m_planes[2], *a_right, point);
    ScaleAdd(&point, center, (Vector3&)*a_right, a_halfWidth);
    SetPlane(&m_planes[3], -*a_right, point);
    ScaleAdd(&point, center, (Vector3&)*a_up, a_halfHeight);
    SetPlane(&m_planes[4], -*a_up, point);
    ScaleAdd(&point, center, (Vector3&)*a_up, -a_halfHeight);
    SetPlane(&m_planes[5], *a_up, point);
    return true;
}

// 0x80092544
bool Frustum::SetFromPlanes(const Vector3* a_origin, const Vector3* a_forward,
                            const Vector3* a_right, const Vector3* a_up, Plane* a_planes,
                            bool a_flip) {
    m_origin = *a_origin;
    m_forward = *a_forward;
    m_right = *a_right;
    m_up = *a_up;
    if (a_flip) {
        for (int i = 0; i < ARRAY_SIZE(m_planes); i++) {
            m_planes[i] = a_planes[i];
            m_planes[i].m_normal.x = -m_planes[i].m_normal.x;
            m_planes[i].m_normal.y = -m_planes[i].m_normal.y;
            m_planes[i].m_normal.z = -m_planes[i].m_normal.z;
            m_planes[i].m_distance = -m_planes[i].m_distance;
        }
    } else {
        for (int i = 0; i < ARRAY_SIZE(m_planes); i++) {
            m_planes[i] = a_planes[i];
        }
    }
    m_near = -m_planes[0].DistanceTo(m_origin);
    m_far = m_planes[1].DistanceTo(m_origin);
    return true;
}

// 0x800927E0
bool Frustum::SetThroughPolygon(float a_near, float a_far, const Vector3* a_origin,
                                const Vector3* a_forward, const Vector3* a_right,
                                const Vector3* a_up, const Vector3* a_vertices,
                                int a_count) {
    m_origin = *a_origin;
    m_forward = *a_forward;
    m_right = *a_right;
    m_up = *a_up;
    m_near = a_near;
    m_far = a_far;

    // The near and far planes
    Vector3 center;
    ScaleAdd(&center, (Vector3&)*a_origin, (Vector3&)*a_forward, m_near);
    SetPlane(&m_planes[0], *a_forward, center);
    Vector3 point;
    ScaleAdd(&point, m_origin, (Vector3&)*a_forward, m_far);
    SetPlane(&m_planes[1], -*a_forward, point);

    // The polygon's extent on the near plane, seen from a_origin
    float along;  // the ray's distance, then the offset along up
    float minX = 3.4028235e38f;
    float maxX = -3.4028235e38f;
    float minY = 3.4028235e38f;
    float maxY = -3.4028235e38f;
    Vector3& origin = (Vector3&)*a_origin;
    while (a_count-- != 0) {
        Vector3 ray(a_vertices[a_count].x - origin.x, a_vertices[a_count].y - origin.y,
                    a_vertices[a_count].z - origin.z);
        Vector3 hit;
        if (!Intersect(&hit, &along, &m_planes[0], origin, ray) || along < 0.0f) {
            return false;
        }
        Vector3 offset;
        offset.z = hit.z - center.z;
        offset.y = hit.y - center.y;
        offset.x = hit.x - center.x;
        float across = Dot((Vector3&)*a_right, offset);
        if (across < minX) {
            minX = across;
        }
        if (across > maxX) {
            maxX = across;
        }
        along = Dot((Vector3&)*a_up, offset);
        if (along < minY) {
            minY = along;
        }
        if (along > maxY) {
            maxY = along;
        }
    }

    // The sides, through the edges of that extent
    Vector3 normal;
    ScaleAdd(&point, center, (Vector3&)*a_right, minX);
    {
        Vector3 toPoint(point.x - m_origin.x, point.y - m_origin.y, point.z - m_origin.z);
        VectorCross(&normal, toPoint, m_up);
    }
    Normalize(normal);
    SetPlane(&m_planes[2], normal, point);
    ScaleAdd(&point, center, (Vector3&)*a_right, maxX);
    {
        Vector3 toPoint(point.x - m_origin.x, point.y - m_origin.y, point.z - m_origin.z);
        VectorCross(&normal, m_up, toPoint);
    }
    Normalize(normal);
    SetPlane(&m_planes[3], normal, point);
    ScaleAdd(&point, center, (Vector3&)*a_up, maxY);
    {
        Vector3 toPoint(point.x - m_origin.x, point.y - m_origin.y, point.z - m_origin.z);
        VectorCross(&normal, toPoint, m_right);
    }
    Normalize(normal);
    SetPlane(&m_planes[4], normal, point);
    ScaleAdd(&point, center, (Vector3&)*a_up, minY);
    {
        Vector3 toPoint(point.x - m_origin.x, point.y - m_origin.y, point.z - m_origin.z);
        VectorCross(&normal, m_right, toPoint);
    }
    Normalize(normal);
    SetPlane(&m_planes[5], normal, point);
    return true;
}

// 0x80093160
bool Frustum::GetPortalFrustum(const Vector3* a_vertices, int a_count, const Plane* a_plane,
                               Frustum* a_result) {
    Vector3 clipped[12];
    // Not if the polygon faces away
    if (Dot(a_plane->m_normal, a_vertices[0] - m_origin) > 0.0f) {
        return false;
    }
    // Not if it's all behind the near plane
    Plane near;
    SetPlane(&near, m_forward, m_origin);
    if (near.ClassifyPoints(a_vertices, a_count, 1e-6f) == SIDE_BEHIND) {
        return false;
    }
    // Seen from right at the polygon: the frustum stays as it is
    if (a_plane->DistanceTo(m_origin) < 0.01f) {
        *a_result = *this;
        return true;
    }
    // Clipped by every plane but the near one
    int clippedCount = ClipPolygon(a_vertices, a_count, clipped, ~FRUSTUM_NEAR);
    if (clippedCount == 0) {
        return false;
    }
    return a_result->SetThroughPolygon(m_near, m_far, &m_origin, &m_forward, &m_right, &m_up,
                                       clipped, clippedCount);
}
