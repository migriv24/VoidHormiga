/* app/pagina_ui.hpp — Pagina's state on a desktop and a phone (2026-12-18,
 * ui/pagina_tab.cpp, phone/phone_pagina.cpp). Its own header so the application's header stays within
 * its budget (tools/find_long.py), and so helpers outside the class can name it. */
#pragma once

#include "domain/pagina_prose.hpp" // PickIndex
#include "voidmaiz/prose.hpp"      // the prose editor's state and atom registry

#include <algorithm>
#include <cctype>
#include <cstddef>
#include <functional>
#include <string>
#include <unordered_map>
#include <vector>

struct HormigaApp;

namespace hormiga {

/* Pagina's websites (ui/pagina_site.cpp): the rail's list and New website, and
 * the open website, which is the Builder's own windows under a strip that says
 * where the site goes (the Antfarm) with Check, Preview and Publish. */
void pagina_websites_rail(HormigaApp& app, const std::function<bool()>& leave);
bool pagina_site_frame(HormigaApp& app); // true: a website is open, and it drew it
void pagina_site_windows(HormigaApp& app); // its windows outside the page, while one is open
struct PaginaSite;                         // their helpers, a friend of HormigaApp

struct PaginaUi {
    std::string doc;               // the open document ("" = none)
    maiz::ProseEditorState st;     // its page
    long long checked_gen = -1;    // the model change the page was last compared with
    long long index_gen = -1;      // the model change the indexes below were built for
    hormiga::pagina::PickIndex picks;                        // what [[ offers
    std::unordered_map<std::string, std::vector<std::size_t>> paras; // document -> its paragraphs' nodes
    std::vector<std::size_t> docs; // every document's node, by title
    std::vector<std::size_t> shown; // `docs` that the rail's search keeps
    std::string shown_for;          // the search `shown` was filtered for
    long long shown_gen = -1;       // and the model change
    maiz::ProseAtomRegistry registry;
    bool registry_ready = false;
    char search[96] = {};
    char title[200] = {};
    std::string title_for;         // the document `title` holds
    char new_title[200] = {};
    int new_template = 0;
    char role_query[96] = {};
    std::string role_for;          // the role whose picker is open
    std::string error;             // the last commit the core refused
    std::string clicked;           // a chip or a role the page's reader tapped (the phone opens its card)
    // ── websites (2026-12-22, ui/pagina_site.cpp): Pagina builds them too ──
    std::string site;              // the open website (a document mantle); "" = the documents
    char site_title[200] = {};     // a new website's title
    int site_template = 0;         // 0: a blank home page; then site::templates() in order
    char site_web[96] = {};        // the web domain to publish to, when there are several
    bool site_publish_ask = false; // the publish question is open
    bool site_check_open = false;  // the check's findings window
    std::string site_said;         // what the last connect, preview or publish said
};

/* The indexes the page reads, once per model change: each document's
 * paragraphs (so opening one is not a pass over the database), every
 * document by title, and what [[ offers. The desktop and the phone share them. */
inline void pagina_index(PaginaUi& ui, const maiz::Scene& scene, long long gen) {
    namespace pg = hormiga::pagina;
    if (ui.index_gen == gen) return;
    ui.paras.clear();
    ui.docs.clear();
    for (std::size_t i = 0; i < scene.nodes.size(); ++i) {
        const auto& n = scene.nodes[i];
        if (pg::is_para(n)) ui.paras[pg::doc_of(n)].push_back(i);
        else if (pg::is_doc(n)) ui.docs.push_back(i);
    }
    for (auto& [doc, v] : ui.paras)
        std::stable_sort(v.begin(), v.end(), [&](std::size_t a, std::size_t b) {
            const std::string oa = pg::order_of(scene.nodes[a]), ob = pg::order_of(scene.nodes[b]);
            return oa != ob ? oa < ob : scene.nodes[a].name < scene.nodes[b].name;
        });
    std::stable_sort(ui.docs.begin(), ui.docs.end(), [&](std::size_t a, std::size_t b) {
        return pg::title_of(scene.nodes[a]) < pg::title_of(scene.nodes[b]);
    });
    ui.picks = pg::index_picks(scene);
    ui.index_gen = gen;
}

/* The documents the search keeps, filtered once per search or model change. */
inline const std::vector<std::size_t>& pagina_shown(PaginaUi& ui, const maiz::Scene& scene) {
    if (ui.shown_gen != ui.index_gen || ui.shown_for != ui.search) {
        ui.shown.clear();
        auto fold = [](std::string s) {
            for (char& c : s) c = (char)std::tolower((unsigned char)c);
            return s;
        };
        const std::string q = fold(ui.search);
        for (const std::size_t i : ui.docs)
            if (q.empty() || fold(hormiga::pagina::title_of(scene.nodes[i])).find(q) != std::string::npos)
                ui.shown.push_back(i);
        ui.shown_gen = ui.index_gen;
        ui.shown_for = ui.search;
    }
    return ui.shown;
}

inline std::vector<const maiz::SceneNode*> pagina_paras(const PaginaUi& ui, const maiz::Scene& scene, const std::string& doc) {
    std::vector<const maiz::SceneNode*> out;
    if (const auto it = ui.paras.find(doc); it != ui.paras.end())
        for (const std::size_t i : it->second) out.push_back(&scene.nodes[i]);
    return out;
}

} // namespace hormiga
