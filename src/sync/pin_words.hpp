/* sync/pin_words.hpp — a pin as twelve words, and the moment's code as three
 * (2026-12-20, Q204; okf/concepts/sections/plaza.md §8).
 *
 * The author: "the key/fingerprint needs to be a lot easier, not random
 * characters ... a long string of random characters won't work. Maybe a
 * selection of words?" A pin is PUBLIC (it names a profile's key, which never
 * leaves the device), so it can be easy to say: the 128 bits of a Plaza pin
 * are written the way BIP-0039 writes 128 bits, 11 bits a word from one list of
 * 2048 (vendor/bip39, MIT), the twelfth word carrying a 4-bit check from
 * SHA-256, so one misheard word is caught. One list for everyone (the author's
 * answer): two people can read their pins aloud to each other.
 *
 * Typed back, a word may be cut to its first four letters (every word in the
 * list is unique by them), in any case, with spaces, dashes or commas between.
 *
 * The handshake's six-character code (sync/handshake.cpp, `sas_of`) stays
 * what is compared on an older device; `code_words` writes the same value as
 * three words, so a newer device shows both and either can be compared.
 *
 * Words name a person; they never protect anything. */
#pragma once

#include <string>
#include <vector>

namespace hormiga::pinwords {

/* The list, in order (2048). */
const std::vector<std::string>& word_list();

/* 32 hex (a Plaza pin) -> 12 words; empty when `pin` is not 32 hex. */
std::vector<std::string> words_of_pin(const std::string& pin);
/* The same, as a line: "abandon ability able about · above ... · ..." in
 * three groups of four. "" when `pin` is not a pin. */
std::string pin_as_words(const std::string& pin);

/* What someone typed -> 32 hex, or "" with `why` saying what was wrong (an
 * unknown word, the count, the check). Accepts 12 words, or the 32 hex (with
 * spaces or dashes) a pin was written as before. */
std::string pin_from_typed_words(const std::string& typed, std::string* why = nullptr);

/* A word by a prefix of at least four letters (or the whole word): its index,
 * or -1. */
int word_index(const std::string& word);

/* The six-character code of a moment (an alphabet of 31) as three words. ""
 * when `code` is not such a code. */
std::string code_words(const std::string& code);

}  // namespace hormiga::pinwords
