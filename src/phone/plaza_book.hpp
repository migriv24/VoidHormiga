/* phone/plaza_book.hpp — the Plaza screens' shared hold on the book: the tags
 * page (phone_plaza.cpp) and the square's card (phone_square.cpp) read the same
 * book and change it the same way, through domain/plaza.hpp's commands. */
#pragma once

#include "phone/phone_ui.hpp"

#include "domain/plaza.hpp"

#include <functional>
#include <string>
#include <vector>

namespace hormiga::phone::plazabook {

struct State {
    hormiga::plaza::Book book;
    std::vector<std::string> dbs;  // what a grant may name here
    std::string pin;               // mine
    double loaded = -1e9;
    char new_tag[40] = {};
    std::string open;              // the tag shown open, by label
    char give_pin[160] = {};
    char give_name[40] = {};
    int grant_db = 0;              // 0 = every database; then dbs[i - 1]
    int grant_right = 2;           // index into the rights list
    bool and_new = false;          // "every database" also opens the ones made later (Q190)
    bool new_local = false;        // the new tag is only mine (2026-12-20)
    std::string confirm;           // "label\npin" of a take-back being confirmed
};

State& state();
void reload(State& s);
/* Reload when the CLI or another app may have changed it (every 2 seconds). */
void fresh(State& s);
/* Make commands from the book as it is on disk now, run them, say what happened. */
bool change(HormigaApp::PhoneUi& ph, State& s,
            const std::function<hormiga::plaza::Commands(const hormiga::plaza::Book&)>& make, const std::string& said);
/* A pin as sixteen coloured cells, one per byte: what a copied name and a
 * copied look cannot match (plaza §8). */
void pin_pattern(const std::string& pin, float size);
std::string short_pin(const std::string& pin);
/* A pin as it is read aloud: twelve words in three groups (sync/pin_words.hpp). */
std::string pin_words(const std::string& pin);
/* A pin from what someone typed: words (or their first four letters) or hex.
 * "" when it is not one yet; `why` says what is wrong once something is typed. */
std::string typed_pin(const char* typed, std::string* why);

}  // namespace hormiga::phone::plazabook
