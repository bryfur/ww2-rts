// Three hours of the music's programme in some seconds: what is played when, how much silence there is, what an event does. out/test_music [FOLDER]
#include "bank.hpp"
#include "music.hpp"
#include <cmath>
#include <cstdio>
#include <functional>

using namespace sound;
static int failed = 0;
static void check(bool good, const char* what) { if (!good) printf("FAILED: %s\n", what), ++failed; }

struct Table {
    Music music;
    Programme plays{music};
    Situation s;
    double now = 0, sounded = 0;
    int last = -1;
    std::vector<std::pair<double, int>> begun;
    float loudest = 0, jump = 0, before[2] = {};
    explicit Table(const char* folder) { music.open(folder, false); }
    void run(double seconds, const std::function<void(double)>& each = {}) {
        constexpr size_t n = kRate / 10;
        static float out[n * 2];
        for (const double until = now + seconds; now < until; now += 0.1) {
            if (each) each(now);
            plays.update(s, now), music.work();
            if (plays.now() != last) { last = plays.now(); if (last >= 0) begun.push_back({now, last}); }
            if (!music.render(out, n)) std::fill(out, out + n * 2, 0.0f);
            else sounded += 0.1;
            for (size_t i = 0; i < n * 2; ++i) loudest = std::max(loudest, std::fabs(out[i])), jump = std::max(jump, std::fabs(out[i] - before[i % 2])), before[i % 2] = out[i];
        }
    }
    void tell(const char* what) { printf("%s:", what); for (auto [t, p] : begun) printf(" %d:%02d %s", int(t) / 60, int(t) % 60, name(Piece(p))); puts(""); begun.clear(); }
};

int main(int argc, char** argv) {
    std::string folder = argc > 1 ? argv[1] : "out/assets/music";
    if (FILE* f = fopen((folder + "/title.ogg").c_str(), "rb"); f) fclose(f); else folder = "assets/music";
    {
        Table t(folder.c_str());
        t.s.title = true, t.run(20);
        if (!t.music.have(Piece::Title)) { puts("no files of the score here: nothing was tested"); return 0; }
        check(t.begun.size() == 1 && t.begun[0].second == int(Piece::Title) && t.begun[0].first < 2, "the title's piece on the front page");
        t.s.title = false, t.s.war = true, t.s.tense = true, t.s.game = 1;
        t.run(10), check(!t.music.playing(), "the title's piece goes out when the war begins");
        t.begun.clear();
        const double from = t.now, was = t.sounded;
        t.run(3 * 3600, [&](double now) { t.s.night = std::fmod(now, 1500) > 750; });
        const double share = (t.sounded - was) / (t.now - from);
        for (size_t i = 0; i < t.begun.size(); ++i) for (size_t j = i + 1; j < t.begun.size(); ++j) check(t.begun[i].second != t.begun[j].second || t.begun[j].first - t.begun[i].first > 14 * 60, "a piece came back within a quarter of an hour");
        t.tell("three hours of war"), printf("   music in %.0f %% of them\n", share * 100);
        check(share > 0.25 && share < 0.65, "music for a quarter to two thirds of the time");
        check(t.loudest < 0.98f && t.jump < 0.25f, "no peaks, no clicks"), printf("   loudest sample %.2f, greatest step from one to the next %.3f\n", double(t.loudest), double(t.jump));
        t.s.near = 1, t.run(400), t.tell("down at a fight");
        t.s.near = 0;
        const double at = t.now;
        t.plays.event(Event::CapitalLost), t.run(8), t.plays.event(Event::CapitalLost), t.run(20);
        check(!t.begun.empty() && t.begun.back().second == int(Piece::Lament) && t.begun.back().first - at < 5 && t.plays.now() == int(Piece::Lament), "a capital falls: the lament, once, within five seconds");
        t.plays.eventOver(), t.run(200), t.plays.event(Event::Lost), t.run(400), t.tell("a capital, then defeat");
        t.plays.on(false), t.run(3), check(!t.music.playing(), "off"), t.run(600), check(t.plays.now() < 0, "off stays off");
        t.plays.on(true), t.run(5), check(t.plays.now() >= 0, "on again is heard at once"), t.tell("switched off and on");
        t.plays.event(Event::Silence), t.run(40), check(t.plays.now() < 0 && !t.music.playing(), "silence");
    }
    Table none("/nowhere");
    none.s.title = true, none.run(120), check(!none.music.playing() && none.sounded == 0, "without files the game is silent");
    puts(failed ? "test_music: FAILED" : "test_music: ok");
    return failed != 0;
}
