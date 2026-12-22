// Pick roads, waterways, rail and a few kinds of places out of OpenStreetMap extracts (.osm.pbf).
//     g++ -O2 -std=c++20 osm.cpp -lz -o osm;  osm OUTDIR THREADS FILE...
// Two passes over the files: ways first, then the positions of the nodes they use. Ways at the edge of two extracts
// are in both, so they are sorted by id and the second copy dropped.
#include "osm.hpp"
#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstring>
#include <mutex>
#include <string_view>
#include <thread>
#include <zlib.h>
using namespace osm;
using sv = std::string_view;

struct Pb {                                                     // one protobuf message
    const uint8_t *p, *e;
    uint32_t f = 0, w = 0;
    uint64_t v = 0;                                             // varint value, or length of `d`
    const uint8_t* d = nullptr;
    static uint64_t var(const uint8_t*& p) {
        uint64_t r = 0;
        for (int s = 0;; s += 7) { uint8_t b = *p++; r |= uint64_t(b & 127) << s; if (b < 128) return r; }
    }
    bool next() {
        if (p >= e) return false;
        uint64_t k = var(p);
        f = uint32_t(k >> 3), w = uint32_t(k & 7);
        if (w == 0) v = var(p);
        else if (w == 2) v = var(p), d = p, p += v;
        else if (w == 1) p += 8;
        else if (w == 5) p += 4;
        else { fprintf(stderr, "bad protobuf\n"); exit(1); }
        return true;
    }
    Pb sub() const { return {d, d + v}; }
};
int64_t zig(uint64_t v) { return int64_t(v >> 1) ^ -int64_t(v & 1); }

struct File { int fd; std::vector<std::pair<uint64_t, uint32_t>> blobs; };
std::vector<File> files;
std::vector<std::pair<int, size_t>> work;                       // file, blob

void inflateBlob(const File& f, size_t i, std::vector<uint8_t>& in, std::vector<uint8_t>& out) {
    auto [at, n] = f.blobs[i];
    in.resize(n);
    if (pread(f.fd, in.data(), n, off_t(at)) != ssize_t(n)) { perror("read"); exit(1); }
    Pb b{in.data(), in.data() + n};
    size_t raw = 0;
    while (b.next()) {
        if (b.f == 2) raw = b.v;
        else if (b.f == 1) out.assign(b.d, b.d + b.v);
        else if (b.f == 3) {
            out.resize(raw);
            uLongf z = raw;
            if (uncompress(out.data(), &z, b.d, b.v) != Z_OK || z != raw) { fprintf(stderr, "bad blob\n"); exit(1); }
        } else if (b.f > 3) { fprintf(stderr, "unknown compression %u\n", b.f); exit(1); }
    }
}

using Tags = std::vector<std::pair<sv, sv>>;
sv get(const Tags& t, sv k) { for (auto& [a, b] : t) if (a == k) return b; return {}; }
int number(sv s) { int v = 0; for (char c : s) { if (c < '0' || c > '9') break; v = std::min(99999999, v * 10 + c - '0'); } return v; }
int year(const Tags& t) {
    for (sv k : {sv("start_date"), sv("opening_date"), sv("construction_date"), sv("year_of_construction")})
        if (sv s = get(t, k); s.size() >= 4) {
            if (s[0] == 'C' && s.size() == 3) return number(s.substr(1)) * 100 - 50;
            size_t i = s.find_first_of("12");
            if (i != sv::npos && s.size() - i >= 4 && isdigit(s[i + 1]) && isdigit(s[i + 2]) && (isdigit(s[i + 3]))) return number(s.substr(i, 4));
        }
    return 0;
}
int decimetres(sv s) {
    if (s.empty() || !isdigit(s[0])) return 0;
    double v = atof(std::string(s).c_str());
    return s.find('\'') != sv::npos ? int(v * 3.05) : v < 2000 ? int(v * 10) : 0;
}

int spotClass(const Tags& t) {
    sv v = get(t, "place");
    if (v == "city") return City;
    if (v == "town") return Town;
    if (v == "village") return Village;
    if (v == "hamlet" || v == "isolated_dwelling") return Hamlet;
    sv b = get(t, "building");
    if (get(t, "amenity") == "place_of_worship" || b == "church" || b == "cathedral" || b == "chapel" || b == "mosque" || b == "synagogue") {
        sv r = get(t, "religion");
        return r == "muslim" || b == "mosque" ? Mosque : r == "jewish" || b == "synagogue" ? Synagogue : r.empty() || r == "christian" ? int(Church) : -1;
    }
    v = get(t, "man_made");
    if (v == "windmill") return Windmill;
    if (v == "watermill") return Watermill;
    v = get(t, "historic");
    if (v == "castle") return Castle;
    if (v == "fort") return Fort;
    if (get(t, "military") == "bunker" || v == "bunker" || get(t, "building") == "bunker") return Bunker;
    if (v = get(t, "aeroway"); v == "aerodrome") return Airfield;
    return -1;
}

// Is this way one we keep? Fills everything but the nodes.
bool classify(const Tags& t, Way_& w) {
    sv h = get(t, "highway");
    if (!h.empty()) {
        w.kind = Way;
        if (h.ends_with("_link")) w.flags |= Link, h.remove_suffix(5);
        if (h == "motorway") w.cls = Motorway;
        else if (h == "trunk") w.cls = Trunk;
        else if (h == "primary") w.cls = Primary;
        else if (h == "secondary") w.cls = Secondary;
        else if (h == "tertiary") w.cls = Tertiary;
        else if (h == "unclassified" || h == "road") w.cls = Minor;
        else if (h == "residential" || h == "living_street") w.cls = Street;
        else if (h == "pedestrian") w.cls = Street, w.flags |= Pedestrian;
        else if (h == "track") w.cls = Track;
        else return false;
        if (get(t, "area") == "yes") return false;
        sv o = get(t, "oneway");
        if (o == "yes" || o == "1" || o == "-1" || o == "true") w.flags |= OneWay;
        if (get(t, "motorroad") == "yes" || get(t, "expressway") == "yes") w.flags |= MotorRoad;
        if (number(get(t, "lanes")) >= 3) w.flags |= Lanes3;
        if (sv j = get(t, "junction"); j == "roundabout" || j == "circular") w.flags |= Roundabout;
        if (!get(t, "tree_lined").empty() && get(t, "tree_lined") != "no") w.flags |= TreeLined;
        if (sv f = get(t, "ford"); !f.empty() && f != "no") w.flags |= Ford;
        if (number(get(t, "maxspeed")) >= 100) w.flags |= Fast;
        if (sv l = get(t, "lit"); !l.empty() && l != "no") w.flags |= Lit;
        if (sv l = get(t, "sidewalk"); !l.empty() && l != "no" && l != "none") w.flags |= Sidewalk;
        sv s = get(t, "surface");
        if (s.starts_with("asphalt") || s.starts_with("concrete") || s == "paved" || s == "paving_stones") w.flags |= Paved;
        else if (s == "sett" || s == "cobblestone" || s.starts_with("unhewn") || s == "cobblestone:flattened") w.flags |= Stone;
        else if (!s.empty()) w.flags |= Unpaved;
    } else if (sv v = get(t, "waterway"); !v.empty()) {
        w.kind = Water;
        if (v == "river") w.cls = River;
        else if (v == "canal") w.cls = Canal;
        else if (v == "stream") w.cls = Stream;
        else return false;
        if (get(t, "intermittent") == "yes") w.flags |= Intermittent;
    } else if (sv r = get(t, "railway"); !r.empty()) {
        if (r != "rail" && r != "narrow_gauge" && r != "disused" && r != "abandoned" && r != "light_rail") return false;
        if (!get(t, "service").empty()) return false;
        w.kind = Rail, w.cls = 0;
        if (r == "narrow_gauge") w.flags |= Narrow;
        if (r == "disused" || r == "abandoned") w.flags |= Gone;
    } else return false;
    if (sv b = get(t, "bridge"); !b.empty() && b != "no") w.flags |= Bridge;
    if (sv b = get(t, "tunnel"); !b.empty() && b != "no") w.flags |= Tunnel;
    if (sv b = get(t, "embankment"); !b.empty() && b != "no") w.flags |= Embankment;
    if (sv b = get(t, "cutting"); !b.empty() && b != "no") w.flags |= Cutting;
    if (sv l = get(t, "layer"); !l.empty() && l != "0") w.flags |= l[0] == '-' ? LayerDown : LayerUp;
    w.width = uint16_t(std::min(60000, decimetres(get(t, "width"))));
    w.year = uint16_t(year(t));
    return true;
}

struct Rec { Way_ w; std::vector<int64_t> dummy; };
struct Out {                                                    // one thread's finds
    std::vector<Way_> ways;
    std::vector<uint64_t> refAt, textAt;
    std::vector<int64_t> refs;
    std::string text;
    std::vector<std::pair<int64_t, SpotRec>> spots;            // node that gives the position, or -1 when known
};

constexpr uint64_t kIds = 1ull << 34;
std::vector<std::atomic<uint64_t>> used(kIds / 64);
std::vector<uint32_t> rankOf;                                   // nodes used before each 512 ids
uint32_t number(int64_t id) {
    size_t w = size_t(id) / 64, b = w / 8 * 8;
    uint32_t r = rankOf[b / 8];
    for (; b < w; ++b) r += uint32_t(__builtin_popcountll(used[b].load(std::memory_order_relaxed)));
    return r + uint32_t(__builtin_popcountll(used[w].load(std::memory_order_relaxed) & ((1ull << (id & 63)) - 1)));
}
bool isUsed(int64_t id) { return id >= 0 && uint64_t(id) < kIds && (used[size_t(id) / 64].load(std::memory_order_relaxed) >> (id & 63) & 1); }

SpotRec spot(const Tags& t, int cls) {
    SpotRec s{};
    s.cls = uint8_t(cls), s.people = uint32_t(number(get(t, "population"))), s.year = uint16_t(year(t));
    sv n = get(t, "name");
    size_t k = std::min(n.size(), sizeof s.name - 1);
    while (k && k < n.size() && (n[k] & 0xc0) == 0x80) --k;
    std::memcpy(s.name, n.data(), k);
    return s;
}

std::vector<Node> nodes;
void block(const std::vector<uint8_t>& raw, int pass, Out& o) {
    std::vector<sv> str;
    int64_t gran = 100, la0 = 0, lo0 = 0;
    for (Pb b{raw.data(), raw.data() + raw.size()}; b.next();) {
        if (b.f == 1) for (Pb s = b.sub(); s.next();) str.push_back({reinterpret_cast<const char*>(s.d), s.v});
        if (b.f == 17) gran = int64_t(b.v);
        if (b.f == 19) la0 = int64_t(b.v);
        if (b.f == 20) lo0 = int64_t(b.v);
    }
    Tags t;
    for (Pb b{raw.data(), raw.data() + raw.size()}; b.next();) {
        if (b.f != 2) continue;
        for (Pb g = b.sub(); g.next();) {
            if (g.f == 3 && pass == 1) {
                Way_ w{};
                Pb keys{}, vals{}, refs{};
                for (Pb m = g.sub(); m.next();) {
                    if (m.f == 1) w.id = int64_t(m.v);
                    if (m.f == 2) keys = m.sub();
                    if (m.f == 3) vals = m.sub();
                    if (m.f == 8) refs = m.sub();
                }
                t.clear();
                while (keys.p < keys.e) { auto a = Pb::var(keys.p), c = Pb::var(vals.p); t.push_back({str[a], str[c]}); }
                if (int c = spotClass(t); c >= Church) {
                    if (refs.p < refs.e) {
                        int64_t id = zig(Pb::var(refs.p));
                        used[size_t(id) / 64].fetch_or(1ull << (id & 63), std::memory_order_relaxed);
                        o.spots.push_back({id, spot(t, c)});
                    }
                    continue;
                }
                if (t.empty() || !classify(t, w)) continue;
                o.refAt.push_back(o.refs.size()), o.textAt.push_back(o.text.size());
                int64_t id = 0;
                while (refs.p < refs.e) {
                    id += zig(Pb::var(refs.p));
                    if (id < 0 || uint64_t(id) >= kIds) { fprintf(stderr, "node id too large\n"); exit(1); }
                    used[size_t(id) / 64].fetch_or(1ull << (id & 63), std::memory_order_relaxed);
                    o.refs.push_back(id), ++w.n;
                }
                sv n = get(t, "name"), r = get(t, "ref");
                n = n.substr(0, 120), r = r.substr(0, 40);
                o.text.append(n), o.text.push_back(0), o.text.append(r), o.text.push_back(0);
                w.text = uint16_t(n.size() + r.size() + 2);
                o.ways.push_back(w);
            } else if (g.f == 2 && pass == 2) {
                Pb ids{}, la{}, lo{}, kv{};
                for (Pb m = g.sub(); m.next();) {
                    if (m.f == 1) ids = m.sub();
                    if (m.f == 8) la = m.sub();
                    if (m.f == 9) lo = m.sub();
                    if (m.f == 10) kv = m.sub();
                }
                int64_t id = 0, a = 0, c = 0;
                while (ids.p < ids.e) {
                    id += zig(Pb::var(ids.p)), a += zig(Pb::var(la.p)), c += zig(Pb::var(lo.p));
                    t.clear();
                    if (kv.p < kv.e) for (;;) { auto k = Pb::var(kv.p); if (!k) break; auto v = Pb::var(kv.p); t.push_back({str[k], str[v]}); }
                    Node n{int32_t((lo0 + gran * c) / 100), int32_t((la0 + gran * a) / 100)};
                    if (isUsed(id)) nodes[number(id)] = n;
                    if (!t.empty()) if (int k = spotClass(t); k >= 0) { SpotRec s = spot(t, k); s.lon = n.lon, s.lat = n.lat; o.spots.push_back({-1, s}); }
                }
            } else if (g.f == 1) { fprintf(stderr, "plain nodes are not handled\n"); exit(1); }
        }
    }
}

void pass(int which, std::vector<Out>& outs) {
    std::atomic<size_t> next = 0;
    std::vector<std::thread> t;
    for (auto& o : outs) t.emplace_back([&, which] {
        std::vector<uint8_t> in, raw;
        for (size_t i; (i = next++) < work.size();) {
            inflateBlob(files[size_t(work[i].first)], work[i].second, in, raw), block(raw, which, o);
            if (i % 50000 == 0) fprintf(stderr, "pass %d: %zu of %zu blobs\n", which, i, work.size());
        }
    });
    for (auto& x : t) x.join();
}

int main(int argc, char** argv) {
    if (argc < 4) return puts("osm OUTDIR THREADS FILE..."), 2;
    std::string dir = argv[1];
    for (int i = 3; i < argc; ++i) {
        File f{::open(argv[i], O_RDONLY), {}};
        if (f.fd < 0) return perror(argv[i]), 1;
        std::vector<uint8_t> h;
        for (uint64_t at = 0;;) {
            uint8_t l[4];
            if (pread(f.fd, l, 4, off_t(at)) != 4) break;
            h.resize(size_t(l[0]) << 24 | size_t(l[1]) << 16 | size_t(l[2]) << 8 | l[3]);
            if (pread(f.fd, h.data(), h.size(), off_t(at + 4)) != ssize_t(h.size())) return fprintf(stderr, "%s is cut short\n", argv[i]), 1;
            at += 4 + h.size();
            uint32_t size = 0; bool data = false;
            for (Pb b{h.data(), h.data() + h.size()}; b.next();) { if (b.f == 1) data = sv(reinterpret_cast<const char*>(b.d), b.v) == "OSMData"; if (b.f == 3) size = uint32_t(b.v); }
            if (data) work.push_back({i - 3, f.blobs.size()}), f.blobs.push_back({at, size});
            at += size;
        }
        files.push_back(std::move(f));
    }
    std::vector<Out> outs(size_t(std::max(1, atoi(argv[2]))));
    pass(1, outs);
    rankOf.resize(kIds / 512);
    uint32_t total = 0;
    for (size_t i = 0; i < used.size(); ++i) { if (i % 8 == 0) rankOf[i / 8] = total; total += uint32_t(__builtin_popcountll(used[i].load())); }
    struct Key { int64_t id; uint32_t out, i; };
    std::vector<Key> order;
    for (uint32_t k = 0; k < outs.size(); ++k) for (uint32_t i = 0; i < outs[k].ways.size(); ++i) order.push_back({outs[k].ways[i].id, k, i});
    std::sort(order.begin(), order.end(), [](auto& a, auto& b) { return a.id < b.id; });
    FILE* f = fopen((dir + "/ways.bin").c_str(), "wb");
    std::vector<uint32_t> r;
    size_t kept = 0, points = 0;
    for (size_t i = 0; i < order.size(); ++i) {
        if (i && order[i].id == order[i - 1].id) continue;
        Out& o = outs[order[i].out];
        Way_& w = o.ways[order[i].i];
        r.clear();
        for (uint32_t k = 0; k < w.n; ++k) r.push_back(number(o.refs[o.refAt[order[i].i] + k]));
        fwrite(&w, sizeof w, 1, f), fwrite(r.data(), 4, r.size(), f), fwrite(o.text.data() + o.textAt[order[i].i], 1, w.text, f);
        ++kept, points += w.n;
    }
    if (fclose(f)) return perror("ways.bin"), 1;
    printf("%zu ways, %zu points, %u nodes\n", kept, points, total);
    fflush(stdout);
    for (auto& o : outs) o.ways = {}, o.refs = {}, o.refAt = {}, o.textAt = {}, o.text = {};
    nodes.assign(total, {INT32_MAX, INT32_MAX});
    pass(2, outs);
    f = fopen((dir + "/spots.bin").c_str(), "wb");
    size_t n = 0;
    for (auto& o : outs) for (auto& [id, s] : o.spots) {
        if (id >= 0) { Node q = nodes[number(id)]; s.lon = q.lon, s.lat = q.lat; }
        if (s.lon != INT32_MAX) fwrite(&s, sizeof s, 1, f), ++n;
    }
    if (fclose(f)) return perror("spots.bin"), 1;
    size_t lost = 0;
    for (auto& q : nodes) lost += q.lon == INT32_MAX;
    f = fopen((dir + "/nodes.bin").c_str(), "wb");
    fwrite(nodes.data(), sizeof(Node), nodes.size(), f);
    if (fclose(f)) return perror("nodes.bin"), 1;
    printf("%zu places, %zu nodes missing\n", n, lost);
}
