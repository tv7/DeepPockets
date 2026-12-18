#include "cam.h"

#include <windows.h>
#include <algorithm>
#include <cmath>

#include "main.h"
#include "natives.h"

namespace cam {
namespace {
constexpr float kPi = 3.14159265f;
int g_cam = -1;
Ped g_on{};  // who it looks at
bool g_turned = false;
float g_heading = 0;   // the way you faced before
struct View { float far_, up, look, side, fov; };
View g_is{};
float g_turn = 0, g_low = 0;  // how much lower your head is than when you stand
uint64_t g_last = 0;

Vector3 v3(float x, float y, float z) { Vector3 v{}; v.x = x; v.y = y; v.z = z; return v; }
View viewOf(On w) {
    switch (w) {
        case On::Head: return {1.75f, .68f, .64f, -.40f, 30};
        case On::Chest: return {1.7f, .42f, .36f, -.36f, 31};
        case On::Legs: return {2.1f, -.35f, -.42f, -.50f, 31};
        case On::Feet: return {1.6f, -.55f, -.84f, -.40f, 31};
        case On::Wrist: return {1.5f, .0f, -.05f, -.30f, 30};
        default: return {3.4f, .10f, -.03f, -.86f, 36};
    }
}
// How far one can see from there to there: 1 is all the way.
bool clear(const Ped& p, const Vector3& from, const Vector3& to) {
    const int probe = SHAPETEST::START_EXPENSIVE_SYNCHRONOUS_SHAPE_TEST_LOS_PROBE(from, to, 0x1FF, p, 7);
    alignas(16) uint64_t hit[2] = {}, at[4] = {}, normal[4] = {}, what[4] = {};
    vh::invoke<int>(0xAEF704E212175383ull, probe, hit, at, normal, what, FALSE);
    return !(hit[0] & 0xFFFFFFFFull);
}
void place(const Ped& p) {
    const Vector3 r = ENTITY::GET_ENTITY_COORDS(p, TRUE), f0 = ENTITY::GET_ENTITY_FORWARD_VECTOR(p);
    const float c = cosf(g_turn), s = sinf(g_turn), fx = f0.x * c - f0.y * s, fy = f0.x * s + f0.y * c;
    const float by = g_low * (g_is.look > .2f ? 1 : g_is.look > -.2f ? .5f : 0);
    const Vector3 at = v3(r.x + fx * g_is.far_ + fy * g_is.side, r.y + fy * g_is.far_ - fx * g_is.side, r.z + g_is.up - by);
    const float dx = -fx * g_is.far_, dy = -fy * g_is.far_, dz = g_is.look - g_is.up;
    CAM::SET_CAM_COORD(g_cam, at, FALSE);
    CAM::SET_CAM_ROT(g_cam, v3(atan2f(dz, sqrtf(dx * dx + dy * dy)), 0, atan2f(-dx, dy)), 2, FALSE);
    CAM::SET_CAM_FOV(g_cam, g_is.fov);
}
}  // namespace

bool running() { return g_cam >= 0; }
void off() { CAM::RENDER_SCRIPT_CAMS(FALSE, FALSE, 0, TRUE, FALSE, 0); }
bool start(const Ped& p) {
    if (g_cam >= 0) return true;
    if (PED::IS_PED_IN_ANY_VEHICLE(p, TRUE, FALSE, FALSE) || !ENTITY::DOES_ENTITY_EXIST(p)) return false;
    // Turn to where there is room: straight on first, then more and more to the sides.
    const Vector3 r = ENTITY::GET_ENTITY_COORDS(p, TRUE), f = ENTITY::GET_ENTITY_FORWARD_VECTOR(p);
    float best = 10;
    for (const float a : {0.0f, .5f, -.5f, 1.0f, -1.0f, 1.6f, -1.6f, 2.3f, -2.3f, kPi}) {
        const float fx = f.x * cosf(a) - f.y * sinf(a), fy = f.x * sinf(a) + f.y * cosf(a);
        const auto to = [&](float side, float up) { return v3(r.x + fx * 3.7f + fy * side, r.y + fy * 3.7f - fx * side, r.z + up); };
        if (clear(p, v3(r.x, r.y, r.z + .5f), to(-.86f, .3f)) && clear(p, v3(r.x, r.y, r.z - .3f), to(-.86f, 0)) && clear(p, v3(r.x, r.y, r.z - .75f), to(-.86f, -.1f))) { best = a; break; }
    }
    if (best > 9) return false;
    g_turned = best != 0;
    g_on = p;
    g_heading = ENTITY::GET_ENTITY_HEADING(p);
    if (g_turned) ENTITY::SET_ENTITY_HEADING(p, g_heading + best);
    g_cam = CAM::CREATE_CAMERA(util::joaat("DEFAULT_SCRIPTED_CAMERA"), FALSE);
    if (g_cam < 0) return false;
    g_is = viewOf(On::Body);
    g_turn = g_low = 0;
    g_last = GetTickCount64();
    CAM::SET_CAM_ACTIVE(g_cam, TRUE);
    place(p);
    CAM::RENDER_SCRIPT_CAMS(TRUE, FALSE, 0, TRUE, FALSE, 0);
    return true;
}
void frame(const Ped& p, On what, float turn) {
    if (g_cam < 0) return;
    const float head = PED::GET_PED_BONE_COORDS(p, int(util::joaat("SKEL_Head")), v3(0, 0, 0)).z - ENTITY::GET_ENTITY_COORDS(p, TRUE).z;
    const uint64_t now = GetTickCount64();
    const float k = 1 - expf(-float(std::min<uint64_t>(now - g_last, 100)) / 130.0f);
    g_last = now;
    const View to = viewOf(what);
    const auto go = [&](float& v, float t) { v += (t - v) * k; };
    go(g_is.far_, to.far_);
    go(g_is.up, to.up);
    go(g_is.look, to.look);
    go(g_is.side, to.side);
    go(g_is.fov, to.fov);
    go(g_turn, turn);
    go(g_low, fabsf(head) < 1 && head != 0 ? std::clamp(.62f - head, 0.0f, .8f) : 0);
    place(p);
}
void stop(const Ped&) {
    if (g_cam < 0) return;
    const Ped p = g_on;
    CAM::SET_CAM_ACTIVE(g_cam, FALSE);
    CAM::DESTROY_CAM(g_cam, FALSE);
    CAM::RENDER_SCRIPT_CAMS(FALSE, FALSE, 0, TRUE, FALSE, 0);
    g_cam = -1;
    if (g_turned && ENTITY::DOES_ENTITY_EXIST(p)) ENTITY::SET_ENTITY_HEADING(p, g_heading);
}
}  // namespace cam
