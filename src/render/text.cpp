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

bool Text::init(Gpu& gpu, const std::string& font, VkFormat colour, std::string& error) {
    std::ifstream f(font, std::ios::binary);
    std::vector<char> b((std::istreambuf_iterator<char>(f)), {});
    if (b.size() < 24 || std::memcmp(b.data(), "WW2FNT1", 8)) { error = "cannot read " + font; return false; }
    uint32_t n, w, h;
    std::memcpy(&n, &b[8], 4), std::memcpy(&w, &b[12], 4), std::memcpy(&h, &b[16], 4), std::memcpy(&range_, &b[20], 4);
    if (b.size() != 24 + size_t(n) * 40 + size_t(w) * h) { error = font + " has the wrong size"; return false; }
    for (uint32_t i = 0; i < n; ++i) {
        uint32_t c;
        Glyph g;
        std::memcpy(&c, &b[24 + i * 40], 4), std::memcpy(&g, &b[28 + i * 40], 36);
        glyphs_[c] = g;
    }
    gpu_ = &gpu;
    atlas_ = gpu.image(w, h, 1, VK_FORMAT_R8_UNORM, VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT);
    Buffer s = gpu.buffer(size_t(w) * h, VK_BUFFER_USAGE_TRANSFER_SRC_BIT, true);
    std::memcpy(s.map, &b[24 + size_t(n) * 40], size_t(w) * h);
    gpu.now([&](VkCommandBuffer c) {
        gpu.toGeneral(atlas_);
        VkBufferImageCopy r{};
        r.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1}, r.imageExtent = {w, h, 1};
        vkCmdCopyBufferToImage(c, s.handle, atlas_.handle, VK_IMAGE_LAYOUT_GENERAL, 1, &r);
    });
    gpu.destroy(s);
    setLayout_ = gpu.setLayout(1), set_ = gpu.set(setLayout_);
    gpu.write(set_, 0, atlas_, Gpu::Linear);
    layout_ = gpu.layout(16, setLayout_);
    PipelineInfo p{text_vert, text_frag, layout_, colour};
    p.write = false, p.blend = true;
    pipeline_ = gpu.pipeline(p);
    return true;
}
void Text::shutdown() {
    if (!gpu_) return;
    gpu_->waitIdle();
    gpu_->destroy(atlas_);
    vkDestroyPipeline(gpu_->device, pipeline_, nullptr), vkDestroyPipelineLayout(gpu_->device, layout_, nullptr), vkDestroyDescriptorSetLayout(gpu_->device, setLayout_, nullptr);
    gpu_ = nullptr;
}
float Text::width(std::string_view s, const Style& st) const {
    float w = 0;
    while (!s.empty()) {
        auto it = glyphs_.find(next(s));
        if (it != glyphs_.end()) w += (it->second.advance + st.spacing) * st.size;
    }
    return w - st.spacing * st.size;
}
void Text::add(float x, float y, std::string_view s, const Style& st) {
    if (!(st.colour >> 24)) return;
    while (!s.empty()) {
        auto it = glyphs_.find(next(s));
        if (it == glyphs_.end()) continue;
        const Glyph& g = it->second;
        if (g.x1 > g.x0)
            quads_.push_back({{x + g.x0 * st.size, y + g.y0 * st.size, x + g.x1 * st.size, y + g.y1 * st.size}, {g.u0, g.v0, g.u1, g.v1}, st.colour, st.halo, range_ / st.size, 0});
        x += (g.advance + st.spacing) * st.size;
    }
}
void Text::box(float x0, float y0, float x1, float y1, uint32_t c) { quads_.push_back({{x0, y0, x1, y1}, {}, c, 0, 0, 1}); }
void Text::disc(float x, float y, float r, uint32_t c, uint32_t ring) {
    float R = r / 0.36f;
    quads_.push_back({{x - R / 2, y - R / 2, x + R / 2, y + R / 2}, {0, 0, 1, 1}, c, ring, 1 / R, 2});
}
void Text::draw(float w, float h) {
    if (quads_.empty()) return;
    Slice s = gpu_->alloc(quads_.size() * sizeof(Quad));
    std::memcpy(s.map, quads_.data(), quads_.size() * sizeof(Quad));
    struct { VkDeviceAddress quads; float w, h; } push{s.address, w, h};
    VkCommandBuffer c = gpu_->cmd;
    vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pipeline_);
    vkCmdBindDescriptorSets(c, VK_PIPELINE_BIND_POINT_GRAPHICS, layout_, 0, 1, &set_, 0, nullptr);
    vkCmdPushConstants(c, layout_, VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0, sizeof push, &push);
    vkCmdDraw(c, uint32_t(quads_.size()) * 6, 1, 0, 0);
    quads_.clear();
}
