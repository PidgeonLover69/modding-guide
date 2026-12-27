// natives.h: the game functions the examples call, each with its 64-bit id.
//
// The function names, ids and argument types come from the native database by modpapi and
// contributors, licensed under CC BY 4.0 (https://creativecommons.org/licenses/by/4.0/).
// Changed: a few entries picked and turned into C++ calls. The rest of this file is part of
// the modding guide examples, MIT License (see LICENSE in the root of this repository).
//
// To add a function: find it in ViceHook's natives.h (or the database it names), copy its
// name, id and argument types into a line like the ones below, and credit the source.
//
// The first word of the comment over each function is how sure ViceHook's list (version 0.35.0)
// is about the name: verified-high or verified-medium = checked in the game; corroborated = a
// name from other people's work that sits where the game's own order says it should, but what it
// does was not checked. Chapter 4 of the guide has the whole list of these words.
// All rotations and headings in this game are in radians, not degrees.
#pragma once
#include "call.h"

namespace PLAYER {
// verified-medium. The handle of the person you play.
inline Ped PLAYER_PED_ID() { return game::call<Ped>(0x6471F11FF69D8A77ull); }
}  // namespace PLAYER

namespace ENTITY {
// corroborated.
inline BOOL DOES_ENTITY_EXIST(Entity entity) { return game::call<BOOL>(0xD1F0E9882BD42914ull, entity); }
// corroborated.
inline BOOL IS_ENTITY_DEAD(Entity entity) { return game::call<BOOL>(0x18AFB44582A4E077ull, entity); }
// verified-medium. Where it is, in metres. ViceHook's own examples and Dragon Mode pass FALSE as the second argument.
inline Vector3 GET_ENTITY_COORDS(Entity entity, BOOL p1) { return game::call<Vector3>(0x6C660BB25792A0F9ull, entity, p1); }
// verified-high.
inline int GET_ENTITY_HEALTH(Entity entity) { return game::call<int>(0x158C3F087DC97878ull, entity); }
// verified-high.
inline int GET_ENTITY_MAX_HEALTH(Entity entity, BOOL p1) { return game::call<int>(0x92E8F3C3EA28A89Full, entity, p1); }
// verified-medium. Sets its health. ViceHook's own template passes "nobody" (Entity{}), FALSE, FALSE as the last three.
inline void SET_ENTITY_HEALTH(Entity entity, int health, Entity p2, BOOL p3, BOOL p4) {
    game::call<void>(0x742054EA53D89812ull, entity, health, p2, p3, p4);
}

// verified-high. A point given relative to the entity (x right, y ahead, z up, in metres) as a
// point in the world.
inline Vector3 GET_OFFSET_FROM_ENTITY_IN_WORLD_COORDS(Entity entity, Vector3 offset) {
    return game::call<Vector3>(0x4F1ED7B7E7660CD7ull, entity, offset);
}
// corroborated. Which way it faces, in radians.
inline float GET_ENTITY_HEADING(Entity entity) { return game::call<float>(0x91D0AAF83DCF226Aull, entity); }
// corroborated. It also puts the entity level: a car on a slope loses its tilt.
inline void SET_ENTITY_HEADING(Entity entity, float heading) { game::call<void>(0xBA3B9AE430D463F9ull, entity, heading); }
// verified-medium. How it is turned, in radians: x up and down, y to the side, z the heading.
// ViceHook's own menu passes 2 as the order.
inline Vector3 GET_ENTITY_ROTATION(Entity entity, int order) { return game::call<Vector3>(0x3CD34B701F635079ull, entity, order); }
// corroborated. The order is 2 again. ViceHook's own menu passes TRUE as the last one, to place a
// thing once. For a car that is turned in every tick, FALSE keeps its wheels on the road (11-follow).
inline void SET_ENTITY_ROTATION(Entity entity, Vector3 rotation, int order, BOOL p3) {
    game::call<void>(0x0121BBE16337CEB2ull, entity, rotation, order, p3);
}
// verified-medium. Moves it. ViceHook's cookbook passes FALSE, FALSE, FALSE, FALSE, -1.0 as the rest.
inline void SET_ENTITY_COORDS(Entity entity, Vector3 to, BOOL p2, BOOL p3, BOOL p4, BOOL p5, float p6) {
    game::call<void>(0xF9F5FD94F97BC258ull, entity, to, p2, p3, p4, p5, p6);
}
// corroborated. Moves it without the game's own small height correction. Dragon Mode passes
// FALSE, FALSE, FALSE, 0.0 as the rest.
inline void SET_ENTITY_COORDS_NO_OFFSET(Entity entity, Vector3 to, BOOL p2, BOOL p3, BOOL p4, float p5) {
    game::call<void>(0x53E25C7ADC65CCAEull, entity, to, p2, p3, p4, p5);
}
// corroborated. TRUE holds it in place: gravity and walking no longer move it.
inline void FREEZE_ENTITY_POSITION(Entity entity, BOOL frozen) { game::call<void>(0x294E68AB82610485ull, entity, frozen); }
// corroborated. TRUE once the ground around it is loaded, so that it does not fall through.
inline BOOL HAS_COLLISION_LOADED_AROUND_ENTITY(Entity entity) { return game::call<BOOL>(0xAD4630A3414E9FF6ull, entity); }
// corroborated. Dragon Mode passes (FALSE, FALSE, FALSE) to switch collision off and
// (TRUE, TRUE, FALSE) to switch it on again.
inline void SET_ENTITY_COLLISION(Entity entity, BOOL p1, BOOL p2, BOOL p3) { game::call<void>(0xF6BAC47309907DF6ull, entity, p1, p2, p3); }
// verified-medium. TRUE: nothing hurts it.
inline void SET_ENTITY_INVINCIBLE(Entity entity, BOOL on) { game::call<void>(0x3BD903475A3C78C9ull, entity, on); }
// corroborated. Its speed and direction, in metres per second.
inline void SET_ENTITY_VELOCITY(Entity entity, Vector3 velocity) { game::call<void>(0x91692E90E3664484ull, entity, velocity); }
// corroborated. The model's key. ViceHook's natives.h types the answer as a 32-bit Hash, but
// ViceHook's own code reads all 64 bits (a model key is 64-bit in this game), so this does too.
inline uint64_t GET_ENTITY_MODEL(Entity entity) { return game::call<uint64_t>(0x6DEF2C9A2589560Cull, entity); }
// corroborated. Takes a pointer to the handle, as ViceHook's own menu passes it. Only for
// things your plugin made.
inline void DELETE_ENTITY(Entity* entity) { game::call<void>(0x42E65B68B32C7387ull, reinterpret_cast<Any>(entity)); }
// corroborated. Hands a vehicle your plugin made back to the game, which may clear it away later.
inline void SET_VEHICLE_AS_NO_LONGER_NEEDED(Vehicle* vehicle) { game::call<void>(0xBE729DC69D64058Bull, reinterpret_cast<Any>(vehicle)); }
}  // namespace ENTITY

namespace PED {
// corroborated. The vehicle the ped sits in or is getting into; an empty handle when none.
inline Vehicle GET_VEHICLE_PED_IS_USING(Ped ped, BOOL p1) { return game::call<Vehicle>(0xE5D157829F6B52FEull, ped, p1); }
// corroborated.
inline BOOL IS_PED_A_PLAYER(Ped ped) { return game::call<BOOL>(0x73934974EDACB3CBull, ped); }
// corroborated. FALSE: the ped does not fall over limp when hit.
inline void SET_PED_CAN_RAGDOLL(Ped ped, BOOL can) { game::call<void>(0xA95AB1D54ED7C88Full, ped, can); }
}  // namespace PED

namespace STREAMING {
// corroborated. Asks the game to load the ground at a place.
inline void REQUEST_COLLISION_AT_COORD(Vector3 at) { game::call<void>(0x9D5FCC36F5C8DF0Eull, at); }
// corroborated. TRUE while the game switches between its characters.
inline BOOL IS_PLAYER_SWITCH_IN_PROGRESS() { return game::call<BOOL>(0xAD6886E212DF34E0ull); }
}  // namespace STREAMING

namespace CLOCK {
// verified-high. The time of day in the game.
inline int GET_CLOCK_HOURS() { return game::call<int>(0x3D4E6E6637D30DF7ull); }
// verified-high.
inline int GET_CLOCK_MINUTES() { return game::call<int>(0x47DC2440B1E9DDCEull); }
// verified-high. Hours, minutes, seconds. ViceHook's cookbook passes FALSE as the last one.
inline void SET_CLOCK_TIME(int hours, int minutes, int seconds, BOOL p3) { game::call<void>(0x04D21127C5AD3A60ull, hours, minutes, seconds, p3); }
// corroborated. TRUE stops the clock. ViceHook's cookbook passes FALSE as the second one.
inline void PAUSE_CLOCK(BOOL paused, BOOL p1) { game::call<void>(0x6D40C881B2E5A6F3ull, paused, p1); }
}  // namespace CLOCK

namespace MISC {
// verified-high. Sets the weather by the 32-bit hash of its name (joaat). ViceHook's cookbook
// passes TRUE, TRUE, TRUE, 0.0, TRUE, FALSE: the weather changes at once and stays.
inline void SET_WEATHER_TYPE(Hash weather, BOOL p1, BOOL p2, BOOL p3, float p4, BOOL p5, BOOL p6) {
    game::call<void>(0x01F6A4A5A6E8B0E5ull, weather, p1, p2, p3, p4, p5, p6);
}
// corroborated. Lets the game choose the weather again.
inline void CLEAR_WEATHER_TYPE_PERSIST() { game::call<void>(0xECE1B51627A201A3ull); }
// corroborated.
inline void CLEAR_OVERRIDE_WEATHER() { game::call<void>(0x9001C33C7F5C670Eull); }
// corroborated. The height of the ground below a point. `z` and `normal` must point at buffers
// aligned to 16 bytes (alignas(16)). ViceHook's cookbook uses it to find the ground.
inline BOOL GET_GROUND_Z_AND_NORMAL_FOR_3D_COORD(Vector3 from, float* z, float* normal) {
    return game::call<BOOL>(0x9CE61954D5D63565ull, from, reinterpret_cast<Any>(z), reinterpret_cast<Any>(normal));
}
}  // namespace MISC

namespace TASK {
// corroborated. The ped runs away from another one. Dragon Mode passes 0, 0 as the last two.
inline void TASK_FLEE_PED(Ped ped, Ped from, int p2, Any p3) { game::call<void>(0x9202831602BAE8A5ull, ped, from, p2, p3); }
}  // namespace TASK

namespace FIRE {
// corroborated. An explosion at a place. ViceHook's own menu passes type 2, 1.0, TRUE, FALSE, 0.5.
inline void ADD_EXPLOSION(Vector3 at, int type, float scale, BOOL p3, BOOL p4, float p5) {
    game::call<void>(0x6256DACF8290A709ull, at, type, scale, p3, p4, p5);
}
}  // namespace FIRE

namespace CAM {
// corroborated. Makes a camera of the kind named by the hash. -1 when it could not.
// ViceHook's own code uses joaat("DEFAULT_SCRIPTED_CAMERA") as the kind.
inline int CREATE_CAMERA(Hash kind, BOOL p1) { return game::call<int>(0x15B993B9A8320786ull, kind, p1); }
// corroborated.
inline void DESTROY_CAM(int cam, BOOL p1) { game::call<void>(0x2802AEBAB1981F49ull, cam, p1); }
// corroborated.
inline BOOL DOES_CAM_EXIST(int cam) { return game::call<BOOL>(0x89B028FBEAC52BA8ull, cam); }
// corroborated.
inline void SET_CAM_ACTIVE(int cam, BOOL on) { game::call<void>(0x9EC7FF3778D6A435ull, cam, on); }
// corroborated. TRUE shows the active script camera, FALSE gives the game's camera back. Dragon
// Mode passes (TRUE or FALSE, TRUE, 700, TRUE, FALSE, 0): 700 ms of blending.
inline void RENDER_SCRIPT_CAMS(BOOL on, BOOL ease, int ms, BOOL p3, BOOL p4, int p5) {
    game::call<void>(0x1B6BD1B0CCD7EE98ull, on, ease, ms, p3, p4, p5);
}
// corroborated.
inline void SET_CAM_COORD(int cam, Vector3 at, BOOL p2) { game::call<void>(0x611B6219061182BEull, cam, at, p2); }
// corroborated. x is the pitch (up and down), y the roll, z the yaw, in radians. Dragon Mode
// passes 2 as the order and FALSE as the last one.
inline void SET_CAM_ROT(int cam, Vector3 rotation, int order, BOOL p3) { game::call<void>(0xF52878E69C20597Eull, cam, rotation, order, p3); }
// corroborated. The field of view in degrees. Dragon Mode uses about 58.
inline void SET_CAM_FOV(int cam, float degrees) { game::call<void>(0x77262BD6D89991A6ull, cam, degrees); }
// corroborated. TRUE while the game shows its own camera, not one of a script.
inline BOOL IS_GAMEPLAY_CAM_RENDERING() { return game::call<BOOL>(0xB7CB1BED799F158Eull); }
// corroborated. TRUE while the picture is black, for example in a loading fade.
inline BOOL IS_SCREEN_FADED_OUT() { return game::call<BOOL>(0x20D007B80AB8D37Full); }
}  // namespace CAM
