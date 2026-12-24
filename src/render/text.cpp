#include "text.hpp"
#include <cstring>
#include <fstream>
#include "text_vert.h"
#include "text_frag.h"

static uint32_t next(std::string_view& s) {             // one UTF-8 character
    auto b = uint8_t(s[0]);
    size_t n = b < 0x80 ? 1 : b < 0xe0 ? 2 : b < 0xf0 ? 3 : 4;
    if (n > s.size()) n = s.size();
    uint32_t c = n == 1 ? b : b & (0xffu >> (n + 1));
    for (size_t i = 1; i < n; ++i) c = c << 6 | (uint8_t(s[i]) & 63u);
    s.remove_prefix(n);
    return c;
}

static constexpr uint32_t kPhotoMips = 5;            // small enough for a picture beside a paper

bool Text::init(Gpu& gpu, const std::string& font, Format colour, std::string& error) {
    std::ifstream f(font, std::ios::binary);
    std::vector<unsigned char> own((std::istreambuf_iterator<char>(f)), {}), pixels;
    uint32_t w = 0, h = 0;
    for (int face = 0; face < kFaces; ++face) {                 // the atlases go below one another in a single image
        std::span<const unsigned char> b = face ? builtIn(face) : std::span<const unsigned char>(own);
        if (b.size() < 24 || std::memcmp(b.data(), "WW2FNT1", 8)) { error = "cannot read " + font; return false; }
        uint32_t n, aw, ah;
        std::memcpy(&n, &b[8], 4), std::memcpy(&aw, &b[12], 4), std::memcpy(&ah, &b[16], 4), std::memcpy(&range_[face], &b[20], 4);
        if (b.size() != 24 + size_t(n) * 40 + size_t(aw) * ah || (w && aw != w)) { error = font + " has the wrong size"; return false; }
        for (uint32_t i = 0; i < n; ++i) {
            uint32_t c;
            Glyph g;
            std::memcpy(&c, &b[24 + i * 40], 4), std::memcpy(&g, &b[28 + i * 40], 36);
            g.v0 = g.v0 * float(ah) + float(h), g.v1 = g.v1 * float(ah) + float(h);
            glyphs_[face][c] = g;
        }
        pixels.insert(pixels.end(), b.begin() + 24 + long(n) * 40, b.end());
        w = aw, h += ah;
    }
    for (auto& m : glyphs_) for (auto& [c, g] : m) g.v0 /= float(h), g.v1 /= float(h);
    gpu_ = &gpu;
    atlas_ = gpu.image({.width = w, .height = h, .format = Format::R8});
    gpu.write(atlas_, {.width = w, .height = h}, pixels.data(), pixels.size());
    set_ = gpu.textures({&atlas_});
    photos_ = gpu.image({.width = kPhotoWide, .height = kPhotoHigh, .layers = kPhotos, .mips = kPhotoMips, .format = Format::R8, .array = true});
    for (int k = 0; k < kPhotos; ++k) photo(k, std::vector<unsigned char>(size_t(kPhotoWide) * kPhotoHigh, 128).data());
    album_ = gpu.textures({&photos_});
    PipelineInfo p{.vert = text_vert, .frag = text_frag, .buffers = 1, .textures = {set_, album_}, .colour = colour, .write = false, .blend = true};
    pipeline_ = gpu.pipeline(p);
    return true;
}
void Text::shutdown() {
    if (!gpu_) return;
    gpu_->destroy(atlas_), gpu_->destroy(photos_), gpu_->destroy(set_), gpu_->destroy(album_), gpu_->destroy(pipeline_);
    gpu_ = nullptr;
}
const Text::Glyph* Text::glyph(Face f, uint32_t c) const {       // a letter the face lacks comes from the map's
    auto it = glyphs_[f].find(c);
    if (it != glyphs_[f].end()) return &it->second;
    it = glyphs_[Map].find(c);
    return it == glyphs_[Map].end() ? nullptr : &it->second;
}
float Text::width(std::string_view s, const Style& st) const {
    float w = 0;
    while (!s.empty())
        if (const Glyph* g = glyph(st.face, next(s))) w += (g->advance + st.spacing) * st.size;
    return w - st.spacing * st.size;
}
void Text::add(float x, float y, std::string_view s, const Style& st) {
    if (!(st.colour >> 24)) return;
    while (!s.empty()) {
        const uint32_t c = next(s);
        const Glyph* g = glyph(st.face, c);
        if (!g) continue;
        if (g->x1 > g->x0)
            quads_.push_back({{x + g->x0 * st.size, y + g->y0 * st.size, x + g->x1 * st.size, y + g->y1 * st.size}, {g->u0, g->v0, g->u1, g->v1}, st.colour, st.halo, range_[has(st.face, c) ? st.face : Map] / st.size, st.worn ? 8u : 0u});
        x += (g->advance + st.spacing) * st.size;
    }
}
void Text::box(float x0, float y0, float x1, float y1, uint32_t c) { quads_.push_back({{x0, y0, x1, y1}, {}, c, 0, 0, 1}); }
void Text::disc(float x, float y, float r, uint32_t c, uint32_t ring) {
    float R = r / 0.36f;
    quads_.push_back({{x - R / 2, y - R / 2, x + R / 2, y + R / 2}, {0, 0, 1, 1}, c, ring, 1 / R, 2});
}
void Text::line(float x0, float y0, float x1, float y1, float w0, float w1, const Pen& p, float along) {
    quads_.push_back({{x0, y0, x1, y1}, {w0 / 2, w1 / 2, p.dash, along}, p.colour, p.halo, p.haloWidth, p.pencil ? 4u : 3u});
}
void Text::frame(float x0, float y0, float x1, float y1, float w, uint32_t c) {
    box(x0, y0, x1, y0 + w, c), box(x0, y1 - w, x1, y1, c), box(x0, y0 + w, x0 + w, y1 - w, c), box(x1 - w, y0 + w, x1, y1 - w, c);
}
void Text::paper(float x0, float y0, float x1, float y1, uint32_t c, float shadow, float scale, float seed) {
    quads_.push_back({{x0, y0, x1, y1}, {scale, seed, 0, 0}, c, 0, shadow, 5});
}
void Text::shade(float x0, float y0, float x1, float y1, uint32_t from, uint32_t to, bool down) { quads_.push_back({{x0, y0, x1, y1}, {0, 0, down ? 0.0f : 1.0f, down ? 1.0f : 0.0f}, from, to, 0, 9}); }
void Text::badge(float x, float y, float r, int cut, uint32_t a, uint32_t b, uint32_t c, uint32_t ring) {
    const float R = r * 1.12f;                                  // room for its shadow
    quads_.push_back({{x - R, y - R, x + R, y + R}, {float(cut), float(c & 0xffffff), float(ring & 0xffffff), 0}, a, b, 1 / r, 10});
}
void Text::photo(int place, const unsigned char* grey) {
    std::vector<unsigned char> b(grey, grey + size_t(kPhotoWide) * kPhotoHigh), half;
    for (uint32_t m = 0, w = kPhotoWide, h = kPhotoHigh; m < kPhotoMips; ++m, w /= 2, h /= 2) {
        gpu_->write(photos_, {.layer = uint32_t(place), .mip = m, .width = w, .height = h}, b.data(), b.size());
        half.resize(size_t(w / 2) * (h / 2));
        for (uint32_t y = 0; y < h / 2; ++y) for (uint32_t x = 0; x < w / 2; ++x) half[size_t(y) * (w / 2) + x] = uint8_t((b[size_t(2 * y) * w + 2 * x] + b[size_t(2 * y) * w + 2 * x + 1] + b[size_t(2 * y + 1) * w + 2 * x] + b[size_t(2 * y + 1) * w + 2 * x + 1] + 2) / 4);
        b.swap(half);
    }
}
void Text::photo(float x0, float y0, float x1, float y1, int place, const float uv[4], uint32_t ink, uint32_t paper, bool print) {
    quads_.push_back({{x0, y0, x1, y1}, {uv[0], uv[1], uv[2], uv[3]}, ink, paper, float(place), print ? 7u : 6u});
}
void Text::draw(float w, float h, bool again) {
    if (quads_.empty()) return;
    auto s = gpu_->alloc<Quad>(quads_.size());
    std::memcpy(s.map, quads_.data(), quads_.size() * sizeof(Quad));
    const struct { float w, h; } push{w, h};
    gpu_->use(pipeline_, {&s.buffer}, {set_, album_});
    gpu_->constants(push);
    gpu_->draw(uint32_t(quads_.size()) * 6, 1, s.first * 6);
    if (!again) quads_.clear();
}
