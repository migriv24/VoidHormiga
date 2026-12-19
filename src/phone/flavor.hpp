/* phone/flavor.hpp — which application this front-end is.
 *
 * Hormiga is one application split into dedicated front-ends that share the
 * same core, the same dispatcher, the same sync and the same .miga file. The
 * four flavours are:
 *
 *   Full     — the whole phone Hormiga: every screen, as today.
 *   Calendar — a calendar app with its own layout (phone/calapp.hpp, 2026-12-04):
 *              views and layers in a drawer, Tasks, plus the network (share a
 *              layer), the database manager, profile and settings. No notes:
 *              Notes is its own app.
 *   Maps     — a GIS annotation/drawing app: the Map screen first, plus the
 *              network (share a layer), databases, profile and settings.
 *   Notes    — an Obsidian-shaped notes app: Notes first, with the Calendar for
 *              daily notes, plus the network, databases, profile and settings.
 *   Plaza    — the sharing hub (2026-12-10, okf/concepts/sections/plaza.md):
 *              one Plaza screen with People, Databases and Sharing tabs
 *              (2026-12-18), then profile and settings. No data screens of its own.
 *
 * This header is deliberately tiny and dependency-free: app.hpp includes it for
 * the `Flavor` enum, and phone_ui.hpp includes it for the screen lists. The
 * implementations live in phone.cpp, beside the other screen metadata.
 */
#pragma once

#include <string>
#include <vector>

namespace hormiga::phone {

enum class Flavor { Full, Calendar, Maps, Notes, Plaza, Pagina };

/* Stable keys: the binary's compile-time default (HORMIGA_APP_FLAVOR), the
 * `--app` flag, and any persisted setting all speak these. */
const char* flavor_key(Flavor f);         // "full", "calendar", "maps", "notes", "plaza", "pagina"
const char* flavor_name(Flavor f);        // "Hormiga", "Calendar", "Maps", "Notes"
const char* flavor_full_name(Flavor f);   // "Void Hormiga", "Hormiga Calendar", …
Flavor flavor_from_key(const std::string& key); // "calendar" → Calendar; unknown → Full
Flavor default_flavor();                  // HORMIGA_APP_FLAVOR if compiled in, else Full
/* The app a desktop binary is, from the name it was started as: the sibling
 * apps are the full binary copied as `voidhormiga-calendar`, `-maps`, `-notes`
 * (CMakeLists.txt). Any other name, `voidhormiga-cli` included, is Full. */
Flavor flavor_from_program(const std::string& argv0);

/* The screens a flavour offers, in gallery order; the full app offers all nine. */
std::vector<int> flavor_screens(Flavor f);
/* The bar a flavour starts with; the first slot is its home screen. */
std::vector<int> flavor_default_bar(Flavor f);
/* The screen Back falls to, and the one the app opens on. */
int flavor_home(Flavor f);
/* May this flavour reach this screen? (a phone saved bar is filtered by it) */
bool flavor_allows(Flavor f, int screen);

} // namespace hormiga::phone
