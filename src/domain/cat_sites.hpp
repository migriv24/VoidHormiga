/* cat_sites.hpp — the Cat Colony's WEBSITES, and the data they need to show
 * everything a Hormiga website can do (2026-11-18,
 * okf/concepts/projects/cat-dataset.md and okf/concepts/website/templates.md).
 *
 * The author: "lets make sure the cat websites (multiple for different
 * templates) have as many features as we can support. so that we can fully
 * test things." So the colony grows what a website reads and it lacked:
 *
 *   - PHOTOS as `image` runes (the fifty cats' pictures had only been avatars,
 *     so no gallery could find them), linked to their cat and some to the
 *     colony event they were taken at, which makes albums;
 *   - moving pictures, from `demo-assets/gifs/` when it is there (it is not
 *     committed; a missing file is skipped and named in the render log);
 *   - EVENT FACTS: cost, ages, a registration link, `region:` and `age:` tags
 *     for the facet chips, and a season of future events so "coming up" is
 *     never empty on the day the dataset ships;
 *   - CONSENT: half the cats `clearance:public`, some with `clearance:contact`
 *     and a 555 phone, long websites, two people with no photo (monograms), and
 *     a PRIVATE organization some cats belong to, which no site may name;
 *   - then one website per template, each wearing its own theme as
 *     `<document>:theme.*`.
 *
 * Fictional and public like the rest of the colony: example.org addresses,
 * 555 numbers, invented places. Replayed on a fresh database after the colony,
 * and written as a script by `catgen --script` for an existing one.
 */
#pragma once

#include "domain/seeds.hpp"
#include "domain/site_templates.hpp"

#include <cstdio>
#include <string>
#include <vector>

namespace hormiga {

inline std::vector<std::string> seed_cat_web_transcript() {
    using site_templates::Build;
    std::vector<std::string> c;
    auto say = [&](std::string s) { c.push_back(std::move(s)); };
    auto q = [](const std::string& s) { return Build::q(s); };
    auto title = [](std::string n) { // garfield -> Garfield, chairman-meow -> Chairman Meow
        bool up = true;
        for (char& ch : n) {
            if (ch == '-') { ch = ' '; up = true; continue; }
            if (up) ch = (char)std::toupper((unsigned char)ch);
            up = false;
        }
        return n;
    };
    const auto& names = cat_colony_names();
    say("use demo-org");

    // ── the colony's events, with what a calendar answers first ──────────────
    struct Ev { const char *slug, *en, *es, *cost, *ages, *region, *age, *venue, *start, *end, *sum_en, *sum_es; };
    const std::vector<Ev> known = {
        {"cat-show-2026", "Annual Cat Show", "Exposicion Felina Anual", "$12", "All ages", "west", "all-ages",
         "Riverton Fairgrounds, Hall B", "10:00 AM", "4:00 PM", "Every coat, every breed, one very long nap break.",
         "Todos los pelajes, todas las razas, una siesta muy larga."},
        {"adoption-fair", "Spring Adoption Fair", "Feria de Adopcion de Primavera", "Free", "All ages", "east",
         "all-ages", "Harbor Park Pavilion", "11:00 AM", "3:00 PM", "Meet a cat who has been waiting for you.",
         "Conoce a un gato que te ha estado esperando."},
        {"vax-clinic", "Vaccination Clinic", "Clinica de Vacunacion", "$5 suggested", "Cats 8 weeks and up",
         "midwest", "kittens", "Lakeside Community Clinic", "9:00 AM", "1:00 PM", "Shots, a check-up and a treat.",
         "Vacunas, una revision y un premio."},
        {"caturday", "Caturday Meetup", "Encuentro Gatuno", "Free", "Grown cats", "west", "adults",
         "Rose Street Commons", "2:00 PM", "5:00 PM", "Bring a box. Sit in it.", "Trae una caja. Sientate en ella."},
        {"nap-championship", "World Napping Championship", "Campeonato Mundial de Siestas", "$3", "Senior cats",
         "west", "seniors", "Sunbeam Arena", "1:00 PM", "6:00 PM", "The longest nap wins. Nobody is in a hurry.",
         "Gana la siesta mas larga. Nadie tiene prisa."}};
    for (const Ev& e : known) {
        const std::string s = e.slug;
        say("set " + s + " title_en " + q(e.en));
        say("set " + s + " title_es " + q(e.es));
        say("set " + s + " cost " + q(e.cost));
        say("set " + s + " ages " + q(e.ages));
        say("set " + s + " venue " + q(e.venue));
        say("set " + s + " start_time " + q(e.start));
        say("set " + s + " end_time " + q(e.end));
        say("set " + s + " summary_en " + q(e.sum_en));
        say("set " + s + " summary_es " + q(e.sum_es));
        say("set " + s + " register " + q("https://example.org/colony/register/" + s));
        say("tag " + s + " +region:" + e.region + " +age:" + e.age);
    }
    // a season ahead, so "coming up" has something in it
    const std::vector<std::pair<const char*, Ev>> ahead = {
        {"2027-01-23", {"winter-whisker-gala", "Winter Whisker Gala", "Gala Invernal de Bigotes", "$25", "Grown cats",
                        "west", "adults", "Whisker Haven Hall, 12 Purr Lane", "6:00 PM", "9:00 PM",
                        "Black tie, white paws. Proceeds feed the shelter.",
                        "Etiqueta y patitas blancas. Lo recaudado alimenta al refugio."}},
        {"2027-02-06", {"kitten-kindergarten", "Kitten Kindergarten", "Kinder de Gatitos", "Free", "8-16 weeks",
                        "east", "kittens", "Harbor Park Pavilion", "10:00 AM", "11:30 AM",
                        "Litter boxes, scratching posts and other first lessons.",
                        "Areneros, rascadores y otras primeras lecciones."}},
        {"2027-02-20", {"senior-cat-social", "Senior Cat Social", "Reunion de Gatos Mayores", "Free", "Senior cats",
                        "midwest", "seniors", "Lakeside Community Clinic, Room 2", "1:00 PM", "3:00 PM",
                        "Warm blankets, soft food, good company.", "Mantas tibias, comida suave, buena compania."}},
        {"2027-03-06", {"laser-pointer-league", "Laser Pointer League", "Liga del Puntero Laser", "$5", "Grown cats",
                        "south", "adults", "Oak Street Gym", "7:00 PM", "8:30 PM",
                        "Nobody has ever caught the dot. Tonight could be different.",
                        "Nadie ha atrapado el punto. Esta noche puede ser distinta."}},
        {"2027-03-20", {"box-fort-build", "Great Box Fort Build", "Gran Fuerte de Cajas", "Free", "All ages", "south",
                        "all-ages", "Riverton Public Library", "11:00 AM", "2:00 PM",
                        "We bring the boxes. The cats bring the opinions.",
                        "Nosotros traemos las cajas. Los gatos, las opiniones."}},
        {"2027-04-10", {"yarn-fest", "Yarn Fest", "Festival del Estambre", "Sliding scale", "All ages", "east",
                        "all-ages", "Harbor Park Pavilion", "12:00 PM", "5:00 PM",
                        "A festival of string, mostly unravelled.", "Un festival de estambre, casi todo deshecho."}}};
    for (const auto& [date, e] : ahead) {
        const std::string s = e.slug;
        say("rune new event " + s);
        say("tag " + s + " +type:event +colony +region:" + e.region + " +age:" + e.age);
        say("set " + s + " date " + q(date));
        say("set " + s + " title_en " + q(e.en));
        say("set " + s + " title_es " + q(e.es));
        say("set " + s + " cost " + q(e.cost));
        say("set " + s + " ages " + q(e.ages));
        say("set " + s + " venue " + q(e.venue));
        say("set " + s + " start_time " + q(e.start));
        say("set " + s + " end_time " + q(e.end));
        say("set " + s + " summary_en " + q(e.sum_en));
        say("set " + s + " summary_es " + q(e.sum_es));
        say("set " + s + " register " + q("https://example.org/colony/register/" + s));
    }

    // ── who consents to what ─────────────────────────────────────────────────
    char buf[96];
    for (size_t i = 0; i < names.size(); ++i) {
        const std::string& n = names[i];
        if (i % 2 == 0) say("tag " + n + " +clearance:public");
        say("set " + n + " display_name " + q(title(n)));
        say("set " + n + " bio_es " + q("Un gato de la colonia."));
        if (i % 8 == 0) {
            std::snprintf(buf, sizeof buf, "541-555-01%02zu", i % 100);
            say("tag " + n + " +clearance:contact");
            say("set " + n + " email " + q(n + "@example.org"));
            say("set " + n + " phone " + q(buf));
        }
        if (i % 6 == 0)
            say("set " + n + " website " + q("https://www.example.org/colony/cats/" + n + "/profile/favorite-sunbeams/"));
    }
    // two people with no photo: the directory draws a monogram
    say("rune new contact ines-gaton");
    say("set ines-gaton display_name " + q("Inés Gatón"));
    say("set ines-gaton role " + q("Volunteer coordinator"));
    say("set ines-gaton bio_en " + q("Knows every cat by name and most by sound."));
    say("tag ines-gaton +type:contact +volunteer +clearance:public");
    say("rune new contact rosa-whitfield");
    say("set rosa-whitfield display_name " + q("Rosa Whitfield"));
    say("set rosa-whitfield role " + q("Foster parent"));
    say("set rosa-whitfield website " + q("https://example.org/foster"));
    say("tag rosa-whitfield +type:contact +volunteer +clearance:public");
    // organizations: public ones a card may name, one private one it may not
    say("tag whisker-haven +clearance:public");
    say("set whisker-haven display_name " + q("Whisker Haven Shelter"));
    say("set whisker-haven url " + q("https://example.org/whisker-haven"));
    say("set whisker-haven location " + q("Riverton"));
    say("rune new organization catnip-coop");
    say("set catnip-coop display_name " + q("Catnip Co-op"));
    say("set catnip-coop bio_en " + q("A growers' collective for the good stuff."));
    say("tag catnip-coop +type:organization +clearance:public");
    say("rune new organization night-shift-feeders");
    say("set night-shift-feeders display_name " + q("Night Shift Feeders"));
    say("tag night-shift-feeders +type:organization"); // NOT public: no card may name it
    say("link ines-gaton whisker-haven --relation member-of");
    say("link rosa-whitfield catnip-coop --relation member-of");
    say("link rosa-whitfield night-shift-feeders --relation member-of");
    for (size_t i = 0; i < names.size(); i += 5) say("link " + names[i] + " catnip-coop --relation member-of");
    for (size_t i = 2; i < names.size(); i += 7) say("link " + names[i] + " night-shift-feeders --relation member-of");

    // ── the photographs, as images a gallery can find ────────────────────────
    const char* albums[] = {"cat-show-2026", "adoption-fair", "caturday", "nap-championship", "vax-clinic"};
    for (size_t i = 0; i < names.size(); ++i) {
        const std::string& n = names[i];
        const std::string img = "photo-" + n;
        std::snprintf(buf, sizeof buf, "demo-assets/cat-%02zu.jpg", i + 1);
        say("rune new image " + img);
        say("set " + img + " path " + q(buf));
        say("set " + img + " description_en " + q(title(n) + (i % 3 == 0 ? " on a good day" : " at home")));
        say("set " + img + " description_es " + q(title(n) + (i % 3 == 0 ? " en un buen dia" : " en casa")));
        say("set " + img + " alt_en " + q("A photo of " + title(n)));
        say("tag " + img + " +type:image +photo " + (i % 2 ? "+indoor" : "+outdoor") + (i % 4 == 0 ? " +sleepy" : ""));
        say("link " + img + " " + n + " --relation photo-of");
        if (i % 3 == 0) say("link " + img + " " + albums[(i / 3) % 5] + " --relation taken-at");
    }
    const char* gifs[] = {"deal.gif", "VegdhM4.gif", "c4c53c48cc5ef5d0af630ba961c5ca73.gif",
                          "tumblr_njtau3F84P1rl1jado1_500.gif", "FISH.webp", "ANOTHERFISH.webp"};
    for (int i = 0; i < 6; ++i) {
        const std::string img = "moving-" + std::to_string(i + 1);
        say("rune new image " + img);
        say("set " + img + " path " + q(std::string("demo-assets/gifs/") + gifs[i]));
        say("set " + img + " description_en " + q(i >= 4 ? "Something in the water" : "A moving moment"));
        say("set " + img + " description_es " + q(i >= 4 ? "Algo en el agua" : "Un momento en movimiento"));
        say("tag " + img + " +type:image +gif +fun");
        if (i < 2) say("link " + img + " caturday --relation taken-at");
    }
    return c;
}

/* One website per template, each wearing its own theme. */
inline std::vector<std::string> seed_cat_sites_transcript() {
    using site_templates::Build;
    std::vector<std::string> c;
    auto q = [](const std::string& s) { return Build::q(s); };
    struct Site { const char* doc; site_templates::SiteTemplate t; std::vector<std::string> extra; };
    std::vector<Site> sites = {
        {"cat-hub", site_templates::community_hub(),
         {"set hm-hero title_en " + q("Whisker Haven Community"),
          "set hm-hero title_es " + q("Comunidad Whisker Haven"),
          "set hm-hero subtitle_en " + q("Shows, clinics, naps, and the cats who run them."),
          "set hm-hero subtitle_es " + q("Exposiciones, clinicas, siestas y los gatos que las organizan."),
          "set ab-mis text_en " + q("Whisker Haven keeps the colony fed, vaccinated and entertained, and "
                                    "keeps one calendar so nobody misses a nap championship."),
          "set hm-foot text_en " + q("Whisker Haven - a fictional colony for testing Void Hormiga.")}},
        {"cat-studio", site_templates::studio(),
         {"set st-hero title_en " + q("We make cats look good."),
          "set st-hero title_es " + q("Hacemos que los gatos se vean bien."),
          "set st-hero subtitle_en " + q("A fictional studio photographing the colony since 2019."),
          "set st-clients text_en " + q("Whisker Haven / Catnip Co-op / The Napping League / Box Fort Builders"),
          "set st-foot text_en " + q("A fictional studio, for testing Void Hormiga.")}},
        {"cat-spotlight", site_templates::spotlight(),
         {"set sp-hero title_en " + q("Garfield"), "set sp-hero title_es " + q("Garfield"),
          "set sp-hero subtitle_en " + q("Orange. Professional napper since 2019."),
          "set sp-hero subtitle_es " + q("Naranja. Siestero profesional desde 2019."),
          "set sp-hero portrait " + q("demo-assets/cat-01.jpg"),
          "set sp-hero image " + q("demo-assets/cat-11.jpg"),
          "set sp-tick text_en " + q("Lasagna enthusiast / Monday skeptic / Nap champion / Box inspector"),
          "set sp-word text_en " + q("I do not chase the dot. The dot comes to me."),
          "set sp-it1 image " + q("demo-assets/cat-04.jpg"),
          "set sp-it2 image " + q("demo-assets/cat-12.jpg"),
          "set sp-foot text_en " + q("A fictional cat, for testing Void Hormiga.")}},
        // the store: cut-outs with transparent backgrounds (demo-assets/shapes, original)
        {"cat-store", site_templates::storefront(),
         {"set sf-win heading_en " + q("Good things for [cats / kittens / old souls] and their people."),
          "set sf-win heading_es " + q("Cosas buenas para [gatos / gatitos / almas viejas] y su gente."),
          "set sf-win-shape image " + q("demo-assets/shapes/blob-a.svg"),
          "set sf-win-a image " + q("demo-assets/shapes/mug.svg"),
          "set sf-win-a alt_en " + q("A teal mug with cat ears"),
          "set sf-win-b image " + q("demo-assets/shapes/yarn.svg"),
          "set sf-win-b alt_en " + q("A ball of orange yarn"),
          "set sf-n2 label_en " + q("Makers in the colony"),
          // one more layer than the template has: a bed under the jumping cat
          "rune new picture sf-hello-bed", "set sf-hello-bed row " + q("9"),
          "set sf-hello-bed image " + q("demo-assets/shapes/cat-bed.svg"),
          "set sf-hello-bed shadow " + q("drop"), "set sf-hello-bed layer_x " + q("58"),
          "set sf-hello-bed layer_y " + q("52"), "set sf-hello-bed layer_w " + q("32"),
          "set sf-hello-bed layer_z " + q("1"),
          "rune new picture sf-win-paw", "set sf-win-paw row " + q("0"),
          "set sf-win-paw image " + q("demo-assets/shapes/paw.svg"), "set sf-win-paw loop " + q("wiggle"),
          "set sf-win-paw depth " + q("3"), "set sf-win-paw layer_x " + q("88"),
          "set sf-win-paw layer_y " + q("14"), "set sf-win-paw layer_w " + q("7"),
          "set sf-win-paw layer_z " + q("4"),
          "set sf-foot text_en " + q("A fictional shop, for testing Void Hormiga.")}}};
    for (const Site& s : sites) {
        c.push_back(std::string("mantle new ") + s.doc);
        c.push_back(std::string("use ") + s.doc);
        for (const auto& cmd : s.t.commands) c.push_back(cmd);
        for (const auto& cmd : s.extra) c.push_back(cmd);
        for (const auto& [k, v] : s.t.theme)
            c.push_back(std::string("config set ") + s.doc + ":theme." + k + " " + q(v));
    }
    c.push_back("use demo-org");
    return c;
}

} // namespace hormiga
