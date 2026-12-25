// The file name is made up (the original's isn't known).
// The camera's follow mode: the camera stays behind and above the object it tracks at a distance
// that depends on its height, turns with the right stick, swings behind the object on a button (or
// says it can't), and is kept out of walls by sweeping a sphere through the collision world, sliding
// round what it hits. When it blends in from another mode it can swing round the object instead of
// cutting across. The names are made up.
// NON-MATCHING: 2 functions. fn_vt2C matches except for which registers hold the camera, the room
// and a few floats (and one data symbol name); fn_80051B94 differs in one float register.
#include "engine/camera/unk_8004FA34.h"
#include "engine/input/unk_80029550.h"
#include "engine/objects/parts/unk_80030B20.h"
#include "engine/sound/unk_80047788.h"
#include "game/rendering/unk_8010BC20.h"
#include "engine/memory/unk_8009597C.h"
#include "engine/system/unk_80020014.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

inline Struct_80007C74::Struct_80007C74() {}

// The world (for its sounds)
extern Struct_8005DF84* lbl_804E67C8;

// Makes a look-at matrix: from pos at target, with up as up
extern "C" void fn_800AD910(RwMatrix* m, const Struct_80007C74* pos, const Struct_80007C74* target,
                            const RwV3d* up);
// The scale of a matrix's axes
void fn_80094F10(const RwMatrix* m, Struct_80007C74* scale);
extern "C" RwMatrix* RwMatrixOptimize(RwMatrix* m, const void* tolerance);

// A matrix's position (as RenderWare's RwMatrixGetPos)
inline Struct_80007C74* fn_matrixPos(RwMatrix* m) {
    return reinterpret_cast<Struct_80007C74*>(&m->unk30);
}

Struct_8004CF80* fn_8004FBA0(Struct_80023FF8* camera, Struct_80024768* data) {
    Struct_8004FC24* mode = new (fn_800959F4(sizeof(Struct_8004FC24), 0)) Struct_8004FC24;
    mode->fn_vt10(camera);
    return mode;
}

// How far behind the object (in its heights) the camera stays for a height (in its heights) above it
static float fn_80051938(float h) {
    if (h > 1.75f) {
        return 0.5999999f * (float)sin(1.5707964f * ((3.0f - h) / 1.25f)) + 3.0f;
    }
    return 2.6f + (float)sin(1.5707964f * ((h - 0.7f) / 1.05f));
}

// Takes out of a the objects that are in b
inline Struct_80009A94<Struct_80009DAC*>& fn_80051F7C(Struct_80009A94<Struct_80009DAC*>& a,
                                                      const Struct_80009A94<Struct_80009DAC*>& b) {
    for (unsigned int i = 0; i < b.unk4; i++) {
        unsigned int j = a.fn_find(b.unk0[i]);
        if (j != -1) {
            a.fn_eraseOrdered(j);
        }
    }
    return a;
}

void Struct_8004FC24::fn_vt2C(float dt) {
    // NON-MATCHING: multiply-adds fused differently, float loads and stores, register moves, float arithmetic, branch layout; register allocation (integer and float) (1 fewer instruction than the original)
    Struct_8004CF80::fn_vt2C(dt);
    Struct_80023FF8* camera = fn_camera();
    Struct_80029550* pad = lbl_804E675C->fn_vt0C(0, 4);
    Struct_80021F3C* player = fn_80052200(camera, 0);
    if (player != 0) {
        Struct_80007C74 up(0.0f, 1.0f, 0.0f);
        Struct_80007C74 target;
        const RwMatrix* m = &player->unk6C->unk10;
        Struct_8001ED98* world = fn_camera()->unk50->unk58;
        Struct_80007C74 pos;
        fn_800521E4(m, &pos);
        Struct_80007C74 scale;
        fn_80094F10(m, &scale);
        Struct_80007C74 camPos;
        fn_800521E4(&camera->unk6C->unk10, &camPos);
        Struct_8000A870 hit;
        float r;

        // Swinging behind the object
        if (!unk28 && (unkAD || unk2C >= 1.0f) && pad != 0 && (pad->unk18 & 0x2000)) {
            Struct_80007C74 top;
            top = pos;
            top.y += scale.y;
            Struct_80007C74 back;
            fn_800521C8(m, &back);
            r = scale.y * -fn_80051938(1.75f);
            back.x *= r;
            back.y *= r;
            back.z *= r;
            fn_80051F48(&back, pos);
            back.y = 1.75f * scale.y + back.y;
            if (!world->fn_80015144(0.2f * scale.y + 0.01f, &top, &back, &hit, 0x100,
                                    (unsigned int)player->unk60[0]) ||
                hit.unk18 > 0.3f) {
                unk28 = true;
                unkAC = true;
                if (unk2C < 1.0f) {
                    float f = -0.5f * (float)cos(3.1415927f * unk2C) + 0.5f;
                    unk5C = *fn_matrixPos(&camera->unk6C->unk10);
                    fn_80051F08(&unk68, unk68, unk50, f);
                    unk38 = f * (unk34 - unk38) + unk38;
                } else {
                    unk38 = unk34;
                    unk5C = unk44;
                    unk68 = unk50;
                }
                unk2C = 0.2f;
                unk30 = 2.0f;
                unkA8 = 0;
                unkAD = true;
            } else {
                bool pressed = false;
                if ((pad->unk18 & 0x2000) && !(pad->unk14 & 0x2000)) {
                    pressed = true;
                }
                if (pressed && lbl_804E67C8 != 0) {
                    lbl_804E67C8->unk64->fn_80048FD4(Struct_8009A2A8("CameraBad"), false, 0.0f);
                }
            }
        }
        // Start again from behind it if it's got too far away
        if (!unk28) {
            float dx = unk78.x - pos.x;
            float dz = unk78.z - pos.z;
            target.x = dx;
            target.y = 0.0f;
            target.z = dz;
            unk28 = target.fn_lengthSq() > 100.0f;
        }

        Struct_80007C74 eye;
        bool moving = false;
        if (unk28) {
            // Start again behind it
            unk28 = false;
            unkAD = false;
            if (!unkAC) {
                unk90 = 0.0f;
                unk94 = 0.0f;
                unk74 = 0;
                unk75 = 0;
                unk98 = 1.0f;
                unk9C = 1.0f;
                unkA0 = 0.0f;
            }
            unkA4 = 0.0f;
            unk78 = pos;
            unk50 = pos;
            unk50.y += scale.y;
            float dx = pos.x - camPos.x;
            float dz = pos.z - camPos.z;
            unk44.x = dx;
            unk44.y = 0.0f;
            unk44.z = dz;
            float len = fn_80051E04(unk44);
            if (!unkAC && len > 0.01f) {
                fn_80051DBC(&unk44, len);
            } else {
                fn_800521C8(m, &unk44);
            }
            r = scale.y * -fn_80051938(1.75f);
            unk44.x *= r;
            unk44.y *= r;
            unk44.z *= r;
            fn_80051F48(&unk44, pos);
            unk44.y = 1.75f * scale.y + unk44.y;
            if (world->fn_80015144(0.2f * scale.y + 0.01f, &unk50, &unk44, &hit, 0x100,
                                   (unsigned int)player->unk60[0])) {
                fn_80051F08(&unk44, unk50, unk44, hit.unk18);
            }
            eye = unk44;
            unk84 = unk44;
            unkAC = false;
            if (player->unk5C != 0) {
                Struct_8006E550* room = camera->unk50->unk58->fn_8001EEA8(player->unk60[0], unk50, unk44);
                if (room != 0 && (camera->unk5C == 0 || room != camera->unk60[0])) {
                    camera->fn_80023250(&room, 1);
                }
                camPos = unk44;
            }
        } else {
            eye.y = unk84.y - unk78.y;
            if (player->unk2C != 0 && player->unk2C->unk14->unk78 != 0) {
                unkA0 = 0.0f;
                unk78.y = 0.1f * (pos.y - unk78.y) + unk78.y;
            } else {
                // Off the ground: only follow it up once it's been up a while (or gone too far)
                unkA0 += dt;
                if (unkA0 >= 2.0f || pos.y < unk78.y || pos.y > 4.0f * scale.y + unk78.y) {
                    unkA0 = 2.0f;
                    unk78.y = 0.1f * (pos.y - unk78.y) + unk78.y;
                }
            }
            moving = fabsf(unk78.x - pos.x) > 0.01f || fabsf(unk78.z - pos.z) > 0.01f;
            unk78.x += 0.4f * (pos.x - unk78.x);
            unk78.z += 0.4f * (pos.z - unk78.z);
            eye.x = unk84.x;
            eye.z = unk84.z;
            eye.y += unk78.y;
        }

        // Where it looks, and where the camera's to go (round the object)
        Struct_80007C74 look(unk78);
        look.y += scale.y;
        Struct_80007C74 d;
        fn_80051D88(&d, eye, unk78);
        float sx = 0.0f;
        float sy = 0.0f;
        if (pad != 0 && unk2C >= 1.0f) {
            sx = pad->unk33[2] / 127.0f;
            sy = pad->unk33[3] / -127.0f;
            if ((sx > 0.05f && unk74 < 0) || (sx < -0.05 && unk74 > 0)) {
                sx = 0.0f;
            }
            if ((sy > 0.05f && unk75 < 0) || (sy < -0.05 && unk75 > 0)) {
                sy = 0.0f;
            }
        }
        unk90 = 0.6f * (sx - unk90) + unk90;
        unk94 = 0.6f * (sy - unk94) + unk94;
        if (moving && fabsf(sy) < 0.05f) {
            // Drift back to the usual height while it moves
            if (d.y < 1.75f * scale.y) {
                unk94 = 0.4f * ((4.0f * (1.75f - d.y / scale.y)) / 1.05f - unk94) + unk94;
            } else {
                unk94 = 0.4f * ((4.0f * (1.75f - d.y / scale.y)) / 1.25f - unk94) + unk94;
            }
        }
        unkA4 += dt;
        if (unk98 < unk9C && unkA4 > 0.1f) {
            unk98 += 0.4f * dt;
            if (unk98 > unk9C) {
                unk98 = unk9C;
            }
        } else if (unk98 > unk9C) {
            unk98 -= 0.5f * dt;
            if (unk98 < unk9C) {
                unk98 = unk9C;
            }
        }
        float dist = sqrtf(d.x * d.x + d.z * d.z);
        float want = unk98 * (scale.y * fn_80051938(d.y / scale.y));
        if (dist < 0.01f) {
            fn_800521C8(m, &target);
            target.y = 0.0f;
            fn_80051D54(&d, target, -0.1f);
            dist = sqrtf(d.x * d.x + d.z * d.z);
        }
        float most = 4.0f * scale.y * dt + dist;
        if (want > most) {
            want = most;
        }
        float k = want / dist;
        if (k > 1.3f) {
            k = 1.3f;
        }
        d.x *= k;
        d.z *= k;
        Struct_80007C74 next;
        fn_80051D20(&next, d, unk78);
        r = 0.2f * scale.y + (dist > want ? dist : want);

        // What's near enough to get in the way
        Struct_80007C74 center;
        center = look;
        Struct_80007C74 extent;
        extent = Struct_80007C74(r, r, r);
        unsigned int room =
            (unsigned int)camera->unk50->unk58->fn_8001EEA8(camera->unk60[0], camPos, center);
        world->unk4.fn_resize(0);
        world->fn_80014A6C(&center, &extent, &world->unk4, 0x100, room, false, false);
        world->unk14.fn_resize(0);
        for (unsigned int i = 0; i < world->unk4.unk4; i++) {
            if (world->unk4.unk0[i]->unk58 & 0x201) {
                world->unk14.fn_80009A94(world->unk4.unk0[i]);
            }
        }
        Struct_80007C74 head(pos);
        head.y = 0.2f * scale.y + head.y;
        head.y = look.y > head.y ? look.y : head.y;

        bool blocked = false;
        if (world->unk4.unk4 != 0) {
            float dy = fabsf(eye.y - unk84.y);
            if (dy > 0.01f) {
                // Move up or down a step at a time, as far as it can
                if (eye.y < unk84.y) {
                    eye.y -= 0.01f;
                } else {
                    eye.y += 0.01f;
                }
                if (world->fn_800159A8(0.2f * scale.y, &unk84, &eye, &hit, &world->unk4)) {
                    hit.unk18 -= 0.01f / (0.01f + dy);
                    fn_80051F08(&eye, unk84, eye, hit.unk18);
                    fn_80051D88(&d, eye, unk78);
                    dist = sqrtf(d.x * d.x + d.z * d.z);
                    want = unk98 * (scale.y * fn_80051938(d.y / scale.y));
                    most = 4.0f * scale.y * dt + dist;
                    if (want > most) {
                        want = most;
                    }
                    k = want / dist;
                    d.x *= k;
                    d.z *= k;
                    fn_80051D20(&next, d, unk78);
                } else {
                    if (eye.y < unk84.y) {
                        eye.y += 0.01f;
                    } else {
                        eye.y -= 0.01f;
                    }
                }
            }
            if (k > 1.01f) {
                // Moving away: slide out, halving back to the last free spot if the object's hidden
                if (world->fn_80017DA0(&world->unk4, &eye, &next, 0.2f * scale.y)) {
                    if (world->fn_800159A8(0.2f * scale.y, &next, &head, &hit, &world->unk4)) {
                        for (unsigned int i = 0; i < 3; i++) {
                            fn_80051F08(&target, eye, next, 0.5f);
                            if (world->fn_800159A8(0.2f * scale.y, &target, &head, &hit, &world->unk4)) {
                                next = target;
                            } else {
                                eye = target;
                            }
                        }
                    } else {
                        eye = next;
                    }
                } else {
                    eye = next;
                }
            } else if (k < 0.99f) {
                // Moving in
                world->fn_80017DA0(&world->unk4, &eye, &next, 0.2f * scale.y);
                eye = next;
                target.x = look.x - eye.x;
                target.y = 0.0f;
                target.z = look.z - eye.z;
                unk28 = target.fn_lengthSq() > 20.25f * unk9C * unk9C;
            }

            if (world->fn_800159A8(0.2f * scale.y, &head, &eye, &hit, &world->unk14)) {
                // Something's between it and the object: turn away from it
                blocked = true;
                Struct_80007C74 toEye;
                fn_80051D88(&toEye, head, eye);
                Struct_80007C74 side;
                fn_80051CE0(&side, toEye, up);
                fn_80051B94(&side);
                Struct_80007C74 vert;
                fn_80051CE0(&vert, side, toEye);
                fn_80051B94(&vert);
                float t0 = hit.unk18;
                float a = -fn_dot(side, hit.unk0);
                float b = -fn_dot(vert, hit.unk0);
                float a2;
                float t2;
                if (world->fn_800159A8(0.2f * scale.y, &eye, &head, &hit, &world->unk14)) {
                    a2 = -fn_dot(side, hit.unk0);
                    t2 = hit.unk18;
                } else {
                    a2 = a;
                    t2 = 0.0f;
                }
                bool turn = true;
                if (a * a2 < 0.0f) {
                    // Hit from both sides: look for a gap between them
                    Struct_80007C74 p0;
                    fn_80051F08(&p0, eye, head, t2);
                    Struct_80007C74 p1;
                    fn_80051F08(&p1, head, eye, t0);
                    fn_80051D88(&target, p1, p0);
                    float len = fn_80051E04(target);
                    float rad = 0.2f * scale.y;
                    if (!(len < 3.0f * rad)) {
                        float t = rad / len;
                        float step = t;
                        bool found = false;
                        turn = false;
                        while (t < 1.0f) {
                            fn_80051F08(&target, p0, p1, t);
                            if (world->fn_800159A8(rad, &target, &p1, &hit, &world->unk4)) {
                                if (hit.unk18 < 0.01f) {
                                    t += step;
                                    continue;
                                }
                                if (a * -fn_dot(side, hit.unk0) < 0.0f) {
                                    fn_80051F08(&p0, target, p1, hit.unk18);
                                    fn_80051D88(&target, p1, p0);
                                    len = fn_80051E04(target);
                                    t = 0.2f * scale.y / len;
                                    step = t;
                                    continue;
                                }
                                found = true;
                            }
                            if (world->fn_800159A8(0.2f * scale.y, &target, &p0, &hit, &world->unk4)) {
                                if (hit.unk18 > 0.01f) {
                                    fn_80051F08(&eye, target, p0, hit.unk18 - 0.01f);
                                } else {
                                    eye = target;
                                }
                            } else {
                                eye = p1;
                            }
                            t = 0.0f;
                            turn = found;
                            break;
                        }
                        if (t >= 1.0f) {
                            unk28 = true;
                        }
                    }
                }
                if (turn) {
                    if (a < 0.0f) {
                        unk74 = 1;
                        float w = 2.0f * (-1.0f / (4.0f * a - 0.25f)) * (1.0f - 0.6f * t0);
                        if (unk90 < w) {
                            unk90 = 0.8f * (w - unk90) + unk90;
                        }
                    } else if (a > 0.0f) {
                        unk74 = -1;
                        float w = 2.0f * (-1.0f / (4.0f * a + 0.25f)) * (1.0f - 0.6f * t0);
                        if (w < unk90) {
                            unk90 = 0.8f * (w - unk90) + unk90;
                        }
                    }
                    if (fabsf(b) > 1.5f * fabsf(a)) {
                        if (b < 0.0f) {
                            unk75 = 1;
                            unk94 = 2.0f * (1.0f + b) * (1.0f - 0.6f * t0) + unk94;
                        } else if (b > 0.0f) {
                            unk75 = -1;
                            unk94 = unk94 - 2.0f * (1.0f - b) * (1.0f - 0.6f * t0);
                        }
                    }
                }
            } else {
                unk74 = 0;
                unk75 = 0;
            }
        } else {
            eye = next;
            unk74 = 0;
            unk75 = 0;
        }

        // Turn round the object and move up and down
        fn_80051D88(&next, eye, unk78);
        if (unk90) {
            float angle = 2.0f * (-unk90 * dt);
            float s = sin(angle);
            float c = cos(angle);
            next = Struct_80007C74(next.x * c - next.z * s, next.y, next.x * s + next.z * c);
        }
        if (unk94) {
            fn_80051D88(&target, look, eye);
            target.y = 0.0f;
            float h = sqrtf(target.x * target.x + target.z * target.z);
            float lo;
            if (h < 0.8f * scale.y) {
                lo = (h / (0.8f * scale.y)) * (0.7f * scale.y - 3.0f * scale.y) + 3.0f * scale.y;
            } else {
                lo = 0.7f * scale.y;
            }
            float y = scale.y * 2.0f * (unk94 * dt) + next.y;
            if (y < lo) {
                next.y = lo;
            } else if (y > 3.0f * scale.y) {
                next.y = 3.0f * scale.y;
            } else {
                next.y = y;
            }
        }
        fn_80051F48(&next, unk78);
        if (blocked) {
            float y = next.y;
            if (world->fn_80017DA0(&world->unk4, &eye, &next, 0.2f * scale.y)) {
                eye = next;
                next.y = y;
                if (world->fn_800159A8(0.2f * scale.y, &eye, &next, &hit, &world->unk4)) {
                    fn_80051F08(&next, eye, next, hit.unk18);
                }
            }
            eye = next;
        } else if (world->fn_800159A8(0.2f * scale.y, &head, &next, &hit, &world->unk14)) {
            // The move would lose sight of the object
            unkA4 = 0.0f;
            if (unk98 > 0.3f) {
                unk98 = unk98 - 0.5f * dt;
            }
            float y = next.y;
            target = next;
            if (world->fn_80017DA0(&world->unk4, &eye, &next, 0.2f * scale.y) &&
                !world->fn_800159A8(0.2f * scale.y, &head, &next, &hit, &world->unk14)) {
                fn_80051D88(&target, next, look);
                if (target.x * target.x + target.z * target.z > 0.8f * scale.y * 0.8f * scale.y) {
                    eye = next;
                }
            } else {
                fn_80051D88(&target, next, look);
                if (target.x * target.x + target.z * target.z > 0.8f * scale.y * 0.8f * scale.y) {
                    for (unsigned int i = 0; i < 2; i++) {
                        fn_80051F08(&target, eye, next, 0.5f);
                        if (world->fn_800159A8(0.2f * scale.y + 0.01f, &target, &head, &hit,
                                                &world->unk14)) {
                            next = target;
                        } else {
                            eye = target;
                        }
                    }
                }
                next.x = eye.x;
                next.y = y;
                next.z = eye.z;
                if (world->fn_800159A8(0.2f * scale.y + 0.01f, &head, &next, &hit, &world->unk4)) {
                    unk90 = 0.0f;
                    unk94 = 0.0f;
                } else {
                    eye = next;
                }
            }
        } else {
            fn_80051F7C(world->unk4, world->unk14);
            if (world->fn_800159A8(0.2f * scale.y, &eye, &next, &hit, &world->unk4)) {
                fn_80051F08(&eye, eye, next, hit.unk18 - 0.01f);
            } else {
                eye = next;
            }
        }
        fn_80051F08(&unk44, unk44, eye, 0.4f);
        unk84 = eye;

        // Look up at the object if it's gone above the view
        target.x = unk78.x;
        target.y = pos.y + scale.y;
        target.z = unk78.z;
        if (target.y > look.y) {
            Struct_80007C74 a;
            fn_80051D88(&a, look, unk44);
            Struct_80007C74 b;
            fn_80051D88(&b, target, unk44);
            fn_80051B94(&a);
            fn_80051B94(&b);
            float angle = acos(fn_dot(a, b));
            float over = angle - 0.3f * camera->unk74 * camera->unkA0->unk8.unk8;
            if (over > 0.0f) {
                look.y = look.y + (over * (target.y - look.y)) / angle;
            }
        }
        unk50.x = look.x;
        unk50.y = 0.6f * (look.y - unk50.y) + unk50.y;
        unk50.z = look.z;

        // Blend in
        if (unk2C < 1.0f) {
            unk2C = unk30 * dt + unk2C;
            if (unk2C > 1.0f) {
                unk2C = 1.0f;
                unkA8 = 0;
                target = unk44;
                look = unk50;
                camera->fn_80024A28(unk34);
            } else if (unkAD) {
                // Swing round the object
                float f = -0.5f * (float)cos(3.1415927f * unk2C) + 0.5f;
                Struct_80007C74 d0;
                fn_80051D88(&d0, unk68, unk5C);
                fn_80051B94(&d0);
                Struct_80007C74 d1;
                fn_80051D88(&d1, unk50, unk44);
                fn_80051B94(&d1);
                float l0 = fn_80051A6C(unk68, unk5C);
                float l1 = fn_80051A6C(unk50, unk44);
                float len = f * (l1 - l0) + l0;
                float p0 = atan2(d0.y, sqrtf(d0.x * d0.x + d0.z * d0.z));
                float p1 = atan2(d1.y, sqrtf(d1.x * d1.x + d1.z * d1.z));
                float pitch = f * (p1 - p0) + p0;
                float y0 = atan2(d0.x, d0.z);
                if (y0 < 0.0f) {
                    y0 += 6.2831855f;
                } else if (y0 >= 6.2831855f) {
                    y0 -= 6.2831855f;
                }
                float y1 = atan2(d1.x, d1.z);
                if (y1 < 0.0f) {
                    y1 += 6.2831855f;
                } else if (y1 >= 6.2831855f) {
                    y1 -= 6.2831855f;
                }
                if (unkA8 == 0) {
                    if (y1 >= y0) {
                        unkA8 = y1 - y0 < 3.1415927f ? 1 : -1;
                    } else {
                        unkA8 = y0 - y1 < 3.1415927f ? -1 : 1;
                    }
                }
                if (unkA8 > 0) {
                    if (y1 < y0) {
                        y1 += 6.2831855f;
                    }
                    if (y1 - y0 > 4.712389f) {
                        unkA8 = -1;
                        y1 -= 6.2831855f;
                    }
                } else {
                    if (y1 > y0) {
                        y1 -= 6.2831855f;
                    }
                    if (y0 - y1 > 4.712389f) {
                        unkA8 = 1;
                        y1 += 6.2831855f;
                    }
                }
                fn_80051F08(&look, unk68, unk50, f);
                camera->fn_80024A28(f * (unk34 - unk38) + unk38);
                float yaw = f * (y1 - y0) + y0;
                target.x = sin(yaw);
                target.z = cos(yaw);
                target.y = tan(pitch);
                fn_80051B94(&target);
                target.x *= -len;
                target.y *= -len;
                target.z *= -len;
                fn_80051F48(&target, look);
                if (world->fn_80015144(0.2f * scale.y + 0.01f, &look, &target, &hit, 0x100,
                                       (unsigned int)player->unk60[0])) {
                    fn_80051F08(&target, look, target, hit.unk18);
                }
            } else {
                float f = -0.5f * (float)cos(3.1415927f * unk2C) + 0.5f;
                fn_80051F08(&target, unk5C, unk44, f);
                fn_80051F08(&look, unk68, unk50, f);
                camera->fn_80024A28(f * (unk34 - unk38) + unk38);
            }
        } else {
            target = unk44;
            look = unk50;
            unkA8 = 0;
        }

        // Place the camera, and move it into the room it's now in
        RwV3d worldUp = {0.0f, 1.0f, 0.0f};
        RwMatrix view;
        fn_800AD910(&view, &target, &look, &worldUp);
        RwMatrixOptimize(&view, 0);
        RwFrameTransform(camera->unk6C, &view, 0);
        Struct_8006E550* last = camera->unk60[0];
        Struct_8006E550* now = 0;
        Struct_80009DAC* ground;
        if (blocked || player->unk5C == 0 || player->unk2C == 0 ||
            (ground = player->unk2C->unk14) == 0) {
            now = camera->unk50->unk58->fn_8001EEA8(last, camPos, target);
        } else {
            look = ground->unk30;
            now = camera->unk50->unk58->fn_8001EEA8(player->unk60[0], look, target);
        }
        if (now != 0 && now != last) {
            camera->fn_80023250(&now, 1);
        }
    } else {
        camera->fn_800258BC();
    }
}

bool Struct_8004FC24::fn_vt38(const char* name, const char* value) {
    if (strcmp(name, "dist") == 0 && sscanf(value, "%f", &unk9C) > 0) {
        return true;
    }
    if (strcmp(name, "Reset") == 0) {
        unk28 = true;
        unkAC = true;
    }
    return false;
}
