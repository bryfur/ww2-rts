#include "whole.hpp"
#include <array>
#include <bit>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <vector>

namespace map {
namespace {
struct File { std::string name, sum; uint64_t bytes = 0; };
std::vector<File> listed(const std::string& folder) {
    std::vector<File> out;
    std::ifstream in(folder + "/files.tsv");
    for (std::string l; std::getline(in, l);) {
        File f;
        if (std::istringstream w(l); l[0] != '#' && w >> f.name >> f.bytes >> f.sum) out.push_back(f);
    }
    return out;
}
uint64_t there(const std::string& file) { std::error_code e; const auto n = std::filesystem::file_size(file, e); return e ? 0 : uint64_t(n); }

// FIPS 180-4.
constexpr uint32_t kSha[64] = {
    0x428a2f98, 0x71374491, 0xb5c0fbcf, 0xe9b5dba5, 0x3956c25b, 0x59f111f1, 0x923f82a4, 0xab1c5ed5, 0xd807aa98, 0x12835b01, 0x243185be, 0x550c7dc3,
    0x72be5d74, 0x80deb1fe, 0x9bdc06a7, 0xc19bf174, 0xe49b69c1, 0xefbe4786, 0x0fc19dc6, 0x240ca1cc, 0x2de92c6f, 0x4a7484aa, 0x5cb0a9dc, 0x76f988da,
    0x983e5152, 0xa831c66d, 0xb00327c8, 0xbf597fc7, 0xc6e00bf3, 0xd5a79147, 0x06ca6351, 0x14292967, 0x27b70a85, 0x2e1b2138, 0x4d2c6dfc, 0x53380d13,
    0x650a7354, 0x766a0abb, 0x81c2c92e, 0x92722c85, 0xa2bfe8a1, 0xa81a664b, 0xc24b8b70, 0xc76c51a3, 0xd192e819, 0xd6990624, 0xf40e3585, 0x106aa070,
    0x19a4c116, 0x1e376c08, 0x2748774c, 0x34b0bcb5, 0x391c0cb3, 0x4ed8aa4a, 0x5b9cca4f, 0x682e6ff3, 0x748f82ee, 0x78a5636f, 0x84c87814, 0x8cc70208,
    0x90befffa, 0xa4506ceb, 0xbef9a3f7, 0xc67178f2,
};
struct Sha {
    std::array<uint32_t, 8> h{0x6a09e667, 0xbb67ae85, 0x3c6ef372, 0xa54ff53a, 0x510e527f, 0x9b05688c, 0x1f83d9ab, 0x5be0cd19};
    uint64_t length = 0;
    void block(const uint8_t* p) {
        uint32_t w[64];
        for (int i = 0; i < 16; ++i) w[i] = uint32_t(p[i * 4]) << 24 | uint32_t(p[i * 4 + 1]) << 16 | uint32_t(p[i * 4 + 2]) << 8 | p[i * 4 + 3];
        for (int i = 16; i < 64; ++i) w[i] = w[i - 16] + w[i - 7] + (std::rotr(w[i - 15], 7) ^ std::rotr(w[i - 15], 18) ^ w[i - 15] >> 3) + (std::rotr(w[i - 2], 17) ^ std::rotr(w[i - 2], 19) ^ w[i - 2] >> 10);
        auto [a, b, c, d, e, f, g, q] = h;
        for (int i = 0; i < 64; ++i) {
            const uint32_t t = q + (std::rotr(e, 6) ^ std::rotr(e, 11) ^ std::rotr(e, 25)) + ((e & f) ^ (~e & g)) + kSha[i] + w[i], s = (std::rotr(a, 2) ^ std::rotr(a, 13) ^ std::rotr(a, 22)) + ((a & b) ^ (a & c) ^ (b & c));
            q = g, g = f, f = e, e = d + t, d = c, c = b, b = a, a = t + s;
        }
        const uint32_t v[8] = {a, b, c, d, e, f, g, q};
        for (size_t i = 0; i < 8; ++i) h[i] += v[i];
    }
};
std::string sumOf(const std::string& file) {
    std::FILE* f = std::fopen(file.c_str(), "rb");
    if (!f) return "";
    Sha s;
    std::vector<uint8_t> b(1 << 20);
    size_t rest = 0;
    for (size_t n; (n = std::fread(b.data(), 1, b.size(), f)) > 0;) {
        s.length += n;
        size_t at = 0;
        for (; at + 64 <= n; at += 64) s.block(&b[at]);
        if ((rest = n - at)) std::memmove(b.data(), &b[at], rest);         // only the last piece ends within a block
    }
    std::fclose(f);
    uint8_t end[128] = {};
    std::memcpy(end, b.data(), rest), end[rest] = 0x80;
    const size_t all = rest < 56 ? 64 : 128;
    for (int i = 0; i < 8; ++i) end[all - 1 - size_t(i)] = uint8_t(s.length * 8 >> (i * 8));
    for (size_t at = 0; at < all; at += 64) s.block(end + at);
    std::string out;
    char t[9];
    for (uint32_t v : s.h) std::snprintf(t, sizeof t, "%08x", v), out += t;
    return out;
}
}  // namespace

std::string lacks(const std::string& folder) {
    if (!there(folder + "/europe.map")) return "There is no europe.map in it.";
    std::string out;
    int n = 0;
    for (const File& f : listed(folder)) if (const uint64_t have = there(folder + "/" + f.name); have != f.bytes) {
        if (++n > 4) continue;
        out += (out.empty() ? "" : "\n") + f.name + (have ? " is cut short or another one: " + std::to_string(have) + " bytes instead of " + std::to_string(f.bytes) + "." : " is missing.");
    }
    return n > 4 ? out + "\nAnd " + std::to_string(n - 4) + " more." : out;
}
bool intact(const std::string& folder, const std::function<void(const std::string&, const char*)>& tell) {
    bool good = there(folder + "/europe.map") > 0;
    for (const File& f : listed(folder)) {
        const uint64_t have = there(folder + "/" + f.name);
        const bool same = have == f.bytes && sumOf(folder + "/" + f.name) == f.sum;
        tell(f.name, !have ? "is missing" : same ? "ok" : "is damaged"), good &= same;
    }
    return good;
}
}  // namespace map
