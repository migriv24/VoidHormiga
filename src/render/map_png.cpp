/* render/map_png.cpp — a saved map view composed to a PNG, CPU-side.
 *
 * An OUTPUT, not a view: it draws no ImGui and takes no window, which is why it
 * belongs beside the newsletter and the website rather than inside the map tab.
 * The newsletter embeds its result; a headless render produces it with no
 * display attached. */

#include "app/app_internal.hpp"
#include "render/mercator.hpp"
#include "gis/marker.hpp" // the marker outlines (one geometry, three surfaces)

using hormiga::merc_lat;
using hormiga::merc_lon;
using hormiga::merc_x;
using hormiga::merc_y;
#include "stb_image_write.h" // decls only - the map exports as a PNG; the ONE implementation lives in app.cpp
#include "json.hpp" // the position channel is a JSON payload

std::string HormigaApp::export_map_png(const std::string& view_name,
                                       bool announce) {
    const maiz::SceneNode* view = scene.find(view_name);
    std::string ch = view ? hormiga::temper::field_value(*view, "channel") : "main";
    if (ch.empty()) ch = "main";
    // rules for coloring (shared parser; independent of the active view)
    std::vector<MapRule> vrules;
    if (view) vrules = parse_view_rules_of(*view);
    // what is on a hidden layer is not in the picture either (domain/canvas.hpp)
    const std::string ex_canvas = view ? hormiga::canvas::of(*view) : std::string();
    const auto ex_layers = hormiga::canvas::layers(scene, ex_canvas);
    auto on_hidden_layer = [&](const maiz::SceneNode& node) {
        const maiz::SceneNode* l = scene.find(hormiga::canvas::layer_of(node, ex_layers));
        return l && hormiga::temper::field_value(*l, "visible") == "0";
    };
    bool show_labels = view_show_labels(view); // map config (#6)
    float label_scale = view_label_scale(view);
    bool no_overlap = view_no_overlap(view);
    unsigned lcol = view_label_color(view);
    // an export can run BEFORE the map section ever drew (boot command,
    // effect from the Console) — load the persisted camera first or we'd
    // compose at the default viewport while the cache holds the real one
    if (!map_cam_loaded) {
        map_cam_loaded = true;
        maiz::Camera saved;
        if (maiz::parse_camera(core.dispatch("config get view.map.camera").data,
                               saved))
            map_cam = saved;
    }
    const BaseSource& bsrc =
        kBaseSources[std::clamp(basemap_src, 0, kBaseSourceCount - 1)];
    const int W = 1200, H = 800;
    std::vector<unsigned char> img((size_t)W * H * 3, 235);
    int z = std::clamp((int)std::lround(map_cam.zoom), 3, 19);
    double cx = merc_x(map_cam.x, z), cy = merc_y(map_cam.y, z);
    int n = 1 << z;
    // tiles
    int tx0 = (int)std::floor(cx - W * 0.5 / 256.0) - 1;
    int tx1 = (int)std::floor(cx + W * 0.5 / 256.0) + 1;
    int ty0 = std::max(0, (int)std::floor(cy - H * 0.5 / 256.0) - 1);
    int ty1 = std::min(n - 1, (int)std::floor(cy + H * 0.5 / 256.0) + 1);
    for (int ty = ty0; ty <= ty1; ++ty)
        for (int txr = tx0; txr <= tx1; ++txr) {
            int tx = ((txr % n) + n) % n;
            char rel[96];
            std::snprintf(rel, sizeof rel, "tiles/%s/%d/%d/%d.png", bsrc.key, z,
                          tx, ty);
            fs::path full = base_dir / rel;
            if (!fs::exists(full)) continue;
            int tw, thh, tc;
            unsigned char* px = stbi_load(full.string().c_str(), &tw, &thh, &tc, 3);
            if (!px) continue;
            int ox = (int)std::lround((txr - cx) * 256.0 + W * 0.5);
            int oy = (int)std::lround((ty - cy) * 256.0 + H * 0.5);
            for (int yy = 0; yy < thh; ++yy) {
                int dy = oy + yy;
                if (dy < 0 || dy >= H) continue;
                for (int xx = 0; xx < tw; ++xx) {
                    int dx = ox + xx;
                    if (dx < 0 || dx >= W) continue;
                    std::memcpy(&img[((size_t)dy * W + dx) * 3],
                                &px[((size_t)yy * tw + xx) * 3], 3);
                }
            }
            stbi_image_free(px);
        }
    // base-map color treatment (author #3): same brightness/fade as the live
    // canvas, applied to the composed pixels BEFORE markers so the export
    // matches what you see (WYSIWYG). Brightness = multiply; Fade = mix toward
    // mid-gray. Markers drawn after stay crisp.
    if (basemap_brightness < 0.999f || basemap_fade > 0.001f) {
        float br = basemap_brightness, fd = basemap_fade;
        for (size_t i = 0; i < img.size(); ++i) {
            float v = img[i] * br;                 // brightness
            v = v * (1.0f - fd) + 150.0f * fd;     // fade toward gray
            img[i] = (unsigned char)std::clamp(v, 0.0f, 255.0f);
        }
    }
    // markers: the view's channel + rules (icons are canvas-only for now)
    auto rule_expr = [](const MapRule& r) { return rule_expr_of(r); };
    // marker SHAPE into the raw buffer: the SAME outline as the canvas and the
    // web widget (gis/marker.hpp), filled with 4x4 supersampling so a pin's
    // curved sides are smooth in print. The anchor is the centre of a circle,
    // square or diamond and the tip of a pin or balloon; a white ring (the
    // outline grown by 2 px) goes under the fill, and a pin with no icon gets
    // its white dot. Returns the icon centre's y offset from the anchor.
    auto blend_cov = [&](int x, int y, unsigned c, float a) {
        if (x < 0 || x >= W || y < 0 || y >= H || a <= 0) return;
        unsigned char* p = &img[((size_t)y * W + x) * 3];
        p[0] = (unsigned char)(p[0] * (1 - a) + (c & 0xFF) * a);
        p[1] = (unsigned char)(p[1] * (1 - a) + ((c >> 8) & 0xFF) * a);
        p[2] = (unsigned char)(p[2] * (1 - a) + ((c >> 16) & 0xFF) * a);
    };
    auto fill_outline = [&](const hormiga::gis::MarkerOutline& o, float ax, float ay, unsigned c,
                            float alpha) {
        const int x0 = (int)std::floor(ax + o.lo.x), x1 = (int)std::ceil(ax + o.hi.x);
        const int y0 = (int)std::floor(ay + o.lo.y), y1 = (int)std::ceil(ay + o.hi.y);
        for (int y = y0; y <= y1; ++y)
            for (int x = x0; x <= x1; ++x) {
                int hits = 0;
                for (int sy = 0; sy < 4; ++sy)
                    for (int sx = 0; sx < 4; ++sx)
                        hits += hormiga::gis::marker_contains(o, x + (sx + 0.5f) / 4 - ax,
                                                              y + (sy + 0.5f) / 4 - ay);
                blend_cov(x, y, c, alpha * hits / 16.0f);
            }
    };
    auto fill_shape = [&](int cx_px, int cy_px, int r, unsigned col, MShape sh) {
        using hormiga::gis::MarkerForm;
        const MarkerForm f = sh == MShape::Pin       ? MarkerForm::Pin
                             : sh == MShape::Square  ? MarkerForm::Square
                             : sh == MShape::Diamond ? MarkerForm::Diamond
                             : sh == MShape::Balloon ? MarkerForm::Balloon
                                                     : MarkerForm::Circle;
        const float rr = hormiga::gis::marker_on_tip(f) ? r * 1.15f : (float)r;
        const auto ring = hormiga::gis::marker_outline(f, rr + 2.0f, 2);
        const auto body = hormiga::gis::marker_outline(f, rr, 2);
        // a form on a tip stands on the map: its ring is grown about the
        // head, so move it down by the growth to keep the tips together
        const float lift = hormiga::gis::marker_on_tip(f) ? (ring.hi.y - body.hi.y) : 0.0f;
        fill_outline(ring, (float)cx_px, (float)cy_px - lift, IM_COL32(255, 255, 255, 255), 1.0f);
        fill_outline(body, (float)cx_px, (float)cy_px, col, 1.0f);
        if (f == MarkerForm::Pin) { // the white dot in the head
            auto dot = hormiga::gis::marker_outline(MarkerForm::Circle, rr * 0.36f, 1);
            fill_outline(dot, cx_px + body.face.x, cy_px + body.face.y, IM_COL32(255, 255, 255, 255), 1.0f);
        }
        return (int)std::lround(body.face.y);
    };
    // TEXT into the raw buffer via ImGui's baked font atlas (author #6: the
    // PNG must show readable labels). We sample each glyph's alpha coverage
    // from the Alpha8 atlas and alpha-blend it — a 1px white halo underneath
    // keeps dark labels legible over busy tiles. label_scale sizes it.
    ImFontBaked* font = ImGui::GetFontBaked(); // 1.92 font system
    float font_px = font ? font->Size : 14.0f;
    // read the live font atlas pixels directly (1.92's dynamic atlas has no
    // legacy Alpha8 copy — GetTexDataAsAlpha8 asserts; use TexRef._TexData)
    unsigned char* atlas = nullptr;
    int atlas_w = 0, atlas_h = 0, atlas_bpp = 4;
    if (ImTextureData* tex = ImGui::GetIO().Fonts->TexRef._TexData) {
        if (tex->Pixels) {
            atlas = tex->Pixels;
            atlas_w = tex->Width;
            atlas_h = tex->Height;
            atlas_bpp = tex->BytesPerPixel; // 4 (RGBA32) or 1 (Alpha8)
        }
    }
    // stamp one string's glyph coverage at an integer offset, in one color.
    // `mul` scales it past the map's label size, `shear` slants it (a shape's
    // italic label), and nothing lands outside [clip_l, clip_r) x [clip_t, clip_b)
    int clip_l = 0, clip_t = 0, clip_r = W, clip_b = H;
    auto stamp_text = [&](int px, int py, int ox, int oy, const std::string& text,
                          unsigned char tr, unsigned char tg, unsigned char tb, float mul = 1.0f,
                          float shear = 0.0f) {
        if (!font) return;
        float scale = label_scale * 1.15f * mul; // 1.0 == the baked font size
        const float base = py + font_px * scale * 0.8f;
        float penx = (float)px;
        for (unsigned char ch2 : text) {
            const ImFontGlyph* gl = font->FindGlyph((ImWchar)ch2);
            if (!gl) continue;
            if (gl->Visible) {
                float gx0 = penx + gl->X0 * scale, gy0 = py + gl->Y0 * scale;
                float gx1 = penx + gl->X1 * scale, gy1 = py + gl->Y1 * scale;
                int ix0 = (int)std::floor(gx0), iy0 = (int)std::floor(gy0);
                int ix1 = (int)std::ceil(gx1), iy1 = (int)std::ceil(gy1);
                for (int yy = iy0; yy < iy1; ++yy) {
                    int dy = yy + oy;
                    if (dy < 0 || dy >= H || dy < clip_t || dy >= clip_b) continue;
                    const int sh = (int)std::lround((base - yy) * shear);
                    float v = (yy + 0.5f - gy0) / (gy1 - gy0);
                    int ay = std::clamp((int)((gl->V0 + v * (gl->V1 - gl->V0)) *
                                              atlas_h), 0, atlas_h - 1);
                    for (int xx = ix0; xx < ix1; ++xx) {
                        int dx = xx + ox + sh;
                        if (dx < 0 || dx >= W || dx < clip_l || dx >= clip_r) continue;
                        float u = (xx + 0.5f - gx0) / (gx1 - gx0);
                        int ax = std::clamp((int)((gl->U0 + u * (gl->U1 - gl->U0)) *
                                                  atlas_w), 0, atlas_w - 1);
                        // alpha channel: RGBA32 => byte 3, Alpha8 => byte 0
                        size_t off = ((size_t)ay * atlas_w + ax) * atlas_bpp;
                        float a = atlas[off + (atlas_bpp == 4 ? 3 : 0)] / 255.0f;
                        if (a <= 0.02f) continue;
                        unsigned char* p = &img[((size_t)dy * W + dx) * 3];
                        p[0] = (unsigned char)(p[0] * (1 - a) + tr * a);
                        p[1] = (unsigned char)(p[1] * (1 - a) + tg * a);
                        p[2] = (unsigned char)(p[2] * (1 - a) + tb * a);
                    }
                }
            }
            penx += gl->AdvanceX * scale;
        }
    };
    auto text_w = [&](const std::string& text) { // width at the label scale
        if (!font) return 0.0f;
        float scale = label_scale * 1.15f, w = 0;
        for (unsigned char c : text)
            if (const ImFontGlyph* gl = font->FindGlyph((ImWchar)c))
                w += gl->AdvanceX * scale;
        return w;
    };
    auto blit_text = [&](int px, int py, const std::string& text,
                         bool force = false) {
        if (!atlas || (!show_labels && !force)) return; // watermark forces
        // white outline (4 offsets), then the label color — legible on tiles
        for (int d = 0; d < 4; ++d) {
            static const int ox[4] = {-1, 1, 0, 0}, oy[4] = {0, 0, -1, 1};
            stamp_text(px, py, ox[d], oy[d], text, 255, 255, 255);
        }
        stamp_text(px, py, 0, 0, text, lcol & 0xFF, (lcol >> 8) & 0xFF,
                   (lcol >> 16) & 0xFF);
    };
    std::vector<ImVec4> placed_labels; // no-overlap bookkeeping (x0,y0,x1,y1)
    // #3: MAP SHAPES into the export (under the markers) — rect/ellipse, filled
    // translucent + outlined, colored by the same rules/tags as on the canvas.
    auto sxy = [&](double la, double lo, int& sx, int& sy) {
        sx = (int)std::lround((merc_x(lo, z) - cx) * 256.0 + W * 0.5);
        sy = (int)std::lround((merc_y(la, z) - cy) * 256.0 + H * 0.5);
    };
    auto blend_px = [&](int x, int y, unsigned c, float a) {
        if (x < 0 || x >= W || y < 0 || y >= H) return;
        unsigned char* p = &img[((size_t)y * W + x) * 3];
        p[0] = (unsigned char)(p[0] * (1 - a) + (c & 0xFF) * a);
        p[1] = (unsigned char)(p[1] * (1 - a) + ((c >> 8) & 0xFF) * a);
        p[2] = (unsigned char)(p[2] * (1 - a) + ((c >> 16) & 0xFF) * a);
    };
    for (const auto& node : scene.nodes) {
        if (node.glyph != "mapshape" || !hormiga::canvas::on(node, ex_canvas) || on_hidden_layer(node)) continue;
        double la1, lo1, la2, lo2;
        if (!hormiga::parse_geo(hormiga::temper::field_value(node, "geo1"), la1, lo1) ||
            !hormiga::parse_geo(hormiga::temper::field_value(node, "geo2"), la2, lo2))
            continue;
        int x1, y1, x2, y2;
        sxy(la1, lo1, x1, y1);
        sxy(la2, lo2, x2, y2);
        int mnx = std::min(x1, x2), mxx = std::max(x1, x2);
        int mny = std::min(y1, y2), mxy = std::max(y1, y2);
        unsigned scol = IM_COL32(46, 107, 79, 255);
        for (const auto& r : vrules) {
            if (r.tags.empty() || !maiz::node_matches(rule_expr(r), node)) continue;
            color_value(r.color, scol);
            break;
        }
        if (const std::string* g = hormiga::bestow::given_color(node.name)) color_value(*g, scol);
        std::string ct = tag_value(node, "color");
        color_value(ct, scol);
        bool ell = hormiga::temper::field_value(node, "kind") == "ellipse";
        /* POLYGONS AND PERIMETERS (2026-11-14, domain/shape_geom.hpp). A polygon is
         * filled where the even-odd test says inside and outlined within 1.2 px of
         * its edges. A PERIMETER, of any kind, has no fill and a dashed outline made
         * of the same dash segments the canvas draws (gis::dashes, 9 on, 6 off). */
        /* EVERY RING (2026-11-17): a polygon's `rings` too, by the even-odd rule,
         * so a hole is left unfilled and a detached part is filled. */
        const auto geom = hormiga::shape::geometry(node);
        const bool perim = hormiga::shape::is_perimeter(node);
        std::vector<std::vector<hormiga::gis::XY>> rings;
        if (geom) {
            for (std::size_t r = 0; r + 1 < geom->starts.size(); ++r) {
                std::vector<hormiga::gis::XY> one;
                for (std::size_t i = geom->starts[r]; i < geom->starts[r + 1]; ++i) {
                    int vx, vy;
                    sxy(geom->all[i].y, geom->all[i].x, vx, vy);
                    one.push_back({(double)vx, (double)vy});
                }
                rings.push_back(std::move(one));
            }
        } else if (ell) {
            rings = {hormiga::gis::ellipse_ring({(double)mnx, (double)mny}, {(double)mxx, (double)mxy}, 96)};
        } else {
            rings = {hormiga::gis::rect_ring({(double)mnx, (double)mny}, {(double)mxx, (double)mxy})};
        }
        const std::vector<hormiga::gis::XY>& ring = rings.front();
        float rx = (mxx - mnx) * 0.5f, ry = (mxy - mny) * 0.5f;
        float ccx = (mnx + mxx) * 0.5f, ccy = (mny + mxy) * 0.5f;
        const bool line = hormiga::shape::is_line(node);
        if (perim || line) { // a perimeter's dashes, or a path's line (dashed when its style says so)
            std::vector<std::pair<hormiga::gis::XY, hormiga::gis::XY>> strokes;
            if (line && !perim)
                for (size_t k = 0; k + 1 < ring.size(); ++k) strokes.push_back({ring[k], ring[k + 1]});
            else
                for (const auto& rg : rings)
                    for (const auto& d : hormiga::gis::dashes(rg, !line, 9.0, 6.0)) strokes.push_back(d);
            for (const auto& [a, b] : strokes) {
                const double L = std::hypot(b.x - a.x, b.y - a.y);
                const int steps = std::max(1, (int)(L * 2));
                for (int k = 0; k <= steps; ++k) {
                    const double t = (double)k / steps, px = a.x + (b.x - a.x) * t, py = a.y + (b.y - a.y) * t;
                    for (int dy = -1; dy <= 1; ++dy)
                        for (int dx = -1; dx <= 1; ++dx)
                            if (dx * dx + dy * dy <= 1) blend_px((int)std::lround(px) + dx, (int)std::lround(py) + dy, scol, 0.55f);
                }
            }
        } else if (geom) {
            /* ROW BY ROW (2026-11-17). Every pixel of the box was tested against
             * every edge, twice: a boundary of a thousand-odd corners across 500 px was ~10^9
             * steps. Now the outline is found near each edge only, and the inside
             * from each row's crossings; the same pixels as before: within 1.2 px of
             * an edge is the outline, and inside is the even-odd rule on the
             * pixel's corner. */
            const int x0 = std::max(0, mnx), x1 = std::min(W - 1, mxx), y0 = std::max(0, mny), y1 = std::min(H - 1, mxy);
            if (x0 <= x1 && y0 <= y1) {
                const int bw = x1 - x0 + 1;
                std::vector<char> edge((std::size_t)bw * (y1 - y0 + 1), 0);
                for (const auto& rg : rings)
                    for (std::size_t i = 0; i < rg.size(); ++i) {
                        const hormiga::gis::XY a = rg[i], b = rg[(i + 1) % rg.size()];
                        const int ex0 = std::max(x0, (int)std::floor(std::min(a.x, b.x) - 2)),
                                  ex1 = std::min(x1, (int)std::ceil(std::max(a.x, b.x) + 2));
                        const int ey0 = std::max(y0, (int)std::floor(std::min(a.y, b.y) - 2)),
                                  ey1 = std::min(y1, (int)std::ceil(std::max(a.y, b.y) + 2));
                        for (int y = ey0; y <= ey1; ++y)
                            for (int x = ex0; x <= ex1; ++x)
                                if (hormiga::gis::seg_dist({(double)x, (double)y}, a, b) <= 1.2)
                                    edge[(std::size_t)(y - y0) * bw + (x - x0)] = 1;
                    }
                std::vector<double> xs;
                for (int y = y0; y <= y1; ++y) {
                    xs.clear();
                    for (const auto& rg : rings)
                        for (std::size_t i = 0, j = rg.size() - 1; i < rg.size(); j = i++) {
                            const hormiga::gis::XY &a = rg[i], &b = rg[j];
                            if ((a.y > y) != (b.y > y)) xs.push_back((b.x - a.x) * (y - a.y) / (b.y - a.y) + a.x);
                        }
                    std::sort(xs.begin(), xs.end());
                    for (int x = x0; x <= x1; ++x) {
                        if (edge[(std::size_t)(y - y0) * bw + (x - x0)]) {
                            blend_px(x, y, scol, 0.9f);
                            continue;
                        }
                        // inside: an odd number of crossings lie to its right
                        const std::size_t right = xs.end() - std::upper_bound(xs.begin(), xs.end(), (double)x);
                        if (right % 2 == 1) blend_px(x, y, scol, 0.2f);
                    }
                }
            }
        } else
        for (int y = std::max(0, mny); y <= std::min(H - 1, mxy); ++y)
            for (int x = std::max(0, mnx); x <= std::min(W - 1, mxx); ++x) {
                bool inside = true, edge = false;
                if (ell) {
                    float nx = (x - ccx) / std::max(1.0f, rx);
                    float ny = (y - ccy) / std::max(1.0f, ry);
                    float d = nx * nx + ny * ny;
                    inside = d <= 1.0f;
                    edge = inside && d > 0.86f;
                } else {
                    edge = (x <= mnx + 1 || x >= mxx - 1 || y <= mny + 1 ||
                            y >= mxy - 1);
                }
                if (edge) blend_px(x, y, scol, 0.9f);
                else if (inside) blend_px(x, y, scol, 0.2f);
            }
        /* ITS LABEL, as its Label widget set it (2026-10-15): the size, colour,
         * weight, slant and one of nine places, inside its own box, as the
         * canvas draws it (app_shared.cpp, draw_shape_label). */
        const std::string sl = hormiga::temper::field_value(node, "label");
        if (rings.size() > 1 && geom) { // several rings: the label on the main outline, not between parcels
            mnx = mxx = (int)rings[0][0].x, mny = mxy = (int)rings[0][0].y;
            for (const auto& p : rings[0])
                mnx = std::min(mnx, (int)p.x), mxx = std::max(mxx, (int)p.x), mny = std::min(mny, (int)p.y),
                mxy = std::max(mxy, (int)p.y);
        }
        if (!sl.empty() && atlas) {
            float mul = 1.0f;
            if (const std::string v = hormiga::temper::field_value(node, "label_size"); !v.empty())
                mul = std::clamp((float)std::atof(v.c_str()), 0.5f, 4.0f);
            unsigned lc = scol;
            color_value(hormiga::temper::field_value(node, "label_color"), lc);
            const bool bold = hormiga::temper::field_value(node, "label_bold") == "1";
            const float shear = hormiga::temper::field_value(node, "label_italic") == "1" ? 0.2f : 0.0f;
            std::string pos = hormiga::temper::field_value(node, "label_pos");
            if (pos.empty()) pos = ell ? "tc" : geom ? "c" : "tl"; // an ellipse's (or a polygon's) corner is outside it
            const char row = pos[0], col = pos.size() > 1 ? pos[1] : 'c';
            const float tw = text_w(sl) * mul, th = font_px * label_scale * 1.15f * mul;
            const int pad = 4;
            const int tx = col == 'l' ? mnx + pad : col == 'r' ? mxx - pad - (int)tw : (mnx + mxx - (int)tw) / 2;
            const int ty = row == 't' ? mny + pad : row == 'b' ? mxy - pad - (int)th : (mny + mxy - (int)th) / 2;
            clip_l = std::max(0, mnx + 1), clip_t = std::max(0, mny + 1);
            clip_r = std::min(W, mxx - 1), clip_b = std::min(H, mxy - 1);
            for (int d = 0; d < 4; ++d) { // the same white halo the markers' labels get
                static const int ox[4] = {-1, 1, 0, 0}, oy[4] = {0, 0, -1, 1};
                stamp_text(tx, ty, ox[d], oy[d], sl, 255, 255, 255, mul, shear);
            }
            for (int b = 0; b <= (bold ? 1 : 0); ++b)
                stamp_text(tx + b, ty, 0, 0, sl, lc & 0xFF, (lc >> 8) & 0xFF, (lc >> 16) & 0xFF, mul, shear);
            clip_l = 0, clip_t = 0, clip_r = W, clip_b = H;
        }
    }
    auto ex_fans = ref_fans(scene, ch); // #4: fan ref-children in the export too
    int placed = 0;
    for (const auto& node : scene.nodes) {
        if (node.glyph == "refpoint") continue; // gizmos never export
        if (node.glyph == "note" || node.glyph == "task") continue; // internal: never leaves through a picture
        if (on_hidden_layer(node)) continue;
        double la, lo;
        int sx, sy;
        auto ff = ex_fans.find(node.name);
        if (ff != ex_fans.end()) { // fanned child: refpoint geo + pixel offset
            la = ff->second.lat; lo = ff->second.lon;
            sx = (int)std::lround((merc_x(lo, z) - cx) * 256.0 + W * 0.5 +
                                  ff->second.dx);
            sy = (int)std::lround((merc_y(la, z) - cy) * 256.0 + H * 0.5 +
                                  ff->second.dy);
        } else {
            std::string g = view_geo(node, ch);
            if (g.empty() || !hormiga::parse_geo(g, la, lo)) continue;
            sx = (int)std::lround((merc_x(lo, z) - cx) * 256.0 + W * 0.5);
            sy = (int)std::lround((merc_y(la, z) - cy) * 256.0 + H * 0.5);
        }
        if (sx < -12 || sx > W + 12 || sy < -12 || sy > H + 12) continue;
        // the same precedence as the canvas (marker_look), less Allomone,
        // which the export has never applied (unchanged here)
        const MarkerLook look = marker_look(node, vrules, static_cast<const AlloStyle*>(nullptr));
        const unsigned col = look.col;
        const std::string shp = look.shape;
        fill_shape(sx, sy, 8, col, shape_from(shp));
        // labels: same no-overlap candidates as the canvas (right/left/up/down)
        if (show_labels) {
            const std::string cap = rune_title(node); // its name, never its handle (2026-10-05)
            float tw2 = text_w(cap), th2 = font_px * label_scale * 1.2f;
            float cand[4][2] = {
                {(float)sx + 14, sy - th2 * 0.5f},
                {(float)sx - 14 - tw2, sy - th2 * 0.5f},
                {(float)sx - tw2 * 0.5f, (float)sy - 14 - th2},
                {(float)sx - tw2 * 0.5f, (float)sy + 14}};
            int pick = no_overlap ? -1 : 0;
            for (int c = 0; c < 4 && pick < 0; ++c) {
                bool clear = true;
                for (const auto& pl : placed_labels)
                    if (cand[c][0] < pl.z && cand[c][0] + tw2 > pl.x &&
                        cand[c][1] < pl.w && cand[c][1] + th2 > pl.y) {
                        clear = false;
                        break;
                    }
                if (clear) pick = c;
            }
            if (pick >= 0) {
                placed_labels.push_back({cand[pick][0], cand[pick][1],
                                         cand[pick][0] + tw2,
                                         cand[pick][1] + th2});
                blit_text((int)cand[pick][0], (int)cand[pick][1], cap);
            }
        }
        ++placed;
    }
    // ── WATERMARK (author 2026-07-24): the org's logo + name, bottom-right, on
    // every map export — automatic branding for newsletters/sites. ──────────
    {
        // read branding from config (robust: reflects the saved database, not
        // a possibly-stale member)
        auto cfg = [&](const char* k) {
            std::string v = core.dispatch(std::string("config get ") + k).data;
            if (v.size() >= 2 && v.front() == '"' && v.back() == '"')
                v = v.substr(1, v.size() - 2);
            return v == "null" ? std::string() : v;
        };
        int wx = W - 12, wy = H - 12; // bottom-right anchor (grows leftward/up)
        std::string label = cfg("org.name");
        std::string logo_path = cfg("org.logo");
        int logo_w = 0, logo_h = 0;
        std::vector<unsigned char> logo_px;
        if (!logo_path.empty()) {
            fs::path lp = fs::path(logo_path).is_absolute() ? fs::path(logo_path)
                                                            : base_dir / logo_path;
            int lw, lh, lc;
            if (unsigned char* px =
                    stbi_load(lp.string().c_str(), &lw, &lh, &lc, 4)) {
                logo_w = lw; // source dimensions (sampled nearest below)
                logo_h = lh;
                logo_px.assign(px, px + (size_t)lw * lh * 4);
                stbi_image_free(px);
            }
        }
        if (!label.empty() || !logo_px.empty()) {
            float lw_draw = logo_px.empty() ? 0 : 40.0f * logo_w / std::max(1, logo_h);
            float tw = label.empty() ? 0 : text_w(label);
            int panel_w = (int)(lw_draw + (lw_draw > 0 && tw > 0 ? 8 : 0) + tw) + 20;
            int panel_h = 52;
            int px0 = wx - panel_w, py0 = wy - panel_h;
            // a soft translucent plate behind the watermark
            for (int y = std::max(0, py0); y < wy && y < H; ++y)
                for (int x = std::max(0, px0); x < wx && x < W; ++x) {
                    unsigned char* p = &img[((size_t)y * W + x) * 3];
                    p[0] = (unsigned char)(p[0] * 0.35f + 255 * 0.65f);
                    p[1] = (unsigned char)(p[1] * 0.35f + 255 * 0.65f);
                    p[2] = (unsigned char)(p[2] * 0.35f + 255 * 0.65f);
                }
            // the logo (nearest-neighbour into a 40px-tall box)
            if (!logo_px.empty()) {
                int dh = 40, dw = (int)lw_draw;
                for (int y = 0; y < dh; ++y)
                    for (int x = 0; x < dw; ++x) {
                        int sxp = x * logo_w / std::max(1, dw);
                        int syp = y * logo_h / std::max(1, dh);
                        const unsigned char* sp =
                            &logo_px[((size_t)syp * logo_w + sxp) * 4];
                        float a = sp[3] / 255.0f;
                        if (a < 0.05f) continue;
                        int dx = px0 + 10 + x, dy = py0 + 6 + y;
                        if (dx < 0 || dx >= W || dy < 0 || dy >= H) continue;
                        unsigned char* p = &img[((size_t)dy * W + dx) * 3];
                        p[0] = (unsigned char)(p[0] * (1 - a) + sp[0] * a);
                        p[1] = (unsigned char)(p[1] * (1 - a) + sp[1] * a);
                        p[2] = (unsigned char)(p[2] * (1 - a) + sp[2] * a);
                    }
            }
            if (!label.empty()) {
                int tx = px0 + 10 + (int)lw_draw + (lw_draw > 0 ? 8 : 0);
                blit_text(tx, py0 + 16, label, true); // force: ignore show_labels
            }
        }
    }
    /* OPENSTREETMAP IS CREDITED ON THE PICTURE ITSELF (2026-11-14). The author: "we
     * can be liberal in crediting open street map ... let's just credit it
     * everywhere". The base map's own line, bottom left, on a plate, on every Earth
     * export, so a picture that travels without its page still says where its
     * streets came from. */
    if (ex_canvas.empty() && atlas && bsrc.attribution && *bsrc.attribution) {
        const std::string credit = bsrc.attribution;
        const int cw = (int)text_w(credit) + 12, ch = 22, cx0 = 8, cy0 = H - ch - 8;
        for (int y = std::max(0, cy0); y < cy0 + ch && y < H; ++y)
            for (int x = cx0; x < cx0 + cw && x < W; ++x) {
                unsigned char* p = &img[((size_t)y * W + x) * 3];
                for (int k = 0; k < 3; ++k) p[k] = (unsigned char)(p[k] * 0.3f + 255 * 0.7f);
            }
        blit_text(cx0 + 6, cy0 + 3, credit, true);
    }
    std::error_code ec;
    fs::create_directories(data_dir("exports"), ec);
    char stamp[32];
    std::time_t t = std::time(nullptr);
    std::strftime(stamp, sizeof stamp, "%Y%m%d-%H%M%S", std::localtime(&t));
    std::string safe = view_name; // view names are filenames here — sanitize
    for (char& c : safe)
        if (!std::isalnum((unsigned char)c) && c != '-' && c != '_') c = '_';
    fs::path out = data_dir("exports") / (safe + "-" + stamp + ".png");
    if (stbi_write_png(out.string().c_str(), W, H, 3, img.data(), W * 3)) {
        if (announce) {
            toast("exported " + out.filename().string() + " (" +
                  std::to_string(placed) + " markers) - credit \"" +
                  std::string(bsrc.attribution) + "\" when publishing");
            if (on_open) on_open(out.string());
        }
        return out.string();
    }
    if (announce) toast("export failed: " + out.string(), true);
    return {};
}


// ── the Territory section: a real slippy map (v1: OSM Earth source) ─────────
