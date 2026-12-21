// Text and simple marks on the screen, from a distance-field font (tools/map/font.py).
#pragma once
#include "gpu.hpp"
#include <string>
#include <string_view>
#include <unordered_map>

class Text {
public:
    bool init(Gpu& gpu, const std::string& font, VkFormat colour, std::string& error);
    void shutdown();
    ~Text() { shutdown(); }
    struct Style { float size = 14; uint32_t colour = 0xff202020, halo = 0; float spacing = 0; };   // colours 0xAABBGGRR
    float width(std::string_view s, const Style& st) const;
    void add(float x, float y, std::string_view s, const Style& st);                                // y is the baseline
    void box(float x0, float y0, float x1, float y1, uint32_t colour);
    void disc(float x, float y, float r, uint32_t colour, uint32_t ring);
    void draw(float w, float h);        // inside the last pass; empties the list
private:
    struct Quad { float box[4], uv[4]; uint32_t colour, halo; float soft; uint32_t kind; };
    struct Glyph { float advance, x0, y0, x1, y1, u0, v0, u1, v1; };
    Gpu* gpu_ = nullptr;
    Image atlas_;
    float range_ = 0;                   // field change per em
    std::unordered_map<uint32_t, Glyph> glyphs_;
    std::vector<Quad> quads_;
    VkDescriptorSetLayout setLayout_ = VK_NULL_HANDLE;
    VkDescriptorSet set_ = VK_NULL_HANDLE;
    VkPipelineLayout layout_ = VK_NULL_HANDLE;
    VkPipeline pipeline_ = VK_NULL_HANDLE;
};
