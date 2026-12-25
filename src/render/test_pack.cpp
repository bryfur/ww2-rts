// The file of models: that a damaged one is refused, and that a whole one is sound. Usage: test_pack [FILE]; without a file it
// looks where the game looks, and passes if there is none, since the game runs without it too.
#include <algorithm>
#include "pack.cpp"
#include "shelf.hpp"
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>

// Three places for six things: what covers most is there, what is few is told of, nothing goes to and fro.
static bool shelf() {
    render::Shelf s;
    s.start(6, 3);
    int moves = 0;
    auto show = [&](const float (&pixels)[6], int pictures) {
        for (int n = 0; n < pictures; ++n) {
            for (size_t i = 0; i < 6; ++i) if (pixels[i] > 0) s.see(i, pixels[i]);
            s.picture(1 / 60.0f, 0);
            int32_t gone;
            for (int32_t i; (i = s.take()) >= 0;) moves += s.put(size_t(i), gone);
        }
    };
    bool good = true;
    auto must = [&](bool b, const char* what) { if (!b) printf("FAIL shelf: %s\n", what), good = false; };
    show({10, 20, 30, 0, 0, 0}, 5);
    must(s.here(0) && s.here(1) && s.here(2) && moves == 3 && !s.starved, "what is wanted comes while there is room");
    show({10, 20, 30, 15, 0, 0}, 100);
    must(!s.here(3) && s.starved == 1 && moves == 3, "a little more than another is no reason to change places, and it is told");
    show({10, 20, 30, 0, 100, 0}, 5);
    must(s.here(4) && !s.here(0) && s.here(2) && moves == 4, "much more takes the place of the least");
    show({10, 20, 30, 0, 100, 0}, 200);
    must(moves == 4, "and there it stays");
    show({0, 0, 0, 0, 0, 1}, 1);
    must(!s.here(5), "what has just gone out of sight keeps its place for a while");
    show({0, 0, 0, 0, 0, 1}, 600);
    must(s.here(5) && !s.starved, "and then gives way");
    render::Shelf ahead;
    ahead.start(6, 5, 1);
    for (int n = 0; n < 50; ++n) {
        ahead.picture(1 / 60.0f, 4);
        int32_t gone;
        for (int32_t i; (i = ahead.take()) >= 0;) ahead.put(size_t(i), gone), must(i > 0, "what stands elsewhere is never fetched");
    }
    must(ahead.here(1) && ahead.here(5) && !ahead.here(0), "with nothing asked for the rest is read ahead");
    return good;
}

int main(int argc, char** argv) {
    if (!shelf()) return 1;

    using render::Pack;
    if (argc == 3 && std::string(argv[1]) == "--names") {       // for tools/assets/state
        Pack p;
        std::string error;
        if (!p.open(argv[2], error)) { fprintf(stderr, "%s\n", error.c_str()); return 1; }
        for (auto& m : p.models) {
            printf("%s", p.text(m.name));
            for (uint32_t l = 0; l < m.levels; ++l) printf("\t%u", p.levels[m.level + l].indices / 3);
            printf("\n");
        }
        return 0;
    }
    int bad = 0;
    auto fail = [&](const std::string& s) { printf("FAIL %s\n", s.c_str()), ++bad; };
    std::string error;
    Pack none;
    if (none.open("/nowhere/models.pack", error) || none.find("Pz4") >= 0) fail("a file that is not there was opened");
    const char* e = std::getenv("WW2_MODELS");
    const char* d = std::getenv("WW2_DATA");
    const std::string file = argc > 1 ? argv[1] : e ? e : std::string(d ? d : ".") + "/models.pack";
    Pack p;
    if (!p.open(file, error)) {
        printf("%s\n", error.c_str());
        return bad || error.find("not there") == std::string::npos;
    }
    // Cut short, or with a byte changed: refused or, in a texture, noticed when it is read.
    {
        FILE* f = fopen(file.c_str(), "rb");
        std::vector<char> all;
        for (char b[65536]; size_t n = fread(b, 1, sizeof b, f);) all.insert(all.end(), b, b + n);
        fclose(f);
        const std::string tmp = (std::filesystem::temp_directory_path() / ("test_pack." + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()))).string();
        auto broken = [&](size_t length, size_t at) {
            std::vector<char> c(all.begin(), all.begin() + long(length));
            if (at < c.size()) c[at] = char(c[at] ^ 0x5a);
            FILE* o = fopen(tmp.c_str(), "wb");
            fwrite(c.data(), 1, c.size(), o), fclose(o);
            Pack q;
            if (!q.open(tmp, error)) return true;
            std::vector<uint8_t> b;
            bool good = true;
            for (auto l : {Pack::Vertices, Pack::Indices, Pack::Poses}) for (uint32_t k = 0; k < (l == Pack::Poses ? 1 : q.chunks.size()); ++k) b.resize(q.size(l)), good &= b.empty() || q.read(l, k, b.data());
            b.resize(q.pageBytes());
            for (uint32_t k = 0; k < q.pages; ++k) good &= q.read(Pack::Base, k, b.data()) && q.read(Pack::Surface, k, b.data());
            b.resize(q.size(Pack::Tiny));
            good &= b.empty() || q.read(Pack::Tiny, 0, b.data());
            return !good;
        };
        if (!broken(all.size() / 2, ~size_t(0))) fail("half a file was taken for a whole one");
        for (size_t k = 1; k < 24; ++k) if (!broken(all.size(), all.size() * k / 24 + 7)) fail("a changed byte at " + std::to_string(all.size() * k / 24 + 7) + " went unnoticed");
        std::remove(tmp.c_str());
    }
    std::vector<uint16_t> index(p.size(Pack::Indices) / 2);
    std::vector<Pack::Vertex> vertex(p.size(Pack::Vertices) / sizeof(Pack::Vertex));
    if (!p.shapes(vertex.data(), index.data())) fail("meshes cannot be read");
    size_t triangles[Pack::kFinest] = {};
    for (auto& m : p.models) {
        const std::string name = p.text(m.name);
        const uint32_t bones = m.skeleton == 0xffff ? m.parts : p.skeletons[m.skeleton].bones;
        for (uint32_t l = 0; l < m.levels; ++l) {
            const auto& q = p.levels[m.level + l];
            triangles[l] += q.indices / 3;
            if (l && q.indices > p.levels[m.level + l - 1].indices) fail(name + ": level " + std::to_string(l) + " is finer than the one before");
            for (uint32_t k = 0; k < q.indices; ++k) if (index[q.index + k] >= q.vertices) { fail(name + ": an index points outside"); break; }
            for (uint32_t k = 0; k < q.vertices; ++k) if (vertex[size_t(q.vertex) + k].bone[0] >= bones || vertex[size_t(q.vertex) + k].bone[1] >= bones) { fail(name + ": a part or bone that is not there"); break; }
        }
        const float w = std::max(m.foot[3] - m.foot[0], m.foot[4] - m.foot[1]), h = m.foot[5] - m.foot[2];
        const bool mark = name.rfind("Landmark_", 0) == 0;       // the Eiffel Tower is 312 m high, the airport of Tempelhof 1,080 m long
        if (!(w > 0.05f && w < (mark ? 1100 : m.kind == Pack::Ship || m.kind == Pack::Big ? 300 : 120) && h > (m.kind == Pack::Big ? -0.01f : 0.004f) && h < (mark ? 320 : 160))) fail(name + " is " + std::to_string(w) + " m long and " + std::to_string(h) + " m high");
        float at[3], ahead[3], up[3];
        bool fires = false;                                     // limbers and nets are of the same class
        for (uint32_t k = 0; k < m.parts; ++k) fires |= p.parts[m.part + k].moves == Pack::Elevates || p.parts[m.part + k].moves == Pack::Barrel;
        if (!fires) continue;
        if (m.kind == Pack::Ship) for (uint32_t k = 0; k < m.places; ++k) {     // each gun that can bear points where all are told to, rises and comes back
            const Pack::Place& q = p.places[m.place + k];
            const char* what = p.text(q.name);
            if (std::strncmp(what, "muzzle", 6)) continue;
            int turret = q.part;
            while (turret >= 0 && p.parts[m.part + uint32_t(turret)].moves != Pack::Turret) turret = p.parts[m.part + uint32_t(turret)].parent;
            if (turret < 0) continue;                           // in the ship's side
            const Pack::Part& t = p.parts[m.part + uint32_t(turret)];
            const float rest = std::atan2(q.ahead[1], q.ahead[0]);
            auto turn = [](float a) { return a - 6.2831853f * std::round(a / 6.2831853f); };
            if (std::fabs(turn(rest - std::atan2(t.ahead[1], t.ahead[0]))) > 0.02f) { fail(name + ": " + what + " does not look where its turret does"); continue; }
            for (int s = 0; s < 24; ++s) {
                const float bearing = float(s) * 0.2618f - 3.1f, off = turn(bearing - rest);
                p.place(p.find(name), what, {bearing, 0, 0, 0}, at, ahead);
                const float looks = std::atan2(ahead[1], ahead[0]);
                if (off > t.least && off < t.most ? std::fabs(turn(looks - bearing)) > 0.02f : (off < t.least - 0.34f || off > t.most + 0.34f) && std::fabs(turn(looks - rest)) > 0.02f) { fail(name + ": " + what + " looks to " + std::to_string(looks) + ", told " + std::to_string(bearing)); break; }
                p.place(p.find(name), what, {bearing, 0.3f, 0, 0}, up, ahead);
                if (up[2] < at[2] - 0.001f) { fail(name + ": " + what + " sinks when it should rise"); break; }
                p.place(p.find(name), what, {bearing, 0, 1, 0}, up, ahead);
                if ((up[0] - at[0]) * ahead[0] + (up[1] - at[1]) * ahead[1] > 0.001f) { fail(name + ": " + what + " recoils forward"); break; }
            }
        }
        if (m.kind == Pack::Gun && !p.place(p.find(name), "muzzle", {}, at, ahead)) fail(name + " is a gun without a muzzle");
        else if (m.kind == Pack::Gun && ahead[0] < 0.2f) fail(name + " does not point forward");
        else if (m.kind == Pack::Gun && p.place(p.find(name), "muzzle", {0, 0.3f, 0, 0}, up, nullptr) && up[2] < at[2] - 0.001f) fail(name + ": its muzzle sinks when it should rise");
    }
    printf("%zu models, %zu, %zu, %zu, %zu and %zu triangles by level, %zu movements, %u texture pages: %s\n", p.models.size(), triangles[0], triangles[1], triangles[2], triangles[3], triangles[4], p.clips.size(), p.pages, bad ? "BAD" : "good");
    return bad > 0;
}
