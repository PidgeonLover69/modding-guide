// flight.h: a small flight model for the player. Only arithmetic: the plugin reads the keys,
// calls fly::step() once per tick and puts the player where the model says.
//
// Part of the modding guide examples. MIT License, see LICENSE in the root of this repository.
// Written for this guide; it is not Dragon Mode's flight code.
//
// The model, in plain words:
//   - The player has a forward speed along its heading. Forward on the stick (or W) speeds up,
//     back (or S) slows down, and air drag slows it down by itself.
//   - Left and right turn the heading, a bit slower at high speed.
//   - Speed gives lift. Below liftSpeed the player sinks, unless "hover" is on (then it keeps its
//     height when nothing is pressed) or up is pressed.
//   - Up and down climb and sink at up to climbRate metres per second.
//   - It never goes below the ground it knows of. Low, slow and not climbing, it lands.
// Angles are in radians, as in the game: heading 0 faces north (+y) and grows to the left.
// This file has no Windows code in it, so examples/tests can test it on any computer.
#pragma once
#include <math.h>

namespace fly {

const float kPi = 3.14159265f;

struct Vec {
    float x = 0, y = 0, z = 0;
};

// What the player asks for this tick. Every value from -1 to 1.
struct Input {
    float turn = 0;      // -1 left, 1 right
    float throttle = 0;  // -1 slower, 1 faster
    float climb = 0;     // -1 down, 1 up
};

// The numbers that make it feel the way it does. Change them and see.
struct Tune {
    float topSpeed = 45;    // metres per second, about 160 km/h
    float accel = 14;       // speeding up, metres per second each second
    float brake = 20;       // slowing down when asked to
    float drag = 0.004f;    // slowing down by itself: drag * speed * speed
    float turnRate = 1.6f;  // radians per second at low speed
    float climbRate = 9;    // metres per second up or down at most
    float climbAccel = 18;  // how quickly the climb follows the stick
    float liftSpeed = 14;   // from this speed on, speed alone holds the height
    float sinkRate = 4;     // metres per second down when slow and not hovering
    float landSpeed = 4;    // slower than this, low and not climbing: land
    float feet = 1.0f;      // the player's position is this far above its feet
    bool hover = true;      // keeps its height when nothing is pressed
};

struct State {
    Vec at;              // where the player is
    float heading = 0;   // which way it flies, radians
    float speed = 0;     // forward, metres per second
    float climb = 0;     // up, metres per second
    float bank = 0;      // -1 to 1, how much it leans into a turn (for a camera or an animation)
    float rising = 0;    // seconds of the take-off still to go: it climbs, and it cannot land
    bool flying = false;
};

inline float clampTo(float v, float lo, float hi) { return v < lo ? lo : (v > hi ? hi : v); }
inline float approach(float v, float target, float step) {
    return v < target ? (v + step > target ? target : v + step) : (v - step < target ? target : v - step);
}
inline float wrap(float a) {
    a = fmodf(a + kPi, 2 * kPi);
    if (a < 0) a += 2 * kPi;
    return a - kPi;
}

// Starts a flight where the player stands.
inline State takeOff(Vec at, float heading) {
    State s;
    s.at = at;
    s.heading = isfinite(heading) ? wrap(heading) : 0;
    s.climb = 6;
    s.rising = 0.6f;  // a hop of a few metres, so that it does not land again at once
    s.flying = true;
    return s;
}

// One tick. `dt` is the time since the last tick in seconds. `ground` is the height of the
// ground below, when `groundKnown`; over unknown ground the model cannot land.
inline void step(State* s, Input in, const Tune& t, float dt, float ground, bool groundKnown) {
    if (!s->flying) return;
    if (!isfinite(dt) || dt <= 0) return;
    if (dt > 0.1f) dt = 0.1f;  // a long frame (a loading pause) must not throw the player far
    in.turn = isfinite(in.turn) ? clampTo(in.turn, -1, 1) : 0;
    in.throttle = isfinite(in.throttle) ? clampTo(in.throttle, -1, 1) : 0;
    in.climb = isfinite(in.climb) ? clampTo(in.climb, -1, 1) : 0;

    // Forward speed: the stick, then drag.
    if (in.throttle > 0) s->speed += in.throttle * t.accel * dt;
    if (in.throttle < 0) s->speed += in.throttle * t.brake * dt;
    s->speed -= t.drag * s->speed * s->speed * dt;
    s->speed = clampTo(s->speed, 0, t.topSpeed);

    // Turning: right makes the heading smaller. Fast, it turns wider.
    const float rate = t.turnRate / (1 + s->speed / 30);
    s->heading = wrap(s->heading - in.turn * rate * dt);
    s->bank = approach(s->bank, in.turn * clampTo(s->speed / t.liftSpeed, 0, 1), 3 * dt);

    // Up and down: what is asked for, or what lift and hover give.
    const float lift = clampTo(s->speed / t.liftSpeed, 0, 1);  // 1: speed alone holds the height
    float wanted = in.climb * t.climbRate;
    if (in.climb == 0) wanted = t.hover ? 0 : -(1 - lift) * t.sinkRate;
    if (s->rising > 0) {
        s->rising -= dt;
        if (wanted < 6) wanted = 6;
    }
    s->climb = approach(s->climb, wanted, t.climbAccel * dt);

    // Move.
    s->at.x += -sinf(s->heading) * s->speed * dt;
    s->at.y += cosf(s->heading) * s->speed * dt;
    s->at.z += s->climb * dt;

    // The ground.
    if (groundKnown && isfinite(ground)) {
        const float lowest = ground + t.feet;
        if (s->at.z < lowest) {
            s->at.z = lowest;
            if (s->climb < 0) s->climb = 0;
        }
        const bool low = s->at.z - lowest < 0.6f;
        if (low && s->rising <= 0 && s->speed < t.landSpeed && in.climb <= 0 && s->climb <= 0.5f) {
            s->flying = false;  // landed: feet on the ground
            s->at.z = lowest;
            s->climb = 0;
        }
    }
}

}  // namespace fly
