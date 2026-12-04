/* render/web_gallery.cpp — THE GALLERY: a page about photographs.
 *
 * The author, 2026-11-18: *"we have image grids, and that's fine, but now i
 * want support for like a whole gallery of images. like a page just dedicated
 * to images and more information that can be gathered from them. not a simple
 * grid display, but something bigger."* — with a photo-sharing app's profile
 * page named as the feel to beat. okf/concepts/website/gallery.md is the design;
 * the short version of what makes it more than `image_grid`:
 *
 *   - THREE WAYS TO LOOK: justified rows (each photo at its own shape, rows
 *     filling the width — done in CSS with flex-grow by aspect ratio, so it
 *     works with scripting off), a one-column feed with captions, and a square
 *     grid. `views` names which are offered; the first is the default.
 *   - A VIEWER, not a lightbox: the photo large, an information panel beside it,
 *     arrows, keys and swipe, and a link to THIS photo (#p=<name>) that can be
 *     shared and opens the viewer on arrival.
 *   - WHAT CAN BE GATHERED, host-side, once per render: the colours a photo is
 *     made of (a palette, and the colour families it belongs to, which become
 *     filter chips), its shape and size, whether it moves, what the camera
 *     recorded (render/exif.hpp — never where), the event it was taken at
 *     (album), and the people and organizations linked to it — ONLY those that
 *     are themselves `clearance:public`, by the directory's rule.
 *   - ALBUMS: `group event` sections the page by the event each photo is linked
 *     to; `group month` by when it was taken.
 *
 * Everything a filter or the viewer needs is in the markup as data-* attributes
 * the renderer wrote; app.js only reacts (the compute boundary). A visitor with
 * scripting off gets every photo, each a link to its full-size file.
 */
#include "render/exif.hpp"
#include "render/published.hpp"
#include "render/text.hpp"
#include "render/web_blocks.hpp"
#include "domain/date_query.hpp"
#include "domain/kinds.hpp"

#include <cmath>
#include <fstream>
#include <iterator>
#include <map>
#include <mutex>

namespace hormiga::web {

namespace {

/* What a file says about itself. Cached per file identity (path, size, time)
 * for the life of the process: the Builder's preview re-renders on every edit,
 * and decoding forty photographs to learn colours that have not changed is the
 * kind of cost that makes a live preview stop feeling live. */
struct Facts {
    int w = 0, h = 0;
    bool animated = false;
    std::uintmax_t bytes = 0;
    std::vector<std::string> palette; // hex, most present first
    std::vector<std::string> families; // "blue", "orange", ... (filter chips)
    exif::Info ex;
};

std::string hex_of(int r, int g, int b) {
    char buf[8];
    std::snprintf(buf, sizeof buf, "#%02x%02x%02x", r, g, b);
    return buf;
}

// the colour family a person would name: what the colour chips filter by
const char* family_of(int r, int g, int b) {
    const double R = r / 255.0, G = g / 255.0, B = b / 255.0;
    const double mx = std::max({R, G, B}), mn = std::min({R, G, B}), d = mx - mn;
    const double v = mx, s = mx > 0 ? d / mx : 0;
    if (v < 0.16) return "black";
    if (s < 0.14) return v > 0.86 ? "white" : "gray";
    double hue = 0;
    if (d > 0) {
        if (mx == R) hue = 60 * std::fmod((G - B) / d, 6.0);
        else if (mx == G) hue = 60 * ((B - R) / d + 2);
        else hue = 60 * ((R - G) / d + 4);
    }
    if (hue < 0) hue += 360;
    if (hue < 14 || hue >= 345) return v < 0.45 ? "brown" : "red";
    if (hue < 42) return (v < 0.62 || s < 0.35) ? "brown" : "orange";
    if (hue < 68) return "yellow";
    if (hue < 160) return "green";
    if (hue < 195) return "teal";
    if (hue < 255) return "blue";
    if (hue < 290) return "purple";
    return "pink";
}

std::string family_label(const std::string& f, std::string_view lang) {
    static const std::map<std::string, std::pair<const char*, const char*>> k = {
        {"black", {"Black", "Negro"}},   {"white", {"White", "Blanco"}},     {"gray", {"Gray", "Gris"}},
        {"brown", {"Brown", "Cafe"}},    {"red", {"Red", "Rojo"}},           {"orange", {"Orange", "Naranja"}},
        {"yellow", {"Yellow", "Amarillo"}}, {"green", {"Green", "Verde"}},   {"teal", {"Teal", "Turquesa"}},
        {"blue", {"Blue", "Azul"}},      {"purple", {"Purple", "Morado"}},   {"pink", {"Pink", "Rosa"}}};
    auto it = k.find(f);
    if (it == k.end()) return f;
    return lang == "es" ? it->second.second : it->second.first;
}

// a WebP's canvas size and animation flag, which stb cannot read
bool webp_info(const std::vector<unsigned char>& b, int& w, int& h, bool& anim) {
    if (b.size() < 30 || std::string((const char*)b.data(), 4) != "RIFF" ||
        std::string((const char*)b.data() + 8, 4) != "WEBP")
        return false;
    const std::string chunk((const char*)b.data() + 12, 4);
    if (chunk == "VP8X") {
        anim = (b[20] & 0x02) != 0;
        w = 1 + (b[24] | b[25] << 8 | b[26] << 16);
        h = 1 + (b[27] | b[28] << 8 | b[29] << 16);
        return true;
    }
    if (chunk == "VP8 " && b.size() >= 30) {
        w = (b[26] | b[27] << 8) & 0x3FFF;
        h = (b[28] | b[29] << 8) & 0x3FFF;
        return true;
    }
    if (chunk == "VP8L" && b.size() >= 25) {
        const std::uint32_t bits = b[21] | b[22] << 8 | b[23] << 16 | (std::uint32_t)b[24] << 24;
        w = 1 + (int)(bits & 0x3FFF);
        h = 1 + (int)((bits >> 14) & 0x3FFF);
        return true;
    }
    return false;
}

void palette_of(const unsigned char* px, int w, int h, Facts& f) {
    struct Bin { long long r = 0, g = 0, b = 0, n = 0; };
    std::vector<Bin> bins(4096);
    const long long total = (long long)w * h;
    const int step = std::max(1, (int)std::sqrt((double)total / 6000.0));
    for (int y = 0; y < h; y += step)
        for (int x = 0; x < w; x += step) {
            const unsigned char* p = px + ((size_t)y * w + x) * 4;
            if (p[3] < 128) continue; // transparent: not a colour of the picture
            Bin& bn = bins[(p[0] >> 4) << 8 | (p[1] >> 4) << 4 | (p[2] >> 4)];
            bn.r += p[0]; bn.g += p[1]; bn.b += p[2]; ++bn.n;
        }
    std::vector<const Bin*> order;
    for (const Bin& bn : bins)
        if (bn.n) order.push_back(&bn);
    std::sort(order.begin(), order.end(), [](const Bin* a, const Bin* b) { return a->n > b->n; });
    long long seen = 0;
    for (const Bin* bn : order) seen += bn->n;
    std::vector<std::array<int, 3>> picked;
    std::map<std::string, long long> fam_weight;
    for (const Bin* bn : order) {
        const int r = (int)(bn->r / bn->n), g = (int)(bn->g / bn->n), b = (int)(bn->b / bn->n);
        fam_weight[family_of(r, g, b)] += bn->n;
        if (picked.size() >= 5) continue;
        bool near = false;
        for (const auto& c : picked) {
            const int dr = c[0] - r, dg = c[1] - g, db = c[2] - b;
            near = near || dr * dr + dg * dg + db * db < 42 * 42;
        }
        if (!near) picked.push_back({r, g, b});
    }
    for (const auto& c : picked) f.palette.push_back(hex_of(c[0], c[1], c[2]));
    // a family counts when it is a real part of the picture, not a stray pixel
    std::vector<std::pair<long long, std::string>> fams;
    for (const auto& [name, wgt] : fam_weight)
        if (seen && wgt * 100 / seen >= 12) fams.push_back({wgt, name});
    std::sort(fams.rbegin(), fams.rend());
    for (size_t i = 0; i < fams.size() && i < 3; ++i) f.families.push_back(fams[i].second);
}

Facts facts_of(const std::filesystem::path& file, const std::filesystem::path& thumb) {
    static std::mutex mu;
    static std::map<std::string, Facts> cache;
    std::error_code ec;
    const auto sz = std::filesystem::file_size(file, ec);
    const auto tm = std::filesystem::last_write_time(file, ec).time_since_epoch().count();
    /* The casts make `to_string` unambiguous on every libc++ build (Android):
     * `sz` is uintmax_t and `tm` is the file clock's rep, whose typedefs differ
     * between platforms, and libc++ offers a `to_string` overload for each. */
    const std::string key = file.string() + "|" + std::to_string((unsigned long long)sz) + "|" +
                            std::to_string((long long)tm);
    {
        std::lock_guard<std::mutex> lk(mu);
        if (auto it = cache.find(key); it != cache.end()) return it->second;
    }
    Facts f;
    f.bytes = ec ? 0 : sz;
    std::ifstream in(file, std::ios::binary);
    std::vector<unsigned char> bytes((std::istreambuf_iterator<char>(in)), {});
    if (!bytes.empty()) {
        int w = 0, h = 0, ch = 0;
        if (webp_info(bytes, w, h, f.animated)) {
            f.w = w; f.h = h;
        } else if (stbi_info_from_memory(bytes.data(), (int)bytes.size(), &w, &h, &ch)) {
            f.w = w; f.h = h;
        }
        if (bytes.size() > 6 && std::string((const char*)bytes.data(), 3) == "GIF") {
            int frames = 0;
            for (size_t i = 0; i + 2 < bytes.size() && frames < 2; ++i)
                if (bytes[i] == 0x21 && bytes[i + 1] == 0xF9 && bytes[i + 2] == 0x04) ++frames;
            f.animated = frames > 1;
        }
        f.ex = exif::read(bytes);
        // the colours: from the derivative when there is one (a 900px JPEG
        // decodes in a fraction of the time and has the same colours)
        std::vector<unsigned char> small;
        if (!thumb.empty()) {
            std::ifstream ti(thumb, std::ios::binary);
            small.assign(std::istreambuf_iterator<char>(ti), {});
        }
        const std::vector<unsigned char>& src = small.empty() ? bytes : small;
        int pw = 0, ph = 0, pc = 0;
        if (unsigned char* px = stbi_load_from_memory(src.data(), (int)src.size(), &pw, &ph, &pc, 4)) {
            palette_of(px, pw, ph, f);
            stbi_image_free(px);
        }
    }
    std::lock_guard<std::mutex> lk(mu);
    cache[key] = f;
    return f;
}

std::string size_label(std::uintmax_t b) {
    char buf[32];
    if (b >= 1024 * 1024) std::snprintf(buf, sizeof buf, "%.1f MB", b / 1048576.0);
    else std::snprintf(buf, sizeof buf, "%.0f KB", b / 1024.0);
    return buf;
}

std::string month_label(const std::string& iso, std::string_view lang) {
    static const char* en[] = {"January", "February", "March", "April", "May", "June", "July",
                               "August", "September", "October", "November", "December"};
    static const char* es[] = {"enero", "febrero", "marzo", "abril", "mayo", "junio", "julio",
                               "agosto", "septiembre", "octubre", "noviembre", "diciembre"};
    if (iso.size() < 7) return {};
    const int m = std::atoi(iso.substr(5, 2).c_str());
    if (m < 1 || m > 12) return {};
    return std::string(lang == "es" ? es[m - 1] : en[m - 1]) + " " + iso.substr(0, 4);
}

struct Item {
    const maiz::SceneNode* n = nullptr;
    std::string href, thumb, cap, date, album, album_key, tags_attr;
    std::vector<std::string> feat, tag_list;
    Facts f;
};

} // namespace

void gallery(std::ostream& h, const maiz::SceneNode& n, const Ctx& c) {
    const std::string q = field_value(n, "query");
    std::string group = field_value(n, "group");
    std::string views = field_value(n, "views");
    if (views.empty()) views = "justified,feed,grid";
    const bool show_info = field_value(n, "info") != "off";
    const std::string sort = field_value(n, "sort");
    const int limit = hormiga::doc_field_int(n, "limit", 0);
    const std::string cap = c.text(n, "caption");

    /* ── one pass over the wires: what each image is linked to ───────────── */
    std::map<std::string, std::vector<const maiz::SceneNode*>> linked;
    for (const auto& w : c.data.wires) {
        const maiz::SceneNode* a = c.data.find(w.from);
        const maiz::SceneNode* b = c.data.find(w.to);
        if (!a || !b) continue;
        if (a->glyph == "image") linked[a->name].push_back(b);
        if (b->glyph == "image") linked[b->name].push_back(a);
    }

    std::vector<Item> items;
    int off_lang = 0;
    std::vector<std::string> otherlangs;
    for (const auto& dn : c.data.nodes) {
        if (dn.glyph != "image" || !hormiga::query_matches(q, c.data, dn, c.today) || c.hidden(dn.name)) continue;
        if (!lang_matches(dn, c.lang)) {
            ++off_lang;
            for (const auto& l : hormiga::tag_values(dn, "lang")) otherlangs.push_back(l);
            continue;
        }
        Item it;
        it.n = &dn;
        it.href = c.stage(field_value(dn, "path"));
        if (it.href.empty()) continue; // not on this machine: image_grid reports these
        it.thumb = c.thumb(it.href, 900);
        it.f = facts_of(c.site_dir / it.href, it.thumb.empty() ? std::filesystem::path() : c.site_dir / it.thumb);
        it.cap = lang_text(dn, "description", c.lang);
        if (it.cap.empty()) it.cap = lang_text(dn, "alt", c.lang);
        if (it.f.ex.taken.size() >= 10) it.date = it.f.ex.taken.substr(0, 10);
        for (const maiz::SceneNode* o : linked[dn.name]) {
            if (c.hidden(o->name)) continue;
            if (o->glyph == "event" && it.album.empty()) {
                it.album = c.title_of(*o);
                it.album_key = o->name;
                if (it.date.empty()) it.date = hormiga::kinds::grid_date(*o);
            } else if ((o->glyph == "contact" || o->glyph == "organization") &&
                       maiz::node_matches("clearance:public", *o)) {
                // the directory's rule: only someone who consented is named
                it.feat.push_back(hormiga::published::listed_name(*o));
            }
        }
        for (const std::string& t : dn.tags)
            if (!is_system_tag(t)) { it.tag_list.push_back(t); it.tags_attr += t + " "; }
        items.push_back(std::move(it));
    }
    if (sort == "name")
        std::stable_sort(items.begin(), items.end(), [](const Item& a, const Item& b) { return a.n->name < b.n->name; });
    else {
        const bool asc = sort == "oldest";
        std::stable_sort(items.begin(), items.end(), [&](const Item& a, const Item& b) {
            if (a.date.empty() != b.date.empty()) return b.date.empty();
            return asc ? a.date < b.date : b.date < a.date;
        });
    }
    if (limit > 0 && (int)items.size() > limit) items.resize((size_t)limit);
    /* NOT added to `published_images`, on purpose: that set feeds the
     * stale-flier check ("this flier's event was 9 days ago"), and a photo of a
     * past event in a gallery is an archive, not a flier left up too long. */

    /* ── the chips: tags, colours, albums — counted over what is shown ───── */
    std::map<std::string, int> tag_n, fam_n;
    for (const Item& it : items) {
        for (const std::string& t : it.tag_list) ++tag_n[t];
        for (const std::string& f : it.f.families) ++fam_n[f];
    }
    std::vector<std::pair<int, std::string>> top_tags;
    for (const auto& [t, k] : tag_n)
        // a tag every photo carries (usually the one the query asked for) filters nothing
        if ((k >= 2 || items.size() < 8) && (size_t)k < items.size()) top_tags.push_back({k, t});
    std::sort(top_tags.begin(), top_tags.end(), [](const auto& a, const auto& b) {
        return a.first != b.first ? a.first > b.first : a.second < b.second;
    });
    if (top_tags.size() > 14) top_tags.resize(14);
    auto tag_label = [](const std::string& t) {
        const size_t colon = t.find(':');
        return humanize(colon == std::string::npos ? t : t.substr(colon + 1));
    };

    const std::string gid = "gal-" + n.name;
    if (!cap.empty()) h << "<p class=\"meta caption\">" << html_escape(cap) << "</p>\n";
    // the default view is the first one offered
    std::vector<std::string> vlist;
    {
        std::string cur;
        for (char ch : views + ",") {
            if (ch == ',' || ch == ' ') {
                if (cur == "justified" || cur == "feed" || cur == "grid") vlist.push_back(cur);
                cur.clear();
            } else cur += (char)std::tolower((unsigned char)ch);
        }
        if (vlist.empty()) vlist.push_back("justified");
    }
    h << "<div class=\"gx reveal\" id=\"" << html_escape(gid) << "\" data-view=\"" << vlist.front() << "\""
      << (show_info ? "" : " data-noinfo=\"1\"") << " data-l-camera=\"" << html_escape(c.ui("Camera", "Camara"))
      << "\" data-l-taken=\"" << html_escape(c.ui("Taken", "Tomada")) << "\" data-l-album=\""
      << html_escape(c.ui("Album", "Album")) << "\" data-l-with=\"" << html_escape(c.ui("Featuring", "Con"))
      << "\" data-l-colors=\"" << html_escape(c.ui("Colors", "Colores")) << "\" data-l-file=\""
      << html_escape(c.ui("File", "Archivo")) << "\" data-l-open=\"" << html_escape(c.ui("Open original", "Abrir original"))
      << "\" data-l-copy=\"" << html_escape(c.ui("Copy link", "Copiar enlace")) << "\" data-l-copied=\""
      << html_escape(c.ui("Link copied", "Enlace copiado")) << "\" data-l-of=\"" << html_escape(c.ui("of", "de"))
      << "\">\n";
    // the toolbar: views, then the filters
    h << "<div class=\"gx-bar\"><span class=\"gx-count\" data-one=\"" << html_escape(c.ui("photo", "foto"))
      << "\" data-many=\"" << html_escape(c.ui("photos", "fotos")) << "\">" << items.size() << " "
      << html_escape(items.size() == 1 ? c.ui("photo", "foto") : c.ui("photos", "fotos")) << "</span>";
    if (vlist.size() > 1) {
        h << "<span class=\"gx-views\" role=\"group\" aria-label=\"" << html_escape(c.ui("View", "Vista")) << "\">";
        for (const std::string& v : vlist)
            h << "<button type=\"button\" data-v=\"" << v << "\" aria-pressed=\"" << (v == vlist.front() ? "true" : "false")
              << "\">"
              << html_escape(v == "justified" ? c.ui("Rows", "Filas") : v == "feed" ? c.ui("Feed", "Lista") : c.ui("Grid", "Cuadricula"))
              << "</button>";
        h << "</span>";
    }
    h << "<button type=\"button\" class=\"gx-clear\" hidden>" << html_escape(c.ui("Show all", "Ver todo")) << "</button></div>\n";
    if (!fam_n.empty()) {
        h << "<div class=\"gx-chips colors\" aria-label=\"" << html_escape(c.ui("By color", "Por color")) << "\">";
        for (const auto& [f, k] : fam_n)
            h << "<button type=\"button\" class=\"chip sw\" data-k=\"c\" data-val=\"" << f << "\" aria-pressed=\"false\">"
              << "<i class=\"dot f-" << f << "\"></i>" << html_escape(family_label(f, c.lang)) << " <span class=\"n\">"
              << k << "</span></button>";
        h << "</div>\n";
    }
    if (!top_tags.empty()) {
        h << "<div class=\"gx-chips tags\">";
        for (const auto& [k, t] : top_tags)
            h << "<button type=\"button\" class=\"chip\" data-k=\"t\" data-val=\"" << html_escape(t)
              << "\" aria-pressed=\"false\">" << html_escape(tag_label(t)) << " <span class=\"n\">" << k
              << "</span></button>";
        h << "</div>\n";
    }

    /* ── the photos, in albums when asked ────────────────────────────────── */
    struct Section { std::string key, title, sub; std::vector<const Item*> items; };
    std::vector<Section> sections;
    auto section_for = [&](const std::string& key, const std::string& title, const std::string& sub) -> Section& {
        for (Section& s : sections)
            if (s.key == key) return s;
        sections.push_back({key, title, sub, {}});
        return sections.back();
    };
    for (const Item& it : items) {
        if (group == "event") {
            if (it.album_key.empty()) section_for("~", c.ui("More photos", "Mas fotos"), "").items.push_back(&it);
            else section_for(it.album_key, it.album, human_date(it.date, c.lang)).items.push_back(&it);
        } else if (group == "month") {
            const std::string m = it.date.size() >= 7 ? it.date.substr(0, 7) : std::string();
            section_for(m.empty() ? "~" : m, m.empty() ? c.ui("Undated", "Sin fecha") : month_label(it.date, c.lang), "")
                .items.push_back(&it);
        } else {
            section_for("", "", "").items.push_back(&it);
        }
    }
    // the catch-all section goes last, whatever order the photos arrived in
    std::stable_partition(sections.begin(), sections.end(), [](const Section& s) { return s.key != "~"; });

    for (const Section& s : sections) {
        h << "<section class=\"gx-album\"" << (s.key.empty() ? "" : " data-album=\"" + html_escape(s.key) + "\"") << ">";
        if (!s.title.empty()) {
            h << "<header class=\"gx-album-head\"><h3>" << html_escape(s.title) << "</h3>";
            if (!s.sub.empty()) h << "<span class=\"meta\">" << html_escape(s.sub) << "</span>";
            h << "<span class=\"meta n\">" << s.items.size() << "</span></header>";
        }
        h << "<div class=\"gx-grid\">\n";
        for (const Item* ip : s.items) {
            const Item& it = *ip;
            const Facts& f = it.f;
            const double ar = (f.w > 0 && f.h > 0) ? (double)f.w / f.h : 1.0;
            char arb[16];
            std::snprintf(arb, sizeof arb, "%.3f", std::clamp(ar, 0.3, 4.0));
            std::string pal, fams, camera, exposure;
            for (const auto& p : f.palette) pal += (pal.empty() ? "" : ",") + p;
            for (const auto& fm : f.families) fams += (fams.empty() ? "" : " ") + fm;
            camera = f.ex.make + (f.ex.make.empty() || f.ex.model.empty() ? "" : " ") + f.ex.model;
            for (const std::string* part : {&f.ex.lens, &f.ex.focal, &f.ex.fnumber, &f.ex.exposure, &f.ex.iso})
                if (!part->empty()) exposure += (exposure.empty() ? "" : " \xc2\xb7 ") + *part;
            std::string feat;
            for (const auto& p : it.feat) feat += (feat.empty() ? "" : ", ") + p;
            std::string file = (f.w ? std::to_string(f.w) + " \xc3\x97 " + std::to_string(f.h) : std::string());
            if (f.bytes) file += (file.empty() ? "" : " \xc2\xb7 ") + size_label(f.bytes);
            const std::string title = it.cap.empty() ? humanize(it.n->name) : it.cap;
            h << "<figure class=\"gx-item" << (f.animated ? " moving" : "") << "\" id=\"p-" << html_escape(it.n->name)
              << "\" style=\"--ar:" << arb << (f.palette.empty() ? "" : ";--dom:" + f.palette.front()) << "\""
              << " data-name=\"" << html_escape(it.n->name) << "\" data-full=\"" << html_escape(it.href)
              << "\" data-cap=\"" << html_escape(title) << "\" data-tags=\"" << html_escape(it.tags_attr)
              << "\" data-fam=\"" << html_escape(fams) << "\"";
            if (!it.date.empty()) h << " data-date=\"" << html_escape(human_date(it.date, c.lang)) << "\"";
            if (!it.album.empty()) h << " data-album=\"" << html_escape(it.album) << "\"";
            if (!feat.empty()) h << " data-feat=\"" << html_escape(feat) << "\"";
            if (show_info) {
                if (!pal.empty()) h << " data-pal=\"" << html_escape(pal) << "\"";
                if (!camera.empty()) h << " data-cam=\"" << html_escape(camera) << "\"";
                if (!exposure.empty()) h << " data-exp=\"" << html_escape(exposure) << "\"";
                if (!f.ex.taken.empty()) h << " data-taken=\"" << html_escape(f.ex.taken) << "\"";
                if (!file.empty()) h << " data-file=\"" << html_escape(file) << "\"";
            }
            h << "><a class=\"gx-link\" href=\"" << html_escape(it.href) << "\"><img loading=\"lazy\" decoding=\"async\" src=\""
              << html_escape(it.thumb.empty() ? it.href : it.thumb) << "\" alt=\""
              << html_escape(lang_text(*it.n, "alt", c.lang)) << "\"";
            if (f.w && f.h) h << " width=\"" << f.w << "\" height=\"" << f.h << "\"";
            h << ">";
            if (f.animated) h << "<span class=\"gx-badge\">GIF</span>";
            h << "</a><figcaption class=\"gx-cap\"><span class=\"t\">" << html_escape(title) << "</span>";
            if (!it.date.empty() || !it.album.empty())
                h << "<span class=\"meta\">"
                  << html_escape(it.album + (it.album.empty() || it.date.empty() ? "" : " \xc2\xb7 ") +
                                 human_date(it.date, c.lang))
                  << "</span>";
            h << "</figcaption></figure>\n";
        }
        h << "</div></section>\n";
    }
    if (items.empty())
        h << "<p class=\"empty\">" << html_escape(c.ui("No photos here yet.", "Todavia no hay fotos.")) << "</p>\n";
    else
        h << "<p class=\"empty gx-none\" hidden>"
          << html_escape(c.ui("No photos match. ", "Ninguna foto coincide. ")) << "</p>\n";
    if (off_lang > 0)
        h << "<p class=\"meta partial\">"
          << html_escape(lang_shortfall((int)items.size(), (int)items.size() + off_lang, otherlangs, c.lang)) << "</p>\n";
    h << "</div>\n";
}

} // namespace hormiga::web
