/* phone/calapp_add.cpp — the quick sheet a new thing is made in (2026-12-04,
 * round two).
 *
 * The author: "more easily just add an event on the day view, not with the
 * plus button and manually putting in times, but using gestures to create the
 * event on the timeline."
 *
 * Every way of making something opens this one sheet: a tap on empty time (a
 * one-hour block there), a block drawn by holding and dragging (its quarter
 * hours), the +, and Tasks. It holds what a person decides in the moment — the
 * title (the keyboard already up), event or task, the layers it goes on (the
 * ones selected in the drawer already on), and when — and NOTHING IS WRITTEN
 * UNTIL SAVE, so a stray tap leaves nothing behind. "More..." saves it and opens
 * its whole page. Saving is one batch (CalUi::make): made, titled, timed, on
 * its layers with the tags they give, its history begun. */
#include "phone/calapp.hpp"

#include "domain/date_query.hpp"

#include <cfloat>

using namespace hormiga::phone;
using CalUi = HormigaApp::PhoneUi::CalUi;
namespace tl = hormiga::timeline;

void CalUi::open_add(CalUi& c, bool task, long long day, int t0, int t1) {
    c.add = Adding{};
    c.add.open = true;
    c.add.focus = true;
    c.add.task = task;
    c.add.day = day;
    c.add.t0 = t0;
    c.add.t1 = t1;
    c.add.someday = day < 0;
    c.add.all_day = t0 < 0;
    c.add.layers = c.into;
    c.add_title[0] = 0;
    c.drawer = false;
}

void CalUi::add_sheet(HormigaApp& app, PhoneUi& ph, CalUi& c, Frame& f) {
    const float dp = ph.dp;
    const ImGuiViewport* vp = ImGui::GetMainViewport();
    const float covered = keyboard_cover(ph); // still under a finger: Save takes one tap
    const float bottom = vp->WorkPos.y + vp->WorkSize.y - covered;

    // the scrim: a tap above the sheet closes it (nothing was written)
    ImGui::SetNextWindowPos(vp->Pos);
    ImGui::SetNextWindowSize(vp->Size);
    ImGui::SetNextWindowBgAlpha(0.0f);
    ImGui::Begin("##add-scrim", nullptr,
                 ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoSavedSettings |
                     ImGuiWindowFlags_NoScrollbar);
    ImGui::GetWindowDrawList()->AddRectFilled(vp->Pos, ImVec2(vp->Pos.x + vp->Size.x, vp->Pos.y + vp->Size.y),
                                              IM_COL32(0, 0, 0, 60));
    ImGui::SetCursorScreenPos(vp->Pos);
    if (ImGui::InvisibleButton("##add-scrim-b", vp->Size)) c.add.open = false;
    ImGui::End();
    if (!c.add.open) return;

    ImGui::SetNextWindowPos(ImVec2(vp->WorkPos.x, bottom), ImGuiCond_Always, ImVec2(0.0f, 1.0f));
    ImGui::SetNextWindowSize(ImVec2(vp->WorkSize.x, 0));
    /* Focused ONCE, when it opens: focusing a window every frame clears a press
     * begun in another, so a tap on the scrim would never land. */
    if (c.add.focus) ImGui::SetNextWindowFocus();
    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 14.0f * dp);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(16.0f * dp, 12.0f * dp));
    ImGui::Begin("##add-sheet", nullptr,
                 ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoSavedSettings |
                     ImGuiWindowFlags_AlwaysAutoResize);
    ImGui::PopStyleVar(2);
    {
        // the grabber, as every sheet has
        const ImVec2 p = ImGui::GetWindowPos();
        const float w = ImGui::GetWindowWidth();
        ImGui::GetWindowDrawList()->AddRectFilled(ImVec2(p.x + w * 0.5f - 18.0f * dp, p.y + 5.0f * dp),
                                                  ImVec2(p.x + w * 0.5f + 18.0f * dp, p.y + 9.0f * dp),
                                                  ImGui::GetColorU32(ImGuiCol_TextDisabled), 2.0f * dp);
    }

    // ── the title ───────────────────────────────────────────────────────────
    ImGui::PushFont(nullptr, ImGui::GetFontSize() * 1.25f);
    ImGui::SetNextItemWidth(-FLT_MIN);
    if (c.add.focus) {
        ImGui::SetKeyboardFocusHere();
        c.add.focus = false;
    }
    const bool enter = ImGui::InputTextWithHint("##add-title", c.add.task ? "What is to do?" : "Add a title",
                                                c.add_title, sizeof c.add_title, ImGuiInputTextFlags_EnterReturnsTrue);
    maiz::text_input_kind(maiz::InputKind::Text, maiz::InputAction::Done);
    ImGui::PopFont();

    // ── event or task ───────────────────────────────────────────────────────
    int kind = c.add.task ? 1 : 0;
    if (maiz::segmented("##add-kind", {ICON_FA_CALENDAR_DAY "  Event", ICON_FA_SQUARE_CHECK "  Task"}, kind))
        c.add.task = kind == 1;

    // ── when ────────────────────────────────────────────────────────────────
    if (c.add.day >= 0) {
        const tl::Ymd d = tl::ymd_of(c.add.day);
        std::string when = std::string(tl::weekday_short(tl::weekday(c.add.day))) + " " + std::to_string(d.d) + " " +
                           tl::month_short(d.m);
        if (c.add.someday) when = "Someday";
        else if (!c.add.all_day && c.add.t0 >= 0)
            when += "   " + tl::clock_label(c.add.t0, app.clock24) + " \xe2\x80\x93 " +
                    tl::clock_label(std::max(c.add.t1, c.add.t0 + 15), app.clock24);
        else when += "   all day";
        ImGui::AlignTextToFramePadding();
        ImGui::TextUnformatted((std::string(ICON_FA_CLOCK "  ") + when).c_str());
        if (!c.add.someday && c.add.t0 >= 0) {
            ImGui::SameLine();
            ImGui::Checkbox("All day", &c.add.all_day);
        }
        if (c.add.task) {
            ImGui::SameLine();
            ImGui::Checkbox("Someday", &c.add.someday);
        }
    } else {
        // a task from Tasks: someday, or today, or tomorrow
        static const char* kWhen[] = {"Someday", "Today", "Tomorrow"};
        const long long today = hormiga::today_days();
        int w = c.add.someday ? 0 : c.add.day == today ? 1 : 2;
        if (maiz::segmented("##add-when", {kWhen[0], kWhen[1], kWhen[2]}, w)) {
            c.add.someday = w == 0;
            if (w) c.add.day = today + (w == 2 ? 1 : 0), c.add.all_day = true;
            else c.add.day = -1;
        }
    }

    // ── its layers ──────────────────────────────────────────────────────────
    const auto ls = layers(app, c);
    std::vector<const hormiga::phone::cal::Layer*> can;
    for (const auto& L : ls)
        if (hormiga::phone::cal::simple_tag(L.filter) || !hormiga::temper::field_value(*L.node, "bestows").empty())
            can.push_back(&L);
    if (!can.empty()) {
        ImGui::Spacing();
        const float right = ImGui::GetWindowPos().x + ImGui::GetWindowContentRegionMax().x;
        for (std::size_t i = 0; i < can.size(); ++i) {
            const auto& L = *can[i];
            const bool on = c.add.layers.count(L.name) > 0;
            const std::string label = (on ? ICON_FA_CHECK "  " : ICON_FA_PLUS "  ") + L.title;
            const float w = ImGui::CalcTextSize(label.c_str()).x + ImGui::GetStyle().FramePadding.x * 2;
            if (i && ImGui::GetItemRectMax().x + ImGui::GetStyle().ItemSpacing.x + w < right) ImGui::SameLine();
            const float lum = 0.299f * (L.col & 0xff) + 0.587f * ((L.col >> 8) & 0xff) + 0.114f * ((L.col >> 16) & 0xff);
            ImGui::PushStyleColor(ImGuiCol_Button, on ? ImGui::ColorConvertU32ToFloat4(L.col)
                                                      : ImGui::GetStyleColorVec4(ImGuiCol_FrameBg));
            ImGui::PushStyleColor(ImGuiCol_Text, on ? (lum > 160.0f ? IM_COL32(20, 20, 24, 255) : IM_COL32_WHITE)
                                                    : ImGui::GetColorU32(ImGuiCol_Text));
            ImGui::PushID(L.name.c_str());
            if (ImGui::Button(label.c_str())) {
                if (on) c.add.layers.erase(L.name);
                else c.add.layers.insert(L.name);
            }
            ImGui::PopID();
            ImGui::PopStyleColor(2);
        }
    }

    // ── save ────────────────────────────────────────────────────────────────
    ImGui::Spacing();
    const float bw = (ImGui::GetContentRegionAvail().x - ImGui::GetStyle().ItemSpacing.x * 2) / 3.0f;
    auto save = [&](bool more) {
        std::string title = c.add_title;
        while (!title.empty() && title.back() == ' ') title.pop_back();
        const long long day = c.add.someday ? -1 : c.add.day;
        const int t0 = c.add.all_day ? -1 : c.add.t0, t1 = c.add.all_day ? -1 : c.add.t1;
        const std::string made = make(app, c, c.add.task, day, t0, t1, title, c.add.layers);
        if (made.empty()) return;
        c.add.open = false;
        if (more) f.stack->push("detail:" + made);
        else maiz::show_snackbar(ph.snack, (c.add.task ? "Task added: " : "Added: ") + title, "UNDO");
    };
    if (ImGui::Button("Cancel", ImVec2(bw, 0))) c.add.open = false;
    ImGui::SameLine();
    if (ImGui::Button("More\xe2\x80\xa6", ImVec2(bw, 0))) save(true);
    ImGui::SameLine();
    ImGui::BeginDisabled(!c.add_title[0]);
    ImGui::PushStyleColor(ImGuiCol_Button, ImGui::GetStyleColorVec4(ImGuiCol_CheckMark));
    ImGui::PushStyleColor(ImGuiCol_Text, IM_COL32_WHITE);
    if (ImGui::Button("Save", ImVec2(bw, 0)) || (enter && c.add_title[0])) save(false);
    ImGui::PopStyleColor(2);
    ImGui::EndDisabled();
    ImGui::End();
}
