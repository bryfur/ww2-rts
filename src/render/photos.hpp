// The photographs of data/pictures: which of them lie on the graphics card. They are read when somebody first wants to see one, by a thread of its own; in a browser they
// come from the server only then (docs/webgpu.md). What they show and when they are taken: data/pictures/pictures.tsv, src/ui/moments.cpp.
#pragma once
#include "text.hpp"
#include <future>
#include <string>
#include <vector>

class Photos {
public:
    void init(const std::string& folder) { folder_ = folder; }
    void update(Text& t);                                       // once a frame, outside the passes: what has been read goes to the card
    int place(const std::string& name);                         // where it lies on the card, for Text::photo(); -1: not here yet. It takes the place of the one not asked for the longest
    bool settled() const { for (auto& p : places_) if (p.coming.valid()) return false; return true; }

private:
    struct Place { std::string name; bool here = false; uint64_t asked = 0; std::future<std::vector<unsigned char>> coming; };
    Place places_[Text::kPhotos];
    std::string folder_;
    uint64_t frame_ = 1;
};
