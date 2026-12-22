/* app/plaza_search.hpp — find a card in every database on this device
 * (2026-12-21; okf/concepts/sections/plaza.md §12).
 *
 * The author: "make sure ... agents can also help with managing these files
 * too. maybe plaza should have some helper tools for this for database
 * searching". `plaza databases` listed the .miga files and nothing could look
 * inside them without opening each one.
 *
 * Each database is read through an INDEX of its own: a Void Rancho store in
 * the per-user cache (`rancho::cache_root("hormiga-search")`), filled from the
 * .miga by streaming (v3) or copying (v4), with no pictures, and kept while the
 * .miga is unchanged (Rancho's cache note). The .miga is only read. A search
 * then asks the store, which answers by index: memory does not grow with the
 * database, and a second search of an unchanged database does not read it
 * again. A database never searched pays one pass over its file first.
 *
 * What it matches: a card's NAME (`ana`, not "Ana Ruiz": Rancho indexes names
 * and tags, not display text), ASCII letters in any case; or, with `tag`, a
 * tag expression (`volunteer`, `type:event`, `a & !b`), the grammar `ls --tag`
 * reads. Never the content of a field. */
#pragma once

#include <filesystem>
#include <functional>
#include <string>
#include <vector>

namespace hormiga::plazasearch {

struct Options {
    std::string text;
    bool tag = false;         // `text` is a tag expression, not part of a name
    long long per_db = 20;    // at most this many cards from one database
    long long total = 100;    // at most this many in all; the search stops there
};

struct Hit {
    std::string database;     // the file's name, as `plaza databases` says it
    std::string path;         // the .miga
    std::string mantle, name; // where it is, and its name (what `get` takes)
    std::string kind, label;  // its glyph, and the text a person reads (display_name or title)
};

struct Searched {
    std::string database, path;
    std::string status;       // "searched", "indexed and searched", or why it was not
    long long found = 0;      // cards listed from it
    bool more = false;        // it had more than were listed
};

struct Result {
    std::vector<Hit> hits;
    std::vector<Searched> databases;
    bool stopped = false;     // `total` was reached before every database was asked
};

/* (name, path) of each database to search, in order. `progress` says which
 * one is being indexed, for a caller that wants to show it. */
Result search(const std::vector<std::pair<std::string, std::string>>& databases, const Options& options,
              const std::function<void(const std::string& database)>& indexing = {});

/* The index for one .miga, built or rebuilt if the file changed since. Empty
 * with `error` set when it could not be. */
std::filesystem::path index_for(const std::filesystem::path& miga, bool& built, std::string& error);

} // namespace hormiga::plazasearch
