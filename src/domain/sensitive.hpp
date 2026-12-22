/* domain/sensitive.hpp — what in a card is a person's, a secret, or private
 * writing (2026-12-22; okf/concepts/foundation/agents-and-databases.md).
 *
 * The author, asking for ways to read a large .miga in sections: "miga files
 * often contain sensative information, and a lot of other things to take into
 * account." The website already has its seam (render/, kinds::withheld, the
 * clearance tags), but an agent reading a database is not a website, and
 * printing a card to a terminal hands every field to whatever is reading the
 * terminal: a log, a transcript, a model's context.
 *
 * So a reader for agents (`voidhormiga-cli miga show`) sorts each field into a
 * class, and shows only `Plain` unless the person asked for more:
 *
 *   Plain     names, titles, dates, places of events, a block's words
 *   Personal  how to reach or find a person: email, phone, address, birthday,
 *             a home's location. `clearance:contact` is the website's consent
 *             for the first two; an agent reading them still gets them only
 *             when asked (`--reveal personal`).
 *   Internal  private writing: a contact's notes (CLAUDE.md rule 6's
 *             internal-notes class), a note's or a Pagina page's text. Never
 *             in a public output; shown to an agent with `--reveal internal`.
 *   Secret    keys, tokens, passwords: never shown, whatever is asked. A key
 *             is never a field by design (the Antfarm's rule 4), so a field
 *             that looks like one is a mistake worth not repeating.
 *
 * By key, not by value: a classifier that read values would have to be right
 * about every format a phone number can take. A database's own kinds name
 * their fields freely, so the rule is by words in the key, and errs toward
 * hiding. */
#pragma once

#include <algorithm>
#include <cctype>
#include <string>
#include <string_view>

namespace hormiga::sensitive {

enum class Class { Plain, Personal, Internal, Secret };

inline const char* name(Class c) {
    switch (c) {
    case Class::Personal: return "personal";
    case Class::Internal: return "internal";
    case Class::Secret: return "secret";
    default: return "plain";
    }
}

namespace detail {
inline bool has(std::string_view s, std::string_view part) { return s.find(part) != std::string_view::npos; }
inline bool word(std::string_view key, std::string_view w) { // `w` as a whole word of a snake_case key
    for (std::size_t at = key.find(w); at != std::string_view::npos; at = key.find(w, at + 1)) {
        const bool left = at == 0 || key[at - 1] == '_' || key[at - 1] == '-';
        const std::size_t end = at + w.size();
        const bool right = end == key.size() || key[end] == '_' || key[end] == '-';
        if (left && right) return true;
    }
    return false;
}
} // namespace detail

/* The class of field `key_in` on a rune of `glyph`. */
inline Class of(std::string_view glyph, std::string_view key_in) {
    using detail::has;
    using detail::word;
    std::string key(key_in);
    std::transform(key.begin(), key.end(), key.begin(), [](unsigned char c) { return (char)std::tolower(c); });
    // secrets, whatever the kind
    for (const char* s : {"password", "passphrase", "secret", "token", "credential", "apikey", "api_key", "private_key"})
        if (has(key, s)) return Class::Secret;
    if (word(key, "key") && key != "key") return Class::Secret; // vault_key, key_file; a field called "key" is a name
    // private writing
    if (key == "notes" || word(key, "notes") || word(key, "internal")) return Class::Internal;
    if ((glyph == "note" || glyph == "pagina" || glyph == "para" || glyph == "task") &&
        (key == "text" || key == "runs" || key == "body"))
        return Class::Internal;
    // how to reach or find a person
    for (const char* s : {"email", "phone", "mobile", "address", "street", "postal", "birth", "ssn", "passport",
                          "medical", "health", "diagnosis", "income", "salary", "bank", "iban", "account_number",
                          "card_number"})
        if (has(key, s)) return Class::Personal;
    // on a person, also where they are and who stands for them (a page's `parent` is a page)
    const bool person = glyph == "contact" || glyph == "member" || glyph == "person";
    if (person && (key == "geo" || key.rfind("geo_", 0) == 0 || word(key, "lat") || word(key, "lon") ||
                   word(key, "lng") || word(key, "location") || word(key, "age") || word(key, "zip") ||
                   word(key, "dob") || has(key, "license") || has(key, "emergency") || has(key, "guardian") ||
                   has(key, "parent")))
        return Class::Personal;
    return Class::Plain;
}

/* What a hidden value is replaced by: its class and size, never a piece of it. */
inline std::string withheld(Class c, std::size_t bytes) {
    return std::string("[") + name(c) + ", " + std::to_string(bytes) + " bytes" +
           (c == Class::Secret ? ": never shown]" : std::string(": --reveal ") + name(c) + "]");
}

} // namespace hormiga::sensitive
