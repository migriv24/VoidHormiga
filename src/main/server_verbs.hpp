/* main/server_verbs.hpp — `voidhormiga-cli server ...`, before any session
 * opens (split out of headless.cpp on 2026-12-09). */
#pragma once

#include <filesystem>

namespace hormiga {

/* If argv[1] is `server`, run the verb and return its exit code. `server run`
 * is the one verb that keeps a database: it rewrites argc/argv into
 * `--state <file> effect station-run ...` and returns -1, so the ordinary CLI
 * carries on with that. Anything else: -1, argv untouched. */
int server_verbs_main(int& argc, char**& argv, const std::filesystem::path& ship_dir);

}  // namespace hormiga
