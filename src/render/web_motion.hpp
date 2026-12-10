/* render/web_motion.hpp — motion, interaction and layers as VOCABULARY (2026-12-05).
 *
 * The brief (a field report from the cat colony's flagship site, and the
 * author): a studio-grade site has words that animate, scroll that means
 * something, media that moves, a pointer the page answers, and pictures layered
 * over each other that react to one another. Hormiga had one entrance (`.reveal`)
 * and one loop (the marquee).
 *
 * The rule from templates.md holds: one site's design becomes everyone's
 * vocabulary. So nothing here is an effect for one page. Every value below is a
 * word a block's field can hold, the Builder offers it in a dropdown with the
 * description written here, `--describe` lists it, and the page gets it as
 * markup and a class that `style.css` and `app.js` answer. One list, read by
 * the renderer AND the GUI, so the two cannot drift (the palette lesson of
 * 2026-08-20, in glyphs_blocks.hpp).
 *
 * WHAT THIS FILE IS: pure functions. No ImGui, no Core, no files. The heading
 * splitter is here because it runs at RENDER time, in C++, not in the browser:
 * the full sentence goes into `aria-label` on the element and each word or
 * letter into an `aria-hidden` span with `--i:N`, so a screen reader hears one
 * sentence, there is no flash of unsplit text, and nothing depends on a script.
 * The compute boundary (website/index.md, rule 3).
 *
 * Every motion has a still version: `prefers-reduced-motion`, `theme.motion 0`
 * and a page with scripting off all show the final state. That is checked by
 * `tests/web_smoke.cpp` and the headless smoke. */
#pragma once

#include <cstdio>
#include <cstdlib>
#include <string>
#include <string_view>
#include <vector>

namespace hormiga::motion {

struct Word {
    const char* value; // what the field stores
    const char* label; // what the Builder's dropdown shows
    const char* about; // its tooltip, and the --describe line
};

/* ── ENTRANCES: how a block arrives when it scrolls into view ──────────────── */
inline constexpr Word kEntrances[] = {
    {"", "Site default", "whatever theme.motion gives this kind of block"},
    {"none", "None", "no entrance: the block is simply there"},
    {"fade-up", "Fade up", "fades in while rising a little (the classic)"},
    {"fade", "Fade", "fades in where it stands"},
    {"scale", "Scale", "grows in from slightly smaller"},
    {"clip", "Wipe", "revealed by a wipe from the left edge"},
    {"blur", "Blur", "comes into focus"},
    {"slide-left", "Slide from right", "slides in toward the left"},
    {"slide-right", "Slide from left", "slides in toward the right"},
    {"rise", "Rise", "a long, slow rise from further down"},
    {"flip", "Flip", "turns into view on its horizontal axis"},
};

/* ── TEXT PRESETS: the heading itself animates (split at render time) ─────── */
inline constexpr Word kTextPresets[] = {
    {"words", "Words", "each word rises out of a clipped line"},
    {"letters", "Letters", "letters cascade in with a slight rotation"},
    {"lines", "Lines", "each line slides up from behind a mask (editorial)"},
    {"rotate-words", "Rotating words",
     "one slot cycles through a list: write `We make cats [nap / play / famous]`"},
    {"scramble", "Scramble", "letters decode from random glyphs into the words"},
    {"typewriter", "Typewriter", "characters appear one by one with a caret"},
    {"highlight", "Highlight", "a marker sweeps under words written `*like this*` (all of it if none are marked)"},
    {"underline-draw", "Underline draws", "a wavy underline draws itself in"},
    {"gradient-sweep", "Gradient sweep", "the accent gradient travels across the words once"},
    {"weight-wave", "Weight wave", "weight ripples across the letters"},
};

/* ── LOOPS: a block that keeps moving (decoration, layers, icons) ──────────── */
inline constexpr Word kLoops[] = {
    {"", "None", "it stays still once it has arrived"},
    {"float", "Float", "drifts gently up and down"},
    {"bob", "Bob", "a quicker, smaller up and down"},
    {"sway", "Sway", "rocks side to side from its base"},
    {"spin", "Spin", "turns all the way round, slowly"},
    {"spin-fast", "Spin fast", "turns round once every few seconds"},
    {"pulse", "Pulse", "swells and settles"},
    {"breathe", "Breathe", "a slow pulse with a fade"},
    {"wiggle", "Wiggle", "a little shake now and then"},
    {"drift", "Drift", "wanders in a slow figure of eight"},
    {"bounce", "Bounce", "hops"},
};

/* ── HOVER: what it does under the pointer (never on touch) ────────────────── */
inline constexpr Word kHovers[] = {
    {"", "None", "nothing on hover"},
    {"lift", "Lift", "rises with a deeper shadow"},
    {"grow", "Grow", "gets a little bigger"},
    {"tilt", "Tilt", "a few degrees of 3D toward the pointer, with a glare"},
    {"glow", "Glow", "a soft glow in the accent colour"},
    {"spotlight", "Spotlight", "a light that follows the pointer across it"},
    {"magnetic", "Magnetic", "drifts a few pixels toward the pointer"},
};

/* ── REACTIONS: what a block does when ANOTHER block is touched ───────────── *
 * The author: layered pictures with "reactions to each other (like live
 * reactions between them somehow)". A block names another (`react_to`) and a
 * moment (`react_on`), and does one of these when it happens. Generic: a cat
 * picture can leap when the "Adopt" button is hovered, a speech bubble can
 * appear when a picture is clicked, a row of icons can spin when a stat
 * scrolls into view. */
inline constexpr Word kReactions[] = {
    {"", "None", "it does not react"},
    {"lift", "Lift", "rises"},
    {"jump", "Jump", "leaps and lands"},
    {"grow", "Grow", "gets bigger"},
    {"shrink", "Shrink", "gets smaller"},
    {"spin", "Spin", "turns all the way round"},
    {"flip", "Flip", "flips over"},
    {"tilt", "Tilt", "leans"},
    {"shake", "Shake", "shakes"},
    {"pulse", "Pulse", "swells once"},
    {"glow", "Glow", "lights up"},
    {"show", "Appear", "hidden until then; appears"},
    {"hide", "Disappear", "fades away"},
    {"fly", "Fly away", "flies up and out"},
    {"color", "Colour", "takes on its full colour (it waits in grey)"},
};

inline constexpr Word kTriggers[] = {
    {"hover", "Hovered or focused", "while the pointer is over it, or it has keyboard focus"},
    {"click", "Clicked", "each click toggles it"},
    {"view", "Scrolled into view", "once, when it comes on screen"},
};

/* mix-blend-mode, for a layer over another (a transparent PNG over a photo) */
inline constexpr Word kBlends[] = {
    {"", "Normal", "drawn as it is"},
    {"multiply", "Multiply", "darkens: white parts vanish (ink, paper cut-outs)"},
    {"screen", "Screen", "lightens: black parts vanish (light, glow, smoke)"},
    {"overlay", "Overlay", "contrast over what is beneath"},
    {"soft-light", "Soft light", "a gentle tint over what is beneath"},
    {"darken", "Darken", "keeps the darker of the two"},
    {"lighten", "Lighten", "keeps the lighter of the two"},
    {"difference", "Difference", "inverts what is beneath (striking over text)"},
    {"luminosity", "Luminosity", "its light and dark over the colours beneath"},
};

/* ── BAND LAYOUTS: how a row's blocks are arranged ─────────────────────────── */
inline constexpr Word kBandLayouts[] = {
    {"", "Side by side", "the grid: blocks sit next to each other by width"},
    {"stack", "Layers", "every block in the row is a layer in one frame, placed and stacked"},
    {"deck", "Sticky deck", "the blocks stack on top of each other as the page scrolls"},
    {"pin", "Pinned row", "the page holds still while the row scrolls sideways"},
};

inline constexpr Word kDrifts[] = {
    {"", "Still", "the photo does not move"},
    {"zoom", "Slow zoom", "eases in very slowly (Ken Burns)"},
    {"pan", "Slow pan", "drifts sideways very slowly"},
};

/* a picture's frame (render/web_layers.cpp) */
inline constexpr Word kShapes[] = {
    {"rounded", "Rounded", "soft corners"},
    {"circle", "Circle", "cropped to a circle"},
    {"blob", "Blob", "an organic rounded shape"},
    {"arch", "Arch", "a doorway: round top, square bottom"},
};
inline constexpr Word kShadows[] = {
    {"soft", "Soft", "a card's shadow around the frame"},
    {"drop", "Drop", "follows the outline of a transparent image"},
    {"float", "Float", "a lifted drop shadow, as if hovering"},
};

template <size_t N>
inline const Word* find(const Word (&list)[N], std::string_view v) {
    for (const Word& w : list)
        if (v == w.value) return &w;
    return nullptr;
}

inline bool is_text_preset(std::string_view m) { return find(kTextPresets, m) != nullptr; }
inline bool is_entrance(std::string_view m) { return !m.empty() && find(kEntrances, m) != nullptr; }

/* A value the vocabulary does not know is dropped with no class at all, never
 * passed through: these words become class names and attribute values. */
template <size_t N>
inline std::string known(const Word (&list)[N], std::string_view v) {
    return find(list, v) ? std::string(v) : std::string();
}

/* ── theme.motion: the site's character in one key ──────────────────────────
 * 0 still, 1 subtle (what every site had before), 2 expressive. A block's own
 * `motion` always wins; this decides what a blank one means. */
inline std::string default_for(std::string_view glyph, int level) {
    if (level <= 0) return "none";
    if (level == 1) return ""; // the classic .reveal, untouched
    if (glyph == "hero") return "words";
    if (glyph == "section_header") return "lines";
    if (glyph == "feature" || glyph == "stat" || glyph == "directory" || glyph == "icon")
        return "scale";
    if (glyph == "image_text" || glyph == "picture") return "clip";
    if (glyph == "quote") return "blur";
    return "fade-up";
}

/* ── THE SPLITTER ────────────────────────────────────────────────────────── */

inline std::string esc(std::string_view s) {
    std::string o;
    o.reserve(s.size());
    for (char c : s) switch (c) {
            case '&': o += "&amp;"; break;
            case '<': o += "&lt;"; break;
            case '>': o += "&gt;"; break;
            case '"': o += "&quot;"; break;
            case '\'': o += "&#39;"; break;
            default: o += c;
        }
    return o;
}

/* One user-perceived character: a UTF-8 code point and any combining marks
 * that follow it (U+0300-036F, U+1AB0-1AFF, U+20D0-20FF, U+FE20-FE2F), and a
 * variation selector or ZWJ sequence's tail. Splitting inside one would draw
 * "e" and a floating accent as two letters. */
inline size_t next_cluster(std::string_view s, size_t i) {
    auto cp_at = [&](size_t k, size_t& len) -> unsigned {
        const unsigned char c = (unsigned char)s[k];
        len = c < 0x80 ? 1 : (c >> 5) == 6 ? 2 : (c >> 4) == 14 ? 3 : (c >> 3) == 30 ? 4 : 1;
        if (k + len > s.size()) { len = 1; return c; }
        unsigned v = len == 1 ? c : len == 2 ? (c & 0x1F) : len == 3 ? (c & 0x0F) : (c & 0x07);
        for (size_t j = 1; j < len; ++j) v = (v << 6) | ((unsigned char)s[k + j] & 0x3F);
        return v;
    };
    size_t len = 0;
    cp_at(i, len);
    size_t j = i + len;
    bool joined = false;
    while (j < s.size()) {
        size_t l2 = 0;
        const unsigned v = cp_at(j, l2);
        const bool mark = (v >= 0x300 && v <= 0x36F) || (v >= 0x1AB0 && v <= 0x1AFF) ||
                          (v >= 0x20D0 && v <= 0x20FF) || (v >= 0xFE20 && v <= 0xFE2F) ||
                          (v >= 0xFE00 && v <= 0xFE0F) || (v >= 0x1F3FB && v <= 0x1F3FF) ||
                          v == 0x200D || (v >= 0xE0020 && v <= 0xE007F);
        if (mark || joined) {
            joined = (v == 0x200D);
            j += l2;
            continue;
        }
        break;
    }
    return j;
}

struct Split {
    std::string label; // the plain sentence: aria-label, and what search engines read
    std::string html;  // aria-hidden markup with --i indices
};

/* A heading's text as written, with the two marks a preset can read:
 *   `*word*`        highlighted words (the `highlight` preset; plain elsewhere)
 *   `[a / b / c]`   the rotating slot (`rotate-words`; the first option elsewhere)
 * `plain()` removes both, keeping the first option, for any output that does
 * not animate (the email, an aria-label, a <title>). */
inline std::string plain(std::string_view t) {
    std::string o;
    for (size_t i = 0; i < t.size(); ++i) {
        if (t[i] == '*') continue;
        if (t[i] == '[') {
            const size_t close = t.find(']', i);
            if (close != std::string_view::npos) {
                std::string_view inner = t.substr(i + 1, close - i - 1);
                const size_t slash = inner.find('/');
                std::string_view first = slash == std::string_view::npos ? inner : inner.substr(0, slash);
                while (!first.empty() && first.front() == ' ') first.remove_prefix(1);
                while (!first.empty() && first.back() == ' ') first.remove_suffix(1);
                o += first;
                i = close;
                continue;
            }
        }
        o += t[i];
    }
    return o;
}

/* Does the text carry marks a still output must not print? (so a caller can
 * leave a heading untouched when it has none — every existing site). */
inline bool has_marks(std::string_view t) {
    return t.find('*') != std::string_view::npos ||
           (t.find('[') != std::string_view::npos && t.find(']') != std::string_view::npos);
}

/* Split a heading for a text preset. Text that is not a text preset comes back
 * as plain escaped text with an empty label (nothing to announce separately). */
inline Split split(std::string_view text, std::string_view preset) {
    Split out;
    if (!is_text_preset(preset)) {
        out.html = esc(plain(text));
        return out;
    }
    out.label = plain(text);
    const bool by_letter = preset == "letters" || preset == "typewriter" || preset == "weight-wave";
    const bool by_word = preset == "words" || preset == "lines";
    std::string& h = out.html;
    int idx = 0;     // --i: the piece's position, for stagger
    bool hl = false; // inside *...*
    bool any_marked = text.find('*') != std::string_view::npos;
    size_t i = 0;
    auto open_hl = [&] { h += "<mark class=\"hl\">"; };
    if (preset == "highlight" && !any_marked) open_hl(); // nothing marked: all of it
    while (i < text.size()) {
        const char c = text[i];
        if (c == '*') {
            hl = !hl;
            h += hl ? "<mark class=\"hl\">" : "</mark>";
            ++i;
            continue;
        }
        if (c == '[' && preset == "rotate-words") {
            const size_t close = text.find(']', i);
            if (close != std::string_view::npos) {
                std::string_view inner = text.substr(i + 1, close - i - 1);
                std::vector<std::string> opts;
                size_t p = 0;
                while (p <= inner.size()) {
                    size_t q = inner.find('/', p);
                    if (q == std::string_view::npos) q = inner.size();
                    std::string_view o = inner.substr(p, q - p);
                    while (!o.empty() && o.front() == ' ') o.remove_prefix(1);
                    while (!o.empty() && o.back() == ' ') o.remove_suffix(1);
                    if (!o.empty()) opts.emplace_back(o);
                    p = q + 1;
                }
                if (!opts.empty()) {
                    std::string all;
                    for (size_t k = 0; k < opts.size(); ++k) all += (k ? "|" : "") + opts[k];
                    h += "<span class=\"rw\" data-words=\"" + esc(all) + "\"><span class=\"rw-w\">" +
                         esc(opts[0]) + "</span></span>";
                }
                i = close + 1;
                continue;
            }
        }
        if (c == ' ') {
            h += ' ';
            ++i;
            continue;
        }
        // a word: up to the next space or mark
        size_t j = i;
        while (j < text.size() && text[j] != ' ' && text[j] != '*' &&
               !(text[j] == '[' && preset == "rotate-words"))
            ++j;
        std::string_view word = text.substr(i, j - i);
        if (by_word) {
            h += "<span class=\"wd\"><span class=\"wi\" style=\"--i:" + std::to_string(idx++) + "\">" +
                 esc(word) + "</span></span>";
        } else if (by_letter) {
            h += "<span class=\"wd\">";
            for (size_t k = 0; k < word.size();) {
                const size_t e = next_cluster(word, k);
                h += "<span class=\"ch\" style=\"--i:" + std::to_string(idx++) + "\">" +
                     esc(word.substr(k, e - k)) + "</span>";
                k = e;
            }
            h += "</span>";
            ++idx; // a beat between words
        } else {
            h += esc(word);
        }
        i = j;
    }
    if (hl) h += "</mark>";
    if (preset == "highlight" && !any_marked) h += "</mark>";
    if (preset == "underline-draw")
        h = "<span class=\"ud\">" + h +
            "<svg class=\"ud-line\" viewBox=\"0 0 200 12\" preserveAspectRatio=\"none\" "
            "aria-hidden=\"true\" focusable=\"false\"><path pathLength=\"1\" d=\"M2 8 Q 27 2 52 8 T 102 8 T 152 8 T 198 8\"/>"
            "</svg></span>";
    if (preset == "scramble") h = "<span class=\"scr\" data-text=\"" + esc(out.label) + "\">" + h + "</span>";
    return out;
}

/* The inside of a heading element, ready to print: the split markup hidden from
 * assistive tech, with `attr` the attribute to put on the element itself. */
struct Heading {
    std::string attr;  // ` aria-label="..."` or ""
    std::string inner; // markup
};
inline Heading heading(std::string_view text, std::string_view preset) {
    Heading hd;
    if (!is_text_preset(preset)) {
        // untouched: a heading that is not animated prints exactly what was
        // written, so an existing site with a literal `*` is unchanged
        hd.inner = esc(text);
        return hd;
    }
    Split s = split(text, preset);
    hd.attr = " aria-label=\"" + esc(s.label) + "\"";
    hd.inner = "<span class=\"mt\" aria-hidden=\"true\">" + s.html + "</span>";
    return hd;
}

/* ── COUNT-UP: "120+" → prefix "", number 120, decimals 0, suffix "+" ──────
 * The final number stays in the HTML; the script counts up to it. A value that
 * is not a number with an optional prefix and suffix (a "24/7", a "½") is left
 * alone and does not count. */
struct Count {
    bool ok = false;
    std::string pre, suf;
    double value = 0;
    int decimals = 0;
    bool grouped = false; // it was written 1,200
};
inline Count parse_count(std::string_view s) {
    Count c;
    size_t i = 0;
    while (i < s.size() && !(s[i] >= '0' && s[i] <= '9')) ++i;
    if (i == s.size() || i > 4) return c;
    size_t j = i;
    std::string digits;
    bool dot = false;
    while (j < s.size()) {
        const char ch = s[j];
        if (ch >= '0' && ch <= '9') digits += ch;
        else if (ch == ',' && !dot && j + 3 < s.size() + 1 && j + 1 < s.size() &&
                 s[j + 1] >= '0' && s[j + 1] <= '9') c.grouped = true;
        else if (ch == '.' && !dot && j + 1 < s.size() && s[j + 1] >= '0' && s[j + 1] <= '9') {
            dot = true;
            digits += '.';
        } else break;
        if (dot && ch >= '0' && ch <= '9') ++c.decimals;
        ++j;
    }
    std::string_view suf = s.substr(j);
    if (suf.size() > 6 || suf.find('/') != std::string_view::npos) return c;
    for (char ch : suf)
        if (ch >= '0' && ch <= '9') return c;
    c.pre = std::string(s.substr(0, i));
    c.suf = std::string(suf);
    c.value = std::strtod(digits.c_str(), nullptr);
    c.ok = true;
    return c;
}

/* A length a person writes for a layer frame or a stack height: `70vh`,
 * `520`, `520px`, `60%`, `40rem`. Anything else is "" (the stylesheet's
 * default), never passed through: this lands in a style attribute. */
inline std::string css_length(std::string_view v, const char* bare_unit = "px") {
    if (v.empty() || v.size() > 10) return {};
    size_t i = 0;
    if (v[0] == '-') ++i;
    bool digit = false, dot = false;
    for (; i < v.size(); ++i) {
        if (v[i] >= '0' && v[i] <= '9') digit = true;
        else if (v[i] == '.' && !dot) dot = true;
        else break;
    }
    if (!digit) return {};
    std::string_view num = v.substr(0, i), unit = v.substr(i);
    if (unit.empty()) return std::string(num) + bare_unit;
    static constexpr const char* kUnits[] = {"px", "%", "vh", "vw", "rem", "em", "svh", "dvh"};
    for (const char* u : kUnits)
        if (unit == u) return std::string(v);
    return {};
}

/* A number in [lo, hi], or `def` when blank or unreadable. */
inline double clamp_num(std::string_view v, double lo, double hi, double def) {
    if (v.empty()) return def;
    char* end = nullptr;
    const std::string s(v);
    const double d = std::strtod(s.c_str(), &end);
    if (end == s.c_str()) return def;
    return d < lo ? lo : d > hi ? hi : d;
}

inline std::string num_str(double d) {
    char b[32];
    std::snprintf(b, sizeof b, "%g", d);
    return b;
}

} // namespace hormiga::motion
