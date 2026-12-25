// The war on the map: who holds the land, the front, divisions, corps and armies, where they are going, and on request
// their supply. Draws what the player's side knows of the enemy, not what is true (F7 shows the truth, for testing).
//   F6 supply   F7 everything. The mouse and the papers are the interface's: src/ui/war.cpp
#include "app/cloth.hpp"
#include "app/game.hpp"
#include "borders.hpp"
#include "stage.hpp"
#include "campaign/battlefield.hpp"
#include "campaign/fights.hpp"
#include "campaign/campaign.hpp"
#include "campaign/chancellery.hpp"
#include "ui/ui.hpp"
#include "campaign/war.hpp"
#include "map/weather.hpp"
#include <SDL3/SDL.h>
#include <chrono>
#include <future>
#include <cstdlib>
#include <cstring>
#include <set>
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

constexpr const char* kComing = "The armies of East Asia are taking their places";
constexpr double kNear = 1.5e6;                                 // metres: from so near a war on the further chart is fought on its squares. Ours
class Theatre : public Layer {
public:
    void init(View& v, Game& g) override;
    bool event(const SDL_Event& e, View& v, Game& g) override;
    void update(View& v, Game& g) override;
    void overlay(View& v, Game& g) override;
    bool read(Game& g, const Opening& o, std::string& error) override;
    void drop(Game& g) override;
    void take(Game& g, const Opening& o) override;
    void save(Game& g, savefile::File& f) override;
    void shutdown(Gpu& gpu) override;

private:
    struct Piece { float x, y, fx, fy, size, alpha; uint32_t fill, look; float strength, supply, heading, pad; };
    struct Corner { float x, y, u, w; uint32_t a, b; float soft; uint32_t kind; };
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

    // The war fought by companies: campaign/fights.hpp
    bool run(Game& g, int to);                                  // brings everything to this second; false: come back, fields are being made
    bool hours(Game& g, int hour);
    void told(Game& g);                                         // what Fights has to say
    void still(Game& g);                                        // waits for those
    void put(Game& g, battlefield::Fight& f);                   // this battle on the table
    void lay(Game& g);                                          // the table: which battle the interface wants on it
    static std::vector<map::World::Square> held(const Campaign& c);
    void spans(Game& g);                                        // the bridges of this war, for the map; and those that go now
    std::vector<std::pair<uint64_t, map::BridgeState>> spans_;
    void ruins(Game& g);                                        // and its works that are broken, as far as we know
    std::vector<uint64_t> ruins_;
    void near(const View& v, Game& g);                          // battles that can be seen, among Game::stands
    void obey(Game& g);                                         // commands taken and given back
    void chancellery(Game& g);                                  // what the player's own government wants, on the desk
    void list(Game& g);
    void enter(Game& g, std::unique_ptr<battlefield::War> w);   // this war instead of the one there was, and everything drawn of that one forgotten
    void sighted();
    void counters(View& v, Game& g);
    void ribbon(const std::vector<std::pair<float, float>>& p, float half, uint32_t a, uint32_t b, uint32_t kind, bool taper = false);
    void flush(View& v);
    uint32_t fill(uint8_t nation) const;
    bool project(View& v, double x, double y, float& sx, float& sy) const { return v.project(x, y, v.terrain.groundAt(x, y), sx, sy); }
    std::string shortName(const std::string& n) const;

    std::unique_ptr<battlefield::War> all_of_it_, next_;        // the war, and one that is about to take its place
    Campaign* war_ = nullptr;                                   // of it
    battlefield::Fights* fights_ = nullptr;
    std::shared_ptr<Ground> base_;                              // as the map has it; a start puts its own owners on a copy
    const battlefield::Far* further(Game& g, bool wait);        // Asia's squares, read in the background when somebody looks there; null: not yet, or there is no map of it
    battlefield::Far far_;
    void rouse(const View& v, Game& g);
    bool comes_ = false, none_ = false;                         // he has been told that they come; there is no way to have them here
    std::future<battlefield::Far> farComing_;
    std::shared_ptr<Ground> north_;                             // the same without the land south of 34 N: for wars that were begun before the map had it
    Borders borders_;                                           // owners on the map, and the front
    std::vector<Corner> corners_;
    std::vector<Shown> shown_;
    std::unordered_map<int, Memory> memory_;
    int version_ = -1;
    uint64_t desk_ = ~0ull;                                         // day and state of affairs when the papers of state were last written
    std::set<std::string> told_;
    uint8_t player_ = 0;
    std::vector<Sighting> seen_;                                // by unit; `unit` -1 where nothing is known
    int heldOn_ = -1;                                           // of what hour Game::heldFar is
    int seenHour_ = -1, takenOn_ = -1;                          // takenOn_: of what day Game::taken is
    bool all_ = false, supply_ = false;
    Stage stage_;                                               // the divisions near the camera, company by company
    bool eve_ = false, asked_ = false;                          // Mokra stands ready and is not joined to the war yet; the interface says by Game::focus what it wants
    int hands_ = 4;                                             // threads for the battles
    std::unordered_map<int, Stand> names_;                      // [Fight::id]: who its companies are; no more of it is filled in
    Pipeline counter_, line_;
};

void Theatre::init(View& v, Game& g) {
    PipelineInfo p{.vert = campaign_counter_vert, .frag = campaign_counter_frag, .buffers = 1, .colour = v.gpu.target.format, .write = false, .blend = true};
    counter_ = v.gpu.pipeline(p);
    p.vert = campaign_line_vert, p.frag = campaign_line_frag;
    line_ = v.gpu.pipeline(p);
    if (std::getenv("WW2_GOVERNED")) Campaign::playerDecides = false;       // for tests of the other way
    all_ = std::getenv("WW2_SEE_ALL") != nullptr, supply_ = std::getenv("WW2_SUPPLY") != nullptr;

    hands_ = std::clamp(int(std::thread::hardware_concurrency()) - 2, 1, 8);
    std::string error;
    base_ = readGround(v.world, error);
    if (!base_ || !read(g, {g.start, g.country, nullptr}, error)) { fprintf(stderr, "no campaign: %s\n", error.c_str()); if (base_) g.broken = error; return; }
    ++g.wars, enter(g, std::move(next_));
    eve_ = g.now() != nullptr;                                  // main.cpp has laid Mokra on the table, or was told not to
    g.runner = [this, &g](int to) { return run(g, to); };
    g.settle = [this, &g] { still(g), lay(g); };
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
    g.supplyShown = supply_;
    if (!war_) return;
    rouse(v, g);
    if (Campaign::skyShift) war_->weather();                       // a script has asked for the sky of another day
    if (fights_ && !(g.front && g.paused && eve_)) hours(g, g.tick() / 60);      // the eve lasts until the player lets the clock run
    if (fights_ && fights_->busy() && fights_->ready()) still(g);               // also while the clock stands
    if (fights_ && !fights_->busy()) obey(g);
    // On which side of the battles his country stands follows from who is at war with whom, and changes with it.
    if (const auto side = battlefield::camps(*war_)[player_] ? sim::Side::Poland : sim::Side::Germany; side != g.player) g.player = side, stage_.clear(g);
    lay(g), near(v, g), spans(g), ruins(g);
    if (g.front && !(fights_ && fights_->busy())) chancellery(g);
    sighted(), g.everything = all_;
    stage_.update(v, g, *war_, [&](int i) {                     // what may be known of their companies: all of ours and our allies'; of an enemy only if he is where he is reported; of a country at peace with us nothing, it has its counter on the map
        const Unit& u = war_->units[size_t(i)];
        if (all_ || war_->friends(player_, u.nation) || !war_->enemies(player_, u.nation)) return 1000;
        return seen_[size_t(i)].unit >= 0 && war_->ground->apart(seen_[size_t(i)].cell, u.cell) == 0 ? 1000 : 0;
    }, [&](int i) {                                             // Mokra stands on the table before the war has begun and its two divisions are told
        const Unit& u = war_->units[size_t(i)];
        return u.state == State::Away || (g.now() && eve_ && g.place == "Mokra" && (u.name == "4th Panzer Division" || u.name == "Volhynian Cavalry Brigade"));
    });
    if (const int day = war_->hour / 24; day != takenOn_) takenOn_ = day, g.taken = war_->farTaken();
    if (!war_->awake()) g.heldFar.clear(), heldOn_ = -1; else if (war_->hour != heldOn_) heldOn_ = war_->hour, g.heldFar = held(*war_);
    borders_.follow(*war_, v.world, v.terrain, player_, g.patient || version_ < 0, g.bordersOf), version_ = war_->version;
}

// Squares of the further chart that somebody else holds than the areas say, for the colour of the land there. Its corner is the chart's own, not that of our rectangle.
std::vector<map::World::Square> Theatre::held(const Campaign& c) {
    std::vector<map::World::Square> out;
    const Ground& r = *c.ground;
    if (!c.farLand || r.sheets.size() < 2) return out;
    const Ground::Sheet& s = r.sheets[1];
    const int dx = int(std::lround((s.x0 - map::east(1) - map::kX0) / kCell)), dy = int(std::lround((s.y0 - map::kY0) / kCell));
    for (int q = s.row * r.w; q < int(r.size()); ++q) if (r.land[size_t(q)]) if (const int k = r.pieceOf(q); k >= 0) {
        const uint8_t his = c.isCommand(c.owner[size_t(q)]) ? c.master(c.owner[size_t(q)]) : c.owner[size_t(q)];
        if (his != c.farHolds[size_t(k)] && his < c.farLand->realm.size() && c.farLand->realm[his]) out.push_back({uint16_t(r.x(q) + dx), uint16_t(r.y(q) - s.row + dy), c.farLand->realm[his]});
    }
    return out;
}

// Answers first; then, once a day, whatever lies open. What was answered or came to nothing is taken away.
void Theatre::chancellery(Game& g) {
    auto his = [](const std::string& id) { return id.starts_with("act:") || id.starts_with("order:") || id.starts_with("matter:") || id.starts_with("ally:") || id.starts_with("deal:") || id.starts_with("hold:") || id.starts_with("side:") || id.starts_with("inward:"); };        // chancellery.cpp
    for (size_t k = 0; k < g.answers.size();) {
        const app::PaperAnswer a = g.answers[k];
        if (a.id.starts_with("begin:")) {                       // of his own accord: the page "What we could do"
            g.answers.erase(g.answers.begin() + long(k)), desk_ = ~0ull, g.refused.clear();
            if (undertake(*war_, a.id.substr(6), &g.refused)) g.report("begun " + a.id.substr(6)); else g.report("not begun " + a.id.substr(6) + ": " + g.refused);
            continue;
        }
        if (!his(a.id)) { ++k; continue; }
        g.answers.erase(g.answers.begin() + long(k)), desk_ = ~0ull;
        if (sign(*war_, a.id, a.answer)) g.report("paper " + a.id + ": " + std::to_string(a.answer + 1));
        else g.word = "Too late: the matter is settled, and the paper changes nothing", g.report("paper too late: " + a.id);
    }
    // Anew once a day, and whenever something is asked, done, moved or dropped: a paper whose matter is over does not lie there until midnight.
    uint64_t stamp = uint64_t(war_->hour / 24);
    auto mix = [&](int64_t v) { stamp = (stamp ^ uint64_t(v)) * 1099511628211ull; };
    if (war_->cabinets) {
        for (auto& a : war_->asks()) mix(a.row), mix(a.due);
        mix(war_->cabinets.states.before().matter), mix(war_->cabinets.states.before().due);
        for (auto& t : war_->cabinets.states.talks()) if (!t.said) mix(t.id), mix(t.due);        // what others propose
        for (auto& a : war_->cabinets.states.choices()) mix(a.question), mix(a.kind), mix(a.with), mix(a.due);        // also what others begin: a war he may stand by
        for (size_t i = 0; i < war_->cabinets.data->questions.size(); ++i) if (const auto& k = war_->cabinets.states.crisis(int(i)); k.stage) mix(int64_t(i) << 8 | k.stage), mix(k.due), mix(k.deed);
    }
    for (auto& f : war_->overseas) if (f.nation == war_->player) mix(f.host), mix(f.wants), mix(f.until);
    if (const auto* s = war_->choice()) mix(s->since);
    if (war_->inward.since) mix(war_->inward.since), mix(war_->inward.said);
    if (desk_ == stamp) return;
    desk_ = stamp;
    const std::string desk = ui::office(g, "government", "The government");
    const auto open = memos(*war_);
    std::erase_if(g.papers, [&](auto& q) {
        const bool over = his(q.id) && std::none_of(open.begin(), open.end(), [&](auto& m) { return m.id == q.id; });
        if (over) g.report("chancellery: over, " + q.title);
        return over;
    });
    for (auto& m : open) {
        app::Paper p;
        p.kind = m.answers.empty() ? app::Paper::Notice : app::Paper::Question;
        p.id = m.id, p.flag = m.flag, p.place = m.place, p.sign = m.sign, p.from = !m.from.empty() ? m.from : m.id.starts_with("deal:") ? ui::office(g, "foreign", "Foreign Office") : desk, p.title = m.title, p.text = m.text, p.hour = war_->hour, p.due = m.due, p.standing = m.standing, p.state = !m.quiet && !m.calm && !m.waits, p.quiet = m.quiet, p.placed = m.placed, p.x = m.x, p.y = m.y;
        auto signs = [](const std::vector<Memo::Sign>& l) { std::vector<app::Paper::Sign> out; for (auto& x : l) out.push_back({x.text, x.country, x.hint, x.good}); return out; };
        for (auto& a : m.answers) p.answers.push_back({a.word, a.price, signs(a.signs)});
        p.stands = signs(m.stands);
        const auto old = std::find_if(g.papers.begin(), g.papers.end(), [&](auto& q) { return q.id == m.id; });
        if (old == g.papers.end()) {                            // what he has read and put away stays away
            const bool fresh = told_.insert(p.id).second;
            if (fresh) g.report("chancellery: " + p.title);
            if (fresh || p.kind == app::Paper::Question) g.papers.push_back(std::move(p));
        }
        else p.hour = old->hour, *old = std::move(p);
    }
}

// ---- The further chart ------------------------------------------------------------------------------------------
const battlefield::Far* Theatre::further(Game& g, bool wait) {
    if (far_.ground) return &far_;
    if (!farComing_.valid()) {
        if (!g.world || far_.globe) return nullptr;             // a globe without squares: it has been tried
        farComing_ = std::async(std::launch::async, [folder = g.world->folder, seen = g.worlds[1]] {
            map::openCharts(2);
            map::World own;                                     // a second one is some hundred megabytes: only if there is none yet. Of the one that is drawn only what never changes is read, and which kilometres are land
            map::World& w = seen ? *seen : own;
            std::string error;
            if (!seen) w.chart = 1;
            battlefield::Far f;
            if (seen || w.open(folder + "asia.map", folder + "asia.vec", error)) f.ground = readGround(w, error), f.globe = w.globe, f.sky = map::Weather::of(folder + "asia.sky", error);
            if (!f.ground) fprintf(stderr, "Asia's squares: %s\n", error.c_str());
            return f;
        });
    }
    if (!wait && farComing_.wait_for(std::chrono::seconds(0)) != std::future_status::ready) return nullptr;
    far_ = farComing_.get();
    if (!far_.globe) far_.globe = g.world->globe;
    return far_.ground ? &far_ : nullptr;
}

// Somebody looks from near at a war on the further chart, or has asked for it: from now on it is fought on its squares. Also while the clock stands, for he looks there before he starts it.
void Theatre::rouse(const View& v, Game& g) {
    if (war_->awake()) { g.wakes = comes_ = false; return; }
    if (!g.wakes && g.worlds[1] && map::chartOf(v.camera.x) == 1 && v.camera.dist < kNear)
        for (size_t n = kFar; n < war_->nations.size() && !g.wakes; ++n) for (size_t o = kFar; o < war_->nations.size() && !g.wakes; ++o) g.wakes = war_->nations[n].foes.has(int(o));
    if (!g.wakes || none_ || (fights_ && fights_->busy())) return;
    if (!std::exchange(comes_, true)) g.word = kComing, g.report("Asia: its armies are on their way");
    const battlefield::Far* far = further(g, g.patient);
    if (!far) {
        if (!farComing_.valid()) none_ = true, g.wakes = false, g.word = "The armies of East Asia cannot be shown: a part of the map is missing", g.report("Asia: no squares");
        return;
    }
    std::vector<std::string> notes;
    if (battlefield::ready(*war_, findFiles("."), *far, notes)) war_->wake(), takenOn_ = seenHour_ = version_ = -1, borders_.forget(), g.report("Asia is awake: " + std::to_string(war_->units.size()) + " divisions");
    else none_ = true;
    g.unsaid = kComing;
    if (war_->awake() && !war_->arrays) notes.push_back("Asia: nobody stands there");
    for (auto& n : notes) fprintf(stderr, "%s\n", n.c_str());
    g.wakes = false;
}

// ---- On disk ---------------------------------------------------------------------------------------------------
bool Theatre::read(Game& g, const Opening& o, std::string& error) {
    if (!base_ || !g.world) return !o.file;                     // a map without a campaign: there is nothing to begin, and nothing a save could be opened on
    const char* seed = std::getenv("WW2_SEED");
    if (o.file && base_->south()) {
        if ((next_ = battlefield::open(*g.world, findFiles("."), *base_, *o.file, all_of_it_.get(), error, [&] { return further(g, true); }))) return true;
        // Begun before the map had the south: on the ground of that day, and with the armies of that day.
        const std::string here = error;
        if (o.file->find("asia")) return false;                // no war of those days had that chart
        if (!north_) north_ = readGround(*g.world, error, false, true);
        if (north_) next_ = battlefield::open(*g.world, findFiles("."), *north_, *o.file, all_of_it_.get(), error);
        if (!next_) fprintf(stderr, "the war cannot be opened: %s; on the ground without the south: %s\n", here.c_str(), error.c_str());
        if (!next_) error = here;                               // the reason he is told is the first one: that it does not fit the older ground either says nothing
        return next_ != nullptr;
    }
    next_ = o.file ? battlefield::open(*g.world, findFiles("."), *base_, *o.file, all_of_it_.get(), error)
                   : battlefield::begin(*g.world, findFiles("."), *base_, {o.start, o.country, seed ? strtoull(seed, nullptr, 10) : 0, g.companies}, all_of_it_.get(), error);
    if (next_) for (auto& n : next_->notes) fprintf(stderr, "%s\n", n.c_str());
    return next_ != nullptr;
}
void Theatre::drop(Game& g) {
    next_.reset();
    if (all_of_it_) g.start = all_of_it_->start, g.country = all_of_it_->country;
}
// Everything that is drawn of a war, or known of it from frame to frame, begins anew here and nowhere else.
void Theatre::enter(Game& g, std::unique_ptr<battlefield::War> w) {
    const bool unfolds = !all_of_it_ || w->layout != all_of_it_->layout;
    stage_.clear(g);
    if (unfolds) stage_.stop();                                 // its thread reads the layout of the last war
    all_of_it_ = std::move(w), war_ = all_of_it_->campaign.get(), fights_ = all_of_it_->fights.get();
    if (fights_) fights_->threads = hands_;
    if (unfolds && all_of_it_->layout) stage_.init(*g.world, *all_of_it_->layout, g);
    g.war = war_, g.nation = player_ = war_->player, g.start = all_of_it_->start, g.country = all_of_it_->country, g.begins = war_->midnight() * 60;
    g.player = battlefield::camps(*war_)[player_] ? sim::Side::Poland : sim::Side::Germany;
    g.word.clear();
    takenOn_ = -1, version_ = seenHour_ = -1, desk_ = ~0ull, seen_.clear(), told_.clear(), memory_.clear(), names_.clear(), opened_.clear(), shown_.clear(), asked_ = false, borders_.forget();
    if (!spans_.empty() && g.world) g.world->setBridgeStates(spans_ = {});
    if (!ruins_.empty() && g.world) g.world->setRuins(ruins_ = {});
}
void Theatre::take(Game& g, const Opening&) {
    if (!next_) return;
    enter(g, std::move(next_));
    g.clock(all_of_it_->seconds);
    eve_ = all_of_it_->eve && g.startMokra(*g.world);
    list(g);
    if (auto* f = fights_ ? fights_->find(all_of_it_->table) : nullptr) put(g, *f), g.report("on the table: " + f->name);      // that lay there when it was saved
}
void Theatre::save(Game& g, savefile::File& f) {
    if (!war_) return;
    still(g);
    all_of_it_->seconds = g.seconds(), all_of_it_->eve = eve_ && g.now(), all_of_it_->table = !eve_ && g.now() ? std::max(0, g.tableKey() - Stand::kBattle) : 0;
    battlefield::save(*all_of_it_, f);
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
                if (fights_->join(c, b, g.scene)) fights_->find(c.sectors)->battle->keen = true, put(g, *fights_->find(c.sectors)), g.report("battle " + g.place + " joined");
                else g.leave();
            }
        }
        fights_->begin(c);
    }
}
bool Theatre::run(Game& g, int to) {
    if (!war_ || !fights_) return true;
    if (player_ != war_->player && !fights_->busy()) {          // his country is in two, and he leads the other half: for everything that is drawn or kept that is another war
        auto same = std::move(all_of_it_);
        enter(g, std::move(same)), ++g.wars, list(g);
        g.report("leads " + war_->nations[player_].name);
    }
    if (!hours(g, (to - 1) / 3600)) return false;
    if (eve_) if (auto b = g.laid()) while (b->seconds() < to) { *g.laid(true) = *b; if (!b->beat && to - b->seconds() >= 60) b->step(); else b->pulse(); }
    fights_->reach(to, hands_);
    hours(g, to / 3600);                                        // a full hour at once, though the next minute may have to wait for the fields
    if (g.front && g.pace.run > 0 && !fights_->busy()) chancellery(g);         // days between two pictures: what his government asks lies there in its hour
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

// The map shows what the picture's minute knows: the war is up to an hour ahead of it, a battle a minute.
void Theatre::spans(Game& g) {
    if (!g.world) return;
    const double now = g.minutes() * 60;
    std::vector<std::pair<uint64_t, map::BridgeState>> all;
    std::vector<Game::Blown> went;
    auto put = [&](uint64_t id, bool gone, int minute) {
        const double at = minute * 60.0;
        const auto s = gone && at <= now ? map::BridgeState::Blown : map::BridgeState::Prepared;
        auto it = std::find_if(all.begin(), all.end(), [&](auto& p) { return p.first == id; });
        if (it == all.end()) all.push_back({id, s}); else if (s == map::BridgeState::Blown) it->second = s; else return;
        if (s == map::BridgeState::Blown) went.push_back({id, at});
    };
    // Only what his side knows, as in the slip and in the diary: a bridge the enemy has charged, or blown with nobody there to see it, stands in the picture as it did.
    for (auto& b : war_->bridges) if (g.everything || war_->knows(b, g.nation)) {
        if (b.state == Campaign::Bridge::Blown) put(b.id, true, b.since);
        else if (b.state == Campaign::Bridge::Prepared) put(b.id, b.fuse >= 0 && !b.dud && !b.battle, b.fuse);
    } else if (b.state == Campaign::Bridge::Blown && !war_->enemies(g.nation, b.nation)) put(b.id, true, b.since);        // in a war that is not his there is nothing to give away
    if (fights_) for (auto& f : fights_->list) {
        int side = -1;                                          // his in it
        for (auto& m : f.members) if (side < 0 && war_->friends(g.nation, war_->units[size_t(m.unit)].nation)) side = int(m.side);
        for (auto& b : f.battle->bridges) {
            const sim::Bridge k = g.everything ? b : side >= 0 ? f.battle->bridgeAs(b, sim::Side(side)) : b;
            if (k.state == sim::Bridge::Blown || (k.state == sim::Bridge::Prepared && (side >= 0 || g.everything))) put(k.id, k.state == sim::Bridge::Blown, k.since);
        }
    }
    std::sort(all.begin(), all.end());
    if (all == spans_) return;
    for (auto& w : went) if (!std::binary_search(spans_.begin(), spans_.end(), std::pair{w.id, map::BridgeState::Blown}) && g.reel.since(w.at) < 6) g.blown.push_back(w);
    g.world->setBridgeStates(spans_ = std::move(all));
}
void Theatre::ruins(Game& g) {
    if (!g.world || !war_) return;
    std::vector<uint64_t> all;
    for (auto& w : war_->worn) if (w.gone()) all.push_back(w.id);
    if (fights_) for (auto& f : fights_->list) for (auto& b : f.battle->bunkers) if (b.gone() && !sim::byHand(b.id) && (g.everything || b.known >> int(g.player) & 1)) all.push_back(b.id);
    std::sort(all.begin(), all.end()), all.erase(std::unique(all.begin(), all.end()), all.end());
    if (all != ruins_) g.world->setRuins(ruins_ = std::move(all));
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
        if (k.mine && std::none_of(f->members.begin(), f->members.end(), [&](auto& m) { return m.here && war_->units[size_t(m.unit)].nation == player_; })) continue;       // friends' own affair
        auto& b = *f->battle;
        if (!k.mine) {                                          // what he held goes back to its battalions, and they to their staffs
            std::vector<int> held;
            for (size_t i = 0; i < b.companies.size(); ++i) if (b.companies[i].side == g.player && b.companies[i].held) held.push_back(int(i));
            b.release(held);
            for (auto& n : b.battalions) if (n.side == g.player) n.held = false;
        }
        fights_->command(*war_, f->id, player_, k.mine);
        if (k.mine) b.keen = true;                              // from here on it is a battle of his: src/sim/reserve.cpp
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
uint32_t Theatre::fill(uint8_t n) const { return app::clothOf(war_->nations[n].name); }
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
    const Ground& gr = *war_->ground;
    const float dist = float(v.camera.dist), S = v.scale;
    const double pixel = v.camera.dist * v.terrain.frame.pixel;                 // metres on the land
    shown_.clear();
    if (g.veiled || dist > 8.6e6) { g.counters.clear(); return; }                // from there on the earth is a ball, and armies would crowd on its rim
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
            p.size = k.men > 0 ? std::clamp(float(k.men) / 16000, 0.1f, 1.0f) : 0.5f, p.alpha = k.peacetime && (!k.old || !c.war(u.nation)) ? 0.8f : (1 - 0.55f * ramp(12, 60, float(age))) * (1 - 0.5f * ramp(60, 21 * 24, float(age)));          // old ones look it at a glance
        } else if (u.gone_()) continue;
        if (cell < 0) continue;
        p.x = gr.mapX(cell), p.y = gr.mapY(cell), p.shown = true;
        // On board it is where its ships are.
        if (!p.told) app::aboard(g, int(i), p.x, p.y);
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
        if (at.told && k.old && war && !s.label.empty()) s.label += ", " + std::to_string((c.hour - k.hour) / 24) + " d"; else if (at.told && k.old && war && dist < 420e3f) s.label = std::to_string((c.hour - k.hour) / 24) + " d";
        if (!war) s.alpha *= u.nation == player_ ? 1.0f : 0.7f, s.piece.size *= 0.85f, s.label = dist < 250e3f ? s.label : "";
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
            const double m = place[size_t(i)].told ? place[size_t(i)].size * 28 * place[size_t(i)].alpha : std::max(1.0f, c.power(u, false));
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
        s.piece.size = (q.level >= 3 ? 30.0f : q.level == 2 ? 27.0f : 24.0f) * S, s.alpha = alpha * (calm ? (q.nation == player_ ? 1.0f : 0.75f) * (1 - ramp(3.0e6f, 4.0e6f, dist)) : 1);        // his own are never pale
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
    // Without those that stand far from the rest: a brigade on Malta does not draw the staff in London over the Channel.
    auto middle = [&](const std::vector<int>& units) {
        auto mean = [&](const std::vector<int>& of) { Spot m; for (int i : of) m.x += place[size_t(i)].x / double(of.size()), m.y += place[size_t(i)].y / double(of.size()); return m; };
        if (units.size() < 3) return mean(units);
        std::vector<double> xs, ys;
        for (int i : units) xs.push_back(place[size_t(i)].x), ys.push_back(place[size_t(i)].y);
        for (auto* v : {&xs, &ys}) std::nth_element(v->begin(), v->begin() + long(v->size() / 2), v->end());
        const double x = xs[xs.size() / 2], y = ys[ys.size() / 2];
        std::vector<int> near;
        for (int i : units) if (std::hypot(place[size_t(i)].x - x, place[size_t(i)].y - y) < 700e3) near.push_back(i);
        return mean(near.empty() ? units : near);
    };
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
    // Whoever has chosen a division wants to see it, not the corps it is in.
    std::vector<uint8_t> chosen(nh);
    if (dist < 900e3f) for (int k : g.formations) if (k < kStaff && size_t(k) < c.units.size() && place[size_t(k)].shown && !place[size_t(k)].told) for (int h = c.units[size_t(k)].hq, deep = 0; h >= 0 && deep < 8; h = c.hqs[size_t(h)].parent, ++deep) chosen[size_t(h)] = 1;
    // And whoever has armies in hand sees them, though his height would show only their army group: the arrows of their orders begin there.
    if (dist < 3.4e6f) for (int k : g.formations) if (k >= kStaff && size_t(k - kStaff) < nh && c.friends(g.nation, c.hqs[size_t(k - kStaff)].nation)) for (int h = c.hqs[size_t(k - kStaff)].parent, deep = 0; h >= 0 && deep < 8; h = c.hqs[size_t(h)].parent, ++deep) chosen[size_t(h)] = 1;
    auto show = [&](int h, auto&& self) -> void {
        const Hq& q = c.hqs[size_t(h)];
        std::vector<Spot> at;
        for (int k : parts[size_t(h)]) at.push_back(middle(all[size_t(k)]));
        const bool leaf = parts[size_t(h)].empty();
        if (leaf) for (int i : held[size_t(h)]) at.push_back({place[size_t(i)].x, place[size_t(i)].y});
        else if (!held[size_t(h)].empty()) at.push_back(middle(held[size_t(h)]));
        // One part only: as if its like stood a usual way off. Countries at peace open later: they are only the background.
        const double room = at.size() > 1 ? apart(at) : leaf ? 14e3 : 70e3, need = (leaf ? 42 : 60) * S * (c.war(q.nation) ? 1 : 1.5) * (opened_[size_t(h)] ? 0.84 : 1);
        const bool open = (room > need * pixel && (!leaf || dist < 900e3f)) || chosen[size_t(h)];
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
            for (auto& t : g.names) if (t.great) {              // out of the way of a great town: its name stays where it is
                const float w = a.piece.size * 0.74f, up = a.piece.size * 0.78f, down = a.piece.size * 0.56f;           // the strokes above it count too
                const float left = a.px + w - t.x0, right = t.x1 - (a.px - w), above = a.py + down - t.y0, below = t.y1 - (a.py - up);
                if (left <= 0 || right <= 0 || above <= 0 || below <= 0) continue;
                const float to[4][2] = {{a.px, a.py - above}, {a.px, a.py + below}, {a.px - left, a.py}, {a.px + right, a.py}};
                const auto* best = to[0];                       // to the side on which its true place lies
                for (auto& q : to) if (std::hypot(q[0] - a.sx, q[1] - a.sy) < std::hypot(best[0] - a.sx, best[1] - a.sy)) best = q;
                a.px = best[0], a.py = best[1];
            }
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
        const uint8_t of = s.key >= kStaff ? c.hqs[size_t(s.key - kStaff)].nation : c.units[size_t(s.key)].nation;
        p.look |= (c.friends(player_, of) ? 1u : c.nations[player_].foes.has(of) ? 2u : 0u) << 26;         // a blue foot under ours and our friends', a red one under his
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
        Text::Style st{13.5f * S, fade(nation(s) == player_ ? 0xff84380eu : 0xff14110eu, std::min(1.0f, s.alpha * 1.35f)), fade(0xc8dcecf4u, s.alpha), 0.012f, Text::Sign};         // ours in our blue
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
        for (int q : war_->ground->landCells) {
            if (!c.friends(player_, c.owner[size_t(q)]) || !c.war(c.owner[size_t(q)])) continue;
            double x = war_->ground->mapX(q), y = war_->ground->mapY(q);
            if (std::hypot(x - v.camera.x, y - v.camera.y) > dist * 1.6) continue;
            float px[4], py[4];
            bool ok = true;
            static const int dx[4] = {-1, 1, -1, 1}, dy[4] = {-1, -1, 1, 1};
            for (int k = 0; k < 4 && ok; ++k) ok = project(v, x + dx[k] * kCell / 2, y + dy[k] * kCell / 2, px[k], py[k]);
            if (!ok || px[0] > v.w || px[3] < 0 || py[3] > v.h || py[0] < 0) continue;
            float f = float(c.flow[size_t(q)]) / 100;
            const bool rail = war_->ground->rail[size_t(q)] && c.track[size_t(q)] >= 100 && c.haul[size_t(q)] == 0;
            uint32_t r = uint32_t(200 * (1 - f) + 60 * f), gr = uint32_t(60 * (1 - f) + 165 * f);
            uint32_t col = (rail ? 0x66000000u : 0x40000000u) | 0x00300000u | gr << 8 | r;
            for (int k : {0, 1, 2, 2, 1, 3}) corners_.push_back({px[k], py[k], 0, 0, col, col, 1, 3});
        }
        flush(v);
        if (dist < 1.6e6f) for (auto& d : c.dumps) if (d.tons >= 50 && c.friends(player_, d.nation)) {          // the depots in the desert, and what lies in them
            float x, y;
            if (!project(v, war_->ground->mapX(d.cell), war_->ground->mapY(d.cell), x, y) || x < 0 || y < 0 || x > v.w || y > v.h) continue;
            const std::string many = (d.tons >= 1000 ? std::to_string(d.tons / 1000) + "," + std::to_string(1000 + d.tons % 1000 / 100 * 100).substr(1) : std::to_string(d.tons / 10 * 10)) + " t";
            Text::Style st{12 * S, 0xff14110eu, 0};
            const float w = v.text.width(many, st) + 24 * S, x0 = std::floor(x - w / 2), y0 = std::floor(y + 14 * S);
            v.text.box(x0, y0, x0 + w, y0 + 17 * S, 0xe8c4dfeau), v.text.frame(x0, y0, x0 + w, y0 + 17 * S, std::max(1.0f, S), 0xff22282cu);
            for (int k = 0; k < 3; ++k) v.text.box(x0 + (4 + 5 * float(k == 1) + 2.5f * float(k == 2)) * S, y0 + (k < 2 ? 9 : 4) * S, x0 + (8 + 5 * float(k == 1) + 2.5f * float(k == 2)) * S, y0 + (k < 2 ? 13 : 8) * S, 0xff22282cu);       // three crates
            v.text.add(x0 + 18 * S, y0 + 13 * S, many, st);
        }
    }
    // The front. Thin from far away, and gone close up, where a line would claim more than anybody knows.
    const float a = ramp(12e3f, 40e3f, dist);
    if (a > 0.01f) for (const Borders::Line& l : borders_.lines) {
        std::vector<std::pair<float, float>> p;
        auto end = [&] { if (p.size() > 1) ribbon(p, (dist > 1.6e6f ? 6.5f : 9.0f) * S, fade(l.left ? app::clothOf(war_->nations[l.left].name) : l.third ? 0xff24247au : kOurs, a), fade(l.right ? app::clothOf(war_->nations[l.right].name) : kTheirs, a), 1); p.clear(); };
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
