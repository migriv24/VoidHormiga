/* main/miga_cli.hpp — `--state <file>.miga`: an agent works on a database as
 * the app does (2026-12-21; okf/concepts/platform/miga-format.md "The CLI").
 *
 * The author: "make sure ... agents can also help with managing these files
 * too", and chose that an agent may open a .miga and save into it. Until
 * then every verb refused a .miga ("unpack it first"), while `plaza
 * databases` listed nothing else.
 *
 * The CLI is one more app taking turns through the file, as Hormiga and
 * Hormiga Calendar already do side by side (app/working_copy.hpp): a working
 * copy of its own, a Void Rancho cache under host "hormiga-cli", filled from
 * the .miga, worked on as a state document, and packed back into the .miga
 * (a backup of it first, where the app keeps its backups) when a run changed
 * it. v3 and v4 files are each written back in their own form.
 *
 * THE FLOOR. A person who has the same .miga open in any Hormiga app holds a
 * claim on that app's working copy. Then an agent may only read it
 * (`--no-save`); a run that would write is refused before it starts. A run
 * whose save a person's open overtook keeps its edits in the working copy
 * (saved next time); one whose file was saved by someone else meanwhile keeps
 * its edits aside among the backups and writes nothing. */
#pragma once

#include <filesystem>
#include <functional>
#include <string>
#include <vector>

struct HormigaApp;

namespace hormiga::migacli {

/* True for a v3 or v4 .miga (by its first bytes, not its name): a v3 is the
 * envelope, never a plain state document. */
bool is_database_file(const std::filesystem::path& p);

/* Whether a person has `miga` open in any Hormiga app (a live claim on that
 * app's working copy of it); `who` says which app and since when. */
bool open_by_person(const std::filesystem::path& miga, std::string& who);

struct Run {
    std::filesystem::path miga, cache, doc; // the file, its working copy, the state document in it
    bool v4 = false, read_only = false;
    long long doc_size = -1, log_size = 0;  // as the run found them: did it change anything?
    std::filesystem::file_time_type doc_time{};
};

/* Ready the working copy. False, having said why on stderr, when the run must
 * not go on. */
bool open(const std::filesystem::path& miga, bool no_save, Run& run);

/* For main(): when `--state` names a .miga, open it and point `--state` (in
 * `args`, and `given_state`) at the working copy's document. False: stop, the
 * reason said. */
bool redirect(std::vector<char*>& args, std::string& given_state, Run& run);

/* After the session (nothing, if no .miga was opened): pack the working copy into the .miga if the run changed
 * it. `wire` readies a HormigaApp to find the files the model points at.
 * Returns the exit code. */
int finish(const Run& run, int rc, const std::function<void(HormigaApp&)>& wire);

} // namespace hormiga::migacli
