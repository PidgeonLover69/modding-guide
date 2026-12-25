// follow.h: where a camera that follows someone stands and where it looks. Only arithmetic.
//
// Part of the modding guide examples. MIT License, see LICENSE in the root of this repository.
//
// The game's angles are in radians. A heading (yaw) of 0 faces north (+y), and it grows to the
// left: the direction of yaw is (-sin(yaw), cos(yaw)). Pitch is up and down, negative is down.
// This file has no Windows code in it, so examples/tests can test it on any computer.
#pragma once
#include <math.h>

namespace follow {

const float kPi = 3.14159265f;

struct Vec {
    float x = 0, y = 0, z = 0;
};

struct View {
    Vec at;           // where the camera stands
    float pitch = 0;  // up and down, radians
    float yaw = 0;    // left and right, radians
};

// An angle moved into -pi to pi, so that "a little to the left" is never "almost all the way round".
inline float wrap(float a) {
    if (!isfinite(a)) return 0;
    a = fmodf(a + kPi, 2 * kPi);
    if (a < 0) a += 2 * kPi;
    return a - kPi;
}

// Moves `current` toward `target` the short way round. `halfLife` is how many seconds it takes
// to close half the gap, so the camera follows softly and the same on fast and slow PCs.
inline float ease(float current, float target, float dt, float halfLife) {
    if (!isfinite(current)) return wrap(target);
    if (dt <= 0 || halfLife <= 0) return wrap(target);
    const float keep = expf(-0.6931472f * dt / halfLife);  // 0.693... is the natural log of 2
    return wrap(current + wrap(target - current) * (1 - keep));
}

// A camera `distance` metres behind a point at heading `yaw`, `height` metres above it, looking
// at a spot `lookUp` metres above the point.
inline View behind(Vec target, float yaw, float distance, float height, float lookUp) {
    View v;
    v.at.x = target.x + sinf(yaw) * distance;  // behind is the opposite of (-sin, cos)
    v.at.y = target.y - cosf(yaw) * distance;
    v.at.z = target.z + height;
    const float dx = target.x - v.at.x, dy = target.y - v.at.y, dz = target.z + lookUp - v.at.z;
    v.pitch = atan2f(dz, sqrtf(dx * dx + dy * dy));
    v.yaw = atan2f(-dx, dy);
    return v;
}

}  // namespace follow
