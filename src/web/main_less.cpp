// less DIR OUT: the map's tables of DIR once more for browsers, in fewer bytes, into OUT: europe.vec.less, europe.map.index.less, south.map.index.less,
// europe.net.index.less (src/map/less.hpp), and the weather by pieces, europe.sky.parts; and asia.map.index.less, asia.net.index.less, asia.sky.parts, if Asia is there. Each is
// read back and compared.
#include "map/codec.hpp"
#include "map/less.hpp"
#include "map/net.hpp"
#include "map/weather.hpp"
#include <cstdio>
#include <fstream>
#include <iterator>
using namespace map;
using less::Bytes;

static bool write(const std::string& path, const Bytes& b, size_t was) {
    std::ofstream f(path, std::ios::binary);
    f.write(reinterpret_cast<const char*>(b.data()), long(b.size())), f.close();
    printf("%s: %.2f MB for %.2f\n", path.c_str(), double(b.size()) / 1e6, double(was) / 1e6);
    return bool(f);
}
template <class H, class E> static bool index(const std::string& in, const std::string& out, uint32_t sizes) {
    std::ifstream f(in, std::ios::binary | std::ios::ate);
    const auto whole = uint64_t(f.tellg());
    H h;
    f.seekg(0), f.read(reinterpret_cast<char*>(&h), sizeof h);
    if (!f || h.index > whole || h.count > (whole - h.index) / sizeof(E)) return false;
    Bytes rows(h.count * sizeof(E)), back;
    f.seekg(long(h.index)), f.read(reinterpret_cast<char*>(rows.data()), long(rows.size()));
    const Bytes b = less::packIndex(rows.data(), rows.size(), sizeof(E) / 4, sizes, h.index, whole);
    return f && less::restore(b, back, h.index, whole) && back == rows && write(out, b, rows.size());
}
int main(int argc, char** argv) {
    if (argc != 3) return fprintf(stderr, "less DIR OUT\n"), 2;
    const std::string in = std::string(argv[1]) + "/", out = std::string(argv[2]) + "/";
    std::ifstream f(in + "europe.vec", std::ios::binary);
    const Bytes vec((std::istreambuf_iterator<char>(f)), {});
    const Bytes b = less::packVectors(vec);
    Bytes back;
    bool good = !b.empty() && less::restore(b, back) && back == vec && write(out + "europe.vec.less", b, vec.size());
    good = good && index<Header, Entry>(in + "europe.map", out + "europe.map.index.less", 1 << 4 | 1 << 5) && index<NetHeader, NetEntry>(in + "europe.net", out + "europe.net.index.less", 1 << 4);
    if (std::ifstream(in + "south.map")) good = good && index<Header, Entry>(in + "south.map", out + "south.map.index.less", 1 << 4 | 1 << 5);
    if (std::ifstream(in + "asia.map")) good = good && index<Header, Entry>(in + "asia.map", out + "asia.map.index.less", 1 << 4 | 1 << 5);
    if (std::ifstream(in + "asia.net")) good = good && index<NetHeader, NetEntry>(in + "asia.net", out + "asia.net.index.less", 1 << 4);
    std::string error;
    if (std::ifstream(in + "asia.sky")) good = good && Weather::split(in + "asia.sky", out + "asia.sky.parts", error);
    good = good && Weather::split(in + "europe.sky", out + "europe.sky.parts", error);
    if (!good) fprintf(stderr, "FAILED %s\n", error.c_str());
    return !good;
}
