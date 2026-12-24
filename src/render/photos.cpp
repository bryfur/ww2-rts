#include "photos.hpp"
#include "map/source.hpp"
#define STB_IMAGE_IMPLEMENTATION
#define STB_IMAGE_STATIC
#define STBI_ONLY_JPEG
#define STBI_NO_STDIO
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wunused-function"
#pragma GCC diagnostic ignored "-Wsign-compare"
#include <stb_image.h>
#pragma GCC diagnostic pop
#include <chrono>

static std::vector<unsigned char> develop(const std::string& file) {
    const std::vector<uint8_t> b = map::readAside(file);
    int w = 0, h = 0, n = 0;
    std::vector<unsigned char> out;
    if (stbi_uc* px = b.empty() ? nullptr : stbi_load_from_memory(b.data(), int(b.size()), &w, &h, &n, 1)) {
        if (w == Text::kPhotoWide && h == Text::kPhotoHigh) out.assign(px, px + size_t(w) * size_t(h));
        stbi_image_free(px);
    }
    if (out.empty()) fprintf(stderr, "%s: no photograph of %d x %d\n", file.c_str(), Text::kPhotoWide, Text::kPhotoHigh);
    return out;
}
void Photos::update(Text& t) {
    ++frame_;
    for (int i = 0; i < Text::kPhotos; ++i) if (Place& p = places_[i]; p.coming.valid() && p.coming.wait_for(std::chrono::seconds(0)) == std::future_status::ready)
        if (const auto grey = p.coming.get(); !grey.empty()) t.photo(i, grey.data()), p.here = true;       // without one its frame stays empty
}
int Photos::place(const std::string& name) {
    if (name.empty()) return -1;
    int old = -1;
    for (int i = 0; i < Text::kPhotos; ++i) {
        if (places_[i].name == name) { places_[i].asked = frame_; return places_[i].here ? i : -1; }
        if (!places_[i].coming.valid() && places_[i].asked + 2 < frame_ && (old < 0 || places_[i].asked < places_[old].asked)) old = i;
    }
    if (old >= 0) places_[old].name = name, places_[old].here = false, places_[old].asked = frame_, places_[old].coming = std::async(std::launch::async, develop, folder_ + "/" + name + ".jpg");
    return -1;
}
