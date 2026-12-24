// Divisions over the sea, both ways, on one page. Ours for an ally: how many and who, the day on which each is ashore, whose word they follow there, what is left at home, what the ally hopes
// for and what the general staff counts on. An ally's for us: who is here, who is on the way, what holds the others back, and the two things we can ask. The sums are allies.cpp's and
// the book of tasks'; the page is opened from "What is asked of you", from Decisions and from the ally's page under Diplomacy.
#include "calendar.hpp"
#include "campaign/chancellery.hpp"
#include "sound/cue.hpp"
#include "ui.hpp"
#include <algorithm>

namespace ui {
using namespace campaign;
static std::string day(int d) { return calendar::words(d).substr(0, calendar::words(d).rfind(' ')); }
static std::string count(int n, const char* one, const char* many) { static const char* const w[] = {"no", "one", "two", "three", "four", "five", "six", "seven", "eight", "nine", "ten", "eleven", "twelve"}; return (n >= 0 && n <= 12 ? std::string(w[n]) : std::to_string(n)) + " " + (n == 1 ? one : many); }
static std::string low(std::string s) { if (!s.empty() && s[0] >= 'A' && s[0] <= 'Z') s[0] = char(s[0] + 32); return s; }
static std::string upper(std::string s) { if (!s.empty() && s[0] >= 'a' && s[0] <= 'z') s[0] = char(s[0] - 32); return s; }

void Ui::abroadOpen(app::Game& g, uint8_t ally) {
    if (!g.war || !ally) return;
    couldOpen_ = false, abroad_ = {}, abroad_.ally = ally, abroad_.ours = !g.war->force(ally, g.nation) && (g.war->maySend(ally) || g.war->force(g.nation, ally));
    abroad_.many = std::clamp(g.war->maySend(ally), 0, 2), sound::play(sound::Cue::Paper), g.report("divisions abroad: " + g.war->nations[ally].name);
}
// Whether there is anything to say on it today.
bool Ui::abroadIs(const app::Game& g, uint8_t ally) const {
    const Campaign& c = *g.war;
    return c.force(g.nation, ally) || c.force(ally, g.nation) || c.maySend(ally) || c.mayBeg(ally, Overseas::More);
}

void Ui::abroadSheet(Paint& p, app::Game& g) {
    Campaign& c = *g.war;
    const uint8_t ally = abroad_.ally;
    if (!ally || c.nations[ally].fallen || !abroadIs(g, ally)) { abroad_.ally = 0; return; }
    if (abroad_.hour != c.hour || abroad_.said) {               // the sum goes once over the whole map
        abroad_.hour = c.hour, abroad_.said = false;
        abroad_.weigh = abroad_.ours ? c.weighAlly(g.nation, ally) : c.weighAlly(ally, g.nation);
        abroad_.most = abroad_.ours ? c.maySend(ally) : 0;
        abroad_.front.clear();
        if (abroad_.ours) if (const auto l = c.fronts(ally); !l.empty() && l[0].head.starts_with("The front")) { const std::string& t = l[0].text; abroad_.front = l[0].head + ": " + low(t.substr(0, t.find(". "))) + "."; }
    }
    const auto& w = abroad_.weigh;
    const Overseas* f = abroad_.ours ? c.force(g.nation, ally) : c.force(ally, g.nation);
    const std::string him = c.city(ally), name = c.nations[ally].name, land = name.starts_with("United ") || name.starts_with("Soviet ") || name == "Netherlands" ? "the " + name : name;
    const float s = p.s, l = std::max(1.0f, s), wide = std::min(800 * s, p.v.w - 40 * s), h = std::min(476 * s, p.v.h - 50 * s), x0 = std::floor(p.v.w / 2 - wide / 2), y0 = std::floor(p.v.h / 2 - h / 2);
    p.t.box(0, 0, p.v.w, p.v.h, rgb(0x000000, 60));
    hots_.push_back({{0, 0, p.v.w, p.v.h}, {}, {}});
    const Laid laid = lay(p, 58);
    p.sheet({x0, y0, x0 + wide, y0 + h}, 58);
    hots_.push_back({{x0, y0, x0 + wide, y0 + h}, {}, {}, "abroad"});
    const float x = x0 + 34 * s, e = x0 + wide - 34 * s, mid = x + 338 * s, top = y0 + 78 * s;
    p.title(x, y0 + 46 * s, (abroad_.ours ? "Divisions for " : "Divisions from ") + land, 28), p.sign(e, y0 + 45 * s, calendar::words(c.hour / 24), 13, kFaint, Right);
    p.t.box(x, y0 + 57 * s, e, y0 + 57 * s + l, alpha(kInk, 0.6f)), p.t.box(mid, top, mid + l, y0 + h - 74 * s, alpha(kInk, 0.25f));
    // Right: what each side says. One heading, one short paragraph.
    float ry = top + 2 * s;
    auto say_ = [&](const std::string& head, const std::string& text, bool red = false) {
        if (text.empty()) return;
        p.sign(mid + 22 * s, ry + 10 * s, head, 12.5f, kFaint), ry += 17 * s;
        for (auto& t : p.lines(text, 13.5f, e - mid - 22 * s)) p.sign(mid + 22 * s, ry + 11 * s, t, 13.5f, red ? kRed : kInk), ry += 17 * s;
        ry += 11 * s;
    };
    float y = top;
    auto line = [&](const std::string& a, const std::string& b, uint32_t ink = kInk) { p.sign(x, y + 13 * s, fits(p, a, 13.5f, mid - x - 96 * s), 13.5f, ink), p.sign(mid - 20 * s, y + 13 * s, b, 12.5f, kFaint, Right), y += 20 * s; };
    auto head = [&](const std::string& a, const std::string& b = "") { p.sign(x, y + 12 * s, a, 12.5f, kFaint), p.sign(mid - 20 * s, y + 12 * s, b, 12.5f, kFaint, Right), y += 20 * s; };
    auto guests = [&](uint8_t whose, uint8_t host) { std::vector<const Unit*> v; for (auto& u : c.units) if (u.nation == whose && !u.gone_() && c.types[size_t(u.type)].men >= 9000) if (const int k = c.guest(u); k >= 0 && c.overseas[size_t(k)].host == host) v.push_back(&u); return v; };
    const auto there = guests(abroad_.ours ? uint8_t(g.nation) : ally, abroad_.ours ? ally : uint8_t(g.nation));
    if (abroad_.ours) {
        const int owed = f ? f->agreed + int(f->bound.size()) : 0, most = abroad_.most;
        abroad_.many = std::clamp(abroad_.many, std::min(1, most), most);
        if (!there.empty() || owed) {
            head("There, or on the way");
            for (size_t i = 0; i < there.size() && i < 4; ++i) line(there[i]->name, "ashore");
            if (there.size() > 4) line(say("and %zu more", there.size() - 4), "");
            for (size_t i = 0; f && i < f->bound.size() && i < 3; ++i) line(c.units[size_t(f->bound[i])].name, "about " + day((f->lands[i] + 23) / 24));
            if (f && f->agreed) line(upper(count(f->agreed, "more is promised", "more are promised")), f->why == Overseas::Sends || f->why == Overseas::Untrained ? "" : f->why == Overseas::Depots ? "next about " + day(c.depotDay(*f, w, 1 - f->agreed) + 5) : "waits", kBlue);
            y += 8 * s;
        }
        const Dispatch go = dispatch(c, ally, most ? abroad_.many : 0);
        if (most) {
            p.sign(x, y + 16 * s, there.empty() && !owed ? "How many" : "How many more", 13.5f, kFaint);
            p.head(x + 142 * s, y + 21 * s, std::to_string(abroad_.many), 26, kInk, Centre);
            button(p, {x + 96 * s, y, x + 120 * s, y + 24 * s}, "-", 0, false, abroad_.many > 1 ? std::function<void()>([this] { --abroad_.many, sound::play(sound::Cue::Pencil); }) : std::function<void()>{}, kBlue, "abroad:less");
            button(p, {x + 164 * s, y, x + 188 * s, y + 24 * s}, "+", 0, false, abroad_.many < most ? std::function<void()>([this] { ++abroad_.many, sound::play(sound::Cue::Pencil); }) : std::function<void()>{}, kBlue, "abroad:more");
            p.sign(mid - 20 * s, y + 16 * s, say("of %d trained", w.home / 10 + int(w.soon.size())), 12.5f, kFaint, Right), y += 34 * s;
            head("The General Staff would send", "ashore about");
            for (size_t i = 0; i < go.names.size(); ++i) line(go.names[i], day(go.ashore[i]));
            y += 8 * s, head("Under whose command");
            for (int k : {0, 1}) {
                const auto t = p.lines(k ? "Their own commander, with " + him + ". He holds the part of the front that he is given, and does not ask you." : "You. They wait for your orders, like every army of yours.", 13, mid - x - 46 * s);
                const Rect b{x - 6 * s, y, mid - 14 * s, y + (float(t.size()) * 16 + 5) * s};
                if (over(b)) p.t.box(b.x0, b.y0, b.x1, b.y1, kWash);
                p.t.frame(x, y + 4 * s, x + 11 * s, y + 15 * s, std::max(1.0f, 1.2f * s), kInk);
                if (abroad_.led == (k == 1)) p.t.box(x + 3 * s, y + 7 * s, x + 8 * s, y + 12 * s, kInk);
                for (size_t i = 0; i < t.size(); ++i) p.sign(x + 20 * s, y + (13 + 16 * float(i)) * s, t[i], 13);
                hots_.push_back({b, [this, k] { abroad_.led = k == 1, sound::play(sound::Cue::Pencil); }, {}, k ? "abroad:theirs" : "abroad:mine"});
                y = b.y1 + 2 * s;
            }
        } else if (!owed && there.empty()) line("Nobody can go now.", "");
        const int left = std::max(0, w.home / 10 + int(w.soon.size()) - (most ? abroad_.many : 0));
        say_("What stays at home", upper(count(left, "trained division", "trained divisions")) + ", and " + count(std::max(0, (w.raw + w.forming) / 10 - int(w.soon.size())), "that is", "that are") + " still in training. " + (w.keep >= 10 ? "The General Staff would keep " + count(w.keep / 10, "trained one", "trained ones") + (w.coast ? " while the enemy holds the coast across the water." : " for our own coast.") : std::string("Our coast needs no more: nobody holds the one across the water.")), left * 10 < w.keep);
        say_("What " + him + " says", w.lost ? "The capital is lost." : (w.pressed ? "The front is broken. " + him + " asks for everything we have." : w.want >= 10 ? him + " hopes for " + count(w.want / 10, "division", "divisions") + " of ours in all." : him + " asks for none.") + (abroad_.front.empty() ? "" : " " + abroad_.front));
        say_("The way", f && f->agreed && f->why == Overseas::Depots ? "The harbour and the roads behind it have to be made ready for each of them: the depots take one division more every six days at first, later one a month." : f && f->why != Overseas::Sends && f->agreed ? "They do not sail for now: " + std::string(words(f->why)) + "." : go.way + ".");
        if (most) ticket(p, {x, y0 + h - 60 * s, x + 170 * s, y0 + h - 22 * s}, abroad_.many == 1 ? "Send one" : "Send them", s * 0.9f, [this, &g, ally, land] {
            did("send"), did("decision"), g.answers.push_back({say("begin:send:%d:%d", int(ally), abroad_.many), 0}), couldDay_ = -1;
            theirLead_ = abroad_.led ? ally : 0, abroad_.ally = 0, sound::play(sound::Cue::Stamp);
            call(g, say(abroad_.many == 1 ? "%d division goes to " : "%d divisions go to ", abroad_.many) + land, "The diary tells when they sail and land. Government has the page.", {});
        }, "abroad:send");
        else if (f && f->agreed) button(p, {x, y0 + h - 46 * s, x + 180 * s, y0 + h - 22 * s}, "Keep the rest at home", 0, false, [this, &g, ally] { g.answers.push_back({say("begin:send:%d:0", int(ally)), 0}), abroad_.said = true, sound::play(sound::Cue::Slide); }, kRed, "abroad:stop");
    } else {
        head(there.empty() ? "With us" : "With us", there.empty() ? "" : say("%zu", there.size()));
        if (there.empty()) line("None yet.", "", kFaint);
        for (size_t i = 0; i < there.size() && i < 8; ++i) line(there[i]->name, there[i]->cell >= 0 ? c.place(there[i]->cell) : "");
        if (there.size() > 8) line(say("and %zu more", there.size() - 8), "");
        if (f && !f->bound.empty()) {
            y += 8 * s, head("On the way", "ashore about");
            for (size_t i = 0; i < f->bound.size() && i < 5; ++i) line(c.units[size_t(f->bound[i])].name, day((f->lands[i] + 23) / 24));
        }
        if (f && f->promised > 0) y += 8 * s, line(upper(count(f->promised, "more is promised", "more are promised")), f->by > 0 ? "by " + day(f->by / 24) : "", kBlue);
        say_("What " + him + " says", !f || !f->begun() ? (w.why == Overseas::Sends ? "Its divisions are getting ready." : "None comes for now: " + std::string(words(w.why)) + ".") : f->why == Overseas::Sends ? "More come as soon as they are ready." : f->why == Overseas::Depots ? "The depots of the first ones are being set up. The next division can come about " + day(c.depotDay(*f, w, 1) + 6) + "." : "No more for now: " + std::string(words(f->why)) + ".");
        if (f && !f->said.empty()) say_("Its last answer", f->said);
        say_("What it has at home", upper(count(w.home / 10, "trained division", "trained divisions")) + ", and " + count(std::max(0, (w.raw + w.forming) / 10 - int(w.soon.size())), "that is", "that are") + " still in training" + (w.keep >= 10 ? ". It keeps " + count(w.keep / 10, "trained one", "trained ones") + " for its own coast." : "."));
        std::string why;
        const std::string id = std::to_string(int(ally));
        const bool may = c.mayBeg(ally, Overseas::More, &why);
        if (may) ticket(p, {x, y0 + h - 60 * s, x + 170 * s, y0 + h - 22 * s}, "Ask for more", s * 0.9f, [this, &g, id] { did("decision"), g.answers.push_back({"begin:more:" + id, 0}), couldDay_ = -1, abroad_.said = true, sound::play(sound::Cue::Stamp); }, "abroad:ask");
        else for (size_t i = 0; auto& t : p.lines(why, 12.5f, 300 * s)) p.sign(x, y0 + h - 42 * s + float(i++) * 15 * s, t, 12.5f, kFaint);
        if (c.mayBeg(ally, Overseas::Place)) button(p, {x + 196 * s, y0 + h - 52 * s, x + 400 * s, y0 + h - 28 * s}, "Give them another front", 0, false, [this, &g, id] { pointing_ = "place:" + id, stretchCell_ = -2, tool_ = Tool::Stretch, abroad_.ally = 0, g.refused.clear(), sound::play(sound::Cue::Pencil); }, kBlue, "abroad:place");
    }
    button(p, {e - 100 * s, y0 + h - 46 * s, e, y0 + h - 22 * s}, "Close", 0, false, [this] { abroad_.ally = 0, sound::play(sound::Cue::Slide); }, kInk, "abroad:away");
}

// Whom he has left to their own commander: said to the staff over there as soon as it exists.
void Ui::abroadHour(app::Game& g) {
    if (!theirLead_) return;
    if (const Overseas* f = g.war->force(g.nation, theirLead_); f && f->hq >= 0) { if (g.war->hqs[size_t(f->hq)].leave == Hq::Unsaid) g.war->trust(f->hq); theirLead_ = 0; }
}
}  // namespace ui
