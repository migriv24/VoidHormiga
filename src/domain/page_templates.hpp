/* domain/page_templates.hpp — what a Pagina document can start as (2026-12-08,
 * okf/concepts/sections/pagina.md, "Templates").
 *
 * A template is a name, the roles it asks for (each an EDGE from the document,
 * never a tag: Q172's lean), and the paragraphs a new one starts with. Adding
 * one is one entry here. `website` and `newsletter` are not a second block
 * system (Q176's lean): they name the Builder document kind they convert to,
 * and Pagina hands them to the Builder. */
#pragma once

#include "domain/pagina.hpp"

#include <string_view>
#include <vector>

namespace hormiga::pagina {

struct Role {
    const char* relation; // the edge from the document
    const char* label;    // as the document's header line reads it
    const char* glyph;    // what it points to
    bool many;            // attendees: several; a chair: one
};

struct Start {
    const char* style;
    const char* text; // the edit form
};

struct Template {
    const char* key;
    const char* label;
    const char* blurb;
    std::vector<Role> roles;
    std::vector<Start> starts;
    const char* builder_kind = nullptr; // "website" / "newsletter": a Builder document, not paragraphs
};

inline const std::vector<Template>& templates() {
    static const std::vector<Template> all = {
        {"prose", "Document", "A page of writing. Type [[ to reference anything in the database.", {}, {{"p", ""}}},
        {"meeting-notes",
         "Meeting notes",
         "Who was there, what was decided, and tasks assigned to real people.",
         {{kDocuments, "Meeting", "event", false},
          {kChair, "Chair", "contact", false},
          {kNoteTaker, "Note-taker", "contact", false},
          {kAttendee, "Attendees", "contact", true}},
         {{"h2", "Agenda"},
          {"li", ""},
          {"h2", "Notes"},
          {"p", ""},
          {"h2", "Decisions"},
          {"li", ""},
          {"h2", "Actions"},
          {"todo", ""}}},
        {"research",
         "Research",
         "A question, the sources, and what they say. Sources are references too.",
         {},
         {{"h2", "Question"}, {"p", ""}, {"h2", "Sources"}, {"li", ""}, {"h2", "Findings"}, {"p", ""}}},
        {"website", "Website", "Opens the Builder: a website is a Builder document.", {}, {}, "website"},
        {"newsletter", "Newsletter", "Opens the Builder: a newsletter is a Builder document.", {}, {}, "newsletter"},
    };
    return all;
}

inline const Template* find_template(std::string_view key) {
    for (const Template& t : templates())
        if (key == t.key) return &t;
    return nullptr;
}

/* The template a document was made from; prose when it names none or one this
 * version does not know (a newer device's), so it always opens. */
inline const Template& template_of(const maiz::SceneNode& doc) {
    const Template* t = find_template(field_value(doc, "template"));
    return t && !t->builder_kind ? *t : templates().front();
}

} // namespace hormiga::pagina
