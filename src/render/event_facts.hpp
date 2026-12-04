/* render/event_facts.hpp — what an event COSTS, who it is FOR, and where to
 * SIGN UP: three facts a community calendar answers before anything else.
 *
 * Asked for 2026-11-18, from a community hub's activity calendar the author
 * pointed at as the model: every card there says whether the event costs money,
 * which ages it is for, and how to register, and a visitor can filter to the
 * free ones. Hormiga's `event` had a date, a time, a venue and a summary — so
 * "is this free?" was a sentence somebody had to remember to write into the
 * summary, and nothing could filter on it.
 *
 * Three FIELDS, not tags, because each is a value a person types the way they
 * would say it ("$5 suggested", "Sliding scale", "Ages 0-4", "All ages") and a
 * tag cannot hold "$5 suggested". What a machine needs from them — is it free?
 * — is derived here, once, for both outputs (the newsletter and the website).
 */
#pragma once

#include <algorithm>
#include <cctype>
#include <string>
#include <string_view>

namespace hormiga::events {

/* Is this cost "free"? Recognized in both languages and in the ways people
 * actually write it. Empty is NOT free: an event that does not say is an
 * event that does not say, and a "Free" badge on it would be a promise the
 * organization never made. */
inline bool is_free(std::string cost) {
    for (char& ch : cost) ch = (char)std::tolower((unsigned char)ch);
    cost.erase(std::remove_if(cost.begin(), cost.end(), [](char ch) { return ch == '!' || ch == '.'; }),
               cost.end());
    while (!cost.empty() && std::isspace((unsigned char)cost.back())) cost.pop_back();
    while (!cost.empty() && std::isspace((unsigned char)cost.front())) cost.erase(cost.begin());
    for (const char* f : {"free", "gratis", "gratuito", "gratuita", "$0", "0", "$0.00", "no cost",
                          "sin costo", "free admission", "entrada gratuita", "entrada libre", "free entry",
                          "free event", "free for all", "free to attend", "gratis para todos"})
        if (cost == f) return true;
    /* NOT "starts with free": "Free parking, $10 entry" is not a free event,
     * and a FREE badge on it is a promise the organization did not make. */
    return false;
}

/* The cost as printed: a free event reads "Free"/"Gratis" in the page's
 * language whatever spelling was typed, so a bilingual site does not print
 * "gratis" on the English page. Anything else is printed as written. */
inline std::string cost_label(const std::string& cost, std::string_view lang) {
    if (cost.empty()) return {};
    if (is_free(cost)) return lang == "es" ? "Gratis" : "Free";
    return cost;
}

/* "0-4" reads as a score, not an audience. A bare range or number gets the
 * word in front of it; anything with words of its own is left alone. */
inline std::string ages_label(const std::string& ages, std::string_view lang) {
    if (ages.empty()) return {};
    for (char ch : ages)
        if (std::isalpha((unsigned char)ch)) return ages;
    return std::string(lang == "es" ? "Edades " : "Ages ") + ages;
}

} // namespace hormiga::events
