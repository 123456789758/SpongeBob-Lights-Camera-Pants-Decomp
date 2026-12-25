#ifndef GAME_UNK_8018CA60_H
#define GAME_UNK_8018CA60_H

// Line tests in two dimensions (unk_8018CA60.cpp). Placeholder names throughout.

// Where the lines a + t * ad and b + u * bd cross: 0 if within both segments, 1 if not, 2 if they
// are parallel
int fn_8018CA60(float& t, float& u, float ax, float ay, float adx, float ady, float bx, float by,
                float bdx, float bdy);
// The squared distance from (px, py) to the segment from (ax, ay) to (bx, by)
float fn_8018CB80(float ax, float ay, float bx, float by, float px, float py);
// The distance from (px, py) to the segment from (ax, ay) to (bx, by)
float fn_8018CD24(float ax, float ay, float bx, float by, float px, float py);
// The point at radius r around (x, y) to head for, to meet something at (tx, ty) going (vx, vy)
bool fn_8018CFA0(float* outX, float* outY, float x, float y, float r, float tx, float ty, float vx,
                 float vy);

#endif
