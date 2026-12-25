// The file name is made up (the original's isn't known).
// Line tests in two dimensions: where two lines cross, how far a point is from a segment, and the
// point on a circle to head for to meet something moving. The names are made up.
// NON-MATCHING: 3 functions
#include "game/util/unk_8018CA60.h"
#include "game/minigames/downtown/ropeburn/unk_8018D284.h"
#include <math.h>

// 0x8018CA60
// Where the lines a + t * ad and b + u * bd cross: 0 if within both segments, 1 if not, 2 if they
// are parallel
int fn_8018CA60(float& t, float& u, float ax, float ay, float adx, float ady, float bx, float by,
                float bdx, float bdy)
{
    float det = ady * bdx - adx * bdy;
    float det2 = adx * bdy - ady * bdx;
    if (fabsf(det) > fabsf(det2)) {
        t = (bdx * (by - ay) + bdy * (ax - bx)) / det;
    } else if (fabsf(det2) > 0.000001f) {
        t = (bdy * (bx - ax) + bdx * (ay - by)) / det2;
    } else {
        return 2;
    }
    if (fabsf(bdx) > fabsf(bdy)) {
        u = (t * adx + ax - bx) / bdx;
    } else if (fabsf(bdy) > 0.000001f) {
        u = (t * ady + ay - by) / bdy;
    } else {
        return 2;
    }
    if (t >= 0.0 && t <= 1.0 && u >= 0.0 && u <= 1.0) {
        return 0;
    }
    return 1;
}

// 0x8018CB80
// The squared distance from (px, py) to the segment from (ax, ay) to (bx, by)
float fn_8018CB80(float ax, float ay, float bx, float by, float px, float py)
{
    // NON-MATCHING: first draft
    float dx = bx - ax;
    float dy = by - ay;
    float nx = -dy;
    float ny = dx;
    float t;
    float u;
    int r = fn_8018CA60(t, u, ax, ay, dx, dy, px, py, nx, ny);
    if (r != 2 && t >= 0.0f && t <= 1.0f) {
        float ex = u * nx + px;
        float ey = u * ny + py;
        return (ex - px) * (ex - px) + (ey - py) * (ey - py);
    }
    float toA = (px - ax) * (px - ax) + (py - ay) * (py - ay);
    float toB = (px - bx) * (px - bx) + (py - by) * (py - by);
    return toA < toB ? toA : toB;
}

// 0x8018CD24
// The distance from (px, py) to the segment from (ax, ay) to (bx, by)
float fn_8018CD24(float ax, float ay, float bx, float by, float px, float py)
{
    // NON-MATCHING: first draft
    return sqrtf(fn_8018CB80(ax, ay, bx, by, px, py));
}

// 0x8018CFA0
// The point at radius r around (x, y) to head for, to meet something at (tx, ty) going (vx, vy)
bool fn_8018CFA0(float* outX, float* outY, float x, float y, float r, float tx, float ty, float vx,
                 float vy)
{
    // NON-MATCHING: first draft
    float dx = x - tx;
    float dy = y - ty;
    float dist = sqrtf(dx * dx + dy * dy);
    if (dist <= r) {
        *outX = tx;
        *outY = ty;
        return true;
    }
    float angle = fn_8018D2C8(dx, dy, vx, vy);
    if (r <= 0.000001f) {
        if (angle <= 0.000001f) {
            *outX = x;
            *outY = y;
            return true;
        }
        return false;
    }
    float s = dist * ((float)sin(angle) / r);
    if (s < -1.0f || s > 1.0f) {
        return false;
    }
    float bend = asin(s);
    float turn = 3.1415927f - fabsf(3.1415927f - fabsf(bend)) - fabsf(angle);
    if (turn < 0.0f) {
        return false;
    }
    float heading = fn_8018D284(tx - x, ty - y);
    float c;
    float sn;
    if (angle > 0.0f) {
        sn = sin(heading - turn);
        c = cos(heading - turn);
    } else {
        sn = sin(heading + turn);
        c = cos(heading + turn);
    }
    *outX = c * r + x;
    *outY = sn * r + y;
    return true;
}
