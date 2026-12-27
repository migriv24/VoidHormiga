/* main/phone_harness.hpp — the phone front-end, driven and photographed on a desktop.
 *
 * The first APK was judged on a phone the day it shipped, and it failed in ways
 * no desktop run had shown (2026-09-25): the system bars covered the navigation
 * bar, the add button sat under the gesture strip, the database could not be
 * joined. None of it could be SEEN here. This is how it is seen now: the desktop
 * shell (`--phone`) takes a phone's screen, density and safe area, runs a script
 * of taps through the same ImGui input queue a finger feeds on Android, and
 * writes screenshots. So a phone change is looked at before it is shipped, and
 * a script that reproduces a bug keeps reproducing it.
 *
 *   voidhormiga --phone --phone-screen 412x915@1 --safe 24,32 --script s.txt <database>
 *
 * Script lines (coordinates in dp from the top-left of the screen):
 *   tap X Y        press and release there (two frames)
 *   move X Y       hover there without pressing (a desktop's menus open on hover)
 *   scroll DY      a mouse wheel where the finger last was (a canvas zooms)
 *   drag X0 Y0 X1 Y1   press, move over several frames, release
 *   type TEXT      characters into whatever field is active
 *   key enter|back|escape|backspace|delete|left|right|up|down|<a letter>
 *   shift down|up  hold or let go of Shift (a desktop's shift-click and shift-drag)
 *   ctrl down|up   hold or let go of Ctrl (Ctrl+click; with `key a`, select all; with `key s`, save)
 *   wait N         N frames
 *   shot PATH      a PNG of the whole screen, safe area included
 *   perf N         over the next N frames: frame times (median, 95th, worst) to stderr
 * The map's gestures (2026-10-04), all through the touch gate:
 *   dtap X Y       a double tap
 *   tap2 X Y       a two-finger tap (fingers 50 dp apart)
 *   qzoom X Y DY   a tap, then put back down and dragged DY (one-handed zoom)
 *   holddrag X0 Y0 X1 Y1 [FRAMES]   hold still (a long press), then drag
 *   location LAT LON [ACC] | deny | off   a stand-in for the phone's location:
 *                  unasked until the app asks, then granted (or refused)
 *   pause | resume   the app leaves / comes back to the front, as Android says
 *                  it (the shell's APP_CMD_PAUSE saves; RESUME reads what another
 *                  app changed meanwhile, app/folder_sync.cpp)
 *   sleep MS       stop for MS milliseconds of real time (two runs taking turns
 *                  on one file, as two apps on one phone do)
 *   probe          every window a finger could scroll sideways (stderr)
 *   (HORMIGA_SIM_KEYBOARD=<dp>: a keyboard that covers the screen while a field is active)
 *   quit
 * `#` starts a comment. */
#pragma once

#include "imgui.h"

#include <string>
#include <vector>

struct PhoneHarness {
    float w_dp = 412, h_dp = 880; // the screen, in dp
    float density = 1.0f;         // px per dp
    float safe_top = 0, safe_bottom = 0; // dp: the status bar, the gesture strip
    bool finger = true;           // a touch screen; false = a mouse (a desktop script)
    std::vector<std::string> script;
    std::string error;
    std::string lifecycle; // "pause" / "resume", for the shell to act on this frame ("" = none)

    /* Reads --phone-screen / --safe / --script. False with `error` on a bad one. */
    bool parse(int argc, char** argv);
    int window_w() const { return (int)(w_dp * density + 0.5f); }
    int window_h() const { return (int)(h_dp * density + 0.5f); }

    /* Before ImGui::NewFrame (after the platform backend's): this frame's input. */
    void inject(ImGuiIO& io);
    /* After rendering, before the swap: screenshots, and whether to quit. */
    bool after_render(int fb_w, int fb_h);
    /* Paint what the system would draw in the safe area, so a screenshot shows it. */
    void draw_system_bars() const;

  private:
    std::size_t pc_ = 0;
    int wait_ = 0;
    int release_in_ = -1;        // frames until a held tap is released
    std::vector<ImVec2> drag_;   // positions still to visit, one a frame
    std::vector<std::pair<ImVec2, ImVec2>> pinch_; // two fingers' positions still to visit
    std::vector<ImVec2> after_hold_; // a holddrag's drag, once the hold is over
    int hold_left_ = 0;              // frames of holding still left
    int two_up_ = -1;                // frames until a two-finger tap lifts
    std::string pending_shot_;
    ImVec2 finger_{-1, -1};      // where the script's finger last touched
    bool quit_ = false;
    int perf_left_ = 0;          // frames still to time (perf N)
    std::vector<float> perf_;    // their durations, seconds
};

#include "voidmaiz/textinput.hpp"

/* A PLATFORM KEYBOARD, PLAYED (2026-12-06; HORMIGA_SIM_KEYBOARD=<dp>, phone mode).
 * Android's keyboard covers the bottom of the screen while a field is active and
 * goes when it lets go, and a sheet laid out above it moves with it. Without one
 * the harness never saw that: Calendar's Save took two taps on a phone, because
 * the first ended the field and the sheet slid out from under the finger. This
 * one covers `height_px` from the field's first frame to its last; keys still
 * come from the desktop (`type`), which the text session takes as a hardware
 * keyboard's. */
struct SimKeyboard : maiz::TextInputPlatform {
    explicit SimKeyboard(float px) : height_px(px) {}
    float height_px = 0.0f;
    bool up = false;
    void show(maiz::InputKind, maiz::InputAction, const maiz::EditingState&) override { up = true; }
    void update(const maiz::EditingState&) override {}
    void hide() override { up = false; }
    void poll(std::vector<maiz::TextInputEvent>&) override {}
    float covered_px() const override { return up ? height_px : 0.0f; }
};
