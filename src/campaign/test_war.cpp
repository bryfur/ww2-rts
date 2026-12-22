// From one war to another: a war is made aside, whole and checked, and whatever is refused changes nothing: neither the war that is going on nor the map under it. Then
// a battle somebody leads from the middle of an hour: everybody stands where he was seen. Needs the map: WW2_DATA or ~/ww2-data.
#include "war.hpp"
#include "deploy.hpp"
#include "map/world.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
using namespace campaign;
using battlefield::War;

namespace {
int faults = 0;
void check(bool ok, const std::string& what, double got = 0) { printf("  %-4s %s (%g)\n", ok ? "ok" : "OFF", what.c_str(), got), fflush(stdout), faults += !ok; }

// The game in small: the one war there is. It takes another only when that is whole, as Theatre does.
struct Table {
    map::World& world;
    const Files& files;
    const Ground& base;
    std::unique_ptr<War> war;
    std::string error;
    bool begin(const std::string& start, const std::string& country) { return put(battlefield::begin(world, files, base, {start, country, 0, false}, war.get(), error)); }
    bool open(const savefile::File& f) { return put(battlefield::open(world, files, base, f, war.get(), error)); }
    bool put(std::unique_ptr<War> w) { if (!w) return false; war = std::move(w); return true; }
    savefile::File save() const { savefile::File f; battlefield::save(*war, f); return f; }
    void hours(int n) { for (int i = 0; i < n; ++i) war->campaign->step(), war->fights->hour(*war->campaign); war->seconds = war->campaign->hour * 3600; }
    uint64_t hash() const { return war->fights->hash(*war->campaign); }
};
savefile::Part* part(savefile::File& f, const std::string& name) { for (auto& p : f.parts) if (p.name.rfind(name, 0) == 0) return &p; return nullptr; }
void drop(savefile::File& f, const std::string& name) { std::erase_if(f.parts, [&](auto& p) { return p.name == name; }); }
void set(savefile::File& f, const std::string& name, const std::string& text) { drop(f, name), f.parts.push_back({name, {text.begin(), text.end()}}); }
}  // namespace

int main(int, char** argv) {
    const char *data = std::getenv("WW2_DATA"), *home = std::getenv("HOME");
    const std::string dir = data ? data : std::string(home ? home : ".") + "/ww2-data";
    map::World world;
    std::string error;
    if (!world.open(dir + "/europe.map", dir + "/europe.vec", error)) return printf("no map, nothing tested: %s\n", error.c_str()), 0;
    const auto base = readGround(world, error);
    const Files files = findFiles(argv[0]);
    if (!base) return printf("%s\n", error.c_str()), 1;
    Table t{world, files, *base, nullptr, {}};

    // A war of each start, led by several countries, an hour or two old; one of them with a battle that is led in person.
    struct Saved { std::string name; savefile::File file; uint64_t hash; };
    std::vector<Saved> saved;
    for (auto [start, country] : {std::pair<const char*, const char*>{"", ""}, {"", "France"}, {"1936-01-01", ""}, {"1936-01-01", "Soviet Union"}, {"", "United Kingdom"}}) {
        const std::string name = std::string(*start ? start : "1939-09-01") + " as " + (*country ? country : "Germany");
        if (!t.begin(start, country)) { check(false, name + ": " + t.error); continue; }
        const Campaign& c = *t.war->campaign;
        check(c.hour == c.start && c.nations[c.player].name == (*country ? country : "Germany"), name + " begins on its first hour, and is led by whom it should be", c.hour);
        check(t.war->eve == (!*start && !*country), "  Mokra lies ready only in the war it belongs to", t.war->eve);
        const uint64_t first = t.hash();
        t.hours(*country ? 1 : 3);
        if (!*start && !*country) {
            const auto all = battlefield::clashes(c, c.player);
            const int id = all.empty() ? 0 : t.war->fights->lead(*t.war->campaign, all[0].attackers[0], c.hour * 60 + 20);
            t.war->table = id, t.war->seconds = c.hour * 3600 + 1200;
            check(id > 0, "  a battle led in person", id);
        }
        const uint64_t before = t.hash();
        saved.push_back({name, t.save(), before});
        const bool again = t.begin(start, country) && t.hash() == first;
        check(again, "  begun again it is the same war as the first time", double(t.war->campaign->hour - t.war->campaign->start));
        check(t.open(saved.back().file) && t.hash() == before && t.save().parts.size() == saved.back().file.parts.size(), "  opened again it is what was saved", double(saved.back().file.parts.size()));
    }
    // From each to each: other start, other country, other ground.
    int wrong = 0;
    for (auto& a : saved) for (auto& b : saved) wrong += !t.open(a.file) || t.hash() != a.hash || !t.open(b.file) || t.hash() != b.hash || t.war->table != (b.name == saved[0].name ? t.war->table : 0);
    check(!wrong, "from every war to every other, there and back", wrong);

    // Whatever is refused changes nothing. Each war is running once, and is offered every file in every state of damage.
    struct Harm { const char* what; void (*to)(savefile::File&, const savefile::File& other); };
    static const Harm harms[] = {
        {"without a war in it", [](savefile::File& f, const savefile::File&) { drop(f, "theatre"); }},
        {"without a clock", [](savefile::File& f, const savefile::File&) { drop(f, "clock"); }},
        {"with half a war", [](savefile::File& f, const savefile::File&) { auto& b = part(f, "theatre")->bytes; b.resize(b.size() / 2); }},
        {"with a byte changed", [](savefile::File& f, const savefile::File&) { auto& b = part(f, "theatre")->bytes; b[b.size() / 3] ^= 1; }},
        {"of a start nobody knows", [](savefile::File& f, const savefile::File&) { set(f, "start", "1941-06-22"); }},
        {"of a country nobody knows", [](savefile::File& f, const savefile::File&) { set(f, "country", "Atlantis"); }},
        {"that says it is of the other start", [](savefile::File& f, const savefile::File&) { if (part(f, "start")) drop(f, "start"); else set(f, "start", "1936-01-01"); }},
        {"that says another country leads it", [](savefile::File& f, const savefile::File&) { if (part(f, "country")) drop(f, "country"); else set(f, "country", "Italy"); }},
        {"with the war of another", [](savefile::File& f, const savefile::File& o) { savefile::File q = o; part(f, "theatre")->bytes = part(q, "theatre")->bytes; }},
        {"with a clock ten days off", [](savefile::File& f, const savefile::File&) { auto& b = part(f, "clock")->bytes; b[2] = uint8_t(b[2] + 13); }},
        {"with a battle cut short", [](savefile::File& f, const savefile::File&) { if (auto* p = part(f, "fight:")) p->bytes.resize(p->bytes.size() - 9); else f.parts.push_back({"fight:7", {1, 2, 3}}); }},
    };
    for (auto& running : saved) {
        t.open(running.file);
        const War* was = t.war.get();
        const Campaign* c = was->campaign.get();
        const auto owner = world.owner;
        int taken = 0, changed = 0, n = 0;
        for (auto& f : saved) for (auto& h : harms) {
            const auto& other = saved[size_t(&f - saved.data() + 1) % saved.size()].file;
            savefile::File bad = f.file;
            h.to(bad, other), ++n;
            const bool took = t.open(bad);
            if (took) ++taken, printf("       %s: taken, a file of %s %s\n", running.name.c_str(), f.name.c_str(), h.what);
            changed += t.war.get() != was || t.war->campaign.get() != c || t.hash() != running.hash || world.owner != owner;
            if (took) t.open(running.file), was = t.war.get(), c = was->campaign.get();
        }
        changed += t.begin("1941-06-22", "") || t.begin("", "Atlantis") || t.war.get() != was || t.hash() != running.hash;
        check(!taken && !changed, running.name + " is running: damaged files taken, or the war changed by them, of " + std::to_string(n), taken + changed);
        // And it goes on as if nothing had been offered.
        Table q{world, files, *base, nullptr, {}};
        q.open(running.file), t.hours(2), q.hours(2);
        check(t.hash() == q.hash(), "  it goes on like one that was never offered any", double(t.war->campaign->hour));
    }

    // ---- Led from the middle of an hour: everybody stands where he was seen a moment ago; saved and opened as well; and given back he stands where the battle left him.
    t.begin("", "");
    t.hours(9);                                                 // the first afternoon: columns are on the road
    int led = 0, moving = 0, jumps = 0, back = 0, after = 0, on = 0;
    double far = 0;
    for (int h = 0; h < 6 && led < 4; ++h, t.hours(1)) {
        Campaign& c = *t.war->campaign;
        for (auto& k : battlefield::clashes(c, c.player)) {
            const int who = k.attackers[0], minute = c.hour * 60 + 47;
            std::vector<std::string> none;
            std::vector<int> all = k.attackers;
            all.insert(all.end(), k.defenders.begin(), k.defenders.end());
            std::vector<std::pair<int, deploy::Division>> seen;
            for (int u : all) if (c.units[size_t(u)].inField() && c.units[size_t(u)].state != State::Away) seen.push_back({u, deploy::muster(t.war->fights->chart(), c, *t.war->layout, u, minute, none)});
            const int id = t.war->fights->lead(c, who, minute);
            if (!id) continue;
            ++led;
            auto* f = t.war->fights->find(id);
            check(f->battle->tick == minute, "a battle led at 47 minutes past begins then", f->battle->tick % 60);
            auto apart = [&](const battlefield::Fight& q, double most, bool tell) {
                int n = 0;
                for (auto& s : q.tie.shares) if (s.troop < 0) for (auto& [u, d] : seen) if (u == s.unit) for (size_t i = 0; i < s.companies.size(); ++i) {
                    const auto& m = q.battle->companies[size_t(s.companies[i])];
                    const auto& p = d.bodies()[size_t(s.numbers[i])].at;
                    const double x = q.scene.x + m.x / 10.0, y = q.scene.y + m.y / 10.0, w = std::hypot(x - p.x, y - p.y), gw = q.battle->ground.w * 32.0, gh = q.battle->ground.h * 32.0;
                    if (p.x < q.scene.x + 300 || p.y < q.scene.y + 300 || p.x > q.scene.x + gw - 300 || p.y > q.scene.y + gh - 300) continue;      // comes in at the edge
                    on += tell, moving += tell && d.bodies()[size_t(s.numbers[i])].moving, n += w > most, far = tell ? std::max(far, w) : far;
                }
                return n;
            };
            jumps += apart(*f, 150, true);
            t.war->seconds = minute * 60, t.war->table = id;
            Table q{world, files, *base, nullptr, {}};
            back += !q.open(t.save()) || q.hash() != t.hash() || q.war->table != id || apart(*q.war->fights->find(id), 150, false) != apart(*f, 150, false);
            // Given back at once: a minute later nobody is further than he can have walked.
            struct Was { int unit, number; double x, y; };
            std::vector<Was> stood;
            for (auto& s : f->tie.shares) if (s.troop < 0) for (size_t i = 0; i < s.companies.size(); ++i) { const auto& m = f->battle->companies[size_t(s.companies[i])]; stood.push_back({s.unit, s.numbers[i], f->scene.x + m.x / 10.0, f->scene.y + m.y / 10.0}); }
            t.war->fights->give(c, id);
            for (auto& [u, old] : seen) {
                const deploy::Division d = deploy::muster(t.war->fights->chart(), c, *t.war->layout, u, minute + 1, none);
                for (auto& w : stood) if (w.unit == u && d.bodies()[size_t(w.number)].here) after += std::hypot(d.bodies()[size_t(w.number)].at.x - w.x, d.bodies()[size_t(w.number)].at.y - w.y) > 700;
            }
            break;
        }
    }
    check(led > 0 && on > 100, "battles led from the middle of an hour, and companies looked at", on);
    check(moving > 0, "of them on the march", moving);
    check(!jumps, "companies that stand elsewhere than where they were seen; the farthest " + std::to_string(int(far)) + " m", jumps);
    check(!back, "saved and opened they stand there still", back);
    check(!after, "given back, companies elsewhere than where the battle left them", after);
    printf("%d failures\n", faults);
    return faults > 0;
}
