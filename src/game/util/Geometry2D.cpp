// The file name is made up (the original's isn't known).
// 2D geometry: where two lines cross, a point's distance from a segment, and the point on a circle
// to head for to meet something moving. The names are made up.
#include "game/util/Geometry2D.h"
#include "game/minigames/downtown/ropeburn/RBWinch.h"
#include <math.h>

// 0x8018CA60
// Where two lines (a point and a direction each) cross, as fractions along them: returns 0 if
// within both segments, 1 if not, 2 if parallel
int IntersectLines2D(float& a_firstFraction, float& a_secondFraction, float a_firstX, float a_firstY, float a_firstDirX,
                     float a_firstDirY, float a_secondX, float a_secondY, float a_secondDirX, float a_secondDirY)
{
    float det = a_firstDirY * a_secondDirX - a_firstDirX * a_secondDirY;
    float det2 = a_firstDirX * a_secondDirY - a_firstDirY * a_secondDirX;
    if (fabsf(det) > fabsf(det2)) {
        a_firstFraction = (a_secondDirX * (a_secondY - a_firstY) + a_secondDirY * (a_firstX - a_secondX)) / det;
    } else if (fabsf(det2) > 0.000001f) {
        a_firstFraction = (a_secondDirY * (a_secondX - a_firstX) + a_secondDirX * (a_firstY - a_secondY)) / det2;
    } else {
        return 2;
    }
    if (fabsf(a_secondDirX) > fabsf(a_secondDirY)) {
        a_secondFraction = (a_firstFraction * a_firstDirX + a_firstX - a_secondX) / a_secondDirX;
    } else if (fabsf(a_secondDirY) > 0.000001f) {
        a_secondFraction = (a_firstFraction * a_firstDirY + a_firstY - a_secondY) / a_secondDirY;
    } else {
        return 2;
    }
    if (a_firstFraction >= 0.0 && a_firstFraction <= 1.0 && a_secondFraction >= 0.0 && a_secondFraction <= 1.0) {
        return 0;
    }
    return 1;
}

// 0x8018CB80
// The squared distance from a point to a segment
float PointSegmentDistanceSq2D(float a_fromX, float a_fromY, float a_toX, float a_toY, float a_pointX, float a_pointY)
{
    float normalX = -(a_toY - a_fromY);
    float normalY = a_toX - a_fromX;
    float fraction;
    float normalFraction;
    int result = IntersectLines2D(fraction, normalFraction, a_fromX, a_fromY, a_toX - a_fromX, a_toY - a_fromY,
                                  a_pointX,
                                  a_pointY, normalX, normalY);
    if (result != 2 && fraction >= 0.0f && fraction <= 1.0f) {
        float footX = normalFraction * normalX + a_pointX;
        float footY = normalFraction * normalY + a_pointY;
        return (footX - a_pointX) * (footX - a_pointX) + (footY - a_pointY) * (footY - a_pointY);
    }
    float fromDistanceSq = (a_pointX - a_fromX) * (a_pointX - a_fromX) + (a_pointY - a_fromY) * (a_pointY - a_fromY);
    float toDistanceSq = (a_pointX - a_toX) * (a_pointX - a_toX) + (a_pointY - a_toY) * (a_pointY - a_toY);
    return fromDistanceSq < toDistanceSq ? fromDistanceSq : toDistanceSq;
}

// 0x8018CD24
// The distance from a point to a segment
float PointSegmentDistance2D(float a_fromX, float a_fromY, float a_toX, float a_toY, float a_pointX, float a_pointY)
{
    return sqrtf(PointSegmentDistanceSq2D(a_fromX, a_fromY, a_toX, a_toY, a_pointX, a_pointY));
}

// The size of an angle, taken the short way round
static inline float AngleSize(float a_angle)
{
    return 3.1415927f - fabsf(3.1415927f - fabsf(a_angle));
}

// 0x8018CFA0
// The point on the circle around the centre to head for to meet a moving target; false if there is
// none
bool FindInterceptOnCircle(float* a_outX, float* a_outY, float a_centreX, float a_centreY, float a_radius,
                           float a_targetX,
                           float a_targetY, float a_velocityX, float a_velocityY)
{
    float dx = a_centreX - a_targetX;
    float dy = a_centreY - a_targetY;
    float dist = sqrtf(dx * dx + dy * dy);
    if (dist <= a_radius) {
        *a_outX = a_targetX;
        *a_outY = a_targetY;
        return true;
    }
    float angle = GetTurnAngle2D(dx, dy, a_velocityX, a_velocityY);
    if (a_radius <= 0.000001f) {
        if (angle <= 0.000001f) {
            *a_outX = a_centreX;
            *a_outY = a_centreY;
            return true;
        }
        return false;
    }
    float leadSine = dist * ((float)sin(angle) / a_radius);
    if (leadSine < -1.0f || leadSine > 1.0f) {
        return false;
    }
    float turn = AngleSize(asin(leadSine)) - fabsf(angle);
    if (turn < 0.0f) {
        return false;
    }
    float heading = GetHeading2D(a_targetX - a_centreX, a_targetY - a_centreY);
    float headingCos;
    float headingSin;
    if (angle > 0.0f) {
        headingSin = sinf(heading - turn);
        headingCos = cosf(heading - turn);
    } else {
        headingSin = sinf(heading + turn);
        headingCos = cosf(heading + turn);
    }
    *a_outX = headingCos * a_radius + a_centreX;
    *a_outY = headingSin * a_radius + a_centreY;
    return true;
}
