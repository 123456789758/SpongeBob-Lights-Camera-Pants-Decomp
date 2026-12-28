#ifndef GAME_GEOMETRY2D_H
#define GAME_GEOMETRY2D_H

// The file name is made up (the original's isn't known).
// 2D geometry helpers (Geometry2D.cpp). The names are made up.

// Where two lines (a point and a direction each) cross, as fractions along them: returns 0 if
// within both segments, 1 if not, 2 if parallel
int IntersectLines2D(float& a_firstFraction, float& a_secondFraction, float a_firstX, float a_firstY, float a_firstDirX,
                     float a_firstDirY, float a_secondX, float a_secondY, float a_secondDirX, float a_secondDirY);
// The squared distance from a point to a segment
float PointSegmentDistanceSq2D(float a_fromX, float a_fromY, float a_toX, float a_toY, float a_pointX, float a_pointY);
// The distance from a point to a segment
float PointSegmentDistance2D(float a_fromX, float a_fromY, float a_toX, float a_toY, float a_pointX, float a_pointY);
// The point on the circle around the centre to head for to meet a moving target; false if there is
// none
bool FindInterceptOnCircle(float* a_outX, float* a_outY, float a_centreX, float a_centreY, float a_radius,
                           float a_targetX,
                           float a_targetY, float a_velocityX, float a_velocityY);

#endif
