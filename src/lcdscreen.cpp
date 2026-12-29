#include "lcdscreen.h"
#include <cmath>
#include <cstring>
#include <cstdlib>
#include <map>
#include <algorithm>

#define NANOSVG_IMPLEMENTATION
#include "third_party/nanosvg.h"
#define NANOSVGRAST_IMPLEMENTATION
#include "third_party/nanosvgrast.h"
#define STB_IMAGE_IMPLEMENTATION
#define STBI_ONLY_PNG
#define STBI_ONLY_JPEG
#include "third_party/stb_image.h"

bool loadImage(const std::vector<uint8_t>& file, Image& out) {
    int w, h, n;
    unsigned char* d = stbi_load_from_memory(file.data(), (int)file.size(), &w, &h, &n, 4);
    if (!d) return false;
    out.w = w; out.h = h;
    out.px.resize((size_t)w * h);
    memcpy(out.px.data(), d, (size_t)w * h * 4);
    stbi_image_free(d);
    return true;
}

// Bilinear resample of src into a dw x dh image.
static void resample(const Image& src, int dw, int dh, Image& dst) {
    dst.w = dw; dst.h = dh;
    dst.px.assign((size_t)dw * dh, 0);
    if (dw <= 0 || dh <= 0 || src.w <= 0) return;
    const float fx = (float)src.w / dw, fy = (float)src.h / dh;
    for (int y = 0; y < dh; y++) {
        float sy = (y + 0.5f) * fy - 0.5f;
        int y0 = (int)floorf(sy); float ty = sy - y0;
        int y1 = std::min(std::max(y0 + 1, 0), src.h - 1); y0 = std::min(std::max(y0, 0), src.h - 1);
        for (int x = 0; x < dw; x++) {
            float sx = (x + 0.5f) * fx - 0.5f;
            int x0 = (int)floorf(sx); float tx = sx - x0;
            int x1 = std::min(std::max(x0 + 1, 0), src.w - 1); x0 = std::min(std::max(x0, 0), src.w - 1);
            uint32_t p00 = src.px[(size_t)y0 * src.w + x0], p10 = src.px[(size_t)y0 * src.w + x1];
            uint32_t p01 = src.px[(size_t)y1 * src.w + x0], p11 = src.px[(size_t)y1 * src.w + x1];
            uint32_t out = 0;
            for (int c = 0; c < 32; c += 8) {
                float a = ((p00 >> c) & 255) * (1 - tx) + ((p10 >> c) & 255) * tx;
                float b = ((p01 >> c) & 255) * (1 - tx) + ((p11 >> c) & 255) * tx;
                out |= (uint32_t)(a * (1 - ty) + b * ty + 0.5f) << c;
            }
            dst.px[(size_t)y * dw + x] = out;
        }
    }
}

static bool parseTitle(const char* t, int& a, int& b, int& c) {
    char tail;
    return sscanf(t, "%d.%d.%d%c", &a, &b, &c, &tail) == 3;
}

bool LcdScreen::build(std::vector<uint8_t> svgText, const Image* bg, uint32_t fallbackColor,
                      int bx, int by, int bw, int bh, Align sa, Align ba) {
    segs.clear();
    bgScaled = Image();
    fill = fallbackColor;
    clipX = bx; clipY = by; clipW = bw; clipH = bh;

    svgText.push_back(0);
    NSVGimage* img = nsvgParse((char*)svgText.data(), "px", 96.0f);
    if (!img || img->width <= 0 || img->height <= 0) { if (img) nsvgDelete(img); return false; }

    // Art box: the background photo fitted (contain) into the region, else the region itself.
    if (bg && bg->w > 0) {
        float s = std::min((float)bw / bg->w, (float)bh / bg->h);
        boxW = (int)lroundf(bg->w * s); boxH = (int)lroundf(bg->h * s);
        boxX = bx + (bw - boxW) / 2;    boxY = by + (bh - boxH) / 2;
        // CSS translate(ox,oy) scale(sx,sy) about the box centre (pre-transform box stays the svg box).
        int dw = (int)lroundf(boxW * ba.sx), dh = (int)lroundf(boxH * ba.sy);
        resample(*bg, dw, dh, bgScaled);
        float k = boxW / 600.0f;
        bgX = boxX + (boxW - dw) / 2 + (int)lroundf(ba.ox * k);
        bgY = boxY + (boxH - dh) / 2 + (int)lroundf(ba.oy * k);
    } else {
        boxX = bx; boxY = by; boxW = bw; boxH = bh;
    }

    // SVG "meet" fit into the art box, then LCD.emu's align: scale about the centre + px offset.
    const float s = std::min((float)boxW / img->width, (float)boxH / img->height);
    const float ox = boxX + (boxW - img->width * s) * 0.5f;
    const float oy = boxY + (boxH - img->height * s) * 0.5f;
    const float cx = boxX + boxW * 0.5f, cy = boxY + boxH * 0.5f;
    const float k = (img->width * s) / 600.0f; // offsets were tuned at ~600px-wide renders

    std::map<int, std::vector<NSVGshape*>> byKey;
    std::vector<NSVGshape*> order;
    for (NSVGshape* sh = img->shapes; sh; sh = sh->next) {
        order.push_back(sh);
        int a, b, c;
        if (!(sh->flags & NSVG_FLAGS_VISIBLE) || !parseTitle(sh->title, a, b, c)) continue;
        for (NSVGpath* p = sh->paths; p; p = p->next) {
            for (int i = 0; i < p->npts; i++) {
                float X = ox + p->pts[i * 2] * s, Y = oy + p->pts[i * 2 + 1] * s;
                p->pts[i * 2]     = cx + (X - cx) * sa.sx + sa.ox * k;
                p->pts[i * 2 + 1] = cy + (Y - cy) * sa.sy + sa.oy * k;
            }
        }
        sh->strokeWidth *= s * std::min(sa.sx, sa.sy);
        byKey[(a & 15) << 8 | (b & 15) << 4 | (c & 15)].push_back(sh);
    }

    NSVGrasterizer* rast = nsvgCreateRasterizer();
    for (auto& kv : byKey) {
        float x0 = 1e9f, y0 = 1e9f, x1 = -1e9f, y1 = -1e9f;
        for (NSVGshape* sh : kv.second)
            for (NSVGpath* p = sh->paths; p; p = p->next)
                for (int i = 0; i < p->npts; i++) {
                    x0 = std::min(x0, p->pts[i * 2]); x1 = std::max(x1, p->pts[i * 2]);
                    y0 = std::min(y0, p->pts[i * 2 + 1]); y1 = std::max(y1, p->pts[i * 2 + 1]);
                }
        Segment sg;
        sg.key = kv.first;
        sg.x = (int)floorf(x0) - 2; sg.y = (int)floorf(y0) - 2;
        sg.w = (int)ceilf(x1) + 2 - sg.x; sg.h = (int)ceilf(y1) + 2 - sg.y;
        if (sg.w <= 0 || sg.h <= 0 || sg.w > 4096 || sg.h > 4096) continue;
        NSVGshape* first = kv.second[0];
        sg.color = (first->fill.type == NSVG_PAINT_COLOR) ? (first->fill.color & 0xffffff) : 0;

        // Rasterize just this segment's shapes: temporarily chain them into their own list.
        std::vector<NSVGshape*> savedNext;
        for (NSVGshape* sh : kv.second) savedNext.push_back(sh->next);
        for (size_t i = 0; i < kv.second.size(); i++) kv.second[i]->next = (i + 1 < kv.second.size()) ? kv.second[i + 1] : nullptr;
        NSVGimage tmp = *img;
        tmp.shapes = kv.second[0];
        std::vector<uint8_t> rgba((size_t)sg.w * sg.h * 4, 0);
        nsvgRasterize(rast, &tmp, (float)-sg.x, (float)-sg.y, 1.0f, rgba.data(), sg.w, sg.h, sg.w * 4);
        for (size_t i = 0; i < kv.second.size(); i++) kv.second[i]->next = savedNext[i];

        sg.alpha.resize((size_t)sg.w * sg.h);
        for (size_t i = 0; i < sg.alpha.size(); i++) sg.alpha[i] = rgba[i * 4 + 3];
        segs.push_back(std::move(sg));
    }
    nsvgDeleteRasterizer(rast);
    // restore the original list order before freeing
    for (size_t i = 0; i < order.size(); i++) order[i]->next = (i + 1 < order.size()) ? order[i + 1] : nullptr;
    nsvgDelete(img);
    return !segs.empty();
}

void LcdScreen::drawBackground(uint32_t* base, int stride, int fbW, int fbH) const {
    const uint32_t c = 0xff000000u | fill;
    for (int y = std::max(clipY, 0); y < std::min(clipY + clipH, fbH); y++)
        for (int x = std::max(clipX, 0); x < std::min(clipX + clipW, fbW); x++)
            base[y * stride + x] = c;
    if (bgScaled.w <= 0) return;
    const int xa = std::max(std::max(bgX, clipX), 0), xb = std::min(std::min(bgX + bgScaled.w, clipX + clipW), fbW);
    const int ya = std::max(std::max(bgY, clipY), 0), yb = std::min(std::min(bgY + bgScaled.h, clipY + clipH), fbH);
    for (int y = ya; y < yb; y++) {
        const uint32_t* src = &bgScaled.px[(size_t)(y - bgY) * bgScaled.w];
        for (int x = xa; x < xb; x++) {
            uint32_t p = src[x - bgX];
            uint32_t a = p >> 24;
            if (a == 255) { base[y * stride + x] = p; continue; }
            uint32_t d = base[y * stride + x], o = 0xff000000u;
            for (int sh = 0; sh < 24; sh += 8)
                o |= ((((p >> sh) & 255) * a + ((d >> sh) & 255) * (255 - a)) / 255) << sh;
            base[y * stride + x] = o;
        }
    }
}

void LcdScreen::drawSegments(uint32_t* fb, int stride, int fbW, int fbH, const uint8_t* segState, float ghost) const {
    const int g = (int)(ghost * 256);
    for (const Segment& s0 : segs) {
        Segment const& sg = s0; const int sx0 = sg.x + offX, sy0 = sg.y + offY;
        const int mul = segState[sg.key] ? 256 : g;
        if (mul <= 0) continue;
        const uint32_t cr = sg.color & 255, cg = (sg.color >> 8) & 255, cb = (sg.color >> 16) & 255;
        if (scX != 1 || scY != 1) {   // stretched: each screen dot takes the shape's dot it came from
            const float cx = boxX + boxW * 0.5f + offX, cy = boxY + boxH * 0.5f + offY;
            const int xa = std::max((int)floorf(cx + (sx0 - cx) * scX), 0), xb = std::min((int)ceilf(cx + (sx0 + sg.w - cx) * scX), fbW);
            const int ya = std::max((int)floorf(cy + (sy0 - cy) * scY), 0), yb = std::min((int)ceilf(cy + (sy0 + sg.h - cy) * scY), fbH);
            for (int y = ya; y < yb; y++) {
                const int sy = (int)floorf((y + 0.5f - cy) / scY + cy) - sy0; if (sy < 0 || sy >= sg.h) continue;
                const uint8_t* al = &sg.alpha[(size_t)sy * sg.w]; uint32_t* row = fb + y * stride;
                for (int x = xa; x < xb; x++) {
                    const int sx = (int)floorf((x + 0.5f - cx) / scX + cx) - sx0; if (sx < 0 || sx >= sg.w) continue;
                    uint32_t a = (al[sx] * mul) >> 8; if (!a) continue;
                    uint32_t d = row[x];
                    uint32_t r = (cr * a + (d & 255) * (255 - a)) / 255, gg = (cg * a + ((d >> 8) & 255) * (255 - a)) / 255, b = (cb * a + ((d >> 16) & 255) * (255 - a)) / 255;
                    row[x] = 0xff000000u | (b << 16) | (gg << 8) | r;
                }
            }
            continue;
        }
        const int xa = std::max(sx0, 0), xb = std::min(sx0 + sg.w, fbW);
        const int ya = std::max(sy0, 0), yb = std::min(sy0 + sg.h, fbH);
        for (int y = ya; y < yb; y++) {
            const uint8_t* al = &sg.alpha[(size_t)(y - sy0) * sg.w];
            uint32_t* row = fb + y * stride;
            for (int x = xa; x < xb; x++) {
                uint32_t a = (al[x - sx0] * mul) >> 8;
                if (!a) continue;
                uint32_t d = row[x];
                uint32_t r = (cr * a + (d & 255) * (255 - a)) / 255;
                uint32_t gg = (cg * a + ((d >> 8) & 255) * (255 - a)) / 255;
                uint32_t b = (cb * a + ((d >> 16) & 255) * (255 - a)) / 255;
                row[x] = 0xff000000u | (b << 16) | (gg << 8) | r;
            }
        }
    }
}
