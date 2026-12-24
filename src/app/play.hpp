// Plays the game by a script, without a window: the same mouse and keyboard events, the same frames, on whatever GPU is
// there. tools/dev/drive plays the same scripts in a real window with a real mouse; see there for what a line can say.
#pragma once
#include "game.hpp"
#include "map/world.hpp"
#include <SDL3/SDL.h>
#include <algorithm>
#include <fstream>
#include <functional>
#include <map>
#include <regex>
#include <set>
#include <sstream>

namespace app {

class Play {
public:
    std::function<void(double seconds)> run;                    // let the game go on
    std::function<void(const SDL_Event&)> send;
    std::function<void(const std::string& name)> shot;
    std::function<void(double x, double y, double dist, double yaw, double tilt)> look;     // be there
    std::function<void(const std::string& day)> sky;            // sky 1941-10-22: the weather and the ground of that day over the war as it stands; sky: its own again
    std::function<void(double hour)> light;                     // light 6.5: the light and the weather of that hour of the day over the war as it stands; light: its own again
    std::function<bool(double x, double y, float& sx, float& sy)> project;     // where a place of the map is in the picture
    std::function<void(int&, int&, int&)> rooms;                // pieces and pages of models that the last picture wanted, and how many had no room
    std::function<void(double dist)> zoom;                      // glide
    std::function<void(const std::string&, int, int, double, double)> film;
    std::function<void(const std::string&, double x, double y, double dist, double yaw, double tilt, double from)> arrive;

    // True if every expectation was met.
    bool play(const std::string& file, Game& g) {
        std::ifstream in(file);
        if (!in) { fprintf(stderr, "cannot read %s\n", file.c_str()); return false; }
        run = [this, let = run](double s) { let(s), sat_ += s; };
        run(1);
        int lines = 0;
        size_t from = 0;                                        // of the log: since the last "clear"
        for (std::string line; std::getline(in, line);) {
            std::istringstream words(line);
            std::string what;
            if (!(words >> what) || what[0] == '#') continue;
            ++lines;
            std::vector<std::string> a;
            for (std::string w; words >> w;) a.push_back(w);
            auto rest = [&] { std::string s; for (auto& w : a) s += (s.empty() ? "" : " ") + w; return s; };
            // One or two words that say where: a name the interface has given, or two numbers.
            size_t at = 0;
            auto place = [&](float& x, float& y) {
                if (at < a.size() && a[at][0] == '@') {
                    for (auto& t : g.targets) if (called(t.name, a[at].substr(1))) { x = t.x, y = t.y, ++at; return true; }
                    printf("NOWHERE %s\n", a[at].c_str()), good_ = false;
                    return false;
                }
                if (double lon, lat, u, v; at < a.size() && a[at].find(':') != std::string::npos && std::sscanf(a[at].c_str(), "%lf:%lf", &lon, &lat) == 2) { map::project(lon, lat, u, v), ++at; return project(u, v, x, y); }
                if (at + 1 >= a.size()) return false;
                x = float(std::atof(a[at].c_str())), y = float(std::atof(a[at + 1].c_str())), at += 2;
                return true;
            };
            auto number = [&](int other) { return at < a.size() ? std::atoi(a[at].c_str()) : other; };
            float x = 0, y = 0;
            // The front page of a great event lies over everything: whoever wrote a script about something else does not know when one comes. It is put away first, and the clock stands as
            // before, unless the line speaks of it, or is a key that puts it away anyhow.
            static const std::set<std::string> hands{"click", "double", "try", "drag", "stroke", "wheel", "key"}, away{"space", "Space", "Return", "return", "Escape", "escape"};
            if (hands.count(what) && !a.empty() && !a[0].starts_with("@story:") && !(what == "key" && away.count(a[0])))
                for (int n = 0; n < 4 && std::any_of(g.targets.begin(), g.targets.end(), [](auto& t) { return t.name == "story:on"; }); ++n) {
                    tap("escape", SDL_KMOD_NONE, true), tap("escape", SDL_KMOD_NONE, false), run(1 / 60.0);
                    if (!g.paused) tap("space", SDL_KMOD_NONE, true), tap("space", SDL_KMOD_NONE, false), run(1 / 60.0);
                }
            if (what == "wait") run(std::atof(a.at(0).c_str()));
            else if (what == "until") {                         // run until the clock shows this minute, or it stops
                int h = 0, m = 0;
                sscanf(a.at(0).c_str(), "%d:%d", &h, &m);
                // "until H:M later": papers of state that stop the clock are put off or refused, whichever come: what governments ask for, and when, is not for a script to know.
                const bool later = a.size() > 1 && a[1] == "later";
                // "until H:M later campaign over": or until the game has reported this.
                std::string told;
                for (size_t k = 2; k < a.size(); ++k) told += (told.empty() ? "" : " ") + a[k];
                size_t heard = g.log.size();
                auto reported = [&] { bool yes = false; for (; heard < g.log.size(); ++heard) yes |= g.log[heard].find(told) != std::string::npos; return yes && !told.empty(); };
                for (int i = 0; i < 60 * 600 && g.minutes() - g.begins < h * 60 + m; ++i) {
                    if (reported()) break;
                    if (g.paused) {
                        auto shown = [&] { return std::find_if(g.targets.begin(), g.targets.end(), [&](auto& t) { return t.name == "story:on" || t.name == "decide:later" || t.name == "decide:no" || t.name == "found:read"; }); };
                        for (int k = 0; later && k < 120 && shown() == g.targets.end(); ++k) run(1 / 60.0);        // it is laid on the table in the next pictures
                        const auto put = shown();
                        // And news that stops the clock and asks nothing.
                        if (later && put == g.targets.end() && !g.log.empty() && g.log.back().find("war held: ") != std::string::npos) { tap("space", held_, true), tap("space", held_, false), run(0.1); continue; }
                        if (!later || put == g.targets.end()) break;
                        const float px = put->x, py = put->y;
                        move(px, py), run(0.05), press(1, true, 1), press(1, false, 1), run(0.3); if (g.paused && std::none_of(g.targets.begin(), g.targets.end(), [](auto& t) { return t.name == "over:on"; })) tap("space", held_, true), tap("space", held_, false); run(0.1);        // a paper put off lets the clock go on by itself, if it has stopped it
                    }
                    run(1 / 60.0);
                }
            } else if (what == "through") {                     // the same, but where the war stops for some news it is let go on, and at the end it stands still
                int h = 0, m = 0;
                sscanf(a.at(0).c_str(), "%d:%d", &h, &m);
                for (int i = 0; i < 60 * 1200 && g.minutes() - g.begins < h * 60 + m; ++i) { if (g.paused) tap("space", SDL_KMOD_NONE, true), tap("space", SDL_KMOD_NONE, false); run(1 / 60.0); }
                if (!g.paused) tap("space", SDL_KMOD_NONE, true), tap("space", SDL_KMOD_NONE, false);
            } else if (what == "orders") {                      // orders H:M first|plan|wait: the same, as one who answers his armies: with their first course, by their staffs' plans, or wait. New divisions go where the staffs want them. A third word, stopped: until one of his attacks has stopped, and that slip lies there; asked: or asks something on its way
                int h = 0, m = 0, said = 0, slips = 0;
                sscanf(a.at(0).c_str(), "%d:%d", &h, &m);
                const std::string how = a.size() > 1 ? a[1] : "first";
                double seconds = 0;
                bool was = false;
                for (int i = 0; i < 60 * 2400 && g.minutes() - g.begins < h * 60 + m; ++i) {
                    auto find = [&](std::initializer_list<const char*> names) { for (auto* n : names) for (auto& t : g.targets) if (t.name == n) return &t; return decltype(&g.targets[0])(nullptr); };
                    auto* t = find({"ask:on", how == "plan" ? "ask:all" : how == "wait" ? "ask:wait" : "ask:course:1", "ask:plan", "strike:leave", how == "wait" ? "strike:hold" : "strike:rest", "pool:staffs", "read:away", "tonight:away", "end:away", "decide:later", "found:read", "lull:done"});
                    const bool weeks = a.size() > 2 && (a[2] == "Dig" || a[2] == "Train" || a[2] == "Patrol" || a[2] == "Rest");         // a third word: what all armies on quiet fronts are to do. Another one: stops at the slip of an attack
                    if (a.size() > 2 && !weeks && (find({"strike:hold"}) || (a[2] == "asked" && find({"strike:leave"})))) break;
                    const std::string name = t ? t->name : "";
                    if (name == "lull:done" && weeks) for (auto& k : decltype(g.targets)(g.targets)) if (k.name == "lull:all:" + a[2]) { move(k.x, k.y), run(0.05), press(1, true, 1), press(1, false, 1), run(0.2); break; }
                    if (t = find({name.c_str()}); !t) { if (g.paused) tap("space", SDL_KMOD_NONE, true), tap("space", SDL_KMOD_NONE, false); run(1 / 60.0), seconds += 1 / 60.0; continue; }
                    slips += t && !was, was = t, said += t && t->name.find(':') < 5 && t->name[0] != 'r' && t->name[0] != 'e';
                    if (t) { const float px = t->x, py = t->y; move(px, py), run(0.05), press(1, true, 1), press(1, false, 1), run(0.3); continue; }
                    if (g.paused) tap("space", SDL_KMOD_NONE, true), tap("space", SDL_KMOD_NONE, false);
                    run(1 / 60.0), seconds += 1 / 60.0;
                }
                if (!g.paused) tap("space", SDL_KMOD_NONE, true), tap("space", SDL_KMOD_NONE, false);
                printf("orders: %d answers to %d slips while the clock ran for %.0f seconds\n", said, slips, seconds);
            } else if (what == "days") {                        // days H:M [no]: N again and again until then, as one who lets quiet times go by. What is asked he answers as late as he can, and as it would be without him; "no": with the second answer. Nothing may be decided while he is not asked.
                int h = 0, m = 0, presses = 0, asked = 0, past = 0;
                sscanf(a.at(0).c_str(), "%d:%d", &h, &m);
                const size_t say = a.size() > 1 && a[1] == "no" ? 1 : 0;
                const double from = g.minutes();
                double seconds = 0, longest = 0, real = 0;
                std::map<std::string, int> open;                // questions that lie there, and when they are over
                auto look = [&] {
                    for (auto& [id, due] : open) if (std::none_of(g.papers.begin(), g.papers.end(), [&, id = id](auto& q) { return q.id == id; })) {
                        if (g.war && g.war->hour >= due) printf("PAST    %s, which waited until hour %d\n", id.c_str(), due), ++past, good_ = false;
                        else printf("gone: %s, %d hours before its time\n", id.c_str(), g.war ? due - g.war->hour : 0);        // its matter came to an end before
                    }
                    open.clear();
                    for (auto& q : g.papers) if (q.kind == Paper::Question) open[q.id] = q.due;
                };
                for (int still = 0; still < 40 && g.minutes() - g.begins < h * 60 + m;) {
                    for (auto& q : g.papers) if (q.kind == Paper::Question && q.answers.size() > 1 && g.war && (q.state || q.due - g.war->hour <= 24)) {
                        const size_t answer = say ? std::min(say, q.answers.size() - 1) : size_t(q.standing);
                        g.answers.push_back({q.id, int(answer)}), ++asked, open.erase(q.id);
                        printf("signed: %s: %s\n", q.title.c_str(), q.answers[answer].word.c_str());
                    }
                    run(0.1);
                    for (auto& t : decltype(g.targets)(g.targets)) if (t.name == "ask:on" || t.name == "ask:all" || t.name == "ask:plan" || t.name == "pool:staffs" || t.name == "read:away" || t.name == "decide:later" || t.name == "tonight:away" || t.name == "end:away" || t.name == "found:read" || t.name == "lull:done") { move(t.x, t.y), run(0.05), press(1, true, 1), press(1, false, 1), run(0.2); break; }
                    look();
                    const double was = g.minutes();
                    tap("n", SDL_KMOD_NONE, true), tap("n", SDL_KMOD_NONE, false), ++presses;
                    double took = 0;
                    const Uint64 at0 = SDL_GetTicksNS();
                    for (run(1 / 60.0); !g.paused && took < 60; took += 1 / 60.0) run(1 / 60.0), look();
                    real += double(SDL_GetTicksNS() - at0) * 1e-9, seconds += took, longest = std::max(longest, g.minutes() - was), still = g.minutes() > was ? 0 : still + 1;
                    if (still > 2) tap("escape", SDL_KMOD_NONE, true), tap("escape", SDL_KMOD_NONE, false), run(0.2);       // some sheet lies there
                }
                const double gone = (g.minutes() - from) / 1440;
                if (g.minutes() - g.begins < h * 60 + m) printf("STUCK   after %.0f days\n", gone), good_ = false;
                printf("%s days: %.0f in %d pictures and %.0f s of this machine, N %d times, %d answers, the longest run %.1f days, %d decisions passed\n", past ? "PAST   " : "ok     ", gone, int(seconds * 60), real, presses, asked, longest / 1440, past);
            } else if (what == "say") say(g);                   // what is written on the papers now and was not when it was last asked, from the top down, and how many words
            else if (what == "sit") {                           // sit SECONDS [H:M]: at the table so long, or until that minute of the war, or until the clock stops, or something new is offered or asked of him: a button on a slip. Then says what
                int h = 1 << 20, m = 0;
                if (a.size() > 1) sscanf(a[1].c_str(), "%d:%d", &h, &m);
                const double from = sat_, began = g.minutes();
                std::string why;
                const auto had = asks(g);
                const bool stood = g.paused;
                while (why.empty() && sat_ - from < std::atof(a.at(0).c_str()) && g.minutes() - g.begins < h * 60.0 + m) {
                    run(1 / 60.0);
                    for (auto& n : asks(g)) if (std::find(had.begin(), had.end(), n) == had.end()) why += " " + n;
                    if (!stood && g.paused) why += " the clock stands";
                }
                run(0.3);
                const int now = int(g.minutes() - g.begins);
                printf("sat %.0f s (%.1f min at the table), %d:%02d gone by, now day %d %02d:%02d;%s\n", sat_ - from, sat_ / 60, int(g.minutes() - began) / 60, int(g.minutes() - began) % 60, now / 1440, int(g.minutes()) / 60 % 24, int(g.minutes()) % 60, why.c_str());
                say(g);
            } else if (what == "wander") {                      // wander SEED STEPS: clicks at random on whatever is offered, draws, presses keys and lets the clock run at every speed; Ui::audit() looks on
                uint64_t seed = std::strtoull(a.at(0).c_str(), nullptr, 10) * 2654435761u + 1;
                auto dice = [&](int n) { seed ^= seed << 13, seed ^= seed >> 7, seed ^= seed << 17; return int(seed % uint64_t(std::max(1, n))); };
                const double began = g.minutes();
                for (int k = 0; k < std::atoi(a.at(1).c_str()); ++k) {
                    std::vector<Game::Target> all;              // not what leaves the war, turns a question off for good, or sets how the clock behaves
                    for (auto& t : g.targets) { bool no = false; for (const char* w : {"menu:", "hud:menu", "choose", "set:", "key", "clock:now", "over:anew", "lead:never", "save:", "warhold", "hold", "lock"}) no |= t.name.starts_with(w); if (!no) all.push_back(t); }
                    std::vector<Game::Target> asked;
                    const auto names = asks(g);
                    for (auto& t : all) if (std::find(names.begin(), names.end(), t.name) != names.end()) asked.push_back(t);
                    const int r = dice(100);
                    if (std::any_of(g.targets.begin(), g.targets.end(), [](auto& t) { return t.name.starts_with("menu:"); })) tap("escape", SDL_KMOD_NONE, true), tap("escape", SDL_KMOD_NONE, false);
                    else if (r < 45 && !asked.empty()) { const auto t = asked[size_t(dice(int(asked.size())))]; move(t.x, t.y), run(0.05), press(1, true, 1), press(1, false, 1); }
                    else if (r < 60 && !all.empty()) { const auto t = all[size_t(dice(int(all.size())))]; move(t.x, t.y), run(0.05), press(1, true, 1), press(1, false, 1); }
                    else if (r < 66) {
                        static const char* const keys[] = {"x", "z", "c", "return", "escape", "l", "tab", "home", "i", "n", "n"};
                        const char* w = keys[dice(11)];
                        tap(w, SDL_KMOD_NONE, true), tap(w, SDL_KMOD_NONE, false);
                    } else if (r < 71) {
                        const float x0 = 300 + float(dice(600)), y0 = 180 + float(dice(440)), x1 = 300 + float(dice(600)), y1 = 180 + float(dice(440));
                        move(x0, y0), run(0.05), press(1, true, 1);
                        for (int i = 1; i <= 12; ++i) move(x0 + (x1 - x0) * float(i) / 12, y0 + (y1 - y0) * float(i) / 12), run(1 / 60.0);
                        press(1, false, 1);
                    } else {
                        const char speed[] = {char('1' + dice(4)), 0};
                        tap(speed, SDL_KMOD_NONE, true), tap(speed, SDL_KMOD_NONE, false);
                        if (g.paused) tap("space", SDL_KMOD_NONE, true), tap("space", SDL_KMOD_NONE, false);
                        for (int i = 60 * (1 + dice(8)); i-- > 0 && !g.paused;) run(1 / 60.0);
                    }
                    run(0.2);
                    if (g.now() && g.minutes() > began && dice(4) == 0) tap("home", SDL_KMOD_NONE, true), tap("home", SDL_KMOD_NONE, false), run(1);       // not for ever at one battle
                }
                printf("wandered: %.1f days\n", (g.minutes() - began) / 1440);
            } else if (what == "note") {                        // note NAME REGEX: a word or number that stands on the screen now, the first group of it. note NAME ^ REGEX: what stands just above that; note NAME > REGEX: to the right of it; >>: the last thing in that line
                run(1 / 60.0);
                const std::string name = a.at(0), way = a.size() > 2 && (a[1] == "^" || a[1] == ">" || a[1] == ">>") ? a[1] : "";
                a.erase(a.begin(), a.begin() + (way.empty() ? 1 : 2));
                const std::regex r(rest());
                std::smatch m;
                const Game::Target* at_text = nullptr;
                std::string got;
                for (auto& t : g.said) if (!at_text && std::regex_search(t.name, m, r)) at_text = &t, got = m.size() > 1 ? m[1].str() : m[0].str();
                if (at_text && !way.empty()) {
                    float best = 1e9f;
                    got.clear();
                    for (auto& t : g.said) if (const float dx = t.x - at_text->x, dy = t.y - at_text->y; way == "^" ? std::abs(dx) < 4 && dy < -4 && dy > -44 : std::abs(dy) < 6 && dx > 4) if (const float d = way == ">>" ? -dx : std::abs(dx) + std::abs(dy); d < best) best = d, got = t.name;
                }
                std::erase(got, ',');
                if (!got.empty() && std::isdigit(uint8_t(got[0]))) got.erase(std::min(got.size(), got.find_first_not_of("0123456789")));       // "73 + 32" and "89 %": the first number
                notes_[name] = got, printf("%s %s: %s\n", got.empty() ? "MISSING" : "noted  ", name.c_str(), got.empty() ? rest().c_str() : got.c_str()), good_ &= !got.empty();
            } else if (what == "agree") {                       // agree NAME NAME ...: what was noted under these names is the same
                std::string all;
                bool same = true;
                for (auto& n : a) all += " " + n + "=" + notes_[n], same &= notes_[n] == notes_[a.at(0)] && !notes_[n].empty();
                printf("%s%s\n", same ? "ok     " : "APART  ", all.c_str()), good_ &= same;
            } else if (what == "names") {                       // what can be clicked now
                run(1 / 60.0);
                for (auto& t : g.targets) puts(t.name.c_str());
            } else if (what == "go") {                          // go [free]: let the clock run, if it stands; free: and nothing lies there that wants an answer
                if (g.paused && (a.empty() || asks(g).empty())) tap("space", SDL_KMOD_NONE, true), tap("space", SDL_KMOD_NONE, false);
                puts(g.paused ? "stands" : "runs");
            } else if (what == "meet") {                        // run until the interface shows this, at most ten minutes at sixty pictures a second
                const std::string n = a.at(0).substr(1);
                auto there = [&] { return std::any_of(g.targets.begin(), g.targets.end(), [&](auto& t) { return called(t.name, n); }); };
                for (int i = 0; i < 60 * (g.paused ? 10 : 600) && !there(); ++i) run(1 / 60.0);
                if (!there()) printf("NEVER %s\n", a[0].c_str()), good_ = false;
            } else if (what == "no") {                          // the interface shows nothing of that name
                run(0.2);
                const bool there = std::any_of(g.targets.begin(), g.targets.end(), [&](auto& t) { return called(t.name, a.at(0).substr(1)); });
                printf("%s %s\n", there ? "THERE  " : "ok      no", a[0].c_str()), good_ &= !there;
            } else if (what == "still") {                       // nothing that has a name moves by itself: with the clock and the camera at rest
                std::vector<std::pair<std::string, std::pair<float, float>>> was;
                std::string worst;
                float most = 0;
                for (int i = 0; i < 40; ++i) {
                    if (i) for (auto& o : was) {
                        float near = 1e9f;                      // several may bear one name
                        for (auto& t : g.targets) if (t.name == o.first) near = std::min(near, std::hypot(t.x - o.second.first, t.y - o.second.second));
                        if (near < 1e9f && near > most) most = near, worst = o.first;
                    }
                    was.clear();
                    for (auto& t : g.targets) if (t.name != "clock:now") was.push_back({t.name, {t.x, t.y}});
                    run(i % 2 ? 0.5 : 1 / 60.0);                // slow pictures and fast ones
                }
                printf("%s still: %s by %.2f\n", most < 0.6f ? "ok     " : "MOVES  ", worst.c_str(), most), good_ &= most < 0.6f;
            } else if (what == "there") {                       // there NAME HOW_MANY METRES: so many things whose names begin like that stand about the place last looked at, once all is worked out
                int n = 0;
                for (int tries = 0; tries < 300 && (g.loading || tries < 3); ++tries) run(1 / 60.0);
                for (auto& t : g.things) n += t.name.rfind(a.at(0), 0) == 0 && std::hypot(t.x - at_[0], t.y - at_[1]) < std::atof(a.at(2).c_str());
                printf("%s there: %d %s%s\n", n >= std::atoi(a.at(1).c_str()) ? "ok     " : "NOBODY ", n, a[0].c_str(), g.paused ? ", the clock stands" : ""), good_ &= n >= std::atoi(a.at(1).c_str());
            } else if (what == "letter") {                      // letter ID: somebody's letter (data/countries/<ID>/letters.txt) lies on his desk now, whether its reasons hold or not
                const int m = g.war && g.war->cabinets ? g.war->cabinets.data->letter(a.at(0)) : -1;
                if (m >= 0) g.war->cabinets.states.lay(m), run(0.2); else printf("MISSING letter %s\n", a.at(0).c_str()), good_ = false;
            } else if (what == "shot") shot(a.at(0));
            else if (what == "sky") sky(a.empty() ? "" : a[0]), run(0.1);
            else if (what == "light") light(a.empty() ? -1 : std::atof(a[0].c_str())), run(1 / 60.0);
            else if (what == "models") {                        // all in the picture is as fine as it should be; `models loose` only says it
                int pieces = 0, pages = 0, starved = 0;
                run(1), rooms(pieces, pages, starved);
                printf("%s models: %d pieces and %d pages wanted, %d without room\n", starved ? "COARSE " : "ok     ", pieces, pages, starved);
                good_ &= !starved || (!a.empty() && a[0] == "loose");
            }
            // Only here, not in tools/dev/drive. A company by its name, spaces as underscores; it is looked at where it is drawn.
            else if (what == "look") {
                std::string who = a.at(0);
                std::replace(who.begin(), who.end(), '_', ' ');
                size_t i = 0;
                auto opt = [&](size_t k) { return k < a.size() ? std::atof(a[k].c_str()) : 0.0; };
                if (double lon, lat; std::sscanf(who.c_str(), "%lf:%lf", &lon, &lat) == 2) {       // or a place: LONGITUDE:LATITUDE DISTANCE
                    double x_, y_;
                    map::project(lon, lat, x_, y_), at_[0] = x_, at_[1] = y_, look(x_, y_, opt(1), opt(2), opt(3));
                    continue;
                }
                if (who == "fire") {                            // the nearest vehicle that burns in the battles near the camera: DISTANCE YAW TILT
                    double best = 1e18, x_ = 0, y_ = 0;
                    for (auto& h : g.heard) for (auto& f : h.fires) if (const double fx = h.x + double(f.x), fy = h.y + double(f.y), d = std::hypot(fx - there_[0], fy - there_[1]); d < best) best = d, x_ = fx, y_ = fy;
                    if (best < 1e18) there_[0] = x_, there_[1] = y_, look(x_, y_, opt(1), opt(2), opt(3)); else printf("NOBODY fire\n"), good_ = false;
                    continue;
                }
                if (who == "there") { look(there_[0] + opt(4), there_[1] + opt(5), opt(1), opt(2), opt(3)); continue; }          // the company looked at last, or so many metres east and north of it, from another height: DISTANCE YAW TILT EAST NORTH
                if (who.rfind("division:", 0) == 0) {           // one of his by its name, wherever the war has taken it: division:4th_Panzer_Division DISTANCE
                    const auto u = g.war ? std::find_if(g.war->units.begin(), g.war->units.end(), [&](const campaign::Unit& q) { return q.nation == g.nation && !q.gone_() && q.name == who.substr(9); }) : decltype(g.war->units.begin()){};
                    if (!g.war || u == g.war->units.end()) { printf("NOWHERE %s\n", who.c_str()), good_ = false; continue; }
                    at_[0] = g.war->ground->mapX(u->cell), at_[1] = g.war->ground->mapY(u->cell), look(at_[0], at_[1], opt(1), opt(2), opt(3)), printf("%s: %s\n", who.c_str(), g.war->place(u->cell).c_str());
                    continue;
                }
                if (who == "friends") {                         // the greatest battle that our friends fight without us: DISTANCE
                    bool found = false;
                    int key = -1;
                    if (g.war) for (auto& f : g.fights) if (!found && !f.ours.empty() && std::none_of(f.ours.begin(), f.ours.end(), [&](int k) { return g.war->units[size_t(k)].nation == g.nation; }))
                        found = true, key = f.key, at_[0] = g.war->ground->mapX(f.cell), at_[1] = g.war->ground->mapY(f.cell), look(at_[0], at_[1], opt(1), opt(2), opt(3)), printf("friends fight: %s\n", f.name.c_str());
                    if (!found) printf("NOWHERE a battle of our friends\n"), good_ = false;
                    for (int tries = 0; found && tries < 900; ++tries) {               // and to where its companies are, once they are there
                        run(1 / 60.0);
                        double x_ = 0, y_ = 0, best = 1e18;
                        for (auto& t : g.stands) if (t.key == key) for (auto& q : t.now->companies) if (q.side == g.player && !q.gone()) if (const double x1 = t.scene.x + q.x / 10.0, y1 = t.scene.y + q.y / 10.0, d = std::hypot(x1 - at_[0], y1 - at_[1]); d < best) best = d, x_ = x1, y_ = y1;
                        if (best < 1e18) { printf("a company of theirs %.1f km from the middle of it\n", best / 1000), look(at_[0] = x_, at_[1] = y_, opt(1), opt(2), opt(3)); break; }
                    }
                    continue;
                }
                const bool life = who == "refugees" || who == "prisoners" || who == "guards" || who == "wounded" || who == "medical" || who == "supply" || who == "airfield" || who == "hospital" || who == "dump" || who == "railhead" || who == "staff" || who == "office" || who == "gate" || who == "drill" || who == "stables" || who == "garage" || who == "range";      // behind the front and in the barracks, whoever is nearest
                if (who == "rest" || who == "horses" || who == "riders" || who == "battery" || who == "trench" || who == "train" || life || (who.rfind("battery:", 0) == 0 || who.rfind("company:", 0) == 0)) {      // of our own near the camera: a company at rest on foot, or with horses; riders or a battery on the march; a train, its middle. The nearest
                    double best = 1e18, bx = 0, by = 0;
                    std::string name;
                    int stand = 0, company = -1;                // whose place it is
                    for (int tries = 0; tries < 300 && (g.loading || !tries); ++tries) run(1 / 60.0);
                    if (who != "train") { for (auto& t : g.stands) if (t.now && (!t.fought || who.rfind("company:", 0) == 0)) for (size_t k = 0; k < t.now->companies.size(); ++k) {
                        const auto& c = t.now->companies[k];
                        const auto branch = sim::types[c.type].branch;
                        if (life && (c.gone() || k >= t.outfits.size() || t.outfits[k] < 0 || g.outfits[size_t(t.outfits[k])].service != who)) continue;
                        if (who == "trench") {                  // whoever has dug for days, wherever that is within the view
                            const double x_ = t.scene.x + c.x / 10.0, y_ = t.scene.y + c.y / 10.0, d = std::hypot(x_ - at_[0], y_ - at_[1]);
                            if (!c.gone() && !c.moving && c.dug >= 860 && t.now->ground.coverAt(c.x / 10, c.y / 10) == sim::Open && (branch == sim::Branch::Rifle || branch == sim::Branch::MotorRifle) && d < best) best = d, bx = x_, by = y_, stand = t.key, company = int(k), name = c.name + ", " + t.name + ", dug " + std::to_string(c.dug) + ", " + std::to_string(c.posts) + " works, wire " + std::to_string(c.wire) + ", " + std::to_string(c.men) + " men";
                            continue;
                        }
                        if ((who.rfind("battery:", 0) == 0 || who.rfind("company:", 0) == 0)) {    // whoever is on the march with such a gun or vehicle, or called so, by a part of the name in the lists: battery:150_mm, battery:motorcycle_company; company: likewise, on the march or not
                            const bool own = k < t.outfits.size() && t.outfits[k] >= 0 && size_t(t.outfits[k]) < g.outfits.size();
                            bool has = own && (g.outfits[size_t(t.outfits[k])].weapons + "\n" + g.outfits[size_t(t.outfits[k])].vehicles + "\n" + g.outfits[size_t(t.outfits[k])].name).find(who.substr(8)) != std::string::npos;
                            has |= !own && std::string(sim::types[c.type].name).find(who.substr(8)) != std::string::npos;
                            for (int q = 0; q < sim::kGroups && !own && !has; ++q) if (const int w = sim::types[c.type].group[q].weapon; w >= 0) has = std::string(sim::weapons[w].name).find(who.substr(8)) != std::string::npos;
                            const double x_ = t.scene.x + c.x / 10.0, y_ = t.scene.y + c.y / 10.0, d = std::hypot(x_ - at_[0], y_ - at_[1]);
                            if (has && (c.moving || who[0] == 'c') && !c.gone() && d < best) best = d, bx = x_, by = y_, stand = t.key, company = int(k), name = c.name + ", " + t.name + (own ? ", " + g.outfits[size_t(t.outfits[k])].weapons : "");
                            continue;
                        }
                        if ((who == "riders" || who == "battery") && (branch != (who == "riders" ? sim::Branch::Cavalry : sim::Branch::Artillery) || !c.moving || c.men < 60)) continue;
                        if (!life && ((c.side != g.player && !g.everything) || c.gone() || ((c.moving || !c.path.empty() || c.dug) && who != "riders" && who != "battery") || (who == "rest" ? branch != sim::Branch::Rifle : branch != sim::Branch::Cavalry && branch != sim::Branch::Artillery))) continue;
                        const double x_ = t.scene.x + c.x / 10.0, y_ = t.scene.y + c.y / 10.0, d = std::hypot(x_ - at_[0], y_ - at_[1]) + (c.men ? 0 : 1e6);       // who is indoors only if nobody is out
                        if (d < best) best = d, bx = x_, by = y_, stand = t.key, company = int(k), name = c.name + ", " + t.name;
                    } } else for (auto& t : g.transports) if (t.line) {
                        double left = t.before + (t.now - t.before) * double(t.between) - 100;
                        const auto& l = *t.line;
                        size_t k = 1;
                        for (double step = 0; k + 1 < l.size() && left > (step = std::hypot(l[k].first - l[k - 1].first, l[k].second - l[k - 1].second)); ++k) left -= step;
                        const double d = std::hypot(l[k].first - at_[0], l[k].second - at_[1]), len = std::max(1.0, std::hypot(l[k].first - l[k - 1].first, l[k].second - l[k - 1].second));
                        if (d < best) best = d, bx = l[k - 1].first + (l[k].first - l[k - 1].first) * left / len, by = l[k - 1].second + (l[k].second - l[k - 1].second) * left / len, name = "a train of " + t.name + ", " + (t.now == t.before ? "standing" : "under way");
                    }
                    if (best > 1e17) { printf("NOBODY %s\n", who.c_str()), good_ = false; continue; }
                    printf("%s\n", name.c_str()), look(bx + opt(4), by + opt(5), opt(1), opt(2), opt(3)), there_[0] = bx, there_[1] = by;
                    // From near by they keep to the road, which may be 300 m from where the war has them.
                    for (int twice = 0; twice < 2 && company >= 0; ++twice) {
                        run(0.3);
                        for (auto& h : g.heard) if (h.key == stand && size_t(company) < h.troops.size() && h.troops[size_t(company)].id >= 0) there_[0] = h.x + double(h.troops[size_t(company)].x), there_[1] = h.y + double(h.troops[size_t(company)].y), look(h.x + double(h.troops[size_t(company)].x) + opt(4), h.y + double(h.troops[size_t(company)].y) + opt(5), opt(1), opt(2), opt(3));
                    }
                    continue;
                }
                if (who == "kill") {                            // where the next vehicle is about to be hit; an hour of the game at most
                    const double until = g.minutes() + 60;
                    double hx = 0, hy = 0;
                    bool found = false;
                    while (!found && g.minutes() < until && !g.paused) {
                        for (auto& h : g.heard) for (auto& q : h.shots) if (const double in = h.from + double(q.at) + double(q.flight) - g.minutes() * 60; !found && q.kill && in > 1) found = true, printf("a hit in %.1f s\n", in), hx = h.x + double(q.tx), hy = h.y + double(q.ty);
                        if (!found) run(1 / 60.0);
                    }
                    if (found) look(hx, hy, opt(1), opt(2), opt(3));
                    else printf("NOBODY kill\n"), good_ = false;
                    continue;
                }
                if (who == "thrown") {                          // where a shell of the record is about to come down among men; two hours of the game at most
                    const double until = g.minutes() + 120;
                    bool found = false;
                    while (!found && g.minutes() < until && !g.paused) {
                        for (auto& h : g.heard) for (auto& q : h.shots) if (const double in = h.from + double(q.at) + double(q.flight) - g.minutes() * 60; !found && q.mark && in > 1.5 && in < 9 && g.now())
                            for (auto& c : g.now()->companies) if (!found && !c.gone() && !c.vehiclesRunning() && c.men > 40 && std::hypot(h.x + double(q.tx) - g.scene.x - c.x / 10.0, h.y + double(q.ty) - g.scene.y - c.y / 10.0) < 14) { found = true, look(h.x + double(q.tx), h.y + double(q.ty), opt(1), opt(2), opt(3)); break; }
                        if (!found) run(1 / 60.0);
                    }
                    if (!found) printf("NOBODY thrown\n"), good_ = false;
                    continue;
                }
                if (who == "ruins" || who == "rubble") {        // a company that lies among ruins; rubble: that drives there on tracks. Three hours of the game at most
                    const double until = g.minutes() + 180, side = map::tileSize(map::kThings);
                    float best = 1e9f;
                    double x = 0, y = 0, cx_ = 0, cy_ = 0;
                    std::string found;
                    while (best > 1e8f && g.minutes() < until && !g.paused) {
                        for (int q = 0; q < 30; ++q) run(1 / 60.0);
                        for (const Stand& t : g.stands) for (const auto& c : t.now->companies) {
                            if (c.gone() || (c.side != g.player && !g.everything && c.seen < 600) || (who == "rubble") != (sim::types[c.type].branch == sim::Branch::Tank) || (who == "rubble" && !c.moving) || (who == "ruins" && c.moving)) continue;
                            const double cx = t.scene.x + c.x / 10.0, cy = t.scene.y + c.y / 10.0;
                            for (const auto& [k, l] : g.left) for (const auto& r : l->ruins) {
                                const double rx = map::kX0 + double(uint32_t(k)) * side + double(r.x), ry = map::kY0 + double(k >> 32) * side + double(r.y);
                                if (const float d = float(std::hypot(rx - cx, ry - cy)); d < (a.size() > 4 ? std::atof(a[4].c_str()) : 60) && d < best) best = d, x = rx, y = ry, found = c.name + ", " + std::to_string(c.men) + " men, state " + std::to_string(int(c.state));
                            }
                        }
                    }
                    if (best > 1e8f) printf("NOBODY among ruins\n"), good_ = false;
                    else map::unproject(x, y, cx_, cy_), printf("%s, %.0f m from a ruin, at %.4f:%.4f\n", found.c_str(), double(best), cx_, cy_), look(x, y, opt(1), opt(2), opt(3));
                    continue;
                }
                if (who == "bridge") {                          // where a bridge has just been blown; a day of the game at most
                    const double until = g.minutes() + 1440;
                    std::vector<std::pair<uint64_t, map::BridgeState>> had = g.world->bridgeStates();
                    bool found = false;
                    while (!found && g.minutes() < until && !g.paused) {
                        run(1 / 60.0);
                        const auto now = g.world->bridgeStates();
                        for (auto& n : now) if (map::Bridge b; !found && n.second == map::BridgeState::Blown && std::find(had.begin(), had.end(), n) == had.end() && g.world->bridge(n.first, b)) found = true, look(b.x, b.y, opt(1), opt(2), opt(3));
                        had = now;
                    }
                    if (!found) printf("NOBODY bridge\n"), good_ = false;
                    else printf("a bridge goes at %02d:%02d\n", int(g.minutes()) / 60 % 24, int(g.minutes()) % 60);
                    continue;
                }
                if (who == "raid") {                            // where dive bombers are about to drop, two seconds before they do; three hours of the game at most
                    const double until = g.minutes() + 180;
                    bool found = false;
                    while (!found && g.minutes() < until && !g.paused) {
                        for (auto& h : g.heard) for (auto& r : h.raids) if (!found && r.state == sound::Raid::Hits && r.since(0, g.reel) < 0) found = true, look(h.x + double(r.x), h.y + double(r.y), opt(1), opt(2), opt(3));
                        if (!found) run(1 / 60.0);
                    }
                    if (!found) printf("NOBODY raid\n"), good_ = false;
                    continue;
                }
                if (who == "shot" || who == "burst" || who == "tank" || who == "hmg" || who == "mortar" || who == "howitzer") {          // the next gun, or machine gun, to fire: be there two seconds of the game before it does
                    const sound::Shot* next = nullptr;
                    const double pace = g.pace.test;
                    g.pace.test = std::max(pace, 6.0);          // while it looks for one
                    for (int tries = 0; tries < 60 * 100 && !next; ++tries) {
                        if (!g.heard.empty()) for (auto& q : g.heard[0].shots) {
                            const double in = g.heard[0].from + double(q.at) - g.minutes() * 60;
                            const bool heavy = !q.vehicle && sound::small(q.arm) && q.rounds > 1 && sim::types[g.now()->companies[size_t(q.company)].type].branch == sim::Branch::MachineGun;
                            const bool fits = who == "tank" ? q.vehicle : who == "hmg" ? heavy : who == "mortar" ? q.arm == sound::Arm::Mortar : who == "howitzer" ? !q.vehicle && q.arm >= sound::Arm::Gun75 && q.flight > 5 : who == "burst" ? !q.vehicle && sound::small(q.arm) && q.rounds > 1 : q.arm >= sound::Arm::Gun20;
                            const auto& by = g.now()->companies[size_t(q.company)];
                            if (fits && (by.side == g.player || by.seen >= 600) && in > 2 && in < 7 && q.chance < 0.3f && (!next || q.at < next->at)) next = &q;
                        }
                        if (!next) run(1 / 60.0);
                    }
                    g.pace.test = pace;
                    if (!next) { printf("NOBODY %s\n", who.c_str()), good_ = false; continue; }
                    printf("%s fires\n", g.now()->companies[size_t(next->company)].name.c_str());
                    // Only near by it is known who of the company it is: go there, and then to him.
                    const int16_t company = next->company;
                    float at = next->at;
                    const sound::Arm arm = next->arm;
                    run(1 / 60.0);                              // now they are tied to men, and those of men who run are not fired
                    for (float first = 1e9f; auto& q : g.heard[0].shots) if (const double in = g.heard[0].from + double(q.at) - g.minutes() * 60; q.company == company && q.arm == arm && q.chance < 0.3f && in > 1.5 && q.at < first) first = at = q.at;
                    for (int twice = 0; twice < 3; ++twice) for (auto& q : g.heard[0].shots) if (q.company == company && q.at == at) { look(g.heard[0].x + double(q.x), g.heard[0].y + double(q.y), opt(1), opt(2), opt(3)); break; }
                    continue;
                }
                while (g.now() && i < g.now()->companies.size() && g.now()->companies[i].name != who) ++i;
                if (g.now() && (who == "attack" || who == "assault" || who == "tanks" || who == "march" || who == "dug" || who == "ride" || who == "digs")) {       // wherever foot soldiers, or tanks, attack under the heaviest fire in open country; or the fastest are on the move out of it
                    int best = -1;
                    for (size_t k = 0; k < g.now()->companies.size(); ++k) {
                        const auto &c = g.now()->companies[k], &b = g.before()->companies[k];
                        const int far = (std::abs(c.x - b.x) + std::abs(c.y - b.y)) * 60 / std::max(1, g.now()->seconds() - g.before()->seconds());       // decimetres a minute
                        if (who == "ride") { if (!c.gone() && sim::types[c.type].branch == sim::Branch::Cavalry && far > 500 && far > best && g.now()->ground.coverAt(c.x / 10, c.y / 10) == sim::Open) best = far, i = k; continue; }
                        if (who == "digs") { if (!c.gone() && !c.moving && !c.fired && c.suppression < 30 && c.dug > 60 && c.dug < 700 && c.men > 100 && c.dug > best) best = c.dug, i = k; continue; }
                        if (who == "dug") { if (!c.gone() && !c.moving && (sim::types[c.type].branch == sim::Branch::Rifle || sim::types[c.type].branch == sim::Branch::Cavalry || sim::types[c.type].branch == sim::Branch::MachineGun) && c.dug > best) best = c.dug, i = k; continue; }
                        if (who == "march") { if (!c.gone() && !c.fired && c.suppression < 20 && c.order != sim::Order::Assault && far > 500 && far > best) best = far, i = k; continue; }
                        const bool tanks = sim::types[c.type].vehicles[0].vehicle >= 0;
                        if (c.gone() || c.order != sim::Order::Assault || tanks != (who == "tanks") || far < 100 || g.now()->ground.coverAt(c.x / 10, c.y / 10) != sim::Open) continue;
                        if (c.suppression > best) best = c.suppression, i = k;
                    }
                    if (best >= 0) {
                        const auto& c = g.now()->companies[i];
                        printf("%s, %02d:%02d, suppression %d, %d men", c.name.c_str(), g.now()->tick / 60 % 24, g.now()->tick % 60, c.suppression, c.men);
                        if (const int t = c.target; t >= 0) printf(", at %s, %.0f m", g.now()->companies[size_t(t)].name.c_str(), std::hypot(double(g.now()->companies[size_t(t)].x - c.x), double(g.now()->companies[size_t(t)].y - c.y)) / 10);
                        printf("\n");
                    }
                }
                if (!g.now() || i >= g.drawn.size()) { printf("NOBODY %s\n", who.c_str()), good_ = false; continue; }
                there_[0] = g.drawn[i].x, there_[1] = g.drawn[i].y, look(there_[0] + opt(4), there_[1] + opt(5), opt(1), opt(2), opt(3));
            } else if (what == "zoom") zoom(std::atof(a.at(0).c_str()));
            else if (what == "wake") g.wakes = true;            // Asia's war on its squares, from the next hour on
            else if (what == "state") { if (g.now()) printf("state %d %016llx\n", g.now()->tick, (unsigned long long)g.now()->hash()); }       // of the battle: it must not depend on where one looks
            else if (what == "unseen") {                        // nobody but ours has a counter outside a battle, unless one of ours is near enough to see him
                const app::Stand* open = nullptr;
                int shown = 0, wrong = 0, there = 0;
                for (auto& s : g.stands) { if (s.fought && !open) open = &s; if (!s.fought) for (auto& c : s.now->companies) there += c.side != g.player && !c.gone(); }
                for (auto& o : g.others) for (auto& s : g.stands) if (s.key == o.stand && !s.fought) {
                    const auto& c = s.now->companies[size_t(o.mark.company)];
                    if (c.side == g.player) continue;
                    const double far = std::min(5000, open ? open->now->visibility() : s.now->visibility()) + 60;
                    bool near = false;
                    for (auto& t : g.stands) for (auto& q : t.now->companies) near |= q.side == g.player && !q.gone() && std::hypot(t.scene.x + q.x / 10.0 - s.scene.x - c.x / 10.0, t.scene.y + q.y / 10.0 - s.scene.y - c.y / 10.0) < far;
                    ++shown, wrong += !near;
                }
                printf("unseen: %d companies of the enemy's outside a battle, %d shown, %d of them that nobody sees\n", there, shown, wrong);
                if (wrong || !there || (!a.empty() && a[0] == "none" && shown)) good_ = false;       // none: while there is no war
            } else if (what == "pace") g.pace.test = std::atof(a.at(0).c_str());        // so many times real time; 0: as the player has it
            else if (what == "arrive") {                        // there at one stroke, and what the player sees of it in the next seconds, by the clock on the wall: NAME LONGITUDE:LATITUDE DISTANCE BEARING TILT [FROM]; "there" is the company looked at last. FROM: glides in from that distance
                double lon = 0, lat = 0, x_, y_;
                if (a.size() > 1 && (a[1] == "there" || std::sscanf(a[1].c_str(), "%lf:%lf", &lon, &lat) == 2)) {
                    auto opt = [&](size_t k) { return k < a.size() ? std::atof(a[k].c_str()) : 0.0; };
                    if (a[1] == "there") x_ = there_[0], y_ = there_[1]; else map::project(lon, lat, x_, y_);
                    at_[0] = x_, at_[1] = y_, arrive(a[0], x_, y_, opt(2), opt(3), opt(4), opt(5));
                }
            } else if (what == "film") film(a.at(0), std::atoi(a.at(1).c_str()), std::atoi(a.at(2).c_str()), a.size() > 3 ? std::atof(a[3].c_str()) : 0, a.size() > 4 ? std::atof(a[4].c_str()) : 0);      // so many pictures, one every so many sixtieths of a second
            else if (what == "mousemove") { if (place(x, y)) move(x, y); }
            else if (what == "click" || what == "double" || what == "try") {               // try: a click, if the interface shows it
                if (what == "try" && std::none_of(g.targets.begin(), g.targets.end(), [&](auto& t) { return called(t.name, a.at(0).substr(1)); })) continue;
                if (place(x, y)) {
                    int b = number(1);
                    move(x, y), run(0.05), press(b, true, 1), press(b, false, 1);
                    if (what == "double") press(b, true, 2), press(b, false, 2);
                    run(0.1);
                }
            } else if (what == "drag") {
                float u = 0, v = 0;
                if (place(x, y) && place(u, v)) {
                    int b = number(1);
                    move(x, y), run(0.05), press(b, true, 1);
                    for (int i = 1; i <= 8; ++i) move(x + (u - x) * float(i) / 8, y + (v - y) * float(i) / 8), run(0.03);
                    press(b, false, 1), run(0.1);
                }
            } else if (what == "stroke" || what == "lift") {    // stroke PLACE PLACE ... [3] [held]: the pencil through all of these without being lifted; a place is @NAME or LONGITUDE:LATITUDE. 3: with the right button. held: it stays down until `lift`
                const bool lift = what == "lift";
                int b = 1;
                bool held = false;
                std::vector<std::pair<float, float>> way;
                for (; !lift && at < a.size();) {
                    double lon, lat, u, v;
                    if (a[at] == "3") b = 3, ++at;
                    else if (a[at] == "held") held = true, ++at;
                    else if (std::sscanf(a[at].c_str(), "%lf:%lf", &lon, &lat) == 2) { map::project(lon, lat, u, v); if (project(u, v, x, y)) way.push_back({x, y}); ++at; }
                    else if (place(x, y)) way.push_back({x, y}); else break;
                }
                if (lift) press(buttons_ & SDL_BUTTON_RMASK ? 3 : 1, false, 1), run(0.1);
                else if (way.size() < 2) printf("NOWHERE stroke %s\n", rest().c_str()), good_ = false;
                else {
                    move(way[0].first, way[0].second), run(0.05), press(b, true, 1);
                    for (size_t k = 1; k < way.size(); ++k) {
                        const float dx = way[k].first - way[k - 1].first, dy = way[k].second - way[k - 1].second;
                        const int n = std::max(2, int(std::hypot(dx, dy) / 9));
                        for (int i = 1; i <= n; ++i) move(way[k - 1].first + dx * float(i) / float(n), way[k - 1].second + dy * float(i) / float(n)), run(1 / 60.0);
                    }
                    if (!held) press(b, false, 1);
                    run(0.1);
                }
            } else if (what == "wheel") {                       // notches up
                SDL_Event e{};
                e.type = SDL_EVENT_MOUSE_WHEEL, e.wheel.mouse_x = x_, e.wheel.mouse_y = y_;
                for (int n = number(1), i = 0; i < std::abs(n); ++i) e.wheel.y = n > 0 ? 1.0f : -1.0f, send(e), run(0.05);
            } else if (what == "keydown" || what == "keyup" || what == "key") {
                std::string k = a.at(0);
                SDL_Keymod mod = held_;
                for (size_t p; (p = k.find('+')) != std::string::npos && p + 1 < k.size(); k = k.substr(p + 1)) mod |= k.substr(0, p) == "ctrl" ? SDL_KMOD_LCTRL : SDL_KMOD_LSHIFT;
                if (k == "shift" || k == "ctrl") held_ = what == "keydown" ? (k == "shift" ? SDL_KMOD_LSHIFT : SDL_KMOD_LCTRL) : SDL_KMOD_NONE, mod = held_;
                if (what != "keyup") tap(k, mod, true);
                if (what != "keydown") tap(k, what == "key" ? held_ : mod, false);
                run(0.1);
            } else if (what == "expect" || what == "refuse") {
                bool found = false;
                const std::regex r(rest());
                for (int t = 0; !found && t < (what == "expect" ? 600 : 1); ++t) {      // what is expected may take ten seconds to come
                    if (t) run(1 / 60.0);
                    for (size_t i = from; i < g.log.size(); ++i) found |= std::regex_search(g.log[i], r);
                }
                const bool ok = found == (what == "expect");
                printf("%s %s\n", ok ? (found ? "ok     " : "ok      no") : found ? "UNWANTED" : "MISSING", rest().c_str()), good_ &= ok;
            } else if (what == "clear") from = g.log.size();
            else printf("what is \"%s\"?\n", what.c_str()), good_ = false;
            fflush(stdout);
        }
        if (!lines) printf("NOWHERE a single line in %s: that tests nothing\n", file.c_str()), good_ = false;
        for (auto& l : g.log) if (l.find("FAULT: ") != std::string::npos) printf("UNWANTED %s\n", l.c_str()), good_ = false;       // ui::Ui::audit
        return good_;
    }

private:
    static std::vector<std::string> asks(const Game& g) {       // the buttons of whatever slip or paper wants an answer
        std::vector<std::string> n;
        for (auto& t : g.targets) for (const char* k : {"ask:", "strike:on", "strike:leave", "strike:hold", "pool:", "read:", "tonight:", "end:", "decide:", "found:", "lull:done", "lead:", "lesson:", "raid:", "fight:here", "fight:give", "fight:yes", "over:", "day:", "aims:sign", "west:", "bridge:blow"}) if (t.name.starts_with(k) && std::find(n.begin(), n.end(), t.name) == n.end()) n.push_back(t.name);
        return n;
    }
    void say(const Game& g) {
        auto now = g.said;
        std::stable_sort(now.begin(), now.end(), [](auto& p, auto& q) { return int(p.y / 4) < int(q.y / 4); });
        std::vector<std::string> all;
        int words = 0;
        for (auto& t : now) {
            all.push_back(t.name);
            if (std::find(said_.begin(), said_.end(), t.name) != said_.end()) continue;
            printf("  | %d,%d %s\n", int(t.x), int(t.y), t.name.c_str());
            std::istringstream in(t.name);
            for (std::string w; in >> w;) words += std::isalpha(uint8_t(w[0])) != 0;
        }
        said_ = all, printf("  = %d words that are new\n", words);
    }
    std::vector<std::string> said_;                             // the last time it was asked
    std::map<std::string, std::string> notes_;                  // "note": what stood on which page
    double sat_ = 0;                                            // seconds at the table, clock running or not
    static bool called(const std::string& name, const std::string& n) { return n.ends_with('*') ? name.starts_with(n.substr(0, n.size() - 1)) : name == n; }       // "other:*": the first of them
    void move(float x, float y) {
        SDL_Event e{};
        e.type = SDL_EVENT_MOUSE_MOTION, e.motion.x = x, e.motion.y = y, e.motion.xrel = x - x_, e.motion.yrel = y - y_, e.motion.state = buttons_;
        x_ = x, y_ = y, send(e);
    }
    void press(int button, bool down, int clicks) {
        SDL_Event e{};
        e.type = down ? SDL_EVENT_MOUSE_BUTTON_DOWN : SDL_EVENT_MOUSE_BUTTON_UP;
        e.button.button = uint8_t(button), e.button.down = down, e.button.clicks = uint8_t(clicks), e.button.x = x_, e.button.y = y_;
        buttons_ = down ? buttons_ | SDL_BUTTON_MASK(button) : buttons_ & ~SDL_BUTTON_MASK(button);
        send(e);
    }
    void tap(std::string k, SDL_Keymod mod, bool down) {
        if (k == "space") k = "Space";                          // xdotool's names to SDL's
        if (k == "shift") k = "Left Shift";
        if (k == "ctrl") k = "Left Ctrl";
        if (k == "BackSpace") k = "Backspace";
        SDL_Event e{};
        e.type = down ? SDL_EVENT_KEY_DOWN : SDL_EVENT_KEY_UP;
        e.key.key = SDL_GetKeyFromName(k.c_str()), e.key.scancode = SDL_GetScancodeFromName(k.c_str()), e.key.mod = mod, e.key.down = down;
        send(e);
    }
    float x_ = 0, y_ = 0;
    SDL_MouseButtonFlags buttons_ = 0;
    SDL_Keymod held_ = SDL_KMOD_NONE;
    double there_[2] = {}, at_[2] = {};                                         // where "look LONGITUDE:LATITUDE" went last
    bool good_ = true;
};
}  // namespace app
