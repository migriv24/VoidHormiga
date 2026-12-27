/* main/phone_harness.cpp — see phone_harness.hpp. */
#include "main/phone_harness.hpp"

#include "imgui_internal.h"   // probe: the hovered window and its scroll
#include "voidmaiz/location.hpp" // a stand-in for where the phone is (`location`)
#include "voidmaiz/mobile.hpp" // the touch gate a scripted finger goes through

#include "stb_image_write.h" // decls only: the one implementation lives in app.cpp

#include <GLFW/glfw3.h> // brings the system GL header: glReadPixels is GL 1.0

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <sstream>
#include <chrono>
#include <thread>

bool PhoneHarness::parse(int argc, char** argv) {
    for (int i = 1; i < argc; ++i) {
        const std::string a = argv[i];
        const bool more = i + 1 < argc;
        if (a == "--phone-screen" && more) {
            float w = 0, h = 0, d = 1;
            if (std::sscanf(argv[++i], "%fx%f@%f", &w, &h, &d) < 2 || w < 200 || h < 300 || d <= 0) {
                error = "--phone-screen takes WxH or WxH@DENSITY in dp, e.g. 412x915@2.625";
                return false;
            }
            w_dp = w;
            h_dp = h;
            density = d;
        } else if (a == "--safe" && more) {
            if (std::sscanf(argv[++i], "%f,%f", &safe_top, &safe_bottom) != 2) {
                error = "--safe takes TOP,BOTTOM in dp, e.g. 24,32";
                return false;
            }
        } else if (a == "--script" && more) {
            std::ifstream in(argv[++i]);
            if (!in) {
                error = std::string("cannot read the script ") + argv[i];
                return false;
            }
            for (std::string line; std::getline(in, line);) {
                while (!line.empty() && (line.back() == '\r' || line.back() == ' ')) line.pop_back();
                if (!line.empty() && line[0] != '#') script.push_back(line);
            }
        }
    }
    return true;
}

void PhoneHarness::inject(ImGuiIO& io) {
    if (perf_left_ > 0) { // the previous frame's duration, as ImGui measured it
        perf_.push_back(io.DeltaTime);
        if (--perf_left_ == 0) {
            std::sort(perf_.begin(), perf_.end());
            const auto at = [&](double q) { return perf_[(std::size_t)(q * (double)(perf_.size() - 1))] * 1000.0; };
            std::fprintf(stderr, "perf: %zu frames  median %.1f ms  p95 %.1f ms  worst %.1f ms\n", perf_.size(),
                         at(0.5), at(0.95), at(1.0));
            perf_.clear();
        }
    }
    if (std::getenv("HORMIGA_SIM_TRACE"))
        std::fprintf(stderr, "sim: pos %.0f,%.0f down %d capture %d shift %d\n", io.MousePos.x, io.MousePos.y,
                     (int)io.MouseDown[0], (int)io.WantCaptureMouse, (int)io.KeyShift);
    /* A SCRIPTED FINGER GOES THROUGH VOID MAIZ'S TOUCH GATE (2026-09-27), as a
     * phone's does: the gate decides tap, press, scroll or pinch and tells
     * ImGui only that. ImGui's pointer is re-asserted to what the gate last
     * said, over the desktop's real cursor, which the GLFW backend feeds every
     * frame (it once dragged the finger away mid-tap, 2026-09-25). */
    maiz::TouchGate& gate = maiz::default_touch_gate();
    const bool gated = finger && !script.empty();
    const double t = ImGui::GetTime();
    if (gated) {
        io.AddMouseSourceEvent(ImGuiMouseSource_TouchScreen);
        io.AddMousePosEvent(gate.px, gate.py);
    } else {
        io.AddMouseSourceEvent(finger ? ImGuiMouseSource_TouchScreen : ImGuiMouseSource_Mouse);
        if (finger_.x >= 0) io.AddMousePosEvent(finger_.x, finger_.y);
    }
    if (release_in_ >= 0 && release_in_-- == 0) {
        if (gated) maiz::touch_gate_up(gate, 0, finger_.x, finger_.y, t);
        else io.AddMouseButtonEvent(0, false);
    }
    if (!pinch_.empty()) { // two fingers, one step a frame
        const auto [a, b] = pinch_.front();
        pinch_.erase(pinch_.begin());
        maiz::touch_gate_move(gate, 0, a.x, a.y, t);
        maiz::touch_gate_move(gate, 1, b.x, b.y, t);
        if (pinch_.empty()) {
            maiz::touch_gate_up(gate, 1, b.x, b.y, t);
            maiz::touch_gate_up(gate, 0, a.x, a.y, t);
        }
        return;
    }
    if (two_up_ >= 0 && two_up_-- == 0) { // a two-finger tap lifts both
        maiz::touch_gate_up(gate, 1, finger_.x + 25 * density, finger_.y, t);
        maiz::touch_gate_up(gate, 0, finger_.x - 25 * density, finger_.y, t);
        return;
    }
    if (hold_left_ > 0) { // a long press, then the drag it picked up
        if (--hold_left_ == 0) drag_.swap(after_hold_);
        return;
    }
    if (!drag_.empty()) {
        finger_ = drag_.front();
        drag_.erase(drag_.begin());
        if (gated) {
            maiz::touch_gate_move(gate, 0, finger_.x, finger_.y, t);
            if (drag_.empty()) maiz::touch_gate_up(gate, 0, finger_.x, finger_.y, t);
        } else {
            io.AddMousePosEvent(finger_.x, finger_.y);
            if (drag_.empty()) io.AddMouseButtonEvent(0, false);
        }
        return;
    }
    if (release_in_ >= 0 || wait_-- > 0) return;
    while (pc_ < script.size()) {
        std::istringstream in(script[pc_++]);
        std::string op;
        in >> op;
        const float d = density;
        if (op == "tap") {
            float x = 0, y = 0;
            in >> x >> y;
            finger_ = ImVec2(x * d, y * d);
            if (gated) {
                maiz::touch_gate_down(gate, 0, finger_.x, finger_.y, t);
            } else {
                io.AddMousePosEvent(finger_.x, finger_.y);
                io.AddMouseButtonEvent(0, true);
            }
            release_in_ = 1; // held for one whole frame, as a real tap is
            return;
        }
        if (op == "move") { // a mouse hovering (menus open on hover); no press
            float x = 0, y = 0;
            in >> x >> y;
            finger_ = ImVec2(x * d, y * d);
            io.AddMousePosEvent(finger_.x, finger_.y);
            return;
        }
        if (op == "scroll") { // a mouse wheel at the finger's place: a canvas zooms
            float dy = 0;
            in >> dy;
            io.AddMouseWheelEvent(0.0f, dy);
            return;
        }
        if (op == "drag") {
            float x0, y0, x1, y1;
            in >> x0 >> y0 >> x1 >> y1;
            finger_ = ImVec2(x0 * d, y0 * d);
            if (gated) {
                maiz::touch_gate_down(gate, 0, finger_.x, finger_.y, t);
            } else {
                io.AddMousePosEvent(finger_.x, finger_.y);
                io.AddMouseButtonEvent(0, true);
            }
            for (int k = 1; k <= 12; ++k)
                drag_.push_back(ImVec2((x0 + (x1 - x0) * k / 12.0f) * d, (y0 + (y1 - y0) * k / 12.0f) * d));
            return;
        }
        if (op == "rclick") { // a mouse's right button: context menus (desktop scripts)
            float x = 0, y = 0;
            in >> x >> y;
            finger_ = ImVec2(x * d, y * d);
            io.AddMousePosEvent(finger_.x, finger_.y);
            io.AddMouseButtonEvent(1, true);
            io.AddMouseButtonEvent(1, false);
            return;
        }
        if (op == "hold") { // a finger that stays: a press, after the gate's delay
            float x = 0, y = 0;
            int frames = 30;
            in >> x >> y >> frames;
            finger_ = ImVec2(x * d, y * d);
            if (gated) maiz::touch_gate_down(gate, 0, finger_.x, finger_.y, t);
            else {
                io.AddMousePosEvent(finger_.x, finger_.y);
                io.AddMouseButtonEvent(0, true);
            }
            release_in_ = frames;
            return;
        }
        if (op == "pinch") { // two fingers about a centre, from one spread to another
            float cx = 0, cy = 0, d0 = 0, d1 = 0;
            in >> cx >> cy >> d0 >> d1;
            const ImVec2 a0((cx - d0 / 2) * d, cy * d), b0((cx + d0 / 2) * d, cy * d);
            maiz::touch_gate_down(gate, 0, a0.x, a0.y, t);
            maiz::touch_gate_down(gate, 1, b0.x, b0.y, t);
            for (int k = 1; k <= 12; ++k) {
                const float s = d0 + (d1 - d0) * k / 12.0f;
                pinch_.push_back({ImVec2((cx - s / 2) * d, cy * d), ImVec2((cx + s / 2) * d, cy * d)});
            }
            return;
        }
        // ── the map's gestures (2026-10-04) ──
        if (op == "dtap" || op == "qzoom") { // a double tap; a tap then a drag (one-handed zoom)
            float x = 0, y = 0, dy = 0;
            in >> x >> y >> dy;
            char a[64], b[96];
            std::snprintf(a, sizeof a, "tap %g %g", x, y);
            if (op == "dtap") std::snprintf(b, sizeof b, "tap %g %g", x, y);
            else std::snprintf(b, sizeof b, "drag %g %g %g %g", x, y, x, y + dy);
            script.insert(script.begin() + (long)pc_, {a, "wait 1", b});
            continue;
        }
        if (op == "tap2") { // two fingers down and up, 50 dp apart
            float x = 0, y = 0;
            in >> x >> y;
            finger_ = ImVec2(x * d, y * d);
            maiz::touch_gate_down(gate, 0, finger_.x - 25 * d, finger_.y, t);
            maiz::touch_gate_down(gate, 1, finger_.x + 25 * d, finger_.y, t);
            two_up_ = 1;
            return;
        }
        if (op == "holddrag") { // hold still (a long press), then drag what it picked up
            float x0, y0, x1, y1;
            int frames = 40;
            in >> x0 >> y0 >> x1 >> y1 >> frames;
            finger_ = ImVec2(x0 * d, y0 * d);
            maiz::touch_gate_down(gate, 0, finger_.x, finger_.y, t);
            after_hold_.clear();
            for (int k = 1; k <= 14; ++k)
                after_hold_.push_back(ImVec2((x0 + (x1 - x0) * k / 14.0f) * d, (y0 + (y1 - y0) * k / 14.0f) * d));
            hold_left_ = frames;
            return;
        }
        if (op == "location") { // LAT LON [ACC] | deny | off: a stand-in for the phone's GPS
            std::string a;
            in >> a;
            auto* fixed = dynamic_cast<maiz::FixedLocation*>(maiz::location());
            if (!fixed) {
                maiz::install_location(std::make_unique<maiz::FixedLocation>());
                fixed = dynamic_cast<maiz::FixedLocation*>(maiz::location());
            }
            if (a == "deny") fixed->grant = maiz::LocationAccess::Denied;
            else if (a == "off") fixed->grant = maiz::LocationAccess::Unavailable;
            else {
                float lon = 0, acc = 10;
                in >> lon >> acc;
                fixed->set(std::atof(a.c_str()), lon, acc);
            }
            continue;
        }
        if (op == "type") {
            std::string rest;
            std::getline(in, rest);
            if (!rest.empty() && rest[0] == ' ') rest.erase(0, 1);
            io.AddInputCharactersUTF8(rest.c_str());
            return;
        }
        if (op == "key") {
            std::string k;
            in >> k;
            const ImGuiKey key = k == "back"        ? ImGuiKey_AppBack
                                 : k == "escape"    ? ImGuiKey_Escape
                                 : k == "backspace" ? ImGuiKey_Backspace
                                 : k == "delete"    ? ImGuiKey_Delete // the list contract (2026-11-17)
                                 : k == "left"      ? ImGuiKey_LeftArrow // the map's nudge (2026-12-24)
                                 : k == "right"     ? ImGuiKey_RightArrow
                                 : k == "up"        ? ImGuiKey_UpArrow
                                 : k == "down"      ? ImGuiKey_DownArrow
                                 // a letter: a tool's key on the map; `a` with `ctrl down` selects all, `s` saves
                                 : k.size() == 1 && k[0] >= 'a' && k[0] <= 'z' ? (ImGuiKey)(ImGuiKey_A + (k[0] - 'a'))
                                                    : ImGuiKey_Enter;
            io.AddKeyEvent(key, true);
            io.AddKeyEvent(key, false);
            return;
        }
        if (op == "ctrl") { // held until released: Ctrl+click, Ctrl+A (2026-11-17, conventions.md)
            std::string st;
            in >> st;
            io.AddKeyEvent(ImGuiMod_Ctrl, st == "down");
            io.AddKeyEvent(ImGuiKey_LeftCtrl, st == "down");
            return;
        }
        if (op == "shift") { // held until released: a desktop's shift-click and shift-drag (2026-11-14)
            std::string st;
            in >> st;
            io.AddKeyEvent(ImGuiMod_Shift, st == "down");
            io.AddKeyEvent(ImGuiKey_LeftShift, st == "down");
            return;
        }
        if (op == "wait") {
            in >> wait_;
            return;
        }
        if (op == "shot") {
            in >> pending_shot_;
            return;
        }
        if (op == "perf") {
            in >> perf_left_;
            perf_.clear();
            return;
        }
        if (op == "quit") {
            quit_ = true;
            return;
        }
        if (op == "pause" || op == "resume") {
            lifecycle = op;
            return;
        }
        if (op == "probe") { // every window that could scroll sideways under a finger (2026-12-06)
            int n = 0;
            for (ImGuiWindow* w : ImGui::GetCurrentContext()->Windows)
                if (w->Active && w->ScrollMax.x > 0.5f && !(w->Flags & ImGuiWindowFlags_NoScrollWithMouse))
                    ++n, std::fprintf(stderr, "probe: %s scrolls sideways: scroll %.1f max %.1f content %.1f inner %.1f\n",
                                      w->Name, w->Scroll.x, w->ScrollMax.x, w->ContentSize.x, w->InnerRect.GetWidth());
            if (!n) std::fprintf(stderr, "probe: nothing scrolls sideways\n");
            return;
        }
        if (op == "sleep") {
            int ms = 0;
            in >> ms;
            std::this_thread::sleep_for(std::chrono::milliseconds(std::clamp(ms, 0, 600000)));
            return;
        }
        std::fprintf(stderr, "phone script: unknown line '%s'\n", script[pc_ - 1].c_str());
    }
}

bool PhoneHarness::after_render(int fb_w, int fb_h) {
    if (!pending_shot_.empty()) {
        std::vector<unsigned char> px((std::size_t)fb_w * fb_h * 4);
        glPixelStorei(GL_PACK_ALIGNMENT, 1);
        glReadPixels(0, 0, fb_w, fb_h, GL_RGBA, GL_UNSIGNED_BYTE, px.data());
        // GL's rows run bottom-up; a PNG's run top-down
        std::vector<unsigned char> flipped(px.size());
        const std::size_t row = (std::size_t)fb_w * 4;
        for (int y = 0; y < fb_h; ++y)
            std::memcpy(&flipped[(std::size_t)y * row], &px[(std::size_t)(fb_h - 1 - y) * row], row);
        if (!stbi_write_png(pending_shot_.c_str(), fb_w, fb_h, 4, flipped.data(), (int)row))
            std::fprintf(stderr, "phone script: could not write %s\n", pending_shot_.c_str());
        pending_shot_.clear();
    }
    return quit_;
}

void PhoneHarness::draw_system_bars() const {
    ImDrawList* dl = ImGui::GetForegroundDrawList();
    const ImGuiViewport* vp = ImGui::GetMainViewport();
    const float d = density;
    if (safe_top > 0) {
        dl->AddRectFilled(vp->Pos, ImVec2(vp->Pos.x + vp->Size.x, vp->Pos.y + safe_top * d), IM_COL32(0, 0, 0, 90));
        dl->AddText(ImVec2(vp->Pos.x + 12 * d, vp->Pos.y + 4 * d), IM_COL32(255, 255, 255, 200), "12:00");
    }
    if (safe_bottom > 0) {
        const float y = vp->Pos.y + vp->Size.y - safe_bottom * d;
        dl->AddRectFilled(ImVec2(vp->Pos.x, y), ImVec2(vp->Pos.x + vp->Size.x, vp->Pos.y + vp->Size.y),
                          IM_COL32(0, 0, 0, 60));
        const float cx = vp->Pos.x + vp->Size.x * 0.5f, cy = y + safe_bottom * d * 0.5f;
        dl->AddRectFilled(ImVec2(cx - 54 * d, cy - 2 * d), ImVec2(cx + 54 * d, cy + 2 * d),
                          IM_COL32(200, 200, 200, 220), 2 * d); // the gesture handle
    }
}
