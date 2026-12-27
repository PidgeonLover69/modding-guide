// steer.h: how a thing follows the player, one tick at a time. Only arithmetic.
//
// Part of the modding guide examples. MIT License, see LICENSE in the root of this repository.
//
// The follower comes toward the player and stops `gap` metres away, on whatever side it is. So it
// never drives through a player who turns round. The further away, the faster, up to `topSpeed`.
// It turns to face where it goes, at most `turnRate` radians a second. The plugin gives the answer
// to the game with SET_ENTITY_ROTATION and SET_ENTITY_VELOCITY.
// Angles are in radians, as in the game: heading 0 faces north (+y) and grows to the left.
// This file has no Windows code in it, so examples/tests can test it on any computer.
#pragma once
#include <math.h>

namespace steer {

const float kPi = 3.14159265f;

struct Vec {
    float x = 0, y = 0, z = 0;
};

struct Tune {
    float gap = 8;        // metres from the player: this close, it stands still
    float topSpeed = 25;  // metres per second, 90 km/h
    float pull = 0.8f;    // metres per second of speed for each metre away
    float turnRate = 2;   // radians per second
    float tooFar = 120;   // metres: further than this, the plugin puts it back behind the player
};

struct Answer {
    float vx = 0, vy = 0;   // the speed to set, metres per second
    float heading = 0;      // the way to face
    float distance = 0;     // from the player, metres
};

inline float wrap(float a) {
    if (!isfinite(a)) return 0;
    a = fmodf(a + kPi, 2 * kPi);
    if (a < 0) a += 2 * kPi;
    return a - kPi;
}

// The point `gap` metres behind someone at `at` who faces `heading`: where the plugin puts a
// follower that was left too far behind.
inline Vec behind(Vec at, float heading, float gap) {
    Vec p = at;
    p.x += sinf(heading) * gap;  // ahead is (-sin, cos), so behind is (sin, -cos)
    p.y -= cosf(heading) * gap;
    return p;
}

// One tick. `me` and `myHeading`: the follower now. `player`: whom it follows.
inline Answer step(Vec me, float myHeading, Vec player, const Tune& t, float dt) {
    Answer a;
    a.heading = wrap(myHeading);
    const float dx = player.x - me.x, dy = player.y - me.y;
    a.distance = sqrtf(dx * dx + dy * dy);
    if (!isfinite(a.distance) || a.distance <= t.gap) return a;
    float speed = (a.distance - t.gap) * t.pull;
    if (speed > t.topSpeed) speed = t.topSpeed;
    a.vx = dx / a.distance * speed;
    a.vy = dy / a.distance * speed;
    if (speed > 1 && dt > 0) {  // turn toward where it goes, not faster than turnRate
        if (dt > 0.1f) dt = 0.1f;  // a loading pause must not spin it round
        const float want = atan2f(-dx, dy);
        const float most = t.turnRate * dt;
        float turn = wrap(want - a.heading);
        if (turn > most) turn = most;
        if (turn < -most) turn = -most;
        a.heading = wrap(a.heading + turn);
    }
    return a;
}

}  // namespace steer
