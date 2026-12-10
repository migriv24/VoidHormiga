/* app/plaza_device.hpp — Plaza's book and held rights, on this device.
 *
 * domain/plaza.hpp is pure: a book in, answers out. This is the seam where
 * those answers meet the profile folder, so the CLI (`voidhormiga-cli plaza`),
 * the LAN share and the phone ask one place:
 *
 *   - THE BOOK: `<profile>/plaza.json`, a Void Core document (mantle `plaza`),
 *     changed only through dispatcher commands (plaza.md §2).
 *   - WHAT THIS DEVICE HOLDS: `<profile>/databases/<id>/right`, one word
 *     (view, edit, share), written when a join arrives with a right. No file
 *     means share (the device's own, or joined before 2026-12-09).
 *
 * Nothing here touches a network. */
#pragma once

#include "domain/plaza.hpp"

#include <filesystem>
#include <string>
#include <vector>

namespace hormiga::plaza {

std::filesystem::path book_file();

/* The book as a Core with the plaza glyphs registered (a new one if none). */
maiz::Core open_book();

/* The book's rows; an unreadable or missing book is an empty one. */
Book load_book();

/* The right this device holds for a database, by its sync id ("" = a
 * database never shared: this device's own, so share). */
Right held(const std::string& database_id);

/* Record the right a join arrived with. Owner-only, written atomically. */
bool hold(const std::string& database_id, Right r, std::string& error);

/* The sync id of the database whose bundle is at `miga` (a UTF-8 path, as the
 * app keeps them), from the keyrings' home notes; "" when no keyring names it
 * (a database never shared). */
std::string id_of_miga(const std::string& miga);

/* What a send path asks: empty when this device may pass the database at
 * `miga` (UTF-8) on, else the sentence to show. */
std::string refuse_sending(const std::string& miga);

/* ── changing the book (the CLI and the Plaza screen, 2026-12-10) ─────────
 * Every change is the dispatcher commands domain/plaza.hpp makes; this runs
 * them on `book` and writes the whole book back atomically, owner-only. On a
 * refusal nothing is written and `error` says why. */
bool change_book(maiz::Core& book, const Commands& cmds, std::string& error);

/* The databases on this device that it may pass on, by file name: what `*`
 * means, and what a grant may name. One held below share is left out. */
std::vector<std::string> passable_databases();

/* Today as an ISO date (UTC), for the book's rows. */
std::string iso_today();

/* This device's person, as Plaza names them: the X-Wing pin ("" when the
 * profile has no key yet). */
std::string my_pin();


}  // namespace hormiga::plaza
