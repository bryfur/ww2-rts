// Text and simple marks on the screen, from distance-field fonts (tools/map/font.py).
#pragma once
#include "gpu.hpp"
#include <span>
#include <string>
#include <string_view>
#include <unordered_map>

class Text {
public:
    enum Face : uint8_t { Map, Typewriter, Sign, Headline, Print, Title, kFaces };      // the map's lettering, the interface's two, a newspaper's: its bold and its text, and our own for titles (tools/ui/letters.py), which has the devices of the emblems from U+E000
    bool init(Gpu& gpu, const std::string& font, Format colour, std::string& error);
    void shutdown();
    ~Text() { shutdown(); }
    struct Style { float size = 14; uint32_t colour = 0xff202020, halo = 0; float spacing = 0; Face face = Map; bool worn = false; };   // colours 0xAABBGGRR
    float width(std::string_view s, const Style& st) const;
    bool has(Face f, uint32_t c) const { return glyphs_[f].count(c) != 0; }        // that face itself, not one that stands in for it
    void add(float x, float y, std::string_view s, const Style& st);                                // y is the baseline
    void box(float x0, float y0, float x1, float y1, uint32_t colour);
    void disc(float x, float y, float r, uint32_t colour, uint32_t ring);
    // A straight stroke whose thickness runs from w0 to w1 (0 makes a point: an arrow head or a triangle). `along` is how
    // far down a longer line it starts, so that dashes and the pencil's grain carry on from piece to piece.
    struct Pen { uint32_t colour = 0xff202020, halo = 0; float haloWidth = 0, dash = 0; bool pencil = false; };
    void line(float x0, float y0, float x1, float y1, float w0, float w1, const Pen& p, float along = 0);
    void line(float x0, float y0, float x1, float y1, float w, uint32_t colour) { line(x0, y0, x1, y1, w, w, {colour}); }
    void frame(float x0, float y0, float x1, float y1, float w, uint32_t colour);
    void paper(float x0, float y0, float x1, float y1, uint32_t colour, float shadow, float scale, float seed);   // a sheet lying on the map
    void shade(float x0, float y0, float x1, float y1, uint32_t from, uint32_t to, bool down = false);         // one colour going over into another, to the right or down
    // A round field with the colours of a country, in a ring: `cut` says how they lie (shaders/text.frag, kind 10).
    void badge(float x, float y, float r, int cut, uint32_t a, uint32_t b, uint32_t c, uint32_t ring);
    // Photographs, grey, all kPhotoWide x kPhotoHigh, in so many places on the card: src/render/photos.hpp says which lies where. photo() only outside the passes.
    static constexpr int kPhotos = 4, kPhotoWide = 1152, kPhotoHigh = 768;
    void photo(int place, const unsigned char* grey);
    // One of them, cut to the box as `uv` (corners, 0..1) says: printed on the paper under it, in its ink, or as a print of its own with a white border.
    void photo(float x0, float y0, float x1, float y1, int place, const float uv[4], uint32_t ink, uint32_t paper, bool print = false);
    void draw(float w, float h, bool again = false);        // inside the last pass; empties the list, or not if it is to be drawn once more
    // What has been added since a moment can be moved and faded as one piece, and kept: papers that slide.
    struct Quad { float box[4], uv[4]; uint32_t colour, halo; float soft; uint32_t kind; };
    using Piece = std::vector<Quad>;
    size_t size() const { return quads_.size(); }
    Piece piece(size_t from) const { return {quads_.begin() + long(from), quads_.end()}; }
    void add(const Piece& p, float dx, float dy, float alpha) { const size_t from = size(); quads_.insert(quads_.end(), p.begin(), p.end()), shift(from, dx, dy, alpha); }
    void shift(size_t from, float dx, float dy, float alpha) {
        auto fade = [&](uint32_t c) { return (c & 0xffffff) | uint32_t(float(c >> 24) * alpha) << 24; };
        for (size_t i = from; i < quads_.size(); ++i) { Quad& q = quads_[i]; q.box[0] += dx, q.box[2] += dx, q.box[1] += dy, q.box[3] += dy, q.colour = fade(q.colour), q.halo = fade(q.halo); }
    }
private:
    struct Glyph { float advance, x0, y0, x1, y1, u0, v0, u1, v1; };
    static std::span<const unsigned char> builtIn(int face);
    const Glyph* glyph(Face f, uint32_t c) const;
    Gpu* gpu_ = nullptr;
    Image atlas_, photos_;
    float range_[kFaces] = {};          // field change per em
    std::unordered_map<uint32_t, Glyph> glyphs_[kFaces];
    std::vector<Quad> quads_;
    Textures set_, album_;
    Pipeline pipeline_;
};
