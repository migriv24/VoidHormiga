/* ui/pagina_site.cpp — Hormiga Pagina builds websites (2026-12-22;
 * okf/concepts/website/builder-for-everyone.md).
 *
 * The author: Pagina "should be able to act as a true website builder now,
 * with all the features of a website builder (plus the things for hormiga).
 * both for a user and an agent", and "properly set up to actually work with
 * antfarms".
 *
 * Everything a website builder does was in Hormiga's Builder: pages, a palette
 * of blocks, rows and widths, an inspector, templates, the theme, motion and
 * layers, preview, publish, rollback, SEO and share cards. So Pagina does not
 * grow a second one. A website opened here IS the Builder's own four windows
 * (Document options, Blocks, Document, Inspector), drawn under a strip that
 * Pagina adds and the Builder never had in one place: where this site goes
 * (its Antfarm node, its preview and its web domain, and Connect when it has
 * none), Check (domain/site_build.hpp, the recipe's checklist read off the
 * model), Preview and Publish (the Antfarm's effects, publish asked first).
 * The CLI's `site` verbs call the same functions, so a site built by an agent
 * and one built here are built one way.
 *
 * The rail lists websites beside the documents; opening one makes its mantle
 * the active one (the Builder edits the active mantle) and closing it goes
 * back to the data, where Pagina's documents live. */
#include "app/app_internal.hpp"
#include "app/farm_host.hpp" // site_link, connect_site
#include "domain/site_build.hpp"

#include <algorithm>

namespace st = hormiga::site;

namespace hormiga {

/* A friend of HormigaApp (app/app.hpp), so the website screen can live outside
 * the class and its header's budget, as LanRuntime does. */
struct PaginaSite {

/* The websites in this database, by mantle, with their titles. Read on demand:
 * a handful of mantles, each projected (a document is small). */
static std::vector<std::pair<std::string, std::string>> websites(HormigaApp& app) {
    std::vector<std::pair<std::string, std::string>> out;
    for (const auto& m : app.list_documents()) {
        maiz::ProjectOptions po;
        po.mantle = m;
        const maiz::Scene s = maiz::project_scene(app.core, po);
        if (!st::is_website(s)) continue;
        const st::Outline o = st::outline(s);
        out.emplace_back(m, o.title.empty() ? m : o.title);
    }
    return out;
}

/* Cached per model change: the rail draws every frame. */
static const std::vector<std::pair<std::string, std::string>>& websites_cached(HormigaApp& app) {
    static std::vector<std::pair<std::string, std::string>> cache;
    static unsigned gen = ~0u;
    if (gen != app.model_gen) {
        cache = websites(app);
        gen = app.model_gen;
    }
    return cache;
}

static void open_site(HormigaApp& app, const std::string& m) {
    if (!app.desk_pagina) { // Pagina as a window of Hormiga: the Builder tab is right there, so it opens there
        app.cur_doc = m;
        app.cur_page.clear();
        app.ed.selection.clear();
        app.sec_open[HormigaApp::Builder] = true;
        app.switch_section(HormigaApp::Builder);
        return;
    }
    app.pagina.site = m;
    app.pagina.site_said.clear();
    app.win_style = false; // Hormiga docks it as a tab and starts it shown; here it floats, so on asking
    app.show_templates = false;
    app.cur_doc = m;
    app.cur_page.clear();
    app.ed.selection.clear();
    if (app.scene.mantle != m) app.dispatch_and_reproject("use " + m);
}

static void close_site(HormigaApp& app) {
    app.pagina.site.clear();
    app.pagina.site_publish_ask = false;
    app.pagina.site_check_open = false;
    app.ed.selection.clear();
    if (app.scene.mantle != kDataMantle) app.dispatch_and_reproject(std::string("use ") + kDataMantle);
}

static bool batch(HormigaApp& app, const std::vector<std::string>& cmds) {
    if (cmds.empty()) return true;
    return app.dispatch_and_reproject(maiz::compile_commit(cmds)).ok;
}

static void rail(HormigaApp& app, const std::function<bool()>& leave) {
    PaginaUi& ui = app.pagina;
    if (ImGui::Button(ICON_FA_GLOBE " New website", ImVec2(-1, 0))) ImGui::OpenPopup("pagina-new-site");
    if (ImGui::BeginPopup("pagina-new-site")) {
        const auto tpls = st::templates();
        ui.site_template = std::clamp(ui.site_template, 0, (int)tpls.size());
        ImGui::SetNextItemWidth(320);
        ImGui::InputTextWithHint("##site-title", "The site's name", ui.site_title, sizeof ui.site_title);
        ImGui::SeparatorText("Start from");
        if (ImGui::RadioButton("A blank home page", ui.site_template == 0)) ui.site_template = 0;
        for (int i = 0; i < (int)tpls.size(); ++i) {
            if (ImGui::RadioButton(tpls[(std::size_t)i].t.name.c_str(), ui.site_template == i + 1)) ui.site_template = i + 1;
            if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s", tpls[(std::size_t)i].t.desc.c_str());
        }
        ImGui::TextDisabled("Every block reads the database: events, people with consent, photos.");
        ImGui::BeginDisabled(!ui.site_title[0]);
        if (ImGui::Button("Make the website") && leave()) {
            std::string m = st::mantle_name(ui.site_title);
            const auto docs = app.list_documents();
            for (int i = 2; std::find(docs.begin(), docs.end(), m) != docs.end(); ++i)
                m = st::mantle_name(ui.site_title) + "-" + std::to_string(i);
            const DocTemplate* t = ui.site_template > 0 ? &tpls[(std::size_t)ui.site_template - 1].t : nullptr;
            if (batch(app, st::new_site(m, ui.site_title, t, kDataMantle))) {
                app.fv2.chambers_dirty = true; // the Antfarm's Documents chamber learns of it
                ui.site_title[0] = 0;
                open_site(app, m);
                ImGui::CloseCurrentPopup();
            } else app.toast("the website could not be made", true);
        }
        ImGui::EndDisabled();
        ImGui::EndPopup();
    }
    const auto& sites = websites_cached(app);
    if (sites.empty()) return;
    ImGui::SeparatorText("Websites");
    for (const auto& [m, title] : sites) {
        ImGui::PushID(m.c_str());
        if (ImGui::Selectable((std::string(ICON_FA_GLOBE " ") + title).c_str(), ui.site == m) && ui.site != m && leave())
            open_site(app, m);
        if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s (a website)", m.c_str());
        ImGui::PopID();
    }
    ImGui::SeparatorText("Documents");
}

static bool frame(HormigaApp& app) {
    PaginaUi& ui = app.pagina;
    if (ui.site.empty()) return false;
    const auto docs = app.list_documents();
    if (std::find(docs.begin(), docs.end(), ui.site) == docs.end()) { // removed, here or elsewhere
        close_site(app);
        return false;
    }
    if (app.cur_doc != ui.site) app.cur_doc = ui.site; // the Builder's picker chose another: follow it
    if (app.scene.mantle != ui.site) app.dispatch_and_reproject("use " + ui.site);

    // ── the strip: the site, where it goes, and what to do next ─────────────
    const st::Outline o = st::outline(app.scene);
    const farmhost::SiteLink l = farmhost::site_link(app.core, ui.site);
    if (ImGui::Button(ICON_FA_ARROW_LEFT " Documents")) {
        close_site(app);
        return false;
    }
    ImGui::SameLine();
    ImGui::Text(ICON_FA_GLOBE "  %s", o.title.empty() ? ui.site.c_str() : o.title.c_str());
    ImGui::SameLine();
    ImGui::TextDisabled("%zu page(s)", o.pages.size());
    ImGui::SameLine(0, 24);
    if (ImGui::Button(ICON_FA_LIST_CHECK " Check")) ui.site_check_open = true;
    ImGui::SameLine();
    if (ImGui::Button("Templates...")) app.show_templates = true;
    ImGui::SameLine();
    if (ImGui::Button("Style...")) app.win_style = true;
    ImGui::SameLine(0, 24);
    auto connect = [&](bool publish_too) {
        bool ok = false;
        ui.site_said = farmhost::connect_site(
            app.core, ui.site, ui.site_web, ui.site, [&](const std::vector<std::string>& c) { return batch(app, c); }, ok,
            publish_too);
        return ok;
    };
    if (ImGui::Button(ICON_FA_EYE " Preview")) {
        if (farmhost::farm_exists(app.core)) connect(false); // the local domain shows THIS site
        const farmhost::SiteLink now = farmhost::site_link(app.core, ui.site);
        if (!now.node.empty() && !now.preview_to.empty()) app.dispatch_and_reproject("effect farm-preview " + now.node);
        else ui.site_said = "nowhere to preview it on this device: the Antfarm has no local domain";
    }
    ImGui::SameLine();
    ImGui::BeginDisabled(l.publish_to.empty());
    if (ImGui::Button(ICON_FA_UPLOAD " Publish...")) ui.site_publish_ask = true;
    ImGui::EndDisabled();
    if (l.publish_to.empty() && ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled))
        ImGui::SetTooltip("Connect it to a web domain first (below).");

    // the Antfarm line: where it goes, in words, with the one action it lacks
    if (!farmhost::farm_exists(app.core)) {
        ImGui::TextDisabled(ICON_FA_DIAGRAM_PROJECT "  This database has no Antfarm yet; Hormiga makes one when it opens it.");
    } else if (l.node.empty() || l.data_from.empty() || (l.publish_to.empty() && !l.web_domains.empty())) {
        ImGui::TextDisabled(ICON_FA_DIAGRAM_PROJECT "  %s",
                            l.node.empty() ? "Not in the Antfarm yet: it cannot be previewed or published."
                                           : l.data_from.empty() ? "In the Antfarm, but it can see no data."
                                                                 : "In the Antfarm; not published anywhere yet.");
        ImGui::SameLine();
        if (l.web_domains.size() > 1) {
            ImGui::SetNextItemWidth(160);
            if (ImGui::BeginCombo("##site-web", ui.site_web[0] ? ui.site_web : "a web domain...")) {
                for (const auto& w : l.web_domains)
                    if (ImGui::Selectable(w.c_str(), w == ui.site_web)) std::snprintf(ui.site_web, sizeof ui.site_web, "%s", w.c_str());
                ImGui::EndCombo();
            }
            ImGui::SameLine();
        }
        if (ImGui::SmallButton("Connect")) connect(true);
    } else {
        ImGui::TextDisabled(ICON_FA_DIAGRAM_PROJECT "  Antfarm: %s  \xc2\xb7  previews on %s  \xc2\xb7  publishes to %s",
                            l.node.c_str(), l.preview_to.empty() ? "(nowhere)" : l.preview_to.c_str(),
                            l.publish_to.empty() ? "(nowhere: add a web domain in Hormiga's Antfarm)" : l.publish_to.c_str());
    }
    if (l.web_domains.empty() && farmhost::farm_exists(app.core) && !l.node.empty())
        ImGui::TextDisabled("To publish, add a web domain (GitHub Pages, Cloudflare Pages or S3) and its key in "
                            "Hormiga's Antfarm, then Connect.");
    if (!ui.site_said.empty()) ImGui::TextWrapped("%s", ui.site_said.c_str());
    ImGui::Separator();

    // ── the Builder, as it is in Hormiga: palette, page, inspector, options ─
    app.draw_builder_section(ImGui::GetContentRegionAvail().y);
    return true;
}

static void windows(HormigaApp& app) {
    PaginaUi& ui = app.pagina;
    if (ui.site.empty()) return;
    app.draw_templates_window();
    app.draw_style_tab();
    app.draw_namer();

    if (ui.site_check_open) {
        ImGui::SetNextWindowSize(ImVec2(560, 420), ImGuiCond_FirstUseEver);
        if (ImGui::Begin("Check this website##pagina", &ui.site_check_open)) {
            const auto found = st::check(app.scene);
            int warns = 0;
            for (const auto& f : found) warns += f.level == "warn";
            ImGui::TextDisabled("%d to fix, %d to look at. Click one to select it.", warns, (int)found.size() - warns);
            for (std::size_t i = 0; i < found.size(); ++i) {
                const auto& f = found[i];
                ImGui::PushID((int)i);
                ImGui::TextColored(f.level == "warn" ? ImVec4(0.92f, 0.55f, 0.25f, 1) : ImVec4(0.55f, 0.6f, 0.68f, 1), "%s",
                                   f.level == "warn" ? "fix" : "look");
                ImGui::SameLine(48);
                const std::string line = (f.where.empty() ? std::string() : f.where + ": ") + f.text;
                if (ImGui::Selectable(line.c_str()) && app.scene.find(f.where)) app.ed.selection = {f.where};
                ImGui::PopID();
            }
            ImGui::Separator();
            ImGui::TextWrapped("Then preview it and look at it, on a wide screen and a phone: a check cannot see white "
                               "text on white. People appear only with their consent (clearance:public).");
        }
        ImGui::End();
    }

    if (ui.site_publish_ask) {
        ImGui::OpenPopup("Publish this website?##pagina");
        ui.site_publish_ask = false;
    }
    if (ImGui::BeginPopupModal("Publish this website?##pagina", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
        const farmhost::SiteLink l = farmhost::site_link(app.core, ui.site);
        ImGui::Text("Publish to %s?", l.publish_to.c_str());
        ImGui::TextWrapped("It becomes the live page everyone sees, immediately (and the calendars and maps mounted on "
                           "the same domain with it). Only what the Antfarm lets this site see, and people who agreed "
                           "to be shown, go out. A previous version can be put back from the Antfarm (rollback).");
        const auto found = st::check(app.scene);
        int warns = 0;
        for (const auto& f : found) warns += f.level == "warn";
        if (warns) ImGui::TextColored(ImVec4(0.92f, 0.55f, 0.25f, 1), "Check found %d thing(s) to fix first.", warns);
        if (ImGui::Button(ICON_FA_UPLOAD " Publish it")) {
            app.dispatch_and_reproject("effect farm-publish " + l.node);
            ImGui::CloseCurrentPopup();
        }
        ImGui::SameLine();
        if (ImGui::Button("Not now")) ImGui::CloseCurrentPopup();
        ImGui::EndPopup();
    }
}

};

void pagina_websites_rail(HormigaApp& app, const std::function<bool()>& leave) { PaginaSite::rail(app, leave); }
bool pagina_site_frame(HormigaApp& app) { return PaginaSite::frame(app); }
void pagina_site_windows(HormigaApp& app) { PaginaSite::windows(app); }

} // namespace hormiga
