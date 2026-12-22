// The war on the map: who holds the land, the front, divisions, corps and armies, where they are going, and on request
// their supply. Draws what the player's side knows of the enemy, not what is true (F7 shows the truth, for testing).
//   F6 supply   F7 everything. The mouse and the papers are the interface's: src/ui/war.cpp
#include "app/game.hpp"
#include "stage.hpp"
#include "campaign/battlefield.hpp"
#include "campaign/fights.hpp"
#include "campaign/campaign.hpp"
#include "campaign/savefile.hpp"
#include <SDL3/SDL.h>
#include <chrono>
#include <cstdlib>
#include <cstring>
#include <unordered_map>
#include <utility>
#include "campaign_counter_frag.h"
#include "campaign_counter_vert.h"
#include "campaign_line_frag.h"
#include "campaign_line_vert.h"

namespace app {
namespace {
using namespace campaign;

float ramp(float a, float b, float x) { x = std::clamp((x - a) / (b - a), 0.0f, 1.0f); return x * x * (3 - 2 * x); }
uint32_t fade(uint32_t c, float a) { return (c & 0xffffff) | uint32_t(float(c >> 24) * std::clamp(a, 0.0f, 1.0f)) << 24; }
constexpr uint32_t kOurs = 0xffa85a28u, kTheirs = 0xff2a28b4u;                      // 0xAABBGGRR: blue and red, as on staff maps
constexpr float kWide = 1.42f;

class Theatre : public Layer {
public:
    void init(View& v, Game& g) override;
    bool event(const SDL_Event& e, View& v, Game& g) override;
    void update(View& v, Game& g) override;
    void overlay(View& v, Game& g) override;
    void begin(Game& g) override;
    void save(Game& g, savefile::File& f) override;
    bool load(Game& g, const savefile::File& f) override;
    void shutdown(Gpu& gpu) override;

private:
    struct Piece { float x, y, fx, fy, size, alpha; uint32_t fill, look; float strength, supply, heading, pad; };
    struct Corner { float x, y, u, w; uint32_t a, b; float soft; uint32_t kind; };
    struct Line { std::vector<float> xy; bool ring = false, third = false; };  // map metres; the hostile side is on its left
    struct Shown {                                              // one counter
        int key;                                                // unit, or headquarters + kStaff
        double x, y;
        float sx = 0, sy = 0, px = 0, py = 0, alpha = 1;
        Piece piece{};
        std::string label;
        std::vector<int> units;
        int stack = 1;                                          // counters that lie here
    };
    struct Memory { float ox = 0, oy = 0; bool fresh = true; float alpha = 0, px = 0, py = 0; };      // px, py: where it was on the screen
    std::vector<uint8_t> opened_;                               // [Hq]: shown by its parts, not as one counter
    static constexpr int kStaff = Game::kStaffKey;

    void owners(View& v);
    // The war fought by companies: campaign/fights.hpp
    bool run(Game& g, int to);                                  // brings everything to this second; false: come back, fields are being made
    bool hours(Game& g, int hour);
    void told(Game& g);                                         // what Fights has to say
    void still(Game& g);                                        // waits for those
    void put(Game& g, battlefield::Fight& f);                   // this battle on the table
    void lay(Game& g);                                          // the table: which battle the interface wants on it
    void near(const View& v, Game& g);                          // battles that can be seen, among Game::stands
    void obey(Game& g);                                         // commands taken and given back
    void list(Game& g);
    void afresh(Game& g);                                       // another war: forget what was drawn of the last
    void fronts();
    void sighted();
    void counters(View& v, Game& g);
    void ribbon(const std::vector<std::pair<float, float>>& p, float half, uint32_t a, uint32_t b, uint32_t kind, bool taper = false);
    void flush(View& v);
    uint32_t fill(uint8_t nation) const;
    bool project(View& v, double x, double y, float& sx, float& sy) const { return v.project(x, y, v.terrain.groundAt(x, y), sx, sy); }
    std::string shortName(const std::string& n) const;

    std::unique_ptr<Campaign> war_;
    std::shared_ptr<Ground> ground_, base_;                     // base_: as the map has it; a start puts its own owners on a copy
    std::string which_ = "?";                                   // Game::start this war was read for
    bool prepare(map::World& world, Game& g);
    std::vector<uint8_t> holders_;                              // by map::World::areas: who has them by right
    bool lands(map::World& world);
    std::vector<uint8_t> drawn_;                                // owners already on the map's texture
    std::vector<uint8_t> original_;                             // the map's own kilometre grid is World::owner, as at the start
    std::vector<Line> lines_;
    std::vector<Corner> corners_;
    std::vector<Shown> shown_;
    std::unordered_map<int, Memory> memory_;
    int version_ = -1;
    uint8_t player_ = 0;
    std::vector<Sighting> seen_;                                // by unit; `unit` -1 where nothing is known
    int seenHour_ = -1;
    bool all_ = false, supply_ = false;
    battlefield::Layout unfold_;                                // how divisions unfold into companies
    Stage stage_;                                               // the divisions near the camera, company by company
    std::unique_ptr<battlefield::Fights> fights_;
    bool eve_ = false, asked_ = false;                          // Mokra stands ready and is not joined to the war yet; the interface says by Game::focus what it wants
    int hands_ = 4;                                             // threads for the battles
    std::unordered_map<int, Stand> names_;                      // [Fight::id]: who its companies are; no more of it is filled in
    std::vector<uint8_t> start_;                                // the war as it began, for fighting it again
    Pipeline counter_, line_;
};

void Theatre::init(View& v, Game& g) {
    PipelineInfo p{.vert = campaign_counter_vert, .frag = campaign_counter_frag, .buffers = 1, .colour = v.gpu.target.format, .write = false, .blend = true};
    counter_ = v.gpu.pipeline(p);
    p.vert = campaign_line_vert, p.frag = campaign_line_frag;
    line_ = v.gpu.pipeline(p);
    all_ = std::getenv("WW2_SEE_ALL") != nullptr, supply_ = std::getenv("WW2_SUPPLY") != nullptr;

    std::string error;
    base_ = readGround(v.world, error);
    if (!base_) { fprintf(stderr, "no campaign: %s\n", error.c_str()); return; }
    if (!prepare(v.world, g)) return;
    eve_ = g.now() != nullptr;
    g.runner = [this, &g](int to) { return run(g, to); };
    g.settle = [this, &g] { still(g), lay(g); };
}

// The war of the start that Game::start names, as its files have it. False: they cannot be read, and the war before stays.
bool Theatre::prepare(map::World& world, Game& g) {
    std::string error;
    auto ground = std::make_shared<Ground>(*base_);
    auto war = std::make_unique<Campaign>();
    std::vector<std::string> notes;
    if (!readStart(findFiles("."), world, ground, *war, error, notes, g.start)) { fprintf(stderr, "no campaign: %s\n", error.c_str()); return false; }
    if (war_) still(g), fights_.reset(), stage_.clear(g), stage_.stop(), unfold_ = {};
    ground_ = std::move(ground), which_ = g.start;
    if (const char* s = std::getenv("WW2_SEED")) war->seed = strtoull(s, nullptr, 10);
    for (size_t i = 0; i < war->nations.size(); ++i) if (war->nations[i].name == "Germany") player_ = war->player = uint8_t(i);
    if (!battlefield::readLayout(findFiles(".").oob, *war, unfold_, error)) fprintf(stderr, "no company battles out of the war: %s\n", error.c_str());
    else stage_.init(world, unfold_, g);
    war->companies = g.companies;                               // every fight is a battle, and the ratio of campaign/combat.cpp only the staffs' estimate; or not
    start_ = war->save();
    war_ = std::move(war);
    fights_ = std::make_unique<battlefield::Fights>(world, unfold_);
    hands_ = std::clamp(int(std::thread::hardware_concurrency()) - 2, 1, 8), fights_->threads = hands_;
    drawn_ = ground_->home, version_ = -1;
    g.war = war_.get(), g.nation = player_, g.begins = war_->midnight() * 60;
    return true;
}

void Theatre::shutdown(Gpu& gpu) {
    stage_.stop();
    gpu.destroy(counter_), gpu.destroy(line_);
}

bool Theatre::event(const SDL_Event& e, View&, Game&) {
    if (!war_ || e.type != SDL_EVENT_KEY_DOWN || e.key.repeat) return false;
    if (e.key.key == SDLK_F6) return supply_ = !supply_, true;
    if (e.key.key == SDLK_F7) return all_ = !all_, true;
    return false;
}

void Theatre::update(View& v, Game& g) {
    g.war = war_.get();
    if (!war_) return;
    if ((g.seconds() - 1) / 3600 < war_->hour - 1) begin(g);         // the clock was put back: begin again
    if (fights_ && !(g.front && g.paused && eve_)) hours(g, g.tick() / 60);      // the eve lasts until the player lets the clock run
    if (fights_ && fights_->busy() && fights_->ready()) still(g);               // also while the clock stands
    if (fights_ && !fights_->busy()) obey(g);
    lay(g), near(v, g);
    sighted(), g.everything = all_;
    stage_.update(v, g, *war_, [&](int i) {                     // what may be known of their companies: all of ours and our allies'; of an enemy only if he is where he is reported; of a country at peace with us nothing, it has its counter on the map
        const Unit& u = war_->units[size_t(i)];
        if (all_ || war_->friends(player_, u.nation) || !war_->enemies(player_, u.nation)) return 1000;
        return seen_[size_t(i)].unit >= 0 && war_->ground->apart(seen_[size_t(i)].cell, u.cell) == 0 ? 1000 : 0;
    }, [&](int i) {                                             // Mokra stands on the table before the war has begun and its two divisions are told
        const Unit& u = war_->units[size_t(i)];
        return u.state == State::Away || (g.now() && eve_ && g.place == "Mokra" && (u.name == "4th Panzer Division" || u.name == "Volhynian Cavalry Brigade"));
    });
    if (version_ != war_->version || version_ < 0) version_ = war_->version, owners(v), fronts();
}

// ---- On disk ---------------------------------------------------------------------------------------------------
void Theatre::afresh(Game& g) {
    version_ = -1, seenHour_ = -1, memory_.clear(), g.formations.clear(), stage_.clear(g), names_.clear();
    g.fights.clear(), g.commands.clear(), g.focus = -1, asked_ = false;
}
void Theatre::begin(Game& g) {
    if (!war_) return;
    still(g);
    if (g.start != which_ && g.world && !prepare(*g.world, g)) g.start = which_;
    war_->load(start_), fights_ = std::make_unique<battlefield::Fights>(*g.world, unfold_), fights_->threads = hands_;
    g.eve(war_->start), afresh(g), eve_ = !war_->timeline.empty();       // Mokra is laid on the table after this, where the war begins with it
    g.begins = war_->midnight() * 60;
}
void Theatre::save(Game& g, savefile::File& f) {
    if (!war_) return;
    still(g);
    const int now = g.seconds();
    f.parts.push_back({"theatre", war_->save()}), fights_->save(f);
    if (!which_.empty()) f.parts.push_back({"start", {which_.begin(), which_.end()}});
    f.parts.push_back({"clock", {uint8_t(now), uint8_t(now >> 8), uint8_t(now >> 16), uint8_t(now >> 24)}});
    if (!eve_ && g.now()) if (const int id = g.tableKey() - Stand::kBattle; id > 0) f.parts.push_back({"table", {uint8_t(id), uint8_t(id >> 8), uint8_t(id >> 16), uint8_t(id >> 24)}});
    if (eve_ && g.now()) f.parts.push_back({"eve", {1}});       // Mokra stands ready, and the war has not begun
}
bool Theatre::load(Game& g, const savefile::File& f) {
    const savefile::Part *p = f.find("theatre"), *clock = f.find("clock");
    if (!war_ || !p) return !war_;
    if (!clock || clock->bytes.size() != 4 || !g.world) return false;
    {
        const savefile::Part* of = f.find("start");
        const std::string was = g.start;
        g.start = of ? std::string(of->bytes.begin(), of->bytes.end()) : "";
        if (g.start != which_ && !prepare(*g.world, g)) { g.start = was; return false; }
    }
    auto fights = std::make_unique<battlefield::Fights>(*g.world, unfold_);
    if (!fights->load(f)) return false;
    still(g);
    if (!war_->load(p->bytes)) return false;
    fights_ = std::move(fights), fights_->threads = hands_;
    g.leave();                                                  // whatever was being fought belongs to the war that was on the table
    const auto& b = clock->bytes;
    g.begins = war_->midnight() * 60;
    g.clock(b[0] | b[1] << 8 | b[2] << 16 | b[3] << 24);
    afresh(g), eve_ = f.find("eve") != nullptr;
    if (eve_) g.startMokra(*g.world);
    list(g);
    // The battle that lay on the table lies there again.
    if (const savefile::Part* t = f.find("table"); t && t->bytes.size() == 4) if (auto* q = fights_->find(t->bytes[0] | t->bytes[1] << 8 | t->bytes[2] << 16 | t->bytes[3] << 24)) {
        put(g, *q);
        g.report("on the table: " + q->name);
    }
    return true;
}

// ---- Battles of companies ------------------------------------------------------------------------------------
// The war up to this full hour: its staffs first, then who fights whom. False when fields are being made and nobody is to wait.
bool Theatre::hours(Game& g, int hour) {
    Campaign& c = *war_;
    for (;;) {
        if (fights_->busy()) { if (!fights_->ready() && !g.patient) return false; still(g); }
        if (c.hour >= hour) return true;
        if (g.hashes) printf("hash %d %016llx\n", c.hour, static_cast<unsigned long long>(fights_->hash(c)));
        c.step(), stage_.heard(c);
        if (c.hour <= c.start) continue;                        // war is declared in the first hour
        if (eve_) {                                             // Mokra begins with the war, and is one of its battles from now on
            eve_ = false;
            if (auto b = g.laid()) {
                if (fights_->join(c, b, g.scene)) put(g, *fights_->find(c.sectors)), g.report("battle " + g.place + " joined");
                else g.leave();
            }
        }
        fights_->begin(c);
    }
}
bool Theatre::run(Game& g, int to) {
    if (!war_ || !fights_) return true;
    if (!hours(g, (to - 1) / 3600)) return false;
    if (eve_) if (auto b = g.laid()) while (b->seconds() < to) { *g.laid(true) = *b; if (!b->beat && to - b->seconds() >= 60) b->step(); else b->pulse(); }
    fights_->reach(to, hands_);
    hours(g, to / 3600);                                        // a full hour at once, though the next minute may have to wait for the fields
    lay(g);
    return true;
}
void Theatre::still(Game& g) {
    if (!fights_ || !fights_->busy()) return;
    fights_->finish(*war_), names_.clear();
    told(g);
}
void Theatre::told(Game& g) {
    for (auto& w : fights_->journal) g.report(w);
    for (auto& w : fights_->notes) g.report(w);
    fights_->journal.clear(), fights_->notes.clear(), list(g);
}

void Theatre::put(Game& g, battlefield::Fight& f) {
    f.watched = true;
    if (!f.before || f.before->companies.size() != f.battle->companies.size()) f.before = std::make_shared<sim::Battle>(*f.battle);
    g.table(Stand::kBattle + f.id, f.before, f.battle, f.scene, f.name);
}
void Theatre::lay(Game& g) {
    if (!fights_ || eve_) return;
    if (g.focus >= 0) asked_ = true;
    const int want = g.focus >= 0 ? g.focus : asked_ ? -1 : g.tableKey();      // as long as nobody has asked for one, the first stays
    auto* f = want >= Stand::kBattle ? fights_->find(want - Stand::kBattle) : nullptr;
    if (!f) {                                                   // it is over, or nothing is wanted
        g.focus = -1, g.leave();
        return;
    }
    put(g, *f);
}

void Theatre::near(const View& v, Game& g) {
    // The one on the table stands first and is Game's; it may still be there a second time, from when it was one among the others.
    g.stands.erase(std::remove_if(g.stands.begin() + (g.now() ? 1 : 0), g.stands.end(), [](const Stand& s) { return s.fought; }), g.stands.end());
    if (!fights_ || eve_) return;
    size_t place = g.now() ? 1 : 0;
    for (auto& f : fights_->list) {
        const double w = f.battle->ground.w * 32.0, h = f.battle->ground.h * 32.0;
        const double off = std::hypot(std::max(0.0, std::abs(v.camera.x - f.scene.x - w / 2) - w / 2), std::max(0.0, std::abs(v.camera.y - f.scene.y - h / 2) - h / 2));
        const bool laid = Stand::kBattle + f.id == g.tableKey();
        f.watched = laid || (v.camera.dist < Game::kHandOverFar && off < 30000 + v.camera.dist);
        if (!f.watched) { f.before.reset(); continue; }
        if (!f.before || f.before->companies.size() != f.battle->companies.size()) f.before = std::make_shared<sim::Battle>(*f.battle);
        // Who its companies are and what they wear: worked out again when somebody has come.
        Stand& known = names_[f.id];
        if (known.ids.size() != f.battle->companies.size()) known.now = f.battle, stage_.dress(known, f.tie, *war_), known.now.reset();
        auto wear = [&](Stand& s) { s.ids = known.ids, s.outfits = known.outfits, s.nations = known.nations; };
        if (laid) { if (!g.stands.empty()) wear(g.stands[0]); continue; }
        Stand s;
        s.key = Stand::kBattle + f.id, s.before = f.before, s.now = f.battle, s.between = g.between(), s.scene = f.scene, s.fought = true, s.name = f.name, wear(s);
        g.stands.insert(g.stands.begin() + long(place++), std::move(s));
    }
}

void Theatre::obey(Game& g) {
    if (g.takeOver >= 0) {                                      // the older way to ask: the fight this division is in
        const int who = std::exchange(g.takeOver, -1);
        int id = fights_->of(who);
        if (!war_->companies && !id) {                          // one at a time: the one on the table goes back to the theatre
            if (g.now()) fights_->give(*war_, g.tableKey() - Stand::kBattle), g.leave();
            if ((id = fights_->lead(*war_, who, g.tick()))) {
                auto* f = fights_->find(id);
                put(g, *f);
                g.report("battle " + f->name + ": " + std::to_string(f->battle->companies.size()) + " companies");
            }
            names_.clear(), told(g);
            if (id) return;
        }
        if (id) g.focus = Stand::kBattle + id, g.commands.push_back({g.focus, true});
        else g.report("no battle: that division is in no fight");
    }
    if (std::exchange(g.handOver, false) && g.now()) {
        if (war_->companies) g.commands.push_back({g.tableKey(), false});
        else fights_->give(*war_, g.tableKey() - Stand::kBattle), g.leave(), told(g);
    }
    for (auto& k : std::exchange(g.commands, {})) {
        auto* f = fights_->find(k.key - Stand::kBattle);
        if (!f) continue;                                       // it is over
        auto& b = *f->battle;
        if (!k.mine) {                                          // what he held goes back to its battalions, and they to their staffs
            std::vector<int> held;
            for (size_t i = 0; i < b.companies.size(); ++i) if (b.companies[i].side == g.player && b.companies[i].held) held.push_back(int(i));
            b.release(held);
            for (auto& n : b.battalions) if (n.side == g.player) n.held = false;
        }
        fights_->command(*war_, f->id, player_, k.mine);
        g.report((k.mine ? "command taken: " : "command given back: ") + f->name);
        list(g);
    }
}

void Theatre::list(Game& g) {
    g.fights.clear();
    if (!war_->companies) return;                               // one battle at a time: the interface asks for it by the older way, takeOver and handOver
    for (auto& f : fights_->list) {
        Game::Fight q;
        q.key = Stand::kBattle + f.id, q.name = f.name, q.cell = f.cell, q.hour = f.hour;
        for (auto& m : f.members) {
            const bool ours = m.side == g.player;
            if (m.here) (ours ? q.ours : q.theirs).push_back(m.unit);
            if (ours && war_->units[size_t(m.unit)].nation != player_) continue;          // friends fight for themselves
            auto& s = ours ? q.us : q.them;
            s.men += m.men, s.tanks += m.tanks, s.menNow += m.menNow, s.tanksNow += m.tanksNow;
        }
        q.mine = f.led == int(player_);
        g.fights.push_back(std::move(q));
    }
    std::stable_sort(g.fights.begin(), g.fights.end(), [](const Game::Fight& a, const Game::Fight& b) { return a.us.menNow + a.them.menNow > b.us.menNow + b.them.menNow; });
}

// ---- Whose land -----------------------------------------------------------------------------------------------
// The map keeps owners by the kilometre, the war by 8 km. Conquered squares are drawn with soft edges, and never spill
// over a border of the start that has not been crossed.
// Land that changes hands by treaty or by a start of another year: borders, tints and names of the whole map follow. True if any did.
bool Theatre::lands(map::World& world) {
    if (world.areas.empty() || ground_->area.empty()) return false;
    std::vector<uint8_t> by = world.ownersOn(war_->start / 24);
    std::vector<std::unordered_map<int, int>> votes(by.size());
    for (int c : ground_->landCells) if (const size_t a = ground_->area[size_t(c)]; a && a < by.size()) ++votes[a][war_->law[size_t(c)]];
    for (size_t a = 1; a < by.size(); ++a) { int most = 0; for (auto& [n, k] : votes[a]) if (n && k > most) most = k, by[a] = uint8_t(n); }
    if (by == holders_) return false;
    holders_ = by, world.setOwners(by);
    return true;
}
void Theatre::owners(View& v) {
    if (lands(v.world)) { drawn_ = ground_->home, version_ = -1; return; }        // the picture takes these first; what is occupied goes on top of it in the next one
    const Ground& g = *ground_;
    const int side = int(v.world.ownerSide), k = kCell / 1000;
    const int bx = int((g.x0 - map::kX0) / 1000), by = int((g.y0 - map::kY0) / 1000);
    int x0 = g.w, y0 = g.h, x1 = -1, y1 = -1;
    for (int c : g.landCells) if (war_->owner[size_t(c)] != drawn_[size_t(c)]) x0 = std::min(x0, g.x(c)), x1 = std::max(x1, g.x(c)), y0 = std::min(y0, g.y(c)), y1 = std::max(y1, g.y(c));
    if (version_ == 0 || x1 < 0) {                              // the first time: Danzig, which the campaign counts as German
        if (x1 < 0 && version_ > 0) return;
        x0 = y0 = 1 << 20, x1 = y1 = -1;
        for (int y = 0; y < g.h * k; ++y) for (int x = 0; x < g.w * k; ++x) {
            uint8_t o = v.world.owner[size_t(y + by) * size_t(side) + size_t(x + bx)];
            if (o && o != 255 && o < war_->nations.size() && war_->nations[o].name == "Danzig") x0 = std::min(x0, x / k), x1 = std::max(x1, x / k), y0 = std::min(y0, y / k), y1 = std::max(y1, y / k);
        }
        if (x1 < 0) return;
    }
    x0 = std::max(1, x0 - 1), y0 = std::max(1, y0 - 1), x1 = std::min(g.w - 2, x1 + 1), y1 = std::min(g.h - 2, y1 + 1);
    drawn_ = war_->owner;
    const int w = (x1 - x0 + 1) * k, h = (y1 - y0 + 1) * k;
    std::vector<uint8_t> out(size_t(w) * size_t(h));
    for (int j = 0; j < h; ++j) for (int i = 0; i < w; ++i) {
        const int kx = x0 * k + i, ky = y0 * k + j;
        uint8_t was = v.world.owner[size_t(ky + by) * size_t(side) + size_t(kx + bx)];
        uint8_t& o = out[size_t(j) * size_t(w) + size_t(i)];
        o = was;
        if (!was || was == 255 || was >= war_->nations.size()) continue;
        if (war_->nations[was].name == "Danzig") was = player_, o = was;
        if (!war_->nations[was].foes && was != player_) continue;
        // The four squares around this kilometre vote with their nearness.
        float fx = (float(kx) + 0.5f) / float(k) - 0.5f, fy = (float(ky) + 0.5f) / float(k) - 0.5f;
        int cx = int(std::floor(fx)), cy = int(std::floor(fy));
        fx -= float(cx), fy -= float(cy);
        uint8_t who[4]; float vote[4] = {};
        int n = 0;
        for (int q = 0; q < 4; ++q) {
            int c = (cy + (q >> 1)) * g.w + cx + (q & 1);
            float s = (q & 1 ? fx : 1 - fx) * (q >> 1 ? fy : 1 - fy);
            if (!g.land[size_t(c)]) continue;
            uint8_t a = war_->law[size_t(c)] == war_->owner[size_t(c)] ? was : war_->owner[size_t(c)];
            if (war_->law[size_t(c)] != was && war_->law[size_t(c)] == war_->owner[size_t(c)]) s *= 0.2f;      // the land beyond the border says little
            int f = 0;
            while (f < n && who[f] != a) ++f;
            if (f == n) who[n++] = a;
            vote[f] += s;
        }
        int best = -1;
        for (int f = 0; f < n; ++f) if (best < 0 || vote[f] > vote[best]) best = f;
        if (best >= 0 && (who[best] == was || war_->enemies(was, who[best]) || war_->nations[was].fallen)) o = who[best];
    }
    v.terrain.own(uint32_t(x0 * k + bx), uint32_t(y0 * k + by), uint32_t(w), uint32_t(h), out.data());
}

// ---- The front -----------------------------------------------------------------------------------------------
// Between hostile squares: a level line of "ours minus theirs", smoothed a little, then rounded.
void Theatre::fronts() {
    lines_.clear();
    const Ground& g = *ground_;
    const Campaign& c = *war_;
    int x0 = g.w, y0 = g.h, x1 = 0, y1 = 0;
    std::vector<int8_t> side(g.size(), 0);                      // 1 ours, -1 against us, 0 neither
    for (int q : g.landCells) {
        uint8_t o = c.owner[size_t(q)];
        if (!c.war(o)) continue;
        side[size_t(q)] = c.friends(player_, o) ? 1 : c.enemies(player_, o) ? -1 : 0;
        // The Soviet Union's own front against Poland is on the map as well.
        if (!side[size_t(q)]) side[size_t(q)] = 2;
        x0 = std::min(x0, g.x(q)), x1 = std::max(x1, g.x(q)), y0 = std::min(y0, g.y(q)), y1 = std::max(y1, g.y(q));
    }
    auto at = [&](int x, int y) { return x < 0 || y < 0 || x >= g.w || y >= g.h ? int8_t(0) : side[size_t(y * g.w + x)]; };
    for (int pass = 0; pass < 2; ++pass) {                      // 0: we against them; 1: the third party against them
        const int8_t us = pass ? 2 : 1;
        auto value = [&](int x, int y, bool& ok) {              // at a square's centre
            int8_t s = at(x, y);
            ok = s == us || s == -1;
            if (!ok) return 0.0f;
            float sum = 0, w = 0;
            for (int j = -1; j <= 1; ++j) for (int i = -1; i <= 1; ++i) {
                int8_t t = at(x + i, y + j);
                if (t != us && t != -1) continue;
                float k = i || j ? (i && j ? 0.35f : 0.6f) : 2.6f;
                sum += t == us ? k : -k, w += k;
            }
            return sum / w;
        };
        struct Piece { float ax, ay, bx, by; };
        std::vector<Piece> pieces;
        for (int y = y0 - 1; y <= y1; ++y) for (int x = x0 - 1; x <= x1; ++x) {
            if (at(x, y) == at(x + 1, y) && at(x, y) == at(x, y + 1) && at(x, y) == at(x + 1, y + 1)) continue;
            bool ok[4];
            float f[4] = {value(x, y, ok[0]), value(x + 1, y, ok[1]), value(x + 1, y + 1, ok[2]), value(x, y + 1, ok[3])};
            // On a coast or beside a neutral the missing corner takes its neighbours' mean, so that lines reach the shore.
            int known = ok[0] + ok[1] + ok[2] + ok[3];
            if (known < 2) continue;
            for (int i = 0; i < 4; ++i) if (!ok[i]) { float s = 0; int n = 0; for (int d : {1, 3}) if (ok[(i + d) & 3]) s += f[(i + d) & 3], ++n; f[i] = n ? s / float(n) : 0.01f; }
            static const float cx[4] = {0, 1, 1, 0}, cy[4] = {0, 0, 1, 1};
            float hx[4], hy[4]; int n = 0; bool up[4];
            for (int e = 0; e < 4; ++e) {
                int a = e, b = (e + 1) & 3;
                if ((f[a] > 0) == (f[b] > 0)) continue;
                float t = f[a] / (f[a] - f[b]);
                hx[n] = float(x) + cx[a] + (cx[b] - cx[a]) * t, hy[n] = float(y) + cy[a] + (cy[b] - cy[a]) * t, up[n] = f[a] > 0, ++n;
            }
            // Leaving through an edge from ours to theirs, going round the square, keeps our land on the right.
            for (int i = 0; i + 1 < n; i += 2) {
                int a = i, b = i + 1;
                if (!up[a]) std::swap(a, b);
                pieces.push_back({hx[a], hy[a], hx[b], hy[b]});
            }
        }
        // Join them end to end.
        auto key = [](float x, float y) { return int64_t(std::lround(x * 1024)) << 32 | uint32_t(std::lround(y * 1024)); };
        std::unordered_map<int64_t, int> starts, ends;
        for (size_t i = 0; i < pieces.size(); ++i) starts[key(pieces[i].ax, pieces[i].ay)] = int(i), ends[key(pieces[i].bx, pieces[i].by)] = int(i);
        std::vector<uint8_t> used(pieces.size());
        for (size_t i = 0; i < pieces.size(); ++i) {
            if (used[i]) continue;
            size_t first = i;
            for (int guard = 0; guard < 20000; ++guard) {
                auto it = ends.find(key(pieces[first].ax, pieces[first].ay));
                if (it == ends.end() || used[size_t(it->second)] || size_t(it->second) == i) break;
                first = size_t(it->second);
            }
            std::vector<std::pair<float, float>> p{{pieces[first].ax, pieces[first].ay}};
            for (size_t k = first;;) {
                used[k] = 1, p.push_back({pieces[k].bx, pieces[k].by});
                auto it = starts.find(key(pieces[k].bx, pieces[k].by));
                if (it == starts.end() || used[size_t(it->second)]) break;
                k = size_t(it->second);
            }
            Line l;
            l.third = pass;
            l.ring = p.size() > 3 && std::hypot(p.front().first - p.back().first, p.front().second - p.back().second) < 0.01f;
            float along = 0;                                    // scraps between two squares say nothing
            for (size_t k = 0; k + 1 < p.size(); ++k) along += std::hypot(p[k + 1].first - p[k].first, p[k + 1].second - p[k].second);
            if (along < (l.ring ? 4.5f : 2.5f)) continue;
            for (int round = 0; round < 3; ++round) {           // cut the corners
                std::vector<std::pair<float, float>> q;
                if (!l.ring) q.push_back(p.front());
                for (size_t k = 0; k + 1 < p.size(); ++k) {
                    auto [ax, ay] = p[k]; auto [bx, by] = p[k + 1];
                    q.push_back({ax * 0.75f + bx * 0.25f, ay * 0.75f + by * 0.25f}), q.push_back({ax * 0.25f + bx * 0.75f, ay * 0.25f + by * 0.75f});
                }
                q.push_back(l.ring ? q.front() : p.back());
                p = std::move(q);
            }
            for (auto [x, y] : p) l.xy.push_back(float(g.x0 + (double(x) + 0.5) * kCell)), l.xy.push_back(float(g.y0 + (double(y) + 0.5) * kCell));
            lines_.push_back(std::move(l));
        }
    }
}

// A band along points on the screen. `u` runs from 0 to 1 along it, `w` from -1 to 1 across.
void Theatre::ribbon(const std::vector<std::pair<float, float>>& p, float half, uint32_t a, uint32_t b, uint32_t kind, bool taper) {
    const size_t n = p.size();
    if (n < 2) return;
    std::vector<std::pair<float, float>> normal(n);
    for (size_t i = 0; i < n; ++i) {
        auto s = p[i ? i - 1 : 0], t = p[std::min(i + 1, n - 1)];
        float dx = t.first - s.first, dy = t.second - s.second, l = std::max(1e-3f, std::hypot(dx, dy));
        normal[i] = {-dy / l, dx / l};
    }
    for (size_t i = 0; i + 1 < n; ++i) {
        float u0 = float(i) / float(n - 1), u1 = float(i + 1) / float(n - 1), h0 = taper ? half * (0.35f + 0.65f * u0) : half, h1 = taper ? half * (0.35f + 0.65f * u1) : half;
        auto put = [&](size_t k, float s, float u, float h) { corners_.push_back({p[k].first + normal[k].first * s * h, p[k].second + normal[k].second * s * h, u, s, a, b, h, kind}); };
        put(i, -1, u0, h0), put(i, 1, u0, h0), put(i + 1, -1, u1, h1), put(i + 1, -1, u1, h1), put(i, 1, u0, h0), put(i + 1, 1, u1, h1);
    }
}
void Theatre::flush(View& v) {
    if (corners_.empty()) return;
    auto s = v.gpu.alloc<Corner>(corners_.size());
    std::memcpy(s.map, corners_.data(), corners_.size() * sizeof(Corner));
    const struct { float w, h; } push{v.w, v.h};
    v.gpu.use(line_, {&s.buffer});
    v.gpu.constants(push);
    v.gpu.draw(uint32_t(corners_.size()), 1, s.first);
    corners_.clear();
}

void Theatre::sighted() {
    if (seenHour_ == war_->hour && seen_.size() == war_->units.size()) return;
    seen_.assign(war_->units.size(), {}), seenHour_ = war_->hour;
    for (auto& k : war_->sightings(player_)) seen_[size_t(k.unit)] = k;
}

// ---- Counters ------------------------------------------------------------------------------------------------
uint32_t Theatre::fill(uint8_t n) const {
    const std::string& s = war_->nations[n].name;
    if (s == "Germany") return 0xff4b5548u;                     // the units layer's field grey and Polish red
    if (s == "Poland") return 0xff2d24b8u;
    if (s == "Soviet Union") return 0xff24247au;
    if (s == "France") return 0xff8a4a2cu;
    if (s == "United Kingdom") return 0xff3f6c8cu;
    if (s == "Slovakia") return 0xff7a6a50u;
    if (s == "Italy") return 0xff4a6e3au;
    return 0xff5e6468u;
}
std::string Theatre::shortName(const std::string& n) const {
    size_t d = 0;
    while (d < n.size() && std::isdigit(static_cast<unsigned char>(n[d]))) ++d;
    if (d) {                                                    // the same number stands on divisions of every kind
        for (auto [w, l] : {std::pair{" Panzer", " Pz"}, {" Light", " L"}, {" Mountain", " Mt"}, {" Motor", " M"}, {" Cavalry", " C"}}) if (n.find(w) != std::string::npos) return n.substr(0, d) + l;
        return n.substr(0, d);
    }
    std::string o = n.substr(0, n.find(" ("));
    for (const char* w : {"SS Regiment ", "Motorised Regiment ", "Frontier Guard ", "Independent Operational Group ", "Operational Group ", "Field Army ", "Army ", "Corps ", "Group ", "Frontier Guard Command "}) if (o.rfind(w, 0) == 0) { o = o.substr(std::strlen(w)); break; }
    size_t cut = std::string::npos;
    for (const char* w : {" Cavalry", " Corps", " Army", " Brigade", " Mountain", " Division", " garrison", " Armoured", " Infantry", " Motor"}) cut = std::min(cut, o.find(w));
    return o.substr(0, cut);
}

// Never more on the map than one can read. A headquarters is one counter until its parts have room to stand side by side; then
// it opens into them: army groups into armies, armies into corps, corps into divisions. What still coincides is a stack.
void Theatre::counters(View& v, Game& g) {
    const Campaign& c = *war_;
    const Ground& gr = *ground_;
    const float dist = float(v.camera.dist), S = v.scale;
    const double pixel = v.camera.dist * v.terrain.frame.pixel;                 // metres on the land
    shown_.clear();
    // Foreign troops stand where they were last seen, as strong as they looked, and nothing more is told of them.
    sighted();
    struct Place { bool shown = false, vague = false, told = false; double x = 0, y = 0; float alpha = 1, size = 1; };
    std::vector<Place> place(c.units.size());
    std::vector<uint8_t> below(c.units.size());                 // its companies are on the map themselves
    for (auto& t : g.stands) if (t.key >= 0 && size_t(t.key) < below.size()) below[size_t(t.key)] = 1;
    for (auto& f : g.fights) for (auto* side : {&f.ours, &f.theirs}) for (int i : *side) below[size_t(i)] = 1;
    for (size_t i = 0; i < c.units.size(); ++i) {
        const Unit& u = c.units[i];
        Place& p = place[i];
        int cell = u.cell, next = u.next;
        if (!all_ && !c.friends(player_, u.nation)) {
            const Sighting& k = seen_[i];
            if (k.unit < 0) continue;
            const int age = c.hour - k.hour;
            p.told = true, cell = k.cell, next = -1, p.vague = !k.known || (!k.peacetime && age > 9);
            p.size = k.men > 0 ? std::clamp(float(k.men) / 16000, 0.1f, 1.0f) : 0.5f, p.alpha = k.peacetime ? 0.8f : 1 - 0.6f * ramp(12, 60, float(age));
        } else if (u.gone_()) continue;
        if (cell < 0) continue;
        p.x = gr.mapX(cell), p.y = gr.mapY(cell), p.shown = true;
        if (next >= 0) { double f = double(u.gone) / 1000; p.x += (gr.mapX(next) - p.x) * f, p.y += (gr.mapY(next) - p.y) * f; }
        // Close up its companies take over.
        if (below[i] && !p.told) p.alpha *= ramp(float(Game::kHandOverNear), float(Game::kHandOverFar), dist);
        else if (below[i]) p.alpha *= ramp(16e3f, 32e3f, dist);   // of an enemy we may know that he is there and none of his companies
        else if (g.now()) p.alpha *= std::max(ramp(float(Game::kHandOverNear), float(Game::kHandOverFar), dist), ramp(30e3f, 45e3f, float(std::hypot(p.x - g.scene.x - 11000, p.y - g.scene.y - 11000))));
        if (p.alpha < 0.01f) p.shown = false;
    }
    auto kindOf = [&](size_t i) -> uint32_t {
        switch (place[i].told ? seen_[i].kind : c.types[size_t(c.units[i].type)].kind) { case Type::Cavalry: return 1; case Type::Mountain: return 2; case Type::Motor: return 3; case Type::Panzer: return 4; case Type::Fortress: return 5; default: return 0; }
    };
    // One division, or a stack of them.
    auto division = [&](int i, float alpha) {
        const Unit& u = c.units[size_t(i)];
        const Type& t = c.types[size_t(u.type)];
        const Place& at = place[size_t(i)];
        const Sighting& k = seen_[size_t(i)];
        const bool war = c.war(u.nation), fresh = at.told && !k.peacetime && c.hour - k.hour <= 3;
        Shown s{i, at.x, at.y};
        s.alpha = alpha * at.alpha, s.units = {i};
        const uint32_t state = at.told ? 0 : u.state == State::OnTrain || u.train >= Rail::Loading ? 5 : u.cut >= 24 ? 4 : u.state == State::Routed ? 3 : u.state == State::Withdrawing ? 2 : war && u.cohesion < 560 && u.state == State::Ready ? 1 : 0;
        float hx = 0;
        const int from = at.told ? k.cell : u.cell, to = at.told ? (fresh && k.heading >= 0 ? gr.step(k.cell, k.heading) : -1) : u.next;
        const bool moving = to >= 0 && war, big = at.told ? !k.brigade : t.men >= 9000 || t.name.find("ivision") != std::string::npos;
        if (moving) { float ax, ay, bx, by; if (project(v, gr.mapX(from), gr.mapY(from), ax, ay) && project(v, gr.mapX(to), gr.mapY(to), bx, by)) hx = std::atan2(by - ay, bx - ax); }
        s.piece.look = kindOf(size_t(i)) | (big ? 2u : 1u) << 8 | state << 12 | uint32_t(at.vague) << 18 | uint32_t(moving) << 19 | uint32_t(supply_) << 20 | uint32_t(!war) << 21;
        s.piece.strength = at.told ? at.size : float(u.men) / float(std::max(1, u.start)) * (0.4f + 0.6f * float(u.cohesion) / 1000), s.piece.supply = at.told ? 1 : float(c.stores(u)) / 1000, s.piece.heading = hx;
        s.piece.size = 25 * S * (0.76f + 0.24f * (1 - ramp(220e3f, 480e3f, dist)));
        if (dist < 420e3f || !war) s.label = shortName(at.told ? k.name : u.name);
        if (!war) s.alpha *= 0.7f, s.piece.size *= 0.85f, s.label = dist < 250e3f ? s.label : "";
        shown_.push_back(std::move(s));
    };
    // Where the sign of a headquarters stands: on ground its own side holds and not at the very front, beside its troops. Those of
    // army groups where they are, as long as that is near; a supreme command in its capital.
    auto ours = [&](uint8_t n, int cell) { return cell >= 0 && gr.land[size_t(cell)] && c.friends(n, c.owner[size_t(cell)]); };
    auto seat = [&](const Hq& q, bool told, double& x, double& y, double ax, double ay) {
        const double clearOf = 25 * S * pixel;                  // above the town it is in: the name is to be read
        if (q.level >= 3 && q.cell >= 0) for (auto& t : gr.cities) if (t.capital && t.country == q.nation && gr.apart(t.cell, q.cell) <= 2 && ours(q.nation, t.cell)) { x = gr.mapX(t.cell), y = gr.mapY(t.cell) + clearOf; return; }       // everybody knows that
        if (q.level >= 3 && !told && ours(q.nation, q.cell) && std::hypot(gr.mapX(q.cell) - ax, gr.mapY(q.cell) - ay) < 200e3) { x = gr.mapX(q.cell), y = gr.mapY(q.cell) + clearOf; return; }
        auto behind = [&](int cell) {
            if (!ours(q.nation, cell)) return false;
            for (int dy = -1; dy <= 1; ++dy) for (int dx = -1; dx <= 1; ++dx) if (const int k = cell + dy * gr.w + dx; k >= 0 && size_t(k) < gr.size() && gr.land[size_t(k)] && c.against(q.nation, c.owner[size_t(k)])) return false;
            return true;
        };
        if (behind(gr.cellAt(x, y))) return;
        const int from = gr.cellAt(ax, ay);                     // from its nearest division outwards, until there is a place
        for (int r = 0; from >= 0 && r <= 20; ++r) {
            double best = 1e18, bx = 0, by = 0;
            for (int dy = -r; dy <= r; ++dy) for (int dx = -r; dx <= r; dx += std::abs(dy) == r ? 1 : std::max(1, 2 * r)) {
                const int cx = gr.x(from) + dx, cy = gr.y(from) + dy;
                if (cx < 0 || cy < 0 || cx >= gr.w || cy >= gr.h || !behind(cy * gr.w + cx)) continue;
                const double px = gr.mapX(cy * gr.w + cx), py = gr.mapY(cy * gr.w + cx);
                if (const double d = std::hypot(px - x, py - y); d < best) best = d, bx = px, by = py;
            }
            if (best < 1e17) { x = bx, y = by; return; }
        }
        x = ax, y = ay;                                         // shut in: among its troops
    };
    // A headquarters by all of its troops, or by those it holds itself while its parts stand beside them.
    auto staff = [&](int h, std::vector<int> units, float alpha) {
        const Hq& q = c.hqs[size_t(h)];
        Shown s{kStaff + h, 0, 0};
        double w = 0; float men = 0, start = 0, sup = 0, coh = 0; int votes[7] = {}, vague = 0;
        for (int i : units) {
            const Unit& u = c.units[size_t(i)];
            const double m = place[size_t(i)].told ? place[size_t(i)].size * 28 : std::max(1.0f, c.power(u, false));
            s.x += place[size_t(i)].x * m, s.y += place[size_t(i)].y * m, w += m;
            men += float(u.men), start += float(u.start), sup += float(c.stores(u)) * float(m), coh += float(u.cohesion) * float(m), ++votes[kindOf(size_t(i))], vague += place[size_t(i)].vague;
        }
        s.x /= w, s.y /= w;
        double best = 1e18, bx = s.x, by = s.y;                 // rather on a division's ground than in the empty middle
        for (int i : units) if (double d = std::hypot(place[size_t(i)].x - s.x, place[size_t(i)].y - s.y); d < best) best = d, bx = place[size_t(i)].x, by = place[size_t(i)].y;
        s.x = s.x * 0.5 + bx * 0.5, s.y = s.y * 0.5 + by * 0.5;
        seat(q, place[size_t(units[0])].told, s.x, s.y, bx, by);
        int kind = int(std::max_element(votes, votes + 6) - votes);
        if ((votes[4] + votes[3]) * 2 >= int(units.size())) kind = votes[4] ? 4 : 3;
        if (place[size_t(units[0])].told) { men = 0, start = float(units.size()), sup = coh = float(w) * 1000; for (int i : units) men += place[size_t(i)].size; }
        const bool calm = !c.war(q.nation), dim = vague * 2 > int(units.size());
        s.piece.look = uint32_t(kind) | uint32_t(std::min(q.level + 2, 5)) << 8 | uint32_t(dim) << 18 | uint32_t(supply_) << 20 | uint32_t(calm) << 21;
        s.piece.strength = men / std::max(1.0f, start) * (0.4f + 0.6f * coh / float(w) / 1000), s.piece.supply = sup / float(w) / 1000;
        s.piece.size = (q.level >= 3 ? 30.0f : q.level == 2 ? 27.0f : 24.0f) * S, s.alpha = alpha * (calm ? 0.75f * (1 - ramp(3.0e6f, 4.0e6f, dist)) : 1);
        if (!calm || dist < 1.6e6f) s.label = shortName(q.name);
        if (s.label.size() > 22) s.label.clear();
        s.units = std::move(units), shown_.push_back(std::move(s));
    };
    // Who is under whom, and where the middle of it lies.
    const size_t nh = c.hqs.size();
    std::vector<std::vector<int>> held(nh), all(nh), parts(nh);
    std::vector<int> strangers;
    for (size_t i = 0; i < c.units.size(); ++i) if (place[i].shown) {
        const int h = place[i].told ? seen_[i].hq : c.units[i].hq;
        if (h >= 0) held[size_t(h)].push_back(int(i)); else if (place[i].told && c.war(c.units[i].nation)) strangers.push_back(int(i)); else if (!place[i].told) division(int(i), 1 - ramp(480e3f, 620e3f, dist));
    }
    for (size_t h = 0; h < nh; ++h) for (int k = int(h), deep = 0; k >= 0 && deep < 8; k = c.hqs[size_t(k)].parent, ++deep) all[size_t(k)].insert(all[size_t(k)].end(), held[h].begin(), held[h].end());
    for (size_t h = 0; h < nh; ++h) if (const int k = c.hqs[h].parent; k >= 0 && !all[h].empty()) parts[size_t(k)].push_back(int(h));
    struct Spot { double x = 0, y = 0; };
    auto middle = [&](const std::vector<int>& units) { Spot m; for (int i : units) m.x += place[size_t(i)].x / double(units.size()), m.y += place[size_t(i)].y / double(units.size()); return m; };
    // How far apart things lie: each to its nearest, on average. Those that share a square count once.
    auto apart = [&](const std::vector<Spot>& at) {
        double sum = 0; int n = 0;
        for (size_t i = 0; i < at.size(); ++i) {
            double near = 1e18;
            for (size_t k = 0; k < at.size(); ++k) if (const double d = std::hypot(at[i].x - at[k].x, at[i].y - at[k].y); k != i && d > 100) near = std::min(near, d);
            if (near < 1e17) sum += near, ++n;
        }
        return n ? sum / n : 0.0;
    };
    opened_.resize(nh);
    auto show = [&](int h, auto&& self) -> void {
        const Hq& q = c.hqs[size_t(h)];
        std::vector<Spot> at;
        for (int k : parts[size_t(h)]) at.push_back(middle(all[size_t(k)]));
        const bool leaf = parts[size_t(h)].empty();
        if (leaf) for (int i : held[size_t(h)]) at.push_back({place[size_t(i)].x, place[size_t(i)].y});
        else if (!held[size_t(h)].empty()) at.push_back(middle(held[size_t(h)]));
        // One part only: as if its like stood a usual way off. Countries at peace open later: they are only the background.
        const double room = at.size() > 1 ? apart(at) : leaf ? 14e3 : 70e3, need = (leaf ? 42 : 60) * S * (c.war(q.nation) ? 1 : 1.5) * (opened_[size_t(h)] ? 0.84 : 1);
        const bool open = room > need * pixel && (!leaf || dist < 900e3f);
        opened_[size_t(h)] = open;
        if (!open) { staff(h, all[size_t(h)], 1); return; }
        if (leaf) { for (int i : held[size_t(h)]) division(i, 1); return; }
        for (int k : parts[size_t(h)]) self(k, self);
        // Those it holds itself open by the same measure as a corps.
        std::vector<Spot> own;
        for (int i : held[size_t(h)]) own.push_back({place[size_t(i)].x, place[size_t(i)].y});
        if (own.size() == 1 && dist > 900e3f) return;           // one that strayed is no army: from high up it is left out
        if (own.size() <= 2 || (dist < 900e3f && apart(own) > 42 * S * pixel)) for (int i : held[size_t(h)]) division(i, 1); else staff(h, held[size_t(h)], 1);
    };
    for (size_t h = 0; h < nh; ++h) if (!all[h].empty() && (c.hqs[h].parent < 0 || all[size_t(c.hqs[h].parent)].empty())) show(int(h), show);
    // Somebody, but nobody knows whose: neighbours share a counter.
    {
        std::unordered_map<int64_t, size_t> area;
        const double wide = std::max(9e3, 60 * S * pixel);
        for (int i : strangers) {
            const Place& at = place[size_t(i)];
            const int64_t key = int64_t(at.x / wide + 4000) << 20 | int64_t(at.y / wide + 4000) << 8 | c.units[size_t(i)].nation;
            if (auto [it, fresh] = area.try_emplace(key, shown_.size()); fresh) division(i, 1);
            else shown_[it->second].units.push_back(i), shown_[it->second].piece.look = 3u << 8 | 1u << 18, shown_[it->second].label.clear();
        }
    }

    // To the screen, then apart: counters push each other aside a little and keep a pin on their true place.
    size_t n = 0;
    for (Shown& s : shown_) {
        // Low down one looks far over the land: without a limit half of Europe's armies would line the horizon.
        s.alpha *= 1 - ramp(3 * dist + 12e3f, 5 * dist + 25e3f, float(std::hypot(s.x - v.camera.x, s.y - v.camera.y)));
        if (s.alpha < 0.01f) continue;
        if (!project(v, s.x, s.y, s.sx, s.sy) || s.sx < -80 || s.sy < -80 || s.sx > v.w + 80 || s.sy > v.h + 80) continue;
        if (&s != &shown_[n]) shown_[n] = std::move(s);
        ++n;
    }
    shown_.resize(n);
    // Counters of one country that would cover each other are one stack: the strongest on top, and how many there are.
    std::sort(shown_.begin(), shown_.end(), [](const Shown& a, const Shown& b) { return a.piece.size != b.piece.size ? a.piece.size > b.piece.size : a.piece.strength != b.piece.strength ? a.piece.strength > b.piece.strength : a.key < b.key; });
    auto nation = [&](const Shown& k) { return k.key >= kStaff ? c.hqs[size_t(k.key - kStaff)].nation : c.units[size_t(k.key)].nation; };
    n = 0;
    for (size_t i = 0; i < shown_.size(); ++i) {
        Shown& a = shown_[i];
        size_t on = n;
        for (size_t k = 0; k < n && on == n; ++k) {
            const Shown& b = shown_[k];
            const float w = (a.piece.size + b.piece.size) * 0.5f;
            if (nation(a) == nation(b) && (a.piece.look >> 8 & 15) == (b.piece.look >> 8 & 15) && std::fabs(a.sx - b.sx) < w * 0.80f && std::fabs(a.sy - b.sy) < w * 0.62f) on = k;
        }
        if (on < n) { Shown& b = shown_[on]; b.units.insert(b.units.end(), a.units.begin(), a.units.end()), ++b.stack; continue; }
        if (i != n) shown_[n] = std::move(a);
        ++n;
    }
    shown_.resize(n);
    // One that is new comes out of the headquarters it belongs to, or that had it until now.
    for (Shown& s : shown_) {
        Memory& m = memory_[s.key];
        if (m.fresh) for (int h = s.key >= kStaff ? c.hqs[size_t(s.key - kStaff)].parent : place[size_t(s.key)].told ? seen_[size_t(s.key)].hq : c.units[size_t(s.key)].hq, deep = 0; h >= 0 && deep < 6; h = c.hqs[size_t(h)].parent, ++deep)
            if (auto it = memory_.find(kStaff + h); it != memory_.end() && !it->second.fresh) { m.ox = std::clamp(it->second.px - s.sx, -160 * S, 160 * S), m.oy = std::clamp(it->second.py - s.sy, -160 * S, 160 * S), m.fresh = false; break; }
        s.px = s.sx + m.ox, s.py = s.sy + m.oy;
        if (m.fresh) s.py = s.sy;
    }
    const int rounds = memory_.empty() ? 40 : 14;
    std::vector<std::vector<int>> grid;
    const float cell = 90 * S;
    const int gw = int(v.w / cell) + 4, gh = int(v.h / cell) + 4;
    for (int round = 0; round < rounds; ++round) {
        grid.assign(size_t(gw * gh), {});
        auto slot = [&](const Shown& s) { return std::clamp(int(s.py / cell) + 2, 0, gh - 1) * gw + std::clamp(int(s.px / cell) + 2, 0, gw - 1); };
        for (size_t i = 0; i < n; ++i) grid[size_t(slot(shown_[i]))].push_back(int(i));
        for (size_t i = 0; i < n; ++i) {
            Shown& a = shown_[i];
            int at = slot(a);
            for (int dy = -1; dy <= 1; ++dy) for (int dx = -1; dx <= 1; ++dx) {
                int k = at + dy * gw + dx;
                if (k < 0 || k >= gw * gh) continue;
                for (int j : grid[size_t(k)]) if (j > int(i)) {
                    Shown& b = shown_[size_t(j)];
                    float w = (a.piece.size + b.piece.size) * 0.5f * (kWide + 0.12f), h = (a.piece.size + b.piece.size) * 0.5f * 1.34f;
                    float ox = w - std::fabs(a.px - b.px), oy = h - std::fabs(a.py - b.py);
                    if (ox <= 0 || oy <= 0) continue;
                    if (ox / w < oy / h) { float s = (a.px < b.px || (a.px == b.px && i % 2) ? -1.0f : 1.0f) * ox * 0.26f; a.px += s, b.px -= s; }
                    else { float s = (a.py < b.py ? -1.0f : 1.0f) * oy * 0.26f; a.py += s, b.py -= s; }
                }
            }
            a.px += (a.sx - a.px) * 0.05f, a.py += (a.sy - a.py) * 0.05f;
            float ox = a.px - a.sx, oy = a.py - a.sy, l = std::hypot(ox, oy), most = 70 * S;
            if (l > most) a.px = a.sx + ox / l * most, a.py = a.sy + oy / l * most;
        }
    }
    const float follow = std::min(1.0f, v.dt * 9);
    std::unordered_map<int, Memory> next;
    for (Shown& s : shown_) {
        Memory m = memory_[s.key];
        float ox = s.px - s.sx, oy = s.py - s.sy;
        if (m.fresh) m.ox = ox, m.oy = oy, m.fresh = false;
        else m.ox += (ox - m.ox) * follow, m.oy += (oy - m.oy) * follow;
        s.px = s.sx + m.ox, s.py = s.sy + m.oy;
        m.alpha += (1 - m.alpha) * std::min(1.0f, v.dt * 10), m.px = s.px, m.py = s.py;
        s.alpha *= g.trace ? 1 : m.alpha;
        s.piece.look |= uint32_t(std::min(2, s.stack - 1)) << 24;
        next[s.key] = m;
    }
    memory_ = std::move(next);

    std::sort(shown_.begin(), shown_.end(), [&](const Shown& a, const Shown& b) {        // whoever is at war, and nearer, on top
        bool wa = !(a.piece.look >> 21 & 1), wb = !(b.piece.look >> 21 & 1);
        return wa != wb ? wb : a.py != b.py ? a.py < b.py : a.key < b.key;
    });
    std::vector<Piece> pieces;
    g.counters.clear();
    for (Shown& s : shown_) {
        if (s.alpha > 0.4f) g.counters.push_back({s.key, s.units, s.px - s.piece.size * 0.72f, s.py - s.piece.size * 0.5f, s.px + s.piece.size * 0.72f, s.py + s.piece.size * 0.5f});
        // A stack is chosen when one of its divisions is.
        auto chosen = [&](int k) { return std::find(g.formations.begin(), g.formations.end(), k) != g.formations.end(); };
        const bool ours = s.key >= kStaff ? chosen(s.key) : std::any_of(s.units.begin(), s.units.end(), chosen);
        Piece& p = s.piece;
        p.x = s.px, p.y = s.py, p.fx = s.sx, p.fy = s.sy, p.alpha = s.alpha, p.fill = g.shade(fill(s.key >= kStaff ? c.hqs[size_t(s.key - kStaff)].nation : c.units[size_t(s.key)].nation));
        p.look |= uint32_t(ours) << 16 | uint32_t(s.key == g.pointed) << 17;
        pieces.push_back(p);
    }
    if (!pieces.empty()) {
        auto s = v.gpu.alloc<Piece>(pieces.size());
        std::memcpy(s.map, pieces.data(), pieces.size() * sizeof(Piece));
        const struct { float w, h; } push{v.w, v.h};
        v.gpu.use(counter_, {&s.buffer});
        v.gpu.constants(push);
        v.gpu.draw(6, uint32_t(pieces.size()) * 2, 0, s.first * 2);
    }
    // Names where there is room for them: not across a counter, not across another name. Ours and the greater first.
    struct Box { float x0, y0, x1, y1; };
    std::vector<Box> taken;
    for (auto& t : g.names) taken.push_back({t.x0, t.y0, t.x1, t.y1});                  // the towns were there first
    for (const Shown& s : shown_) if (s.alpha > 0.3f) taken.push_back({s.px - s.piece.size * 0.72f, s.py - s.piece.size * 0.5f, s.px + s.piece.size * 0.72f, s.py + s.piece.size * 0.5f});
    auto clear = [&](const Box& b) { return std::none_of(taken.begin(), taken.end(), [&](const Box& o) { return b.x0 < o.x1 && b.x1 > o.x0 && b.y0 < o.y1 && b.y1 > o.y0; }); };
    std::vector<const Shown*> order;
    for (const Shown& s : shown_) order.push_back(&s);
    std::stable_sort(order.begin(), order.end(), [&](auto* a, auto* b) { const bool x = nation(*a) == player_, y = nation(*b) == player_; return x != y ? x : a->piece.size > b->piece.size; });
    for (const Shown* q : order) {
        const Shown& s = *q;
        const float half = s.piece.size * 0.72f;
        if (s.stack > 1) {                                      // how many, on the corner
            const std::string many = std::to_string(s.stack);
            Text::Style st{11 * S, fade(0xff14110eu, s.alpha), 0};
            const float w = v.text.width(many, st) + 6 * S, x = s.px + half - w * 0.5f, y = s.py + s.piece.size * 0.5f - 7 * S;
            v.text.box(x, y, x + w, y + 14 * S, fade(0xffc4dfeau, s.alpha)), v.text.frame(x, y, x + w, y + 14 * S, std::max(1.0f, S), fade(0xff22282cu, s.alpha));
            v.text.add(x + 3 * S, y + 11 * S, many, st);
        }
        if (s.label.empty()) continue;
        Text::Style st{12 * S, fade(0xff14110eu, s.alpha), fade(0xd8ecf2f5u, s.alpha)};
        const float w = v.text.width(s.label, st);
        const Box places[] = {{s.px + half + 3 * S, s.py - 6 * S, s.px + half + 3 * S + w, s.py + 7 * S}, {s.px - half - 3 * S - w, s.py - 6 * S, s.px - half - 3 * S, s.py + 7 * S}, {s.px - w / 2, s.py + s.piece.size * 0.5f + 2 * S, s.px + w / 2, s.py + s.piece.size * 0.5f + 15 * S}};
        for (const Box& b : places) if (clear(b)) { taken.push_back(b), v.text.add(b.x0, b.y1 - 3 * S, s.label, st); break; }
    }
}

void Theatre::overlay(View& v, Game& g) {
    if (!war_) return;
    const Campaign& c = *war_;
    const float dist = float(v.camera.dist), S = v.scale;
    if (supply_) {                                              // how much supply reaches the ground our side holds, and the working railways
        for (int q : ground_->landCells) {
            if (!c.friends(player_, c.owner[size_t(q)]) || !c.war(c.owner[size_t(q)])) continue;
            double x = ground_->mapX(q), y = ground_->mapY(q);
            if (std::hypot(x - v.camera.x, y - v.camera.y) > dist * 1.6) continue;
            float px[4], py[4];
            bool ok = true;
            static const int dx[4] = {-1, 1, -1, 1}, dy[4] = {-1, -1, 1, 1};
            for (int k = 0; k < 4 && ok; ++k) ok = project(v, x + dx[k] * kCell / 2, y + dy[k] * kCell / 2, px[k], py[k]);
            if (!ok || px[0] > v.w || px[3] < 0 || py[3] > v.h || py[0] < 0) continue;
            float f = float(c.flow[size_t(q)]) / 100;
            const bool rail = ground_->rail[size_t(q)] && c.track[size_t(q)] >= 100 && c.haul[size_t(q)] == 0;
            uint32_t r = uint32_t(200 * (1 - f) + 60 * f), gr = uint32_t(60 * (1 - f) + 165 * f);
            uint32_t col = (rail ? 0x66000000u : 0x40000000u) | 0x00300000u | gr << 8 | r;
            for (int k : {0, 1, 2, 2, 1, 3}) corners_.push_back({px[k], py[k], 0, 0, col, col, 1, 3});
        }
        flush(v);
    }
    // The front. Thin from far away, and gone close up, where a line would claim more than anybody knows.
    const float a = ramp(12e3f, 40e3f, dist);
    if (a > 0.01f) for (const Line& l : lines_) {
        std::vector<std::pair<float, float>> p;
        auto end = [&] { if (p.size() > 1) ribbon(p, (dist > 1.6e6f ? 6.5f : 9.0f) * S, fade(l.third ? 0xff24247au : kOurs, a), fade(kTheirs, a), 1); p.clear(); };
        for (size_t i = 0; i + 1 < l.xy.size(); i += 2) {
            float x, y;
            if (!project(v, l.xy[i], l.xy[i + 1], x, y) || x < -300 || y < -300 || x > v.w + 300 || y > v.h + 300) { end(); continue; }
            if (p.empty() || std::hypot(x - p.back().first, y - p.back().second) > 2.5f * S || i + 3 >= l.xy.size()) p.push_back({x, y});
        }
        end();
    }
    flush(v);
    v.text.draw(v.w, v.h);                                      // names go under the counters
    counters(v, g);
    v.text.draw(v.w, v.h);
}
}  // namespace

std::unique_ptr<Layer> makeCampaign() { return std::make_unique<Theatre>(); }
}  // namespace app
