/* site_templates.hpp — the WEBSITE templates (2026-11-18,
 * okf/concepts/website/templates.md).
 *
 * The author: "We have email templates, we should work on website templates
 * as well ... we should have a variety of templates, and we should be able to
 * test them with our cat database." And the hard part, in their words: a
 * template has to be "advanced enough to be a template, but easy enough such
 * that it can apply to many other situations".
 *
 * So each template here is three things kept apart:
 *
 *   - a LAYOUT made only of generic blocks (no block exists for one template);
 *   - QUERIES that ask for kinds, not for one organization's tags
 *     (`type:event AND date:future`, `type:image`, `type:contact`), so the same
 *     template is live on any database the day it is applied;
 *   - a THEME: a preset plus colours. Applied from the Builder it becomes the
 *     organization's theme; the cat colony writes it as the document's own
 *     (`<doc>:theme.*`) so several sites can each keep theirs.
 *
 * A template is a NAMED TRANSCRIPT (templates.hpp): dispatcher commands, one
 * undoable batch. These were written against the patterns of sites the author
 * named — a community hub, a design studio, a one-person showcase — and copy
 * no page: no wording, no styling, no assets.
 */
#pragma once

#include <string>
#include <utility>
#include <vector>

namespace hormiga::site_templates {

/* The transcript, written as rows of blocks rather than as `set` lines, so a
 * template reads as a layout. */
struct Build {
    std::vector<std::string> cmds;
    static std::string q(const std::string& s) {
        std::string o = "\"";
        for (char ch : s) {
            if (ch == '"' || ch == '\\') o += '\\';
            o += ch;
        }
        return o + "\"";
    }
    void page(const std::string& slug, const std::string& en, const std::string& es, int order, bool nav = true) {
        cmds.push_back("rune new page " + slug);
        cmds.push_back("set " + slug + " slug " + q(slug));
        cmds.push_back("set " + slug + " title_en " + q(en));
        cmds.push_back("set " + slug + " title_es " + q(es));
        cmds.push_back("set " + slug + " order " + q(std::to_string(order)));
        cmds.push_back("set " + slug + " in_nav " + q(nav ? "1" : "0"));
    }
    // one block: its page, row, column and width, then its fields
    void block(const std::string& glyph, const std::string& name, const std::string& page, int row,
               std::vector<std::pair<std::string, std::string>> fields, int col = -1, int span = 0) {
        cmds.push_back("rune new " + glyph + " " + name);
        if (!page.empty()) cmds.push_back("set " + name + " page " + q(page));
        cmds.push_back("set " + name + " row " + q(std::to_string(row)));
        if (col >= 0) cmds.push_back("set " + name + " col " + q(std::to_string(col)));
        if (span > 0) cmds.push_back("set " + name + " span " + q(std::to_string(span)));
        for (const auto& [k, v] : fields) cmds.push_back("set " + name + " " + k + " " + q(v));
    }
};

struct SiteTemplate {
    std::string name, desc;
    std::vector<std::pair<std::string, std::string>> theme; // theme.<key> -> value
    std::vector<std::string> commands;
};

/* ── COMMUNITY HUB: a friendly front door with a real calendar ────────────── */
inline SiteTemplate community_hub() {
    Build b;
    b.page("home", "Home", "Inicio", 0);
    b.page("events", "Activities", "Actividades", 1);
    b.page("photos", "Photos", "Fotos", 2);
    b.page("about", "About", "Nosotros", 3);
    b.page("people", "Our network", "Nuestra red", 4);
    // HOME
    b.block("hero", "hm-hero", "", 0,
            {{"title_en", "Something good is happening nearby"},
             {"title_es", "Algo bueno pasa cerca de ti"},
             {"subtitle_en", "Activities, people and places for everyone in the community."},
             {"subtitle_es", "Actividades, personas y lugares para toda la comunidad."}});
    b.block("feature", "hm-f1", "", 1,
            {{"icon", "calendar"}, {"heading_en", "Find an activity"}, {"heading_es", "Busca una actividad"},
             {"text_en", "Free and low-cost things to do this week."},
             {"text_es", "Cosas gratis o de bajo costo para esta semana."},
             {"target", "events"}, {"style", "card"}}, 0, 4);
    b.block("feature", "hm-f2", "", 1,
            {{"icon", "image"}, {"heading_en", "See the photos"}, {"heading_es", "Mira las fotos"},
             {"text_en", "Moments from the last few months."}, {"text_es", "Momentos de los ultimos meses."},
             {"target", "photos"}, {"style", "card"}}, 4, 4);
    b.block("feature", "hm-f3", "", 1,
            {{"icon", "users"}, {"heading_en", "Meet the network"}, {"heading_es", "Conoce la red"},
             {"text_en", "The people and groups who make it happen."},
             {"text_es", "Las personas y grupos que lo hacen posible."},
             {"target", "people"}, {"style", "card"}}, 8, 4);
    b.block("section_header", "hm-next-h", "", 2, {{"title_en", "Coming up"}, {"title_es", "Proximamente"}});
    b.block("event_grid", "hm-next", "", 3,
            {{"query", "type:event AND date:future"}, {"limit", "6"}, {"columns", "3"}, {"detail", "compact"},
             {"search", "off"}});
    b.block("link", "hm-all", "", 4,
            {{"label_en", "See every activity"}, {"label_es", "Ver todas las actividades"}, {"target", "events"},
             {"link_style", "button"}});
    b.block("section_header", "hm-mom-h", "", 5, {{"title_en", "Moments"}, {"title_es", "Momentos"}});
    b.block("image_grid", "hm-mom", "", 6, {{"query", "type:image"}, {"display", "carousel"}, {"limit", "12"}});
    b.block("narrative", "hm-news", "", 7,
            {{"heading_en", "Stay in the loop"}, {"heading_es", "Mantente al dia"},
             {"text_en", "One email a month: what is coming up, and what we made together."},
             {"text_es", "Un correo al mes: lo que viene y lo que hicimos juntos."},
             {"band_bg", "tint"}, {"band_full", "1"}}, 0, 8);
    b.block("link", "hm-news-btn", "", 7,
            {{"label_en", "Get in touch"}, {"label_es", "Contactanos"}, {"target", "about"}}, 8, 4);
    b.block("footer", "hm-foot", "", 8,
            {{"text_en", "Made by and for the community."}, {"text_es", "Hecho por y para la comunidad."}});
    // ACTIVITIES: the community calendar
    b.block("hero", "ev-hero", "events", 0,
            {{"title_en", "Activity calendar"}, {"title_es", "Calendario de actividades"},
             {"subtitle_en", "Filter by where, who it is for, or what it costs."},
             {"subtitle_es", "Filtra por lugar, publico o costo."}});
    b.block("event_grid", "ev-grid", "events", 1,
            {{"query", "type:event AND date:future"}, {"facets", "region,age,free"}, {"page_size", "9"},
             {"columns", "3"}, {"search", "on"}});
    b.block("section_header", "ev-cal-h", "events", 2, {{"title_en", "Month at a glance"}, {"title_es", "El mes"}});
    b.block("calendar_embed", "ev-cal", "events", 3, {{"mode", "month"}});
    b.block("section_header", "ev-past-h", "events", 4, {{"title_en", "Past activities"}, {"title_es", "Actividades pasadas"}});
    b.block("event_grid", "ev-past", "events", 5,
            {{"query", "type:event AND date:past"}, {"sort", "date-desc"}, {"detail", "title"}, {"page_size", "6"},
             {"columns", "3"}});
    b.block("footer", "ev-foot", "events", 6, {{"text_en", "Made by and for the community."}});
    // PHOTOS
    b.block("hero", "ph-hero", "photos", 0,
            {{"title_en", "Photos"}, {"title_es", "Fotos"},
             {"subtitle_en", "Tap a photo to see more about it."}, {"subtitle_es", "Toca una foto para ver mas."}});
    b.block("gallery", "ph-gal", "photos", 1,
            {{"query", "type:image"}, {"group", "event"}, {"views", "justified,feed,grid"}});
    b.block("footer", "ph-foot", "photos", 2, {{"text_en", "Made by and for the community."}});
    // ABOUT: long enough for the page's own section bar
    b.block("hero", "ab-hero", "about", 0, {{"title_en", "About us"}, {"title_es", "Sobre nosotros"}});
    b.block("section_header", "ab-mis-h", "about", 1, {{"title_en", "Our mission"}, {"title_es", "Nuestra mision"}});
    b.block("narrative", "ab-mis", "about", 2,
            {{"text_en", "Tell your story here: who you serve, why, and how long you have been at it."},
             {"text_es", "Cuenta tu historia: a quien sirves, por que y desde cuando."}});
    b.block("section_header", "ab-do-h", "about", 3, {{"title_en", "What we do"}, {"title_es", "Lo que hacemos"}});
    b.block("feature", "ab-do1", "about", 4,
            {{"icon", "hand-heart"}, {"heading_en", "Connect"}, {"heading_es", "Conectar"},
             {"text_en", "We introduce neighbors to the people who can help."},
             {"text_es", "Presentamos a vecinos con quienes pueden ayudar."}, {"style", "tint"}}, 0, 4);
    b.block("feature", "ab-do2", "about", 4,
            {{"icon", "megaphone"}, {"heading_en", "Inform"}, {"heading_es", "Informar"},
             {"text_en", "One calendar for everything happening nearby."},
             {"text_es", "Un calendario para todo lo que pasa cerca."}, {"style", "tint"}}, 4, 4);
    b.block("feature", "ab-do3", "about", 4,
            {{"icon", "party-popper"}, {"heading_en", "Celebrate"}, {"heading_es", "Celebrar"},
             {"text_en", "Gatherings where everyone is welcome."},
             {"text_es", "Encuentros donde todos son bienvenidos."}, {"style", "tint"}}, 8, 4);
    b.block("section_header", "ab-num-h", "about", 5, {{"title_en", "By the numbers"}, {"title_es", "En numeros"}});
    b.block("stat", "ab-s1", "about", 6, {{"number", "120+"}, {"label_en", "activities a year"}, {"label_es", "actividades al ano"}}, 0, 4);
    b.block("stat", "ab-s2", "about", 6, {{"number", "40"}, {"label_en", "partner groups"}, {"label_es", "grupos aliados"}}, 4, 4);
    b.block("stat", "ab-s3", "about", 6, {{"number", "0"}, {"label_en", "cost to join"}, {"label_es", "costo para unirse"}}, 8, 4);
    b.block("section_header", "ab-faq-h", "about", 7, {{"title_en", "Questions"}, {"title_es", "Preguntas"}});
    b.block("faq", "ab-faq", "about", 8,
            {{"items_en", "Who can come?\nEveryone. Every activity says who it is meant for.\n\n"
                          "Does it cost anything?\nMost activities are free; the calendar marks the ones that are not.\n\n"
                          "How do I add an activity?\nTell us about it and we will put it on the calendar."},
             {"items_es", "Quien puede venir?\nTodos. Cada actividad dice para quien es.\n\n"
                          "Cuesta algo?\nLa mayoria es gratis; el calendario marca las que no.\n\n"
                          "Como agrego una actividad?\nCuentanos y la ponemos en el calendario."},
             {"open", "first"}});
    b.block("footer", "ab-foot", "about", 9, {{"text_en", "Made by and for the community."}});
    // PEOPLE
    b.block("hero", "pp-hero", "people", 0, {{"title_en", "Our network"}, {"title_es", "Nuestra red"}});
    b.block("section_header", "pp-org-h", "people", 1, {{"title_en", "Organizations"}, {"title_es", "Organizaciones"}});
    b.block("directory", "pp-orgs", "people", 2, {{"query", "type:organization"}, {"kind", "organization"}, {"display", "list"}});
    b.block("section_header", "pp-ppl-h", "people", 3, {{"title_en", "People"}, {"title_es", "Personas"}});
    b.block("directory", "pp-ppl", "people", 4, {{"query", "type:contact"}, {"display", "card"}});
    b.block("footer", "pp-foot", "people", 5, {{"text_en", "Made by and for the community."}});
    return {"Community Hub",
            "A friendly five-page front door: activities with filters (where, for whom, free), a "
            "photo gallery with albums, an About page with its own section bar, and the network's "
            "directory. Rounded, colourful, made to be found.",
            {{"preset", "6"}, {"accent", "#6b2fa0"}, {"accent2", "#f2a900"}, {"bg", "#fbf8f3"}, {"ink", "#24212b"},
             {"font", "0"}, {"bodyfont", "0"}, {"dark", "0"}, {"radius", "3"}},
            b.cmds};
}

/* ── STUDIO: a portfolio where the site is the work ───────────────────────── */
inline SiteTemplate studio() {
    Build b;
    b.page("home", "Index", "Inicio", 0);
    b.page("work", "Work", "Trabajo", 1);
    b.page("studio", "Studio", "Estudio", 2);
    b.block("hero", "st-hero", "", 0,
            {{"title_en", "We make things people remember."},
             {"title_es", "Hacemos cosas que la gente recuerda."},
             {"subtitle_en", "An independent studio for brands, places and the people behind them."},
             {"subtitle_es", "Un estudio independiente para marcas, lugares y las personas detras."}});
    b.block("marquee", "st-caps", "", 1,
            {{"text_en", "Identity / Websites / Motion / Photography / Strategy / Research"},
             {"text_es", "Identidad / Sitios web / Animacion / Fotografia / Estrategia / Investigacion"},
             {"style", "outline"}, {"speed", "slow"}});
    b.block("section_header", "st-work-h", "", 2, {{"title_en", "Selected work"}, {"title_es", "Trabajo selecto"}});
    b.block("gallery", "st-work", "", 3,
            {{"query", "type:image"}, {"limit", "9"}, {"views", "justified,grid"}, {"info", "on"}});
    b.block("link", "st-all", "", 4, {{"label_en", "All work"}, {"label_es", "Todo el trabajo"}, {"target", "work"}});
    b.block("section_header", "st-do-h", "", 5, {{"title_en", "What we do"}, {"title_es", "Lo que hacemos"}});
    b.block("feature", "st-do1", "", 6,
            {{"icon", "star"}, {"heading_en", "Identity"}, {"heading_es", "Identidad"},
             {"text_en", "Names, marks and the voice that goes with them."},
             {"text_es", "Nombres, marcas y la voz que las acompana."}, {"style", "plain"}}, 0, 4);
    b.block("feature", "st-do2", "", 6,
            {{"icon", "globe"}, {"heading_en", "Digital"}, {"heading_es", "Digital"},
             {"text_en", "Sites and tools that feel as good as they work."},
             {"text_es", "Sitios y herramientas que se sienten tan bien como funcionan."}, {"style", "plain"}}, 4, 4);
    b.block("feature", "st-do3", "", 6,
            {{"icon", "video"}, {"heading_en", "Motion"}, {"heading_es", "Movimiento"},
             {"text_en", "Things that move, for screens of every size."},
             {"text_es", "Cosas que se mueven, para pantallas de todo tamano."}, {"style", "plain"}}, 8, 4);
    b.block("stat", "st-n1", "", 7, {{"number", "12"}, {"label_en", "years"}, {"label_es", "anos"}}, 0, 4);
    b.block("stat", "st-n2", "", 7, {{"number", "300+"}, {"label_en", "projects"}, {"label_es", "proyectos"}}, 4, 4);
    b.block("stat", "st-n3", "", 7, {{"number", "9"}, {"label_en", "people"}, {"label_es", "personas"}}, 8, 4);
    b.block("section_header", "st-kind-h", "", 8, {{"title_en", "Kind words"}, {"title_es", "Palabras amables"}});
    b.block("quote", "st-q1", "", 9,
            {{"text_en", "They listened for a week before they drew anything. It showed."},
             {"text_es", "Escucharon una semana antes de dibujar nada. Se nota."}, {"author", "A client"}}, 0, 6);
    b.block("quote", "st-q2", "", 9,
            {{"text_en", "The launch was the calmest day of the whole project."},
             {"text_es", "El lanzamiento fue el dia mas tranquilo del proyecto."}, {"author", "Another client"}}, 6, 6);
    b.block("marquee", "st-clients", "", 10,
            {{"text_en", "Clients / Partners / Friends"}, {"style", "small"}, {"direction", "right"}});
    b.block("section_header", "st-faq-h", "", 11, {{"title_en", "Before you ask"}, {"title_es", "Antes de preguntar"}});
    b.block("faq", "st-faq", "", 12,
            {{"items_en", "How long does a project take?\nMost run six to twelve weeks.\n\n"
                          "Do you work with small teams?\nMostly. Small teams decide quickly."},
             {"items_es", "Cuanto dura un proyecto?\nLa mayoria, de seis a doce semanas.\n\n"
                          "Trabajan con equipos pequenos?\nSobre todo. Deciden rapido."}});
    b.block("narrative", "st-cta", "", 13,
            {{"heading_en", "Have something in mind?"}, {"heading_es", "Tienes algo en mente?"},
             {"text_en", "Tell us about it. We answer every message."},
             {"text_es", "Cuentanos. Respondemos todos los mensajes."}, {"band_bg", "accent"}, {"band_full", "1"}}, 0, 8);
    b.block("link", "st-cta-btn", "", 13, {{"label_en", "Start a project"}, {"label_es", "Empezar"}, {"target", "studio"}}, 8, 4);
    b.block("footer", "st-foot", "", 14, {{"text_en", "Independent since day one."}, {"text_es", "Independientes desde el primer dia."}});
    // WORK
    b.block("hero", "wk-hero", "work", 0, {{"title_en", "Work"}, {"title_es", "Trabajo"}});
    b.block("gallery", "wk-gal", "work", 1,
            {{"query", "type:image"}, {"group", "event"}, {"views", "justified,grid,feed"}});
    b.block("footer", "wk-foot", "work", 2, {{"text_en", "Independent since day one."}});
    // STUDIO
    b.block("hero", "sd-hero", "studio", 0, {{"title_en", "The studio"}, {"title_es", "El estudio"}});
    b.block("narrative", "sd-body", "studio", 1,
            {{"text_en", "Who you are, how you work, and what you will not do."},
             {"text_es", "Quienes son, como trabajan y lo que no haran."}});
    b.block("section_header", "sd-team-h", "studio", 2, {{"title_en", "People"}, {"title_es", "Personas"}});
    b.block("directory", "sd-team", "studio", 3, {{"query", "type:contact"}, {"display", "carousel"}});
    b.block("section_header", "sd-next-h", "studio", 4, {{"title_en", "Where to find us"}, {"title_es", "Donde encontrarnos"}});
    b.block("event_grid", "sd-next", "studio", 5,
            {{"query", "type:event AND date:future"}, {"limit", "3"}, {"columns", "3"}, {"detail", "title"}});
    b.block("footer", "sd-foot", "studio", 6, {{"text_en", "Independent since day one."}});
    return {"Studio",
            "A dark, three-page portfolio for a studio or an artist: giant type, a moving line of "
            "what you do, selected work as a gallery with a viewer, services, numbers, kind words, "
            "a FAQ and one clear call to action.",
            {{"preset", "5"}, {"accent", "#ff5a1f"}, {"accent2", "#8b5cf6"}, {"bg", "#0c0c10"}, {"ink", "#f1efe9"},
             {"font", "2"}, {"bodyfont", "0"}, {"dark", "0"}, {"radius", "2"}},
            b.cmds};
}

/* ── SPOTLIGHT: one subject, told in pictures ─────────────────────────────── */
inline SiteTemplate spotlight() {
    Build b;
    b.page("home", "Home", "Inicio", 0);
    b.page("journal", "Journal", "Diario", 1);
    b.page("calendar", "Calendar", "Calendario", 2);
    b.block("hero", "sp-hero", "", 0,
            {{"title_en", "One name, big"}, {"title_es", "Un nombre, grande"},
             {"subtitle_en", "What they do, and since when."}, {"subtitle_es", "Lo que hace, y desde cuando."}});
    b.block("marquee", "sp-tick", "", 1, {{"text_en", "Since day one / On the record / Off the record"},
                                          {"style", "small"}, {"speed", "fast"}});
    b.block("quote", "sp-word", "", 2,
            {{"text_en", "A first-person sentence that says what all of this is for."},
             {"text_es", "Una frase en primera persona que dice para que es todo esto."}});
    b.block("image_text", "sp-it1", "", 3,
            {{"side", "left"}, {"heading_en", "Where it started"}, {"heading_es", "Donde empezo"},
             {"text_en", "A photograph, and the two sentences that belong with it."},
             {"text_es", "Una foto, y las dos frases que la acompanan."}});
    b.block("image_text", "sp-it2", "", 4,
            {{"side", "right"}, {"heading_en", "Where it is going"}, {"heading_es", "A donde va"},
             {"text_en", "Another photograph, another two sentences."},
             {"text_es", "Otra foto, otras dos frases."}});
    b.block("section_header", "sp-hof-h", "", 5, {{"title_en", "Hall of fame"}, {"title_es", "Salon de la fama"}});
    b.block("gallery", "sp-hof", "", 6, {{"query", "type:image"}, {"limit", "12"}, {"views", "grid,justified"}});
    b.block("feature", "sp-on", "", 7,
            {{"heading_en", "On the record"}, {"heading_es", "En publico"},
             {"text_en", "Every appearance, by date."}, {"text_es", "Cada aparicion, por fecha."},
             {"target", "calendar"}, {"style", "bold"}}, 0, 6);
    b.block("feature", "sp-off", "", 7,
            {{"heading_en", "Off the record"}, {"heading_es", "En privado"},
             {"text_en", "The journal: every photo, with what we know about it."},
             {"text_es", "El diario: cada foto, con lo que sabemos de ella."},
             {"target", "journal"}, {"style", "tint"}}, 6, 6);
    b.block("section_header", "sp-next-h", "", 8, {{"title_en", "Next up"}, {"title_es", "Lo proximo"}});
    b.block("event_grid", "sp-next", "", 9,
            {{"query", "type:event AND date:future"}, {"limit", "3"}, {"columns", "3"}, {"detail", "compact"}});
    b.block("section_header", "sp-crew-h", "", 10, {{"title_en", "The crew"}, {"title_es", "El equipo"}});
    b.block("directory", "sp-crew", "", 11, {{"query", "type:contact"}, {"display", "carousel"}, {"limit", "12"}});
    b.block("footer", "sp-foot", "", 12, {{"text_en", "Thanks for stopping by."}, {"text_es", "Gracias por pasar."}});
    b.block("hero", "jr-hero", "journal", 0, {{"title_en", "Journal"}, {"title_es", "Diario"}});
    b.block("gallery", "jr-gal", "journal", 1, {{"query", "type:image"}, {"group", "month"}, {"views", "feed,grid,justified"}});
    b.block("footer", "jr-foot", "journal", 2, {{"text_en", "Thanks for stopping by."}});
    b.block("hero", "ca-hero", "calendar", 0, {{"title_en", "Calendar"}, {"title_es", "Calendario"}});
    b.block("calendar_embed", "ca-cal", "calendar", 1, {{"mode", "month"}});
    b.block("section_header", "ca-all-h", "calendar", 2, {{"title_en", "Every date"}, {"title_es", "Todas las fechas"}});
    b.block("event_grid", "ca-all", "calendar", 3,
            {{"query", "type:event"}, {"sort", "date-desc"}, {"page_size", "9"}, {"columns", "3"}, {"facets", "free"}});
    b.block("footer", "ca-foot", "calendar", 4, {{"text_en", "Thanks for stopping by."}});
    return {"Spotlight",
            "One subject told in pictures: a portrait hero, a ticker, a statement, alternating "
            "photo-and-caption sections, a hall of fame, two big doors, and a journal of every "
            "photo grouped by month. Loud type on a dark ground.",
            {{"preset", "2"}, {"accent", "#c8f031"}, {"accent2", "#3ddc97"}, {"bg", "#0f1410"}, {"ink", "#eef3e6"},
             {"font", "2"}, {"bodyfont", "0"}, {"dark", "0"}, {"radius", "1"}},
            b.cmds};
}

/* ── STOREFRONT: a shop that wants to look like one (2026-12-05) ───────────
 *
 * The author, of a store client: "they want it very professional ... a lot of
 * images, and visuals ... we should try to assume that a website will have
 * assets for it", with layered images on transparent backgrounds, animation,
 * and pieces that react to each other. So this is the template that uses the
 * motion and layer vocabulary ON PURPOSE (website/motion.md, layers.md):
 *
 *   - a LAYERED front window: the words, the shop's cut-out product shots and a
 *     shape behind them, each in its own layer, drifting at its own depth;
 *   - a row of promises drawn as symbols, a pinned shelf of departments that
 *     slides sideways, numbers that count up, a sticky deck of how the shop
 *     works, and a "come say hello" band whose cat jumps when the button is
 *     touched — a reaction between two blocks;
 *   - every picture field EMPTY. A template carries no assets (above): a store
 *     fills them with its own product shots, and a picture with no file is
 *     simply not drawn, so the template is complete on day one with symbols
 *     standing where the photographs will go. */
inline SiteTemplate storefront() {
    Build b;
    b.page("home", "Home", "Inicio", 0);
    b.page("shop", "Shop", "Tienda", 1);
    b.page("visit", "Visit", "Visitanos", 2);
    // HOME, row 0: the front window, a band of layers
    b.block("narrative", "sf-win", "", 0,
            {{"heading_en", "Small things, [made well / chosen well / wrapped well]."},
             {"heading_es", "Cosas pequenas, [bien hechas / bien elegidas / bien envueltas]."},
             {"text_en", "An independent shop. Everything on the shelves was picked by hand, one maker at a time."},
             {"text_es", "Una tienda independiente. Todo en los estantes fue elegido a mano, un artesano a la vez."},
             {"motion", "rotate-words"},
             {"band_layout", "stack"}, {"band_bg", "tint"}, {"band_full", "1"}, {"band_height", "86vh"},
             {"layer_x", "5"}, {"layer_y", "24"}, {"layer_w", "46"}, {"layer_z", "5"}});
    b.block("link", "sf-win-go", "", 0,
            {{"label_en", "See what is new"}, {"label_es", "Mira lo nuevo"}, {"target", "shop"},
             {"link_style", "button"}, {"motion", "fade-up"}, {"motion_delay", "500"}, {"hover", "magnetic"},
             {"layer_x", "5"}, {"layer_y", "72"}, {"layer_z", "6"}});
    b.block("picture", "sf-win-shape", "", 0,
            {{"loop", "drift"}, {"depth", "0.4"}, {"motion", "scale"},
             {"layer_x", "50"}, {"layer_y", "6"}, {"layer_w", "46"}, {"layer_z", "0"}});
    b.block("picture", "sf-win-a", "", 0,
            {{"alt_en", ""}, {"shadow", "drop"}, {"loop", "float"}, {"depth", "1"}, {"hover", "tilt"},
             {"motion", "rise"}, {"motion_delay", "150"},
             {"layer_x", "56"}, {"layer_y", "16"}, {"layer_w", "30"}, {"layer_z", "2"}});
    b.block("picture", "sf-win-b", "", 0,
            {{"shadow", "drop"}, {"loop", "bob"}, {"depth", "1.8"}, {"motion", "rise"}, {"motion_delay", "300"},
             {"layer_x", "78"}, {"layer_y", "56"}, {"layer_w", "17"}, {"layer_z", "3"}});
    b.block("icon", "sf-win-spark", "", 0,
            {{"icon", "sparkles"}, {"icon_size", "xl"}, {"icon_color", "accent2"}, {"loop", "pulse"},
             {"depth", "2.4"}, {"layer_x", "53"}, {"layer_y", "10"}, {"layer_z", "4"}});
    // row 1: what is true every day, as a ticker
    b.block("marquee", "sf-tick", "", 1,
            {{"text_en", "Free local pickup / Gift wrapping on request / Returns within 30 days / New arrivals every Friday"},
             {"text_es", "Recogida local gratis / Envoltura de regalo / Devoluciones en 30 dias / Novedades cada viernes"},
             {"speed", "slow"}, {"style", "small"}});
    // row 2: four promises as symbols, one after another
    const char* prom[4][5] = {{"store", "Open every day", "Abierto todos los dias", "sf-p1", "0"},
                              {"gift", "Wrapped for free", "Envuelto gratis", "sf-p2", "3"},
                              {"refresh-cw", "Easy returns", "Devoluciones faciles", "sf-p3", "6"},
                              {"hand-heart", "Made by people", "Hecho por personas", "sf-p4", "9"}};
    for (auto& p : prom)
        b.block("icon", p[3], "", 2,
                {{"icon", p[0]}, {"label_en", p[1]}, {"label_es", p[2]}, {"icon_style", "soft"},
                 {"icon_size", "l"}, {"motion", "scale"}, {"motion_stagger", "90"}, {"hover", "lift"}},
                std::stoi(p[4]), 3);
    // rows 3-4: the departments, a pinned shelf that slides sideways
    b.block("section_header", "sf-dept-h", "", 3,
            {{"title_en", "Find your *shelf*"}, {"title_es", "Encuentra tu *estante*"}, {"icon", "sparkles"},
             {"motion", "highlight"}});
    const char* dept[4][6] = {{"house", "For the home", "Para la casa", "Cups, cushions and things that sit on a shelf.",
                               "Tazas, cojines y cosas para un estante.", "sf-d1"},
                              {"shirt", "To wear", "Para vestir", "Knits, prints and the odd hat.",
                               "Tejidos, estampados y algun sombrero.", "sf-d2"},
                              {"gift", "To give", "Para regalar", "Wrapped, carded and ready to go.",
                               "Envuelto, con tarjeta y listo.", "sf-d3"},
                              {"paw-print", "For pets", "Para mascotas", "Beds, toys and treats, all tested.",
                               "Camas, juguetes y premios, todo probado.", "sf-d4"}};
    int dc = 0;
    for (auto& d : dept) {
        std::vector<std::pair<std::string, std::string>> f = {
            {"icon", d[0]}, {"heading_en", d[1]}, {"heading_es", d[2]}, {"text_en", d[3]}, {"text_es", d[4]},
            {"target", "shop"}, {"style", "card"}, {"hover", "tilt"}};
        if (dc == 0) {
            f.push_back({"band_layout", "pin"});
            f.push_back({"band_bg", "card"});
        }
        b.block("feature", d[5], "", 4, f, dc * 4, 5);
        ++dc;
    }
    // row 5: numbers that count up
    b.block("stat", "sf-n1", "", 5,
            {{"number", "1,200+"}, {"label_en", "Things sold this year"}, {"label_es", "Cosas vendidas este ano"},
             {"count", "on"}, {"icon", "shopping-bag"}, {"band_bg", "accent"}, {"band_full", "1"}}, 0, 4);
    b.block("stat", "sf-n2", "", 5,
            {{"number", "48"}, {"label_en", "Makers on our shelves"}, {"label_es", "Artesanos en los estantes"},
             {"count", "on"}, {"icon", "hand-heart"}}, 4, 4);
    b.block("stat", "sf-n3", "", 5,
            {{"number", "4.9"}, {"label_en", "Average review"}, {"label_es", "Resena promedio"},
             {"count", "on"}, {"icon", "star"}}, 8, 4);
    // rows 6: how the shop works, a sticky deck
    const char* deck[3][5] = {{"How we choose", "Como elegimos",
                               "We meet every maker, and we only stock what we would keep ourselves.",
                               "Conocemos a cada artesano y solo vendemos lo que nos quedariamos.", "sf-k1"},
                              {"How we wrap", "Como envolvemos",
                               "Recycled paper, a hand-written card, and no plastic anywhere.",
                               "Papel reciclado, una tarjeta escrita a mano y nada de plastico.", "sf-k2"},
                              {"How we ship", "Como enviamos",
                               "Pick up in the shop for free, or we bring it to your door the same week.",
                               "Recoge gratis en la tienda, o te lo llevamos la misma semana.", "sf-k3"}};
    int kc = 0;
    for (auto& k : deck) {
        std::vector<std::pair<std::string, std::string>> f = {
            {"heading_en", k[0]}, {"heading_es", k[1]}, {"text_en", k[2]}, {"text_es", k[3]}};
        if (kc == 0) f.push_back({"band_layout", "deck"});
        b.block("narrative", k[4], "", 6, f, 0, 12);
        ++kc;
    }
    // rows 7-8: kind words
    b.block("section_header", "sf-say-h", "", 7, {{"title_en", "Overheard at the counter"},
                                                  {"title_es", "Escuchado en el mostrador"}, {"motion", "lines"}});
    b.block("quote", "sf-say", "", 8,
            {{"text_en", "I came in for a card and left with a lamp, a scarf and a new favourite shop."},
             {"text_es", "Entre por una tarjeta y sali con una lampara, una bufanda y una tienda favorita."},
             {"author", "A regular"}});
    // row 9: come say hello -- the cat jumps when the button is touched
    b.block("narrative", "sf-hello", "", 9,
            {{"heading_en", "Come say hello"}, {"heading_es", "Ven a saludar"},
             {"text_en", "We are open every day. Bring a friend, bring the dog, stay for a coffee."},
             {"text_es", "Abrimos todos los dias. Trae a un amigo, trae al perro, quedate a un cafe."},
             {"band_layout", "stack"}, {"band_bg", "card"}, {"band_height", "62vh"},
             {"layer_x", "6"}, {"layer_y", "18"}, {"layer_w", "48"}, {"layer_z", "3"}});
    b.block("link", "sf-hello-go", "", 9,
            {{"label_en", "Plan a visit"}, {"label_es", "Planea tu visita"}, {"target", "visit"},
             {"link_style", "button"}, {"layer_x", "6"}, {"layer_y", "68"}, {"layer_z", "4"}});
    b.block("icon", "sf-hello-cat", "", 9,
            {{"icon", "cat"}, {"icon_size", "xxl"}, {"icon_color", "accent"}, {"loop", "sway"},
             {"react_to", "sf-hello-go"}, {"react_on", "hover"}, {"reaction", "jump"},
             {"layer_x", "66"}, {"layer_y", "30"}, {"layer_z", "2"}});
    b.block("icon", "sf-hello-pin", "", 9,
            {{"icon", "map-pin"}, {"icon_size", "xl"}, {"icon_color", "accent2"},
             {"react_to", "sf-hello-go"}, {"react_on", "hover"}, {"reaction", "show"},
             {"layer_x", "84"}, {"layer_y", "18"}, {"layer_z", "3"}});
    b.block("footer", "sf-foot", "", 10,
            {{"text_en", "Independent, and glad you stopped by."}, {"text_es", "Independientes, y felices de verte."}});
    // SHOP: everything, as a gallery with a viewer
    b.block("hero", "sh-hero", "shop", 0,
            {{"title_en", "The shop"}, {"title_es", "La tienda"},
             {"subtitle_en", "Everything on the shelves this week."},
             {"subtitle_es", "Todo lo que hay en los estantes esta semana."}});
    b.block("gallery", "sh-gal", "shop", 1,
            {{"query", "type:image"}, {"views", "grid,justified"}, {"limit", "24"}, {"motion_stagger", "60"}});
    b.block("faq", "sh-faq", "shop", 2,
            {{"items_en", "Can I order by phone?\nYes: call the shop and we will set it aside for a week.\n\n"
                          "Do you wrap gifts?\nAlways, and for free.\n\n"
                          "Can I return something?\nWithin 30 days, with the receipt."},
             {"items_es", "Puedo pedir por telefono?\nSi: llama y lo apartamos una semana.\n\n"
                          "Envuelven regalos?\nSiempre, y gratis.\n\n"
                          "Puedo devolver algo?\nEn 30 dias, con el recibo."},
             {"open", "first"}});
    b.block("footer", "sh-foot", "shop", 3, {{"text_en", "Independent, and glad you stopped by."}});
    // VISIT: where, when, and what is on
    b.block("hero", "vi-hero", "visit", 0,
            {{"title_en", "Visit"}, {"title_es", "Visitanos"},
             {"subtitle_en", "Ten to six, every day."}, {"subtitle_es", "De diez a seis, todos los dias."}});
    const char* vis[3][5] = {{"clock", "Every day, 10-6", "Todos los dias, 10-6", "vi-i1", "0"},
                             {"phone", "Call to set something aside", "Llama para apartar algo", "vi-i2", "4"},
                             {"map-pin", "Street parking out front", "Estacionamiento en la calle", "vi-i3", "8"}};
    for (auto& v : vis)
        b.block("icon", v[3], "visit", 1,
                {{"icon", v[0]}, {"label_en", v[1]}, {"label_es", v[2]}, {"icon_style", "circle"},
                 {"motion", "scale"}, {"motion_stagger", "90"}},
                std::stoi(v[4]), 4);
    b.block("section_header", "vi-on-h", "visit", 2,
            {{"title_en", "On in the shop"}, {"title_es", "En la tienda"}, {"icon", "calendar"}});
    b.block("calendar_embed", "vi-cal", "visit", 3, {{"mode", "agenda"}});
    b.block("footer", "vi-foot", "visit", 4, {{"text_en", "Independent, and glad you stopped by."}});
    return {"Storefront",
            "A shop that looks like one: a layered front window of product cut-outs that drift at "
            "different depths, a ticker, promises as symbols, a pinned shelf of departments, numbers "
            "that count up, a sticky deck, and a band where a symbol jumps when the button is touched. "
            "Every picture is waiting for the shop's own product shots.",
            {{"preset", "0"}, {"accent", "#d9572b"}, {"accent2", "#1f7a6d"}, {"bg", "#fbf7f1"}, {"ink", "#1d1b19"},
             {"font", "1"}, {"bodyfont", "0"}, {"dark", "0"}, {"radius", "3"}, {"motion", "2"}},
            b.cmds};
}

inline std::vector<SiteTemplate> all() { return {community_hub(), studio(), spotlight(), storefront()}; }

} // namespace hormiga::site_templates
