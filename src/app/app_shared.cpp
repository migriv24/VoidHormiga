/* app_shared.cpp — the helpers every section leans on, compiled ONCE.
 *
 * Declared in app_internal.hpp; the note there says why they are not inline.
 * Nothing here knows about HormigaApp: these are pure functions over strings,
 * dates, scene nodes and ImGui draw lists, which is what made them safe to
 * share in the first place and is the test for whether anything else belongs.
 */
extern "C" {
#include "voidcore.h"   // the SPEC 6.1 codec, exported in 0.2.7
}
#include <cstdlib>
#include "app/app_internal.hpp"
#include "gis/marker.hpp" // the marker outlines, one geometry for every surface
#include "domain/shape_geom.hpp" // a map shape's kind, style and ring (2026-11-14)
#include "domain/label_fit.hpp"  // a label that does not fit turns (2026-12-24)

#include "json.hpp" // unjson_str decodes a setjson-escaped field
#include "domain/clock.hpp" // parse_clock — ONE time parser, grid and .ics alike

std::string json_str(const std::string& s) {
    std::string out = "\"";
    for (char c : s) {
        if (c == '"' || c == '\\') out += '\\';
        out += c;
    }
    return out + "\"";
}

std::string json_arg(const std::string& json) {
    // TRAILING BACKSLASHES GO OUTSIDE THE QUOTES. Void Core SPEC §6.1, added
    // 2026-08-17 after they found the third spelling of a bug we had already
    // hit twice. A value ENDING in a backslash puts it immediately before the
    // closing quote, where the tokenizer reads the pair as an escaped
    // apostrophe: the argument never closes, it swallows the rest of the line,
    // and dispatch still returns ok:true. Pinned upstream in
    // VoidCore/conformance/cases/12-arg-quoting.vs, where the naive spelling
    // demonstrably turns the value `C:\` into `C:'`.
    //
    // Outside the quotes a backslash is literal and, being neither whitespace
    // nor a quote, still belongs to the same token — so the run is emitted bare.
    //
    // Everything else passes through untouched: inside single quotes the ONLY
    // escape args.c honours is a backslash before an apostrophe, so escaping a
    // backslash would itself be a bug. Emitting the backslash AND a closing
    // quote is what truncated an Allomone comment saying "don't" in August.
    //
    // NOT using maiz::arg() yet: Void Maiz shipped it 2026-08-18 with the naive
    // spelling, one day after Void Core documented the trap. Reported; adopt
    // theirs once it carries this fix.
    size_t end = json.size();
    while (end > 0 && json[end - 1] == '\\') --end; // the trailing run
    std::string out = "'";
    for (size_t i = 0; i < end; ++i) {
        if (json[i] == '\'') out += '\\';
        out += json[i];
    }
    out += '\'';
    out.append(json, end, std::string::npos); // the run, bare and literal
    return out;
}

std::string unjson_str(const std::string& raw) {
    if (raw.empty() || raw.find('\\') == std::string::npos) return raw;
    try {
        return nlohmann::json::parse("\"" + raw + "\"").get<std::string>();
    } catch (...) {
        return raw;
    }
}

bool slider_field(const char* label, float stored, float mn, float mx,
                         const char* fmt, float* out) {
    ImGui::PushID(label);
    ImGuiID vkey = ImGui::GetID("##drag"), akey = ImGui::GetID("##editing");
    ImGui::PopID();
    ImGuiStorage* st = ImGui::GetStateStorage();
    float v = st->GetBool(akey, false) ? st->GetFloat(vkey, stored) : stored;
    ImGui::SliderFloat(label, &v, mn, mx, fmt);
    st->SetFloat(vkey, v);
    st->SetBool(akey, ImGui::IsItemActive());
    *out = v;
    return ImGui::IsItemDeactivatedAfterEdit();
}

bool color_wheel(const char* id, unsigned stored, unsigned& out) {
    ImGui::PushID(id);
    ImGuiStorage* st = ImGui::GetStateStorage();
    const ImGuiID ckey = ImGui::GetID("##col"), akey = ImGui::GetID("##editing");
    const bool editing = st->GetBool(akey, false);
    const unsigned shown = editing ? (unsigned)st->GetInt(ckey, (int)stored) : stored;
    ImVec4 f = ImGui::ColorConvertU32ToFloat4(shown);
    float rgb[3] = {f.x, f.y, f.z};
    ImGui::SetNextItemWidth(ImGui::GetFontSize() * 11.0f);
    const bool changed = ImGui::ColorPicker3("##wheel", rgb,
                                             ImGuiColorEditFlags_PickerHueWheel | ImGuiColorEditFlags_NoSidePreview |
                                                 ImGuiColorEditFlags_DisplayHex | ImGuiColorEditFlags_NoAlpha);
    const unsigned now = ImGui::ColorConvertFloat4ToU32(ImVec4(rgb[0], rgb[1], rgb[2], 1.0f));
    if (changed) {
        st->SetInt(ckey, (int)now);
        st->SetBool(akey, true);
    }
    bool commit = false;
    // a drag commits on release; typing in the hex box commits on the edit itself
    if (st->GetBool(akey, false) && !ImGui::IsMouseDown(ImGuiMouseButton_Left) && !ImGui::IsAnyItemActive()) {
        st->SetBool(akey, false);
        out = (unsigned)st->GetInt(ckey, (int)now);
        commit = out != stored;
    }
    ImGui::PopID();
    return commit;
}

static std::vector<std::pair<std::size_t, std::size_t>> ring_spans(const maiz::SceneNode& n,
                                                                    const std::vector<ImVec2>& ring);

void draw_shape_label(ImDrawList* dl, const maiz::SceneNode& n, ImVec2 mn, ImVec2 mx, unsigned line, float px,
                      float pad, const std::vector<ImVec2>* ring) {
    const std::string text = hormiga::temper::field_value(n, "label");
    if (text.empty()) return;
    float scale = 1.0f;
    if (const std::string s = hormiga::temper::field_value(n, "label_size"); !s.empty())
        scale = std::clamp((float)std::atof(s.c_str()), 0.5f, 4.0f);
    unsigned col = line; // a chosen colour is opaque, whatever the outline's alpha
    if (color_value(hormiga::temper::field_value(n, "label_color"), col)) col |= 0xFF000000;
    const bool bold = hormiga::temper::field_value(n, "label_bold") == "1";
    const bool italic = hormiga::temper::field_value(n, "label_italic") == "1";
    std::string pos = hormiga::temper::field_value(n, "label_pos");
    if (pos.empty()) { // inside the curve; a polygon's box corner is usually outside it
        const std::string k = hormiga::temper::field_value(n, "kind");
        pos = k == "ellipse" ? "tc" : k == "polygon" ? "c" : "tl";
    }
    ImFont* f = ImGui::GetFont();
    const float size = px * scale;
    const ImVec2 ts = f->CalcTextSizeA(size, FLT_MAX, 0, text.c_str());
    const char row = pos[0], colm = pos.size() > 1 ? pos[1] : 'c'; // "c" alone is the centre
    float x = colm == 'l' ? mn.x + pad : colm == 'r' ? mx.x - pad - ts.x : (mn.x + mx.x - ts.x) * 0.5f;
    float y = row == 't' ? mn.y + pad * 0.75f : row == 'b' ? mx.y - pad * 0.75f - ts.y : (mn.y + mx.y - ts.y) * 0.5f;
    if (pos == "c") x = (mn.x + mx.x - ts.x) * 0.5f;
    /* A LABEL THAT DOES NOT FIT TURNS (2026-12-24, domain/label_fit.hpp; gis/
     * drafting.md §3): horizontal whenever it fits, as before; else along the
     * shape's long side, centred, reading bottom to top on a tall room. */
    hormiga::labelfit::Fit turn;
    if (ring && ring->size() >= 2) {
        std::vector<hormiga::labelfit::P> outline;
        const auto spans = ring_spans(n, *ring);
        for (std::size_t i = spans[0].first; i < spans[0].first + spans[0].second; ++i)
            outline.push_back({(*ring)[i].x, (*ring)[i].y});
        turn = hormiga::labelfit::fit(outline, ts.x, ts.y, pad, mn.x, mn.y, mx.x, mx.y,
                                      hormiga::temper::field_value(n, "label_orient"));
        if (turn.turned) x = (float)turn.cx - ts.x * 0.5f, y = (float)turn.cy - ts.y * 0.5f;
    }
    /* A turned label is laid out flat and then turned, and ImGui drops the glyphs
     * outside the clip rectangle as it lays them out: so the rectangle holds the
     * flat text too. Turned, it runs along the box's long side, which the same
     * rectangle still clips at the box's ends. */
    ImVec2 c0(mn.x + 1, mn.y + 1), c1(mx.x - 1, mx.y - 1);
    if (turn.turned)
        c0 = ImVec2(std::min(c0.x, x), std::min(c0.y, y)), c1 = ImVec2(std::max(c1.x, x + ts.x), std::max(c1.y, y + ts.y));
    dl->PushClipRect(c0, c1, true);
    const int v0 = dl->VtxBuffer.Size;
    dl->AddText(f, size, ImVec2(x, y), col, text.c_str());
    if (bold) dl->AddText(f, size, ImVec2(x + std::max(1.0f, size / 16.0f), y), col, text.c_str());
    if (italic) { // shear what was just drawn about its baseline: ImGui has no italic face
        const float base = y + size * 0.8f;
        for (int i = v0; i < dl->VtxBuffer.Size; ++i) dl->VtxBuffer[i].pos.x += (base - dl->VtxBuffer[i].pos.y) * 0.2f;
    }
    if (turn.turned) { // turn what was just drawn about its centre
        const float c = (float)std::cos(turn.angle), sn = (float)std::sin(turn.angle);
        const ImVec2 o((float)turn.cx, (float)turn.cy);
        for (int i = v0; i < dl->VtxBuffer.Size; ++i) {
            const ImVec2 d(dl->VtxBuffer[i].pos.x - o.x, dl->VtxBuffer[i].pos.y - o.y);
            dl->VtxBuffer[i].pos = ImVec2(o.x + d.x * c - d.y * sn, o.y + d.x * sn + d.y * c);
        }
    }
    dl->PopClipRect();
}

std::vector<ImVec2> shape_screen_ring(const maiz::SceneNode& n, ImVec2 mn, ImVec2 mx,
                                      const std::function<ImVec2(double, double)>& to_screen) {
    std::vector<ImVec2> out;
    const std::string kind = hormiga::shape::kind_of(n);
    if (kind == "polygon" || kind == "path") {
        if (const auto g = hormiga::shape::geometry(n)) { // parsed once per change (shape_geom.hpp)
            out.reserve(g->all.size()); // every ring, end to end; the main one first
            for (const auto& p : g->all) out.push_back(to_screen(p.y, p.x));
            return out;
        }
    }
    const auto r = kind == "ellipse" ? hormiga::gis::ellipse_ring({mn.x, mn.y}, {mx.x, mx.y}, 72)
                                     : hormiga::gis::rect_ring({mn.x, mn.y}, {mx.x, mx.y});
    out.reserve(r.size());
    for (const auto& p : r) out.push_back(ImVec2((float)p.x, (float)p.y));
    return out;
}

/* Where each ring is in a screen ring: a polygon's stored rings end to end
 * when the ring is its stored vertices, else one ring (one being reshaped). */
static std::vector<std::pair<std::size_t, std::size_t>> ring_spans(const maiz::SceneNode& n,
                                                                    const std::vector<ImVec2>& ring) {
    const auto g = hormiga::shape::geometry(n);
    if (!g || ring.size() != g->all.size() || g->starts.size() < 2) return {{0, ring.size()}};
    std::vector<std::pair<std::size_t, std::size_t>> out;
    for (std::size_t i = 0; i + 1 < g->starts.size(); ++i) out.push_back({g->starts[i], g->starts[i + 1] - g->starts[i]});
    return out;
}

void shape_label_box(const maiz::SceneNode& n, const std::vector<ImVec2>& ring, ImVec2& mn, ImVec2& mx) {
    const auto spans = ring_spans(n, ring);
    if (spans.size() < 2 || spans[0].second == 0) return;
    mn = mx = ring[spans[0].first];
    for (std::size_t i = spans[0].first; i < spans[0].first + spans[0].second; ++i)
        mn = ImVec2(std::min(mn.x, ring[i].x), std::min(mn.y, ring[i].y)),
        mx = ImVec2(std::max(mx.x, ring[i].x), std::max(mx.y, ring[i].y));
}

bool shape_off_view(const ImDrawList* dl, ImVec2 mn, ImVec2 mx) {
    const ImVec2 c0 = dl->GetClipRectMin(), c1 = dl->GetClipRectMax();
    const float pad = 8.0f; // an outline's width, a label's edge
    return mx.x < c0.x - pad || mn.x > c1.x + pad || mx.y < c0.y - pad || mn.y > c1.y + pad;
}

/* ImGui fills a concave polygon by ear clipping, which expects the ring CLOCKWISE
 * on screen and turns it round only when it finds no ear at all; a ring the
 * other way, drawn as clicked or imported, filled its notches (found on an
 * imported boundary, 2026-11-17). Its signed area on screen says which way it runs. */
static bool clockwise_on_screen(const std::vector<ImVec2>& r) {
    double s = 0;
    for (std::size_t i = 0, j = r.size() - 1; i < r.size(); j = i++) s += (double)r[j].x * r[i].y - (double)r[i].x * r[j].y;
    return s >= 0;
}

void draw_map_shape(ImDrawList* dl, const maiz::SceneNode& n, const std::vector<ImVec2>& ring, ImVec2 mn, ImVec2 mx,
                    unsigned fill, unsigned line, float width, float dp) {
    const std::string kind = hormiga::shape::kind_of(n);
    const bool poly = kind == "polygon" && ring.size() >= 3 && hormiga::shape::geometry(n) != nullptr;
    if (hormiga::shape::is_line(n) && ring.size() >= 2) { // a PATH: an open line, dashed when its style says so
        if (!hormiga::shape::is_perimeter(n)) {
            dl->AddPolyline(ring.data(), (int)ring.size(), line, 0, width + 1.0f);
            return;
        }
        std::vector<hormiga::gis::XY> r;
        for (const auto& p : ring) r.push_back({p.x, p.y});
        for (const auto& [a, b] : hormiga::gis::dashes(r, false, 9.0 * dp, 6.0 * dp))
            dl->AddLine(ImVec2((float)a.x, (float)a.y), ImVec2((float)b.x, (float)b.y), line, width + 1.0f);
        return;
    }
    const auto spans = ring_spans(n, ring);
    if (hormiga::shape::is_perimeter(n)) { // an outline only, dashed: what is inside stays in reach
        for (const auto& [s0, sn] : spans) {
            std::vector<hormiga::gis::XY> r;
            r.reserve(sn);
            for (std::size_t i = s0; i < s0 + sn; ++i) r.push_back({ring[i].x, ring[i].y});
            for (const auto& [a, b] : hormiga::gis::dashes(r, true, 9.0 * dp, 6.0 * dp))
                dl->AddLine(ImVec2((float)a.x, (float)a.y), ImVec2((float)b.x, (float)b.y), line, width);
        }
        return;
    }
    if (poly) {
        const auto g = hormiga::shape::geometry(n);
        if (g && ring.size() == g->all.size() && !g->triangles().empty()) {
            // its stored vertices: the triangles cut once, mapped to the screen
            const auto& tri = g->triangles();
            const ImVec2 uv = ImGui::GetFontTexUvWhitePixel();
            dl->PrimReserve((int)tri.size(), (int)ring.size());
            const unsigned base = dl->_VtxCurrentIdx;
            for (const auto& p : ring) dl->PrimWriteVtx(p, uv, fill);
            for (const unsigned i : tri) dl->PrimWriteIdx((ImDrawIdx)(base + i));
        } else if (clockwise_on_screen(ring)) { // being reshaped: cut this frame
            dl->AddConcavePolyFilled(ring.data(), (int)ring.size(), fill);
        } else {
            const std::vector<ImVec2> cw(ring.rbegin(), ring.rend());
            dl->AddConcavePolyFilled(cw.data(), (int)cw.size(), fill);
        }
        // each ring's outline at the screen's resolution: a vertex within a pixel of the last adds nothing
        std::vector<ImVec2> thin;
        for (const auto& [s0, sn] : spans) {
            thin.clear();
            for (std::size_t i = s0; i < s0 + sn; ++i)
                if (thin.empty() || std::fabs(ring[i].x - thin.back().x) + std::fabs(ring[i].y - thin.back().y) >= 1.0f)
                    thin.push_back(ring[i]);
            if (thin.size() < 3) continue; // a ring smaller than a pixel or so: its fill says it
            dl->AddPolyline(thin.data(), (int)thin.size(), line, ImDrawFlags_Closed, width);
        }
    } else if (kind == "ellipse") {
        const ImVec2 c((mn.x + mx.x) * 0.5f, (mn.y + mx.y) * 0.5f), r((mx.x - mn.x) * 0.5f, (mx.y - mn.y) * 0.5f);
        dl->AddEllipseFilled(c, r, fill);
        dl->AddEllipse(c, r, line, 0, 0, width);
    } else {
        dl->AddRectFilled(mn, mx, fill, 4.0f * dp);
        dl->AddRect(mn, mx, line, 4.0f * dp, 0, width);
    }
}

bool map_shape_hit(const maiz::SceneNode& n, const std::vector<ImVec2>& ring, ImVec2 mn, ImVec2 mx, ImVec2 p,
                   float tol) {
    if (p.x < mn.x - tol || p.x > mx.x + tol || p.y < mn.y - tol || p.y > mx.y + tol) return false;
    std::vector<hormiga::gis::XY> r;
    r.reserve(ring.size());
    for (const auto& q : ring) r.push_back({q.x, q.y});
    if (hormiga::shape::is_line(n)) { // a path is hit along its line, never "inside"
        for (size_t i = 0; i + 1 < r.size(); ++i)
            if (hormiga::gis::seg_dist({p.x, p.y}, r[i], r[i + 1]) <= tol) return true;
        return false;
    }
    bool in = false; // every ring, by the even-odd rule; a perimeter, near any of them
    for (const auto& [s0, sn] : ring_spans(n, ring)) {
        const std::vector<hormiga::gis::XY> one(r.begin() + (long)s0, r.begin() + (long)(s0 + sn));
        if (hormiga::shape::is_perimeter(n)) {
            if (hormiga::gis::ring_edge_dist(one, {p.x, p.y}) <= tol) return true;
        } else {
            in ^= hormiga::gis::ring_contains(one, {p.x, p.y});
        }
    }
    return in;
}

std::string tag_value(const maiz::SceneNode& n, const char* ns) {
    std::string prefix = std::string(ns) + ":";
    for (const auto& t : n.tags)
        if (t.rfind(prefix, 0) == 0) return t.substr(prefix.size());
    return {};
}

MShape shape_from(const std::string& s) {
    if (s == "pin") return MShape::Pin;
    if (s == "square") return MShape::Square;
    if (s == "diamond") return MShape::Diamond;
    if (s == "balloon") return MShape::Balloon;
    return MShape::Circle;
}

/* ── KINDS' ICONS AND COLOURS (2026-10-06, domain/kinds.hpp) ───────────────
 * A kind names its icon; this is the vocabulary, broad enough for the kinds
 * the author listed (stores, homes, campaigns) and short enough to pick from. */
const std::vector<std::string>& kind_icon_names() {
    static const std::vector<std::string> names = {
        "user", "users", "building", "store", "calendar", "warning", "briefcase", "book", "image", "note",
        "basket", "cart", "receipt", "coins", "truck", "box", "tag", "fish", "bowl", "utensils", "leaf",
        "house", "door", "lightbulb", "plug", "bolt", "thermometer", "camera", "video", "lock", "key",
        "wrench", "clock", "cat", "paw", "dragon", "skull", "crown", "wizard", "wand", "dice", "scroll",
        "shield", "fire", "map", "flag", "star", "heart", "gift"};
    return names;
}
const char* kind_icon_named(const std::string& name) {
    struct Row { const char* name; const char* icon; };
    static const Row kRows[] = {
        {"user", ICON_FA_USER}, {"users", ICON_FA_USERS}, {"building", ICON_FA_BUILDING}, {"store", ICON_FA_STORE},
        {"calendar", ICON_FA_CALENDAR}, {"warning", ICON_FA_TRIANGLE_EXCLAMATION}, {"briefcase", ICON_FA_BRIEFCASE},
        {"book", ICON_FA_BOOK_OPEN}, {"image", ICON_FA_IMAGE}, {"note", ICON_FA_NOTE_STICKY},
        {"basket", ICON_FA_BASKET_SHOPPING}, {"cart", ICON_FA_CART_SHOPPING}, {"receipt", ICON_FA_RECEIPT},
        {"coins", ICON_FA_COINS}, {"truck", ICON_FA_TRUCK}, {"box", ICON_FA_BOX}, {"tag", ICON_FA_TAG},
        {"fish", ICON_FA_FISH}, {"bowl", ICON_FA_BOWL_FOOD}, {"utensils", ICON_FA_UTENSILS}, {"leaf", ICON_FA_LEAF},
        {"house", ICON_FA_HOUSE}, {"door", ICON_FA_DOOR_OPEN}, {"lightbulb", ICON_FA_LIGHTBULB},
        {"plug", ICON_FA_PLUG}, {"bolt", ICON_FA_BOLT}, {"thermometer", ICON_FA_TEMPERATURE_HALF},
        {"camera", ICON_FA_CAMERA}, {"video", ICON_FA_VIDEO}, {"lock", ICON_FA_LOCK}, {"key", ICON_FA_KEY},
        {"wrench", ICON_FA_WRENCH}, {"clock", ICON_FA_CLOCK}, {"cat", ICON_FA_CAT}, {"paw", ICON_FA_PAW},
        {"dragon", ICON_FA_DRAGON}, {"skull", ICON_FA_SKULL}, {"crown", ICON_FA_CROWN},
        {"wizard", ICON_FA_HAT_WIZARD}, {"wand", ICON_FA_WAND_MAGIC_SPARKLES}, {"dice", ICON_FA_DICE_D20},
        {"scroll", ICON_FA_SCROLL}, {"shield", ICON_FA_SHIELD_HALVED}, {"fire", ICON_FA_FIRE}, {"map", ICON_FA_MAP},
        {"flag", ICON_FA_FLAG}, {"star", ICON_FA_STAR}, {"heart", ICON_FA_HEART}, {"gift", ICON_FA_GIFT},
    };
    for (const Row& r : kRows)
        if (name == r.name) return r.icon;
    return ICON_FA_TAG;
}
unsigned kind_colour_u32(const std::string& hex, unsigned fallback) {
    if (hex.size() != 7 || hex[0] != '#') return fallback;
    unsigned v = 0;
    for (size_t i = 1; i < 7; ++i) {
        const char c = hex[i];
        v <<= 4;
        if (c >= '0' && c <= '9') v |= (unsigned)(c - '0');
        else if (c >= 'a' && c <= 'f') v |= (unsigned)(c - 'a' + 10);
        else if (c >= 'A' && c <= 'F') v |= (unsigned)(c - 'A' + 10);
        else return fallback;
    }
    return IM_COL32((v >> 16) & 0xFF, (v >> 8) & 0xFF, v & 0xFF, 255);
}

unsigned glyph_marker_colour(const std::string& glyph) {
    // a kind the database made, or recoloured, is drawn in its own colour
    if (const auto* k = hormiga::kinds::current().find(glyph); k && (!k->builtin || k->defined))
        return kind_colour_u32(k->color, IM_COL32(179, 89, 46, 255));
    if (glyph == "incident") return IM_COL32(200, 50, 50, 255);
    if (glyph == "organization") return IM_COL32(138, 109, 59, 255);
    if (glyph == "event") return IM_COL32(63, 111, 174, 255);
    if (glyph == "note") return IM_COL32(214, 158, 46, 255);
    return IM_COL32(179, 89, 46, 255);
}
const char* glyph_marker_shape(const std::string& glyph) { return glyph == "note" ? "balloon" : ""; }
void draw_plan_grid(ImDrawList* dl, ImVec2 p0, ImVec2 p1, const hormiga::canvas::Canvas& cv, ImVec2 origin,
                    float px_m) {
    dl->AddRectFilled(p0, p1, IM_COL32(214, 216, 220, 255)); // beyond the walls
    const ImVec2 a = origin, b(origin.x + (float)cv.w * px_m, origin.y + (float)cv.h * px_m);
    dl->AddRectFilled(a, b, IM_COL32(250, 250, 247, 255));
    const double g = cv.grid > 0 ? cv.grid : 1.0;
    if (g * px_m >= 5.0f) { // a grid finer than 5 px is noise
        const int nx = (int)(cv.w / g), ny = (int)(cv.h / g);
        for (int i = 1; i < nx + (cv.w / g > nx ? 1 : 0); ++i) {
            const float x = a.x + (float)(i * g) * px_m;
            if (x < p0.x || x > p1.x) continue;
            dl->AddLine(ImVec2(x, std::max(a.y, p0.y)), ImVec2(x, std::min(b.y, p1.y)),
                        i % 5 ? IM_COL32(226, 228, 232, 255) : IM_COL32(200, 204, 212, 255), i % 5 ? 1.0f : 1.4f);
        }
        for (int j = 1; j < ny + (cv.h / g > ny ? 1 : 0); ++j) {
            const float y = a.y + (float)(j * g) * px_m;
            if (y < p0.y || y > p1.y) continue;
            dl->AddLine(ImVec2(std::max(a.x, p0.x), y), ImVec2(std::min(b.x, p1.x), y),
                        j % 5 ? IM_COL32(226, 228, 232, 255) : IM_COL32(200, 204, 212, 255), j % 5 ? 1.0f : 1.4f);
        }
    }
    dl->AddRect(a, b, IM_COL32(90, 96, 110, 255), 0, 0, 2.0f);
    char note[96];
    std::snprintf(note, sizeof note, "%s  %g x %g %s   grid %g %s", cv.title.c_str(), cv.w, cv.h, cv.unit.c_str(), g,
                  cv.unit.c_str());
    dl->AddText(ImVec2(p0.x + 8, p1.y - ImGui::GetFontSize() - 6), IM_COL32(90, 96, 110, 230), note);
}

const char* glyph_marker_icon(const std::string& glyph) {
    if (const auto* k = hormiga::kinds::current().find(glyph); k && !k->builtin) return kind_icon_named(k->icon);
    return glyph == "note" ? ICON_FA_NOTE_STICKY : nullptr;
}

std::string marker_caption(const maiz::SceneNode& n) {
    if (n.glyph != "note") return rune_title(n);
    if (std::string named = hormiga::temper::field_value(n, "title"); !named.empty()) return named;
    std::string t = hormiga::temper::field_value(n, "text");
    const auto nl = t.find_first_of("\r\n");
    if (nl != std::string::npos) t.resize(nl);
    while (!t.empty() && t.back() == ' ') t.pop_back();
    // a markdown heading reads as its words (`# Monday` is "Monday")
    std::size_t lead = 0;
    while (lead < t.size() && t[lead] == '#') ++lead;
    if (lead && lead < t.size() && t[lead] == ' ') t.erase(0, lead + 1);
    if (t.size() > 32) { // cut on a character boundary, not inside one
        size_t k = 31;
        while (k > 0 && ((unsigned char)t[k] & 0xC0) == 0x80) --k;
        t = t.substr(0, k) + "...";
    }
    return t.empty() ? std::string("Note") : t;
}

/* The ImGui half of gis/marker.hpp: fill the outline, ring it, and give a form
 * that stands on a tip a shadow where it touches the ground, which is most of
 * what makes a pin look like it is standing on the map rather than printed on
 * it. A pin with no icon gets the white dot in its head that every map's pin
 * has (the caller draws an icon over it when there is one). */
ImVec2 draw_marker_shape(ImDrawList* dl, ImVec2 s, float r, ImU32 col,
                                ImU32 ring, MShape sh) {
    using hormiga::gis::MarkerForm;
    const MarkerForm f = sh == MShape::Pin       ? MarkerForm::Pin
                         : sh == MShape::Square  ? MarkerForm::Square
                         : sh == MShape::Diamond ? MarkerForm::Diamond
                         : sh == MShape::Balloon ? MarkerForm::Balloon
                                                 : MarkerForm::Circle;
    /* One outline per form and size, not per marker per frame (2026-10-15):
     * the sizes a map uses are a handful, and the outline is all trigonometry. */
    static std::unordered_map<unsigned long long, hormiga::gis::MarkerOutline> outlines;
    const unsigned long long key = (unsigned long long)f << 32 | (unsigned)std::lround(r * 64.0f);
    auto oi = outlines.find(key);
    if (oi == outlines.end()) {
        if (outlines.size() > 256) outlines.clear(); // a weight per rune could make many sizes
        oi = outlines.emplace(key, hormiga::gis::marker_outline(f, r, r > 12 ? 2 : 1)).first;
    }
    const hormiga::gis::MarkerOutline& o = oi->second;
    static thread_local std::vector<ImVec2> pts;
    pts.clear();
    for (const auto& p : o.pts) pts.push_back(ImVec2(s.x + p.x, s.y + p.y));
    if (hormiga::gis::marker_on_tip(f)) // the shadow: a flat ellipse at the tip
        dl->AddEllipseFilled(ImVec2(s.x, s.y), ImVec2(r * 0.55f, r * 0.2f), IM_COL32(0, 0, 0, 60));
    else
        dl->AddCircleFilled(ImVec2(s.x + r * 0.08f, s.y + r * 0.14f), r * 1.04f, IM_COL32(0, 0, 0, 40));
    if (o.convex) dl->AddConvexPolyFilled(pts.data(), (int)pts.size(), col);
    else dl->AddConcavePolyFilled(pts.data(), (int)pts.size(), col);
    dl->AddPolyline(pts.data(), (int)pts.size(), ring, ImDrawFlags_Closed, std::max(1.5f, r * 0.16f));
    return ImVec2(s.x + o.face.x, s.y + o.face.y);
}

bool cal_leap(int y) { return (y % 4 == 0 && y % 100 != 0) || y % 400 == 0; }

int cal_dim(int y, int m) { // days in month
    static const int d[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    return (m == 2 && cal_leap(y)) ? 29 : d[m - 1];
}

int cal_dow(int y, int m, int d) { // Zeller; 0 = Sunday
    if (m < 3) { m += 12; --y; }
    int k = y % 100, j = y / 100;
    int h = (d + 13 * (m + 1) / 5 + k + k / 4 + j / 4 + 5 * j) % 7; // 0=Sat
    return (h + 6) % 7;
}

std::string clock_label(const std::string& hhmm, bool h24) {
    int h = 0, m = 0;
    if (std::sscanf(hhmm.c_str(), "%d:%d", &h, &m) != 2 || h < 0 || h > 23 || m < 0 || m > 59) return hhmm;
    char b[16];
    if (h24) std::snprintf(b, sizeof b, "%02d:%02d", h, m);
    else if (m) std::snprintf(b, sizeof b, "%d:%02d %s", h % 12 ? h % 12 : 12, m, h < 12 ? "AM" : "PM");
    else std::snprintf(b, sizeof b, "%d %s", h % 12 ? h % 12 : 12, h < 12 ? "AM" : "PM");
    return b;
}

void cal_today(int& y, int& m, int& d) {
    std::time_t t = std::time(nullptr);
    std::tm* lt = std::localtime(&t);
    y = lt->tm_year + 1900; m = lt->tm_mon + 1; d = lt->tm_mday;
}

void cal_add_days(int& y, int& m, int& d, int delta) {
    for (; delta > 0; --delta) {
        if (d < cal_dim(y, m)) ++d;
        else { d = 1; if (++m > 12) { m = 1; ++y; } }
    }
    for (; delta < 0; ++delta) {
        if (d > 1) --d;
        else { if (--m < 1) { m = 12; --y; } d = cal_dim(y, m); }
    }
}

/* A stored time as hours; <0 = "no time here", which means ALL-DAY and is not
 * an error.
 *
 * ── WHY THIS DELEGATES (2026-09-10) ─────────────────────────────────────────
 *
 * This was `sscanf("%d:%d")`, and the renderers have used `parse_clock` since
 * 2026-08-19 — so the calendar GRID and the `.ics` EXPORT had two different
 * ideas of what time an event was, which is the same class of bug the OKF calls
 * "the absence of a second styling system" a feature for avoiding.
 *
 * The divergence was not academic. `render/text.hpp` says it out loud: *"Every
 * time in a real community database is 12-hour with a meridiem, because that is
 * what a flier prints."* Against that input, the old parser here:
 *
 *   "3:00 PM"  → sscanf reads 3 and 0, discards the meridiem → drawn at 03:00.
 *                A three-in-the-afternoon meeting rendered at three in the
 *                morning, silently, in week and 3-day view.
 *   "9 AM"     → no colon, sscanf fails → treated as ALL-DAY, so a timed event
 *                vanished off the time grid into the chip lane.
 *   "noon"     → same: invisible on the grid.
 *
 * The export got all three right and the screen got all three wrong, which is
 * the worst arrangement available: what you check is correct and what you look
 * at is not. One parser, both surfaces. */
float cal_parse_hhmm(const std::string& s) {
    int h = 0, mi = 0;
    if (!parse_clock(s, h, mi)) return -1.0f;
    return h + mi / 60.0f;
}

std::string cal_fmt_hhmm(float t) { // hours → "HH:MM", clamped
    t = std::clamp(t, 0.0f, 23.99f);
    int h = (int)t, mi = (int)std::lround((t - h) * 60.0f);
    if (mi == 60) { mi = 0; ++h; }
    char b[8];
    std::snprintf(b, sizeof b, "%02d:%02d", h, mi);
    return b;
}

bool parse_two(const std::string& data, float& a, float& b) {
    std::string s = data;
    if (s.size() >= 2 && s.front() == '"' && s.back() == '"')
        s = s.substr(1, s.size() - 2);
    return std::sscanf(s.c_str(), "%f %f", &a, &b) == 2;
}

/* A field's value, DECODED (2026-08-20).
 *
 * `value_json` is the JSON *encoding* of the value, so this stripped the
 * surrounding quotes and stopped — leaving every escape sequence as its literal
 * characters. A real `U+000A` in a job description therefore reached the public
 * page as the two characters `\` and `n`, and the site printed them: 32 in one
 * card on a live page. Every multi-line field on every surface had it — `bio`,
 * `summary_en`, `description`, `narrative.text_en`.
 *
 * The decoder existed the whole time. `unjson_str` sits twenty lines above and
 * was applied BY HAND at five call sites — an Allomone script body, a query, a
 * note's text — which is why the bug was invisible in the places anyone looked
 * and live everywhere else. A correction applied per-caller is a correction
 * that is missing from every caller nobody thought of.
 *
 * So it belongs in the primitive, and there is now exactly one primitive: the
 * duplicate in `temper.hpp` delegates here. Two copies of this function is what
 * let the two drift, and the hand-applied wrappers are removed — double
 * decoding is not harmless, because a decoded value holding a real backslash (a
 * Windows path) would be re-parsed and corrupted. */
std::string field_value(const maiz::SceneNode& n, std::string_view key) {
    return hormiga::field_value(n, key); // scene_value.hpp — the one reader
}

std::string subtitle(const maiz::SceneNode& n) {
    for (const auto& f : n.fields) {
        std::string v = field_value(n, f.key);
        if (v.empty()) continue;
        if (v.size() > 34) v = v.substr(0, 31) + "...";
        return v;
    }
    return {};
}

/* ── WE NO LONGER IMPLEMENT §6.1. WE CALL IT. (2026-08-21 -> 2026-08-25) ─────
 *
 * This function was hand-rolled twice. The first version toggled on `"` and
 * knew nothing else — no single quotes, no escapes, empty arguments dropped —
 * so a command typed into our command bar tokenized differently from the same
 * command dispatched to Core. The second was a careful reimplementation of
 * SPEC §6.1, rule for rule, written on 2026-08-21.
 *
 * The second one was also a mistake, and Void Core said so better than we
 * could:
 *
 *   > Five implementations of that section have been wrong, and the fifth was
 *   > the reference core that the other four were copying from. Documentation
 *   > did not stop the fourth instance, and it did not stop us. Code is the
 *   > only form of a rule that cannot be misread.
 *
 * Core 0.2.7 exports the codec. A careful reimplementation is still a
 * reimplementation — it is correct on the day it is written and drifts the day
 * the spec moves, which it just did (rule 5 changed: an unterminated quote is
 * now an ERROR rather than running to end of input). Ours would have kept the
 * old behaviour and been quietly wrong again.
 *
 * So this is now a thin adapter over `vc_argv_split_json`, and the only thing
 * it decides is what a HOST does with a refusal.
 *
 * ── WHAT WE DO WITH AN UNTERMINATED QUOTE ────────────────────────────────────
 *
 * Core returns `ok:false`. This returns an empty vector, and every caller
 * already treats "no tokens" as "not my verb / nothing to do" — so a malformed
 * line reaches the dispatcher instead, which refuses it with Core's own
 * message. That is deliberate: the error a person should see is the one from
 * the layer that owns the rule, not a paraphrase from us. */
std::vector<std::string> tokenize(const std::string& s) {
    std::vector<std::string> out;
    char* raw = vc_argv_split_json(s.c_str());
    if (!raw) return out;
    try {
        const auto j = nlohmann::json::parse(raw);
        if (j.value("ok", false) && j.contains("argv") && j["argv"].is_array())
            for (const auto& a : j["argv"]) out.push_back(a.get<std::string>());
    } catch (...) {
        // a malformed reply is Core's problem to report, not ours to guess at
    }
    std::free(raw);
    return out;
}

/* Quote an arbitrary value as ONE dispatcher argument (SPEC §6.1).
 *
 * Replaces `json_arg`'s hand-rolled version, whose long comment above is kept
 * because the trailing-backslash trap it describes is real and is exactly the
 * kind of thing a reader should know is handled rather than absent. It is
 * handled by Core now. */
std::string arg_quote(const std::string& value) {
    char* raw = vc_arg_quote(value.c_str());
    if (!raw) return "''";
    std::string out(raw);
    std::free(raw);
    return out;
}

bool contains_ci(std::string_view hay, std::string_view needle) {
    if (needle.empty()) return true;
    auto lower = [](std::string_view s) {
        std::string o(s);
        std::transform(o.begin(), o.end(), o.begin(),
                       [](unsigned char c) { return (char)std::tolower(c); });
        return o;
    };
    return lower(hay).find(lower(needle)) != std::string::npos;
}

std::string rune_title(const maiz::SceneNode& n) {
    for (const char* k : {"display_name", "title", "title_en", "label"}) {
        std::string v = hormiga::temper::field_value(n, k);
        if (!v.empty()) return v;
    }
    if (n.glyph == "note") return marker_caption(n);
    // an incident is named by what happened: its description's first words
    if (std::string d = hormiga::temper::field_value(n, "description"); !d.empty()) {
        if (const auto nl = d.find_first_of("\r\n"); nl != std::string::npos) d.resize(nl);
        if (d.size() > 48) {
            size_t k = 47;
            while (k > 0 && ((unsigned char)d[k] & 0xC0) == 0x80) --k;
            d = d.substr(0, k) + "...";
        }
        return d;
    }
    return n.name;
}

bool search_match(const maiz::SceneNode& n, std::string_view query) {
    auto low = [](std::string_view s) {
        std::string o(s);
        for (char& c : o) c = (char)std::tolower((unsigned char)c);
        return o;
    };
    const std::string q = low(query);
    size_t i = 0;
    while (i < q.size()) {
        while (i < q.size() && std::isspace((unsigned char)q[i])) ++i;
        size_t j = i;
        while (j < q.size() && !std::isspace((unsigned char)q[j])) ++j;
        if (j == i) break;
        std::string w = q.substr(i, j - i);
        i = j;
        bool neg = false;
        if (w.size() > 1 && w[0] == '-') {
            neg = true;
            w.erase(0, 1);
        }
        bool tag_only = false;
        if (w[0] == '@' || w[0] == '#') {
            tag_only = true;
            w.erase(0, 1);
        } else if (w.find(':') != std::string::npos) {
            tag_only = true;
        }
        if (w.empty()) continue; // a lone "@" while typing: no constraint yet
        bool hit = false;
        for (const auto& t : n.tags) {
            const std::string lt = low(t);
            if (tag_only ? lt.rfind(w, 0) == 0 : lt.find(w) != std::string::npos) {
                hit = true;
                break;
            }
        }
        if (!hit && !tag_only)
            hit = low(n.name).find(w) != std::string::npos || low(rune_title(n)).find(w) != std::string::npos;
        if (hit == neg) return false;
    }
    return true;
}

std::string humanize(const std::string& slug) {
    std::string out;
    bool cap = true;
    for (char c : slug) {
        if (c == '-' || c == '_') { out += ' '; cap = true; }
        else if (cap) { out += (char)std::toupper((unsigned char)c); cap = false; }
        else out += c;
    }
    return out;
}

std::vector<const maiz::SceneNode*> block_chain(const maiz::Scene& issue) {
    std::map<std::string, std::string> next;
    std::map<std::string, bool> has_prev;
    for (const auto& w : issue.wires)
        if (w.style == maiz::SceneWire::Style::Adjacency) {
            next[w.from] = w.to;
            has_prev[w.to] = true;
        }
    std::vector<const maiz::SceneNode*> chain;
    for (const auto& n : issue.nodes)
        if (next.count(n.name) && !has_prev[n.name])
            for (const maiz::SceneNode* c = &n; c;) {
                chain.push_back(c);
                auto it = next.find(c->name);
                c = (it != next.end()) ? issue.find(it->second) : nullptr;
            }
    for (const auto& n : issue.nodes)
        if (std::find(chain.begin(), chain.end(), &n) == chain.end())
            chain.push_back(&n);
    return chain;
}

std::string html_escape(const std::string& s) {
    std::string out;
    for (char c : s) {
        if (c == '&') out += "&amp;";
        else if (c == '<') out += "&lt;";
        else if (c == '>') out += "&gt;";
        else if (c == '"') out += "&quot;"; // attributes carry JSON (widgets);
        else out += c;                      // harmless in text content
    }
    return out;
}

unsigned long long fnv1a64(const std::string& bytes) {
    unsigned long long h = 1469598103934665603ull;
    for (unsigned char c : bytes) {
        h ^= c;
        h *= 1099511628211ull;
    }
    return h;
}

const char* month_name_now() {
    static const char* names[] = {"january", "february", "march",     "april",
                                  "may",     "june",     "july",      "august",
                                  "september", "october", "november", "december"};
    auto t = std::time(nullptr);
    std::tm tm{};
#ifdef _WIN32
    localtime_s(&tm, &t);
#else
    localtime_r(&t, &tm);
#endif
    return names[tm.tm_mon];
}

/* ── colour arithmetic (2026-08-20) ──────────────────────────────────────────
 * See app_internal.hpp for why this is host compute rather than CSS tricks. */

static void hex_rgb(const std::string& hex, double& r, double& g, double& b) {
    unsigned v = 0;
    const size_t h = hex.find('#');
    if (h != std::string::npos && hex.size() >= h + 7)
        v = (unsigned)std::strtoul(hex.substr(h + 1, 6).c_str(), nullptr, 16);
    r = ((v >> 16) & 0xFF) / 255.0;
    g = ((v >> 8) & 0xFF) / 255.0;
    b = (v & 0xFF) / 255.0;
}

static std::string rgb_hex(double r, double g, double b) {
    auto q = [](double c) {
        int i = (int)std::lround(std::clamp(c, 0.0, 1.0) * 255.0);
        return i;
    };
    char out[10];
    std::snprintf(out, sizeof out, "#%02x%02x%02x", q(r), q(g), q(b));
    return out;
}

double srgb_luminance(const std::string& hex) {
    double c[3];
    hex_rgb(hex, c[0], c[1], c[2]);
    for (double& x : c) // the sRGB → linear transfer function, per WCAG
        x = (x <= 0.04045) ? x / 12.92 : std::pow((x + 0.055) / 1.055, 2.4);
    return 0.2126 * c[0] + 0.7152 * c[1] + 0.0722 * c[2];
}

double contrast_ratio(const std::string& a, const std::string& b) {
    const double la = srgb_luminance(a), lb = srgb_luminance(b);
    const double hi = std::max(la, lb), lo = std::min(la, lb);
    return (hi + 0.05) / (lo + 0.05);
}

std::string ink_on(const std::string& bg) {
    /* Not "is the background light" — the two ratios, compared. They disagree
     * with the intuitive answer in the middle of the range, which is exactly
     * where a mid-tone brand colour lives and exactly where the old hardcoded
     * white was wrong. */
    return contrast_ratio("#ffffff", bg) >= contrast_ratio("#111111", bg)
               ? std::string("#ffffff")
               : std::string("#111111");
}

std::string ink_on_pair(const std::string& a, const std::string& b) {
    const double w = std::min(contrast_ratio("#ffffff", a), contrast_ratio("#ffffff", b));
    const double k = std::min(contrast_ratio("#111111", a), contrast_ratio("#111111", b));
    return w >= k ? std::string("#ffffff") : std::string("#111111");
}

std::string shade(const std::string& hex, double amount) {
    double r, g, b;
    hex_rgb(hex, r, g, b);
    const double t = std::clamp(std::fabs(amount), 0.0, 1.0);
    const double target = amount >= 0 ? 1.0 : 0.0;
    return rgb_hex(r + (target - r) * t, g + (target - g) * t,
                   b + (target - b) * t);
}

std::string meet_contrast(const std::string& fg, const std::string& bg,
                          double target) {
    if (contrast_ratio(fg, bg) >= target) return fg;
    /* Walk AWAY from the background — darker text on a light ground, lighter on
     * a dark one — in small steps, keeping the hue. Twenty steps is enough to
     * reach black or white from anywhere, and stopping at the first passing
     * value keeps as much of the author's colour as the floor allows. */
    const bool darken = srgb_luminance(bg) > 0.35;
    for (int i = 1; i <= 20; ++i) {
        const std::string c = shade(fg, (darken ? -1.0 : 1.0) * (i * 0.05));
        if (contrast_ratio(c, bg) >= target) return c;
    }
    return ink_on(bg);
}

SiteTheme read_site_theme(maiz::Core& core, const std::string& doc) {
    SiteTheme t;
    /* ── A DOCUMENT MAY WEAR ITS OWN THEME (2026-11-18) ──────────────────────
     *
     * The theme was one set of `theme.*` keys for the whole organization, so a
     * database with two websites had one look: a community hub and a design
     * studio's portfolio could not both exist in it, and the cat colony could
     * not test more than one template at a time. A key written as
     * `<document>:theme.<key>` now wins for that document, and every key it
     * does not state falls through to the organization's. Config, like the rest
     * of the theme: logged, replayable, no new verb (okf/concepts/website/themes.md). */
    auto get = [&](const std::string& key) {
        if (!doc.empty()) {
            std::string v = core.dispatch("config get " + doc + ":" + key).data;
            if (!v.empty() && v != "null" && v != "\"\"") return v;
        }
        return core.dispatch("config get " + key).data;
    };
    auto hex = [&](const char* key, const char* def) {
        std::string s = get(key);
        size_t hp = s.find('#');
        return hp != std::string::npos ? s.substr(hp, 7) : std::string(def);
    };
    auto digit = [&](const char* key, int def) {
        std::string s = get(key);
        for (char c : s)
            if (c >= '0' && c <= '9') return c - '0';
        return def;
    };
    t.accent = hex("theme.accent", "#d4a017");
    t.accent2 = hex("theme.accent2", t.accent.c_str()); // default: same as accent
    t.bg = hex("theme.bg", "#faf8f3");
    t.ink = hex("theme.ink", "#20201d");
    t.preset = std::clamp(digit("theme.preset", 0), 0, 6);
    t.font = std::clamp(digit("theme.font", 0), 0, kNumFonts - 1);
    t.bodyfont = std::clamp(digit("theme.bodyfont", 0), 0, kNumFonts - 1);
    t.scale = std::clamp(digit("theme.scale", 2), 0, 4);
    t.radius = std::clamp(digit("theme.radius", 2), 0, 4);
    t.texture = std::clamp(digit("theme.texture", 0), 0, 3);
    t.dark = get("theme.dark").find('0') ==
             std::string::npos;
    auto str = [&](const char* key) {
        std::string v = get(key);
        if (v.size() >= 2 && v.front() == '"' && v.back() == '"')
            v = v.substr(1, v.size() - 2);
        return v == "null" ? std::string() : v;
    };
    auto num = [&](const char* key, int def) {
        const std::string v = str(key);
        if (v.empty()) return def;
        char* end = nullptr;
        const long n = std::strtol(v.c_str(), &end, 10);
        return (end && end != v.c_str()) ? (int)n : def;
    };
    t.font_custom = str("theme.font_custom");
    /* The partners: authored when stated, derived otherwise. Derived rather
     * than "same colour at 20% opacity" because a tint over an unknown page
     * background is a different colour on every band, and because an
     * organization should be able to read its own palette out of the config
     * and hand it to a printer. */
    t.accent_lite = str("theme.accent_lite");
    if (t.accent_lite.empty()) t.accent_lite = shade(t.accent, 0.62);
    t.accent_dark = str("theme.accent_dark");
    if (t.accent_dark.empty()) t.accent_dark = shade(t.accent, -0.38);
    t.contrast = std::clamp(num("theme.contrast", 1), 0, 2);
    t.banner_filter = std::clamp(num("theme.banner_filter", 0), 0, 5);
    t.banner_dim = std::clamp(num("theme.banner_dim", 45), 0, 100);
    t.grid_gap = std::clamp(num("theme.grid_gap", 2), 0, 4);
    t.grid_even = num("theme.grid_even", 1) != 0;
    t.icons = num("theme.icons", 1) != 0;
    t.motion = std::clamp(num("theme.motion", 1), 0, 2);
    t.cursor = std::clamp(num("theme.cursor", 0), 0, 3);
    return t;
}
