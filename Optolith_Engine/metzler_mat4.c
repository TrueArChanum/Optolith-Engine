
// metzler_mat4.c

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#include <math.h>
#include "metzler_types.h"

Mat4 mat4_identity(void)
{
    Mat4 r = {0};
    r.m[0]  = 1.0f; // (0,0)
    r.m[5]  = 1.0f; // (1,1)
    r.m[10] = 1.0f; // (2,2)
    r.m[15] = 1.0f; // (3,3)
    return r;
}

// r = a * b  (column-major, index = row + col*4)
Mat4 mat4_mul(Mat4 a, Mat4 b)
{
    Mat4 r;
    for (int col = 0; col < 4; ++col) {
        for (int row = 0; row < 4; ++row) {
            r.m[row + col*4] =
            a.m[row + 0*4] * b.m[0 + col*4] +
            a.m[row + 1*4] * b.m[1 + col*4] +
            a.m[row + 2*4] * b.m[2 + col*4] +
            a.m[row + 3*4] * b.m[3 + col*4];
        }
    }
    return r;
}

Mat4 mat4_perspective(float fov_deg, float aspect, float near, float far)
{
    float f = 1.0f / tanf((fov_deg * 0.5f) * (3.14159265f / 180.0f));

    Mat4 r = {0};
    r.m[0]  = f / aspect;                 // (0,0)
    r.m[5]  = f;                          // (1,1)
    r.m[10] = (far + near) / (near - far); // (2,2)
    r.m[11] = -1.0f;                      // (3,2)
    r.m[14] = (2.0f * far * near) / (near - far); // (2,3)
    return r;
}

// NOTE: for ROLL_BACKWARD & ROLL_FORWARD
static Mat4 mat4_pitch_camera(float pitch)
{
    float c = cosf(pitch);
    float s = sinf(pitch);

    Mat4 r = mat4_identity();

    // Column-major:
    // [ 1  0  0  0 ]
    // [ 0  c -s  0 ]
    // [ 0  s  c  0 ]
    // [ 0  0  0  1 ]

    r.m[5] =  c;
    r.m[6] = -s;
    r.m[9] =  s;
    r.m[10] = c;

    return r;
}

// NOTE: SIDE-ROLLS
static Mat4 mat4_roll_camera(float roll)
{
    float c = cosf(roll);
    float s = sinf(roll);

    Mat4 r = mat4_identity();

    // Column-major:
    // [  c -s  0  0 ]
    // [  s  c  0  0 ]
    // [  0  0  1  0 ]
    // [  0  0  0  1 ]

    r.m[0] =  c;
    r.m[1] = -s;
    r.m[4] =  s;
    r.m[5] =  c;

    return r;
}

Mat4 mat4_look_yaw_pitch_roll(Vec3 pos, float yaw, float pitch, float roll)
{
    Mat4 view_yaw   = mat4_look_yaw(pos, yaw);
    Mat4 pitch_cam  = mat4_pitch_camera(pitch);
    Mat4 roll_cam   = mat4_roll_camera(roll);

    // Order: yaw → pitch → roll
    Mat4 view = mat4_mul(pitch_cam, view_yaw);
    view = mat4_mul(roll_cam, view);

    return view;
}

// NOTE: works but WARNING:
// two independent systems defining “forward”:
// Camera forward (from mat4_look_yaw): forward = (-sin(yaw), 0, -cos(yaw))
// Gameplay forward (movement, hitscan, AI): forward = (cos(angle), sin(angle))
// So even though player.angle == g_cam.angle,
// they did not mean the same direction in world space.
// NOTE: The entire renderer, BSP traversal, sprite billboarding, and world geometry are already built around that camera basis.
// NOTE: engine currently has two coordinate conventions:
// Camera (view matrix)	(-sin, -cos)	world → camera transform
// Gameplay (movement, AI)	(cos, sin)	logical forward
Mat4 mat4_look_yaw(Vec3 pos, float yaw)
{
    float c = cosf(yaw);
    float s = sinf(yaw);

    // Forward = (-s, 0, -c)
    // Right   = ( c, 0, -s)
    // Up      = ( 0, 1,  0)

    Mat4 r = mat4_identity();

    // Column-major
    r.m[0] =  c;   // right.x
    r.m[1] =  0;   // right.y
    r.m[2] = -s;   // right.z

    r.m[4] =  0;   // up.x
    r.m[5] =  1;   // up.y
    r.m[6] =  0;   // up.z

    r.m[8]  = -s;  // forward.x
    r.m[9]  =  0;  // forward.y
    r.m[10] = -c;  // forward.z

    // Translation
    r.m[12] = -(pos.x * r.m[0] + pos.y * r.m[1] + pos.z * r.m[2]);
    r.m[13] = -(pos.x * r.m[4] + pos.y * r.m[5] + pos.z * r.m[6]);
    r.m[14] = -(pos.x * r.m[8] + pos.y * r.m[9] + pos.z * r.m[10]);

    return r;
}

