#include "touch.h"

#include <algorithm>
#include <cmath>
#include <cstring>

namespace obf {

namespace {

constexpr float kStickDeadzone = 0.15f;

int zone_of(const TouchLayout& l, float x, float y) {
    for (int i = 0; i < kTouchCount; ++i)
        if (l.button[static_cast<size_t>(i)].has(x, y)) return i;
    if (l.move_zone.has(x, y)) return static_cast<int>(TouchButton::Move);
    if (l.look_zone.has(x, y)) return static_cast<int>(TouchButton::Look);
    return -1;
}

// The stick's displacement of one finger, scaled by the radius, clamped to the unit circle and with a dead zone.
void stick(const TouchFinger& f, const TouchLayout& l, float& x, float& y) {
    x = y = 0;
    const float r = std::max(l.stick_r, 1.0f), dx0 = f.x - f.x0, dy0 = f.y - f.y0, len = std::sqrt(dx0 * dx0 + dy0 * dy0);
    if (len < kStickDeadzone * r) return;
    const float k = len > r ? r / len : 1.0f;
    x = dx0 * k / r, y = -dy0 * k / r;  // up on the screen is forward
}

}  // namespace

TouchLayout touch_layout(int w, int h) {
    TouchLayout l;
    const float W = static_cast<float>(std::max(w, 1)), H = static_cast<float>(std::max(h, 1));
    const float A = W / H;  // the width in screen heights; the layout is drawn in height units, then scaled by H
    const auto place = [&](TouchButton b, float cx, float cy, float side) {
        l.button[static_cast<size_t>(b)] = {(cx - side / 2) * H, (cy - side / 2) * H, side * H, side * H};
    };
    // Right thumb: Fire in the corner, Crouch and Lie to its left, Zoom and Run above it.
    place(TouchButton::Fire, A - 0.135f, 0.85f, 0.18f);
    place(TouchButton::Zoom, A - 0.135f, 0.63f, 0.115f);
    place(TouchButton::Run, A - 0.135f, 0.49f, 0.115f);
    place(TouchButton::Crouch, A - 0.315f, 0.80f, 0.125f);
    place(TouchButton::Lie, A - 0.315f, 0.65f, 0.125f);
    // Left thumb: a row of small buttons above the stick (the stick starts wherever the thumb goes down).
    place(TouchButton::Jump, 0.075f, 0.43f, 0.11f);
    place(TouchButton::Reload, 0.205f, 0.43f, 0.11f);
    place(TouchButton::Use, 0.335f, 0.43f, 0.11f);
    place(TouchButton::Switch, 0.465f, 0.43f, 0.11f);
    // Top right: Map, Scores, Menu and Class, the smallest, out of the thumbs' way.
    place(TouchButton::Map, A - 0.075f, 0.09f, 0.10f);
    place(TouchButton::Scores, A - 0.19f, 0.09f, 0.10f);
    place(TouchButton::Menu, A - 0.305f, 0.09f, 0.10f);
    place(TouchButton::Class, A - 0.42f, 0.09f, 0.10f);
    l.move_zone = {0, 0, 0.5f * W, H};
    l.look_zone = {0.5f * W, 0, 0.5f * W, H};
    l.stick_r = 0.13f * H;
    l.stick_x = 0.20f * H;  // its base icon (2.8 radii wide) stays on the screen
    l.stick_y = 0.71f * H;
    return l;
}

TouchInput::TouchInput(int w, int h) : layout_(touch_layout(w, h)) {}
void TouchInput::resize(int w, int h) { layout_ = touch_layout(w, h); }

const TouchFinger* TouchInput::find(int64_t id) const {
    for (const TouchFinger& f : fingers_)
        if (f.id == id) return &f;
    return nullptr;
}

void TouchInput::down(int64_t id, float x, float y) {
    // A down for a finger still in the list is a new touch (its up was lost): the old one goes, so an id is never stuck.
    fingers_.erase(std::remove_if(fingers_.begin(), fingers_.end(), [&](const TouchFinger& f) { return f.id == id; }), fingers_.end());
    TouchFinger f;
    f.id = id, f.x0 = f.x = x, f.y0 = f.y = y, f.zone = zone_of(layout_, x, y), f.fresh = true;
    fingers_.push_back(f);
    if (f.zone == static_cast<int>(TouchButton::Run)) walk_ = !walk_;
}

void TouchInput::motion(int64_t id, float x, float y) {
    for (TouchFinger& f : fingers_)
        if (f.id == id) {
            if (f.zone == static_cast<int>(TouchButton::Look)) look_dx_ += x - f.x, look_dy_ += y - f.y;
            f.x = x, f.y = y;
            return;
        }
}

void TouchInput::up(int64_t id) {
    fingers_.erase(std::remove_if(fingers_.begin(), fingers_.end(), [&](const TouchFinger& f) { return f.id == id; }), fingers_.end());
}

void TouchInput::cancel() { fingers_.clear(), look_dx_ = look_dy_ = 0, walk_ = false; }

bool TouchInput::held(TouchButton b) const {
    const int z = static_cast<int>(b);
    return std::any_of(fingers_.begin(), fingers_.end(), [&](const TouchFinger& f) { return f.zone == z; });
}

bool TouchInput::tap(TouchButton b) const {
    const int z = static_cast<int>(b);
    return std::any_of(fingers_.begin(), fingers_.end(), [&](const TouchFinger& f) { return f.zone == z && f.fresh; });
}

float TouchInput::move_x() const {
    float x = 0, y = 0;
    for (const TouchFinger& f : fingers_)
        if (f.zone == static_cast<int>(TouchButton::Move)) {
            stick(f, layout_, x, y);
            break;
        }
    return x;
}

float TouchInput::move_y() const {
    float x = 0, y = 0;
    for (const TouchFinger& f : fingers_)
        if (f.zone == static_cast<int>(TouchButton::Move)) {
            stick(f, layout_, x, y);
            break;
        }
    return y;
}

void TouchInput::look(float& dx, float& dy) const { dx = look_dx_, dy = look_dy_; }

bool TouchInput::holds(const std::string& input) const {
    struct Entry {
        const char* input;
        TouchButton button;
    };
    static const Entry kMap[] = {
        {"c_pifire", TouchButton::Fire},        {"c_pialtfire", TouchButton::Zoom},       {"c_picrouch", TouchButton::Crouch},
        {"c_pilie", TouchButton::Lie},          {"c_piwalk", TouchButton::Run},           {"c_piaction", TouchButton::Jump},
        {"c_pireload", TouchButton::Reload},    {"c_piuse", TouchButton::Use},            {"c_pinextitem", TouchButton::Switch},
        {"c_pimap", TouchButton::Map},          {"c_pishowscoreboard", TouchButton::Scores}, {"c_gishowscoreboard", TouchButton::Scores},
    };
    for (const Entry& e : kMap)
        if (input == e.input) {
            if (e.button == TouchButton::Run) return walk_;
            if (e.button == TouchButton::Switch) return tap(TouchButton::Switch);  // one item per tap
            return held(e.button);
        }
    return false;
}

void TouchInput::end_frame() {
    for (TouchFinger& f : fingers_) f.fresh = false;
    look_dx_ = look_dy_ = 0;
}

void touch_quads(const TouchLayout& l, const TouchInput& t, std::vector<HudQuad>& out) {
    const auto solid = [&](const TouchRect& r, float red, float green, float blue, float alpha) {
        HudQuad q{};
        q.x = r.x, q.y = r.y, q.w = r.w, q.h = r.h;
        q.u0 = q.v0 = q.u1 = q.v1 = -1;  // solid colour
        q.rgba[0] = red, q.rgba[1] = green, q.rgba[2] = blue, q.rgba[3] = alpha;
        out.push_back(q);
    };
    const auto icon = [&](float cx, float cy, float side, int cell, float alpha) {
        HudQuad q{};
        q.x = cx - side / 2, q.y = cy - side / 2, q.w = side, q.h = side;
        const float u = static_cast<float>(cell % 4) * 0.25f, v = static_cast<float>(cell / 4) * 0.25f;
        q.u0 = u, q.v0 = v, q.u1 = u + 0.25f, q.v1 = v + 0.25f;
        q.rgba[0] = q.rgba[1] = q.rgba[2] = 1, q.rgba[3] = alpha;
        q.tex = kTouchTexture;
        out.push_back(q);
    };
    // The stick: its icon dimmed at rest, a smaller one as the knob where the thumb pushed it.
    const float r = l.stick_r, base = r * 2.8f;
    solid({l.stick_x - base / 2, l.stick_y - base / 2, base, base}, 0.02f, 0.02f, 0.02f, 0.20f);
    icon(l.stick_x, l.stick_y, base, static_cast<int>(TouchButton::Move), 0.35f);
    icon(l.stick_x + t.move_x() * r, l.stick_y - t.move_y() * r, r * 1.4f, static_cast<int>(TouchButton::Move), 0.9f);
    // The buttons: a dark square and the icon; lit while held, the Run icon dim while walking.
    for (int i = static_cast<int>(TouchButton::Fire); i <= static_cast<int>(TouchButton::Class); ++i) {
        const TouchButton b = static_cast<TouchButton>(i);
        const TouchRect& q = l.button[static_cast<size_t>(i)];
        const bool on = t.held(b), slow = b == TouchButton::Run && t.walk();
        solid(q, on ? 0.55f : 0.02f, on ? 0.45f : 0.02f, on ? 0.15f : 0.02f, on ? 0.55f : 0.35f);
        const float pad = 0.10f * q.w;
        icon(q.x + q.w / 2, q.y + q.h / 2, q.w - 2 * pad, i, slow ? 0.40f : 0.92f);
    }
}

}  // namespace obf
