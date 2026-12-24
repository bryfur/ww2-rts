// Sets of small numbers: countries (Nations), governments (states::Bits), questions. A type of its own for each, so that the compiler finds whoever mixes them up, or takes one for a number.
//   Nations foes;  foes.add(him);  if (foes.has(o)) ...  for (int o : foes) ...  foes & ~Nations{me, him}
#pragma once
#include <bit>
#include <compare>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <string>

constexpr int kNations = 192;                                   // country numbers are below this: 1 to 62 lie on the chart of Europe, or are the halves of one that has split; the powers beyond it begin at kFar
constexpr int kFar = 64;

template <int Size, class Tag> class Set {
public:
    static constexpr int kSize = Size, kWords = (Size + 63) / 64, kRoom = int(std::bit_ceil(unsigned(kWords)));
    constexpr Set() = default;
    template <std::integral... T> explicit constexpr Set(T... n) requires(sizeof...(n) > 0) { (add(int(n)), ...); }         // of these numbers. What is no number of the set, -1, is left out
    constexpr void add(int n) { if (n >= 0 && n < Size) w_[std::size_t(n) / 64] |= uint64_t(1) << n % 64; }
    constexpr void drop(int n) { if (n >= 0 && n < Size) w_[std::size_t(n) / 64] &= ~(uint64_t(1) << n % 64); }
    constexpr bool has(int n) const { const auto i = unsigned(n); return (w_[i / 64 & (kRoom - 1)] >> i % 64 & 1) & (i < unsigned(Size)); }           // without a branch: it is asked for every square
    explicit constexpr operator bool() const { for (uint64_t w : w_) if (w) return true; return false; }
    constexpr bool operator==(const Set&) const = default;
    constexpr auto operator<=>(const Set&) const = default;
    constexpr Set& operator|=(const Set& o) { for (int i = 0; i < kWords; ++i) w_[std::size_t(i)] |= o.w_[std::size_t(i)]; return *this; }
    constexpr Set& operator&=(const Set& o) { for (int i = 0; i < kWords; ++i) w_[std::size_t(i)] &= o.w_[std::size_t(i)]; return *this; }
    friend constexpr Set operator|(Set a, const Set& b) { return a |= b; }
    friend constexpr Set operator&(Set a, const Set& b) { return a &= b; }
    constexpr Set operator~() const { Set s; for (int i = 0; i < kWords; ++i) s.w_[std::size_t(i)] = ~w_[std::size_t(i)]; if constexpr (Size % 64) s.w_[kWords - 1] &= (uint64_t(1) << Size % 64) - 1; return s; }
    constexpr int count() const { int n = 0; for (uint64_t w : w_) n += std::popcount(w); return n; }
    constexpr int next(int from) const {                        // the first of them from this number on; Size: there is none
        for (int i = from / 64; from < Size && i < kWords; ++i, from = i * 64) if (const uint64_t w = w_[std::size_t(i)] >> from % 64) return from + std::countr_zero(w);
        return Size;
    }
    struct Each { const Set* s; int n; int operator*() const { return n; } Each& operator++() { n = s->next(n + 1); return *this; } bool operator!=(const Each& o) const { return n != o.n; } };
    Each begin() const { return {this, next(0)}; }              // in order of number
    Each end() const { return {this, Size}; }
    // For saving, and for hashes: the first word is what the whole set was as long as there were 64 countries, and folded() is that word while nobody stands beyond it.
    constexpr uint64_t word(int i) const { return w_[std::size_t(i)]; }
    constexpr void word(int i, uint64_t v) { w_[std::size_t(i)] = v; if constexpr (Size % 64) w_[kWords - 1] &= (uint64_t(1) << Size % 64) - 1; }
    // In a line of text: the first word as a number, as it always was, and only where there is more the others behind it.
    std::string text() const { std::string t = std::to_string(w_[0]); bool more = false; for (int i = 1; i < kWords; ++i) more |= w_[std::size_t(i)] != 0; for (int i = 1; more && i < kWords; ++i) t += '+' + std::to_string(w_[std::size_t(i)]); return t; }
    template <class In> friend In& operator>>(In& in, Set& s) requires requires(std::string& t) { in >> t; } {
        std::string t;
        s = {};
        if (in >> t) for (std::size_t i = 0, at = 0; i < std::size_t(kWords) && at < t.size(); ++i) { uint64_t v = 0; for (; at < t.size() && t[at] >= '0' && t[at] <= '9'; ++at) v = v * 10 + uint64_t(t[at] - '0'); s.word(int(i), v), ++at; }
        return in;
    }
    constexpr uint64_t folded() const { uint64_t h = w_[0]; for (int i = 1; i < kWords; ++i) h ^= w_[std::size_t(i)] * 0x9e3779b97f4a7c15ull * uint64_t(2 * i + 1); return h; }

private:
    uint64_t w_[kRoom] = {};                                    // those behind kWords are always empty
};
using Nations = Set<kNations, struct OfNations>;
constexpr int kHolders = 128;                                   // and of those who can hold land on a chart: Asia's belongs to numbers from kFar on
using Holders = Set<kHolders, struct OfHolders>;                // of land on the charts. In Europe whatever troops from beyond take is held by the one they fight beside, so there no square belongs to a number from kFar on

// To bytes and back, for the writers and readers of saved wars. As long as it holds in 64 bits it has the eight bytes it always had. Else both ends of the first word are set, which no set of
// before had, and the other words follow, with a byte that says whether they were.
template <class A, int Size, class Tag> void visitSet(A& a, Set<Size, Tag>& s) {
    constexpr uint64_t kMore = uint64_t(1) << 63 | 1;
    uint64_t first = s.word(0);
    bool more = (first & kMore) == kMore;
    if constexpr (!A::reading) for (int i = 1; i < s.kWords; ++i) more |= s.word(i) != 0;
    if (more) first |= kMore;
    a.number(first);
    if constexpr (A::reading) s = {}, more = (first & kMore) == kMore;
    if (more) {
        auto ends = uint8_t((s.word(0) & 1) | (s.word(0) >> 63) << 1);
        a.number(ends);
        if constexpr (A::reading) first = (first & ~kMore) | (ends & 1) | uint64_t(ends >> 1 & 1) << 63;
        for (int i = 1; i < s.kWords; ++i) { uint64_t w = s.word(i); a.number(w); if constexpr (A::reading) s.word(i, w); }
    }
    if constexpr (A::reading) s.word(0, first);
}
// A list with a place for every country, to bytes and back: of the 64 there once were, as long as nothing stands beyond them.
template <class A, class V, class F> void visitCountries(A& a, V& v, F each) {
    auto n = uint32_t(v.size());
    if constexpr (!A::reading) if (n == uint32_t(kNations)) {
        bool beyond = false;
        for (std::size_t i = kFar; i < v.size(); ++i) if constexpr (requires { v[i].empty(); }) beyond |= !v[i].empty(); else beyond |= bool(v[i]);
        if (!beyond) n = kFar;
    }
    a.number(n);
    if constexpr (A::reading) { if (n && n != uint32_t(kFar) && n != uint32_t(kNations)) a.ok = false, n = 0; v.clear(), v.resize(n ? std::size_t(kNations) : 0); }
    for (std::size_t i = 0; i < n && a.ok; ++i) each(v[i]);
}
