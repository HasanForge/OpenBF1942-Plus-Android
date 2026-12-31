// On-screen touch controls for the Android port: a move stick on the left, look drag on the right and one icon
// button per action, drawn as HUD quads from the sheet assets/touch_icons.tga (white icons on transparent, a 4 x 4
// grid of 256 x 256 px cells, in the order of TouchButton). No GL.
#pragma once
#include <array>
#include <cstdint>
#include <string>
#include <vector>

#include "hud.h"

namespace obf {

// The icons of the sheet, cell by cell (0-13); cell 14 is a pause symbol, cell 15 is empty. Move and Look are the
// zones, not buttons: the stick icon is drawn for the stick and the eye icon is not drawn.
enum class TouchButton { Move = 0, Look = 1, Fire = 2, Zoom = 3, Crouch = 4, Lie = 5, Run = 6, Jump = 7, Reload = 8, Use = 9, Switch = 10, Map = 11, Scores = 12, Menu = 13, Count = 14 };
inline constexpr int kTouchCount = static_cast<int>(TouchButton::Count);

// The name of the icon sheet without extension, as HudQuad::tex and the Vfs know it.
inline constexpr const char* kTouchTexture = "touch_icons";

struct TouchRect {
    float x = 0, y = 0, w = 0, h = 0;  // pixels, top-left origin
    bool has(float px, float py) const { return px >= x && py >= y && px < x + w && py < y + h; }
};

// The zones on a w x h screen (pixels): a button each, the left half as the move stick's touch zone and the right
// half as the look drag (buttons win over the zones). Button sides are 0.10 to 0.18 of the screen height.
struct TouchLayout {
    std::array<TouchRect, kTouchCount> button{};
    TouchRect move_zone, look_zone;
    float stick_x = 0, stick_y = 0, stick_r = 0;  // where the stick rests and how far it travels (pixels)
};
TouchLayout touch_layout(int w, int h);

// A finger on the screen, in pixels of the size the TouchInput was last resized to.
struct TouchFinger {
    int64_t id = -1;
    int zone = -1;                // the TouchButton it went down on; -1: nothing
    float x0 = 0, y0 = 0;         // where it went down
    float x = 0, y = 0;           // where it is
    bool fresh = false;           // it went down this frame (one-frame taps)
};

// Multi-touch state: a finger keeps the zone it went down on until it lifts, so a thumb can slide over a button
// without taking it. The first finger on the stick drives it. No GL.
class TouchInput {
public:
    TouchInput(int w = 1280, int h = 720);
    void resize(int w, int h);
    const TouchLayout& layout() const { return layout_; }

    // SDL_FINGERDOWN / SDL_FINGERMOTION / SDL_FINGERUP, converted to pixels of the resized screen. A down of a fingerprint
    // that is already down replaces it (a lost up must not block the id).
    void down(int64_t id, float x, float y);
    void motion(int64_t id, float x, float y);
    void up(int64_t id);
    void cancel();  // all fingers lift (pause, the spawn screen): the stick restarts and the walk toggle resets

    // This frame:
    bool held(TouchButton b) const;  // a finger is on the button (Move: the stick is touched)
    bool tap(TouchButton b) const;   // the finger went down on it this frame
    bool walk() const { return walk_; }                  // Run was toggled to slow walking
    float move_x() const, move_y() const;                // stick, [-1, 1]; y up = forward, x right = right
    void look(float& dx, float& dy) const;               // the look drag of this frame (pixels, as mouse motion)
    // True when the touch controls hold the ControlMap input `input` ("c_pifire", "c_picrouch"...), as the game's
    // Controls::held() names them. Run holds c_piwalk while slow walking; Switch (c_pinextitem) is a one-frame pulse so
    // one tap moves one item.
    bool holds(const std::string& input) const;
    void end_frame();  // clear taps and the look drag after the frame

    const std::vector<TouchFinger>& fingers() const { return fingers_; }

private:
    const TouchFinger* find(int64_t id) const;
    TouchLayout layout_;
    std::vector<TouchFinger> fingers_;
    float look_dx_ = 0, look_dy_ = 0;
    bool walk_ = false;
};

// The icon and background quads of the buttons and the stick (append to `out`). A held button and the Run button
// while walking show a different colour.
void touch_quads(const TouchLayout& layout, const TouchInput& touch, std::vector<HudQuad>& out);

}  // namespace obf
