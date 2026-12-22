/* main/miga_read.hpp — `voidhormiga-cli miga …` and `voidhormiga-cli guide`:
 * reading a person's database a piece at a time, and the map of every tool an
 * agent has (2026-12-22; okf/concepts/foundation/agents-and-databases.md).
 *
 * The author: "miga files can be quite large, so simple listing a miga file
 * isn't exactly the best choice, there should be ways to section things,
 * preview the miga file, etc. also note again, miga files often contain
 * sensative information".
 *
 *   miga info <db>     what it is and what is in it: size, format, who has it
 *                      open, each section (mantle) with its counts by kind
 *   miga list <db>     one page of cards: by section, kind, tag or name
 *   miga show <db> <card>   one card; personal and private fields hidden
 *                      unless asked for, secrets never
 *   miga forget <db>   remove the index this machine keeps to read it
 *
 * All of it reads; none of it opens a session, takes a lock or writes to the
 * .miga. It reads through the same index `plaza search` builds (a Void Rancho
 * store in the per-user cache, app/plaza_search.hpp), so a page costs what it
 * shows, not what the database holds, after the first read. */
#pragma once

namespace hormiga {

/* -1 when argv is not `miga …` or `guide …`; otherwise its exit code. */
int miga_read_main(int argc, char** argv);

} // namespace hormiga
