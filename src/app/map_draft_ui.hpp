/* app/map_draft_ui.hpp — the map as a drafting table: its state on a desktop
 * (2026-12-24; okf/concepts/sections/gis/drafting.md). Its own header so the
 * application's header stays within its budget; the code is ui/map_draft.cpp
 * and ui/map_image.cpp, through `MapDraft`, a friend of HormigaApp. */
#pragma once

#include "imgui.h"

#include <string>
#include <vector>

namespace hormiga {

struct MapDraft; // ui/map_draft.hpp: the functions, a friend of HormigaApp

struct MapDraftUi {
    // the box's catch: how much of a shape may lie outside it (1 = touching is enough)
    float select_tol = 1.0f;
    bool tol_loaded = false;
    // moving several: what moves, where the press was, how far it has gone (screen)
    bool moving = false;
    std::vector<std::string> move_names;
    std::string move_pressed; // the one pressed: a click without a drag selects just it
    ImVec2 move_grab, move_from; // the press; the pressed thing's place (snapping lands it)
    // a picture whose handles crop instead of stretch
    std::string crop_shape;
    // the Size and place card: what is typed, for which shape
    std::string typed_for;
    char tx[32] = {}, ty[32] = {}, tw[32] = {}, th[32] = {};
    bool keep_ratio = false;
    bool typing = false; // one of the four was being edited last frame: leave its text alone
    bool keys_open = false; // the list of keys (Help)
    bool desk = false;      // this run is Hormiga Maps on a desktop (desk/deskmaps.cpp)
};

} // namespace hormiga
