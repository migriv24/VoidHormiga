/* main/plaza_verbs.hpp — `voidhormiga-cli plaza ...`: Hormiga Plaza's book
 * (domain/plaza.hpp) from a terminal, before any session opens: the book is
 * the person's, beside the profile, never a database's. 2026-12-09. */
#pragma once

namespace hormiga {

/* If argv[1] is `plaza`, run the verb and return its exit code; else -1. */
int plaza_verbs_main(int argc, char** argv);

}  // namespace hormiga
