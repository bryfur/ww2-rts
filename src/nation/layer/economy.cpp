// The war economy on paper: what was made and what held it back, the shares the player sets, and what a change would
// do six and twelve months on, before it is signed. Key E, tapped; held down it still turns the map.
//
// The economy shown is the campaign's: what is signed here reaches its fronts, and what they lose shows here. Without a
// campaign (no map data, or WW2_ECONOMY for pictures) it runs here by itself, on history's losses.
#include "campaign/campaign.hpp"
#include "campaign/savefile.hpp"
#include "nation/compare.hpp"
#include "nation/papers.hpp"
#include "ui/paint.hpp"
#include <SDL3/SDL.h>
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <functional>
#include <map>

namespace {
using namespace nation;
using ui::Rect, ui::rgb, ui::alpha, ui::say;
using ui::kInk, ui::kFaint, ui::kRule, ui::kBlue, ui::kRed;
using ui::Left, ui::Right, ui::Centre;

struct Dial { std::string label, key; int64_t most = 1000, step = 10; const char* unit = ""; };
struct Group { std::string title; bool shares; std::vector<Dial> dials; };          // shares: the dials add up to a whole
struct Tab { const char* name; const char* note; std::vector<Group> groups; };
struct Line { const char* name; const char* series; const char* form; };            // what the forecast shows
const Line kLines[] = {{"Steel, 1,000 t", "steel", "%.0f"}, {"Ammunition, 1,000 t", "ammo", "%.0f"}, {"Tanks and assault guns", "tanks", "%.0f"}, {"Aircraft", "aircraft", "%.0f"},
    {"Lorries", "kind.truck", "%.0f"}, {"U-boats", "kind.submarine", "%.0f"}, {"Goods wagons", "kind.wagon", "%.0f"}, {"Petrol in store, 1,000 t", "stock.petrol", "%.0f"}, {"Aviation spirit in store", "stock.avgas", "%.0f"},
    {"Copper in store", "stock.copper", "%.0f"}, {"Rubber in store", "stock.rubber", "%.1f"}, {"Field army, in full divisions", "power", "%.0f"}, {"   its men, %", "manned", "%.0f"}, {"   its weapons", "armed", "%.0f"},
    {"   shells and fuel it gets", "supplied", "%.0f"}, {"Bombers, fighters with fuel", "airpower", "%.0f"}, {"Foreign and forced workers, million", "people.foreign", "%.1f"}, {"Standard of living, 1938 = 1000", "comfort", "%.0f"}};
constexpr int kFlows = 7;                                      // the first ones are made in a month; the rest is there from the start
constexpr int kCount = int(sizeof kLines / sizeof *kLines);
const char* const kMonths[] = {"January", "February", "March", "April", "May", "June", "July", "August", "September", "October", "November", "December"};

std::string thousands(double v) {
    std::string n = std::to_string(int64_t(std::llround(std::fabs(v))));
    for (int i = int(n.size()) - 3; i > 0; i -= 3) n.insert(size_t(i), ",");
    return v < -0.5 ? "-" + n : n;
}
std::string figure(const Line& l, double v) { return std::string_view(l.form) == "%.0f" ? thousands(v) : l.form[2] == '1' ? say("%.1f", v) : say("%.2f", v); }

class EconomyLayer : public app::Layer {
    Files files_;
    std::string error_;
    Economy own_;                               // run on history's losses, when there is no campaign
    std::unique_ptr<Replay> history_;
    Demand last_;                               // what its fronts asked for yesterday
    campaign::Campaign* war_ = nullptr;
    bool open_ = false, alone_ = false;
    std::vector<Tab> tabs_;
    size_t tab_ = 0;
    Policy draft_, seen_, held_;                // on the table; in force when last looked at; as it was when a dial of the allotment was gripped
    int month_ = -1;
    int kind_ = 0;                              // the type of division under the pointer
    float choices_ = 0;
    bool figures_ = false;                      // the second leaf of a long month
    int leaf_ = -1;                             // of the closing reckoning or of a year; -1: neither is open
    int year_ = 0, lived_ = 0;                  // the year whose page is open, 0: the reckoning is; the year it was when we last looked
    bool closed_ = false;                       // it has been shown
    int back_ = 0;                              // months back on the page Report; -1: the whole war
    std::string grip_;                          // the dial held by the pointer
    struct Hot { Rect r; std::function<void(float)> press; std::string dial; };
    std::vector<Hot> hots_;
    double now_[kCount] = {}, plan_[2][kCount] = {}, change_[2][kCount] = {};       // last month; in 6 and 12 months, as signed and as drafted
    bool stale_ = true;
    uint64_t tapped_ = 0;
    float mx_ = 0, my_ = 0;
    bool mine_ = false;                         // the button now held went down on the sheet

public:
    void init(app::View&, app::Game& g) override {
        if (!nation::load(findData(SDL_GetBasePath() ? std::string(SDL_GetBasePath()) + "ww2" : "ww2"), files_, error_, SDL_getenv("WW2_START") ? SDL_getenv("WW2_START") : "1939-09-01")) { SDL_Log("war economy: %s", error_.c_str()); return; }
        if (SDL_getenv("WW2_PEACE")) for (auto* l : {&files_.events, &files_.choices}) std::erase_if(*l, [](auto& c) { return c.day >= dayOf({1939, 8, 1}); });       // for pictures of an economy to which no war comes
        own_.policy = files_.start;
        own_.begin(files_.data);
        history_ = std::make_unique<Replay>(files_);
        build();
        g.onRun.push_back([this, &g] {
            if (!war_ || war_ != g.war || !g.front || !others_.empty()) return;
            newYear(g);
            papers(g);
        });
        // For pictures and tests: WW2_ECONOMY=1940-05 opens the sheet at that month, =1940-05:3 on the fourth page; without a month, =:3, the campaign's own.
        if (const char* at = SDL_getenv("WW2_ECONOMY")) {
            std::string s = at;
            size_t colon = s.find(':');
            if (colon != std::string::npos) tab_ = size_t(std::atoi(s.c_str() + colon + 1)) % tabs_.size();
            int day = 0;
            if (readDate(s.substr(0, colon), day)) for (alone_ = true; eco().today() < day;) step();
            open_ = true, draft_ = seen_ = eco().policy, stale_ = true;
            if (over()) closed_ = true, leaf_ = colon != std::string::npos ? int(tab_) % leaves() : 0;       // the leaves of the closing reckoning
            if (const char* y = SDL_getenv("WW2_YEAR")) year_ = std::atoi(y), leaf_ = int(tab_) % 2;       // or a year's page
        }
    }

    // The campaign's economy is saved and opened with the campaign. Only one that runs alone here is a part of its own.
    void take(app::Game&, const app::Opening& o) override {     // a new war, or an old one opened: from the first day again
        if (!history_) return;
        own_ = Economy{}, own_.policy = files_.start, own_.begin(files_.data);
        history_ = std::make_unique<Replay>(files_), last_ = {}, open_ = false, closed_ = false, leaf_ = -1, year_ = lived_ = 0, war_ = nullptr, month_ = -1, stale_ = true;
        // Update() takes the campaign's, if there is one. Without a part of its own it goes through history again, up to the day.
        if (const savefile::Part* p = o.file ? o.file->find("economy") : nullptr) if (Economy e = own_; e.load(p->bytes, files_.data)) own_ = std::move(e);
        draft_ = seen_ = own_.policy;
    }
    void save(app::Game&, savefile::File& f) override {
        if (history_ && !war_) f.parts.push_back({"economy", own_.save()});
    }

    void update(app::View&, app::Game& g) override {
        front_ = g.front;
        if (back2_) back2_ = false, g.books = 1;
        if (g.books == 3 && !tabs_.empty()) tab_ = tabs_.size() - 1, g.books = 2;               // the report is the last of them
        if (g.books == 2) g.books = 0, open_ = true, mine_ = false, grip_.clear(), stale_ = true;
        g.sheet = open_;
        if (!history_) return;
        if (open_ && !told_) g.report("books of " + (others_.empty() ? names().land : others_));
        told_ = open_;
        campaign::Campaign* war = !alone_ && g.war && g.war->home ? g.war : nullptr;
        // Whoever leads another country has his own books, if they are kept yet; of Germany's he knows nothing: its staff keeps them by itself, by its plan, and signs its own papers.
        nation_ = war ? g.nation : uint8_t(0);
        others_ = war && !war->books(nation_) ? war->nations[nation_].name : "";
        if (others_.empty() && !closed_ && over() && (g.reckoned || !fell())) closed_ = true, lay(g, 0), g.report("the long account");         // and again when a war that is over is opened from a file
        else newYear(g);
        if (war != war_ || whose_ != nation_) war_ = war, whose_ = nation_, asked_.clear(), paperDay_ = -1, kind_ = 0, draft_ = seen_ = eco().policy, stale_ = true, build();
        if (!war_ && !alone_) {
            const int day = int(g.minutes() / 1440);
            for (int i = 0; i < 40 && own_.today() < day; ++i) step();
        }
        if (war_ && g.front && others_.empty()) papers(g);
        keepUp();
    }

    void lay(app::Game& g, int year) { open_ = true, leaf_ = 0, year_ = year, g.paused = true, mine_ = false, grip_.clear(); }
    void newYear(app::Game& g) {
        const int now = dateOf(eco().today()).year;
        if (others_.empty() && lived_ && now > lived_ && eco().peace() && g.front && eco().data->begins <= dayOf({now - 1, 1, 1}) && eco().today() <= dayOf({now, 1, 4})) lay(g, now - 1), g.report("the year " + std::to_string(now - 1));       // on New Year's morning, once; a year that the books only know from September on has no page, and a war opened from a file later in the year does not show it again
        lived_ = now;
    }
    // What the economy asks of him goes to the desk. Which questions lie open follows from the economy itself; their prices are reckoned once, when they come.
    void papers(app::Game& g) {
        for (size_t k = 0; k < g.answers.size();) {
            const app::PaperAnswer a = g.answers[k];
            const auto q = std::find_if(asked_.begin(), asked_.end(), [&](auto& x) { return paperId(x) == a.id; });
            if (q == asked_.end()) { ++k; continue; }
            answer(eco(), *q, a.answer), stale_ = true;
            g.report("paper " + a.id + ": " + q->answers[size_t(a.answer)].word);
            g.answers.erase(g.answers.begin() + long(k)), paperDay_ = -1;
        }
        if (paperDay_ == eco().today()) return;
        paperDay_ = eco().today();
        auto lie = book().data->names.german ? nation::open(eco()) : std::vector<Question>();        // these are Germany's; those of the others come with their papers. Those of the quiet months are everybody's
        for (auto& q : nation::winter(eco())) lie.push_back(q);
        for (auto& q : asked_) if (std::none_of(lie.begin(), lie.end(), [&](auto& x) { return x.code == q.code; })) std::erase_if(g.papers, [&](auto& p) { return p.id == paperId(q); });
        std::erase_if(asked_, [&](auto& q) { return std::none_of(lie.begin(), lie.end(), [&](auto& x) { return x.code == q.code; }); });
        for (auto q : lie) if (std::none_of(asked_.begin(), asked_.end(), [&](auto& x) { return x.code == q.code; })) {
            write(q, eco(), mine().asked);
            if (q.answers.size() < 2) { asked_.push_back(std::move(q)); continue; }
            app::Paper p;
            p.id = paperId(q), p.from = q.from, p.title = q.title, p.text = q.text, p.hour = war_->hour, p.due = q.due * 24, p.standing = 0;
            for (auto& a : q.answers) p.answers.push_back({a.word, a.price});
            std::erase_if(g.papers, [&](auto& x) { return x.id == p.id; });
            g.papers.push_back(std::move(p)), asked_.push_back(std::move(q));
        }
    }
    static std::string paperId(const Question& q) { static const char* const kind[] = {"steel", "purse", "autumn", "programme", "service", "trains", "levy", "petrol", "hands", "spring", "cities", "wings"}; return std::string(kind[q.kind]) + ":" + std::to_string(q.code % 100000); }

    bool event(const SDL_Event& e, app::View&, app::Game& g) override {
        if (!history_) return false;
        if (g.typing && !open_) return false;
        SDL_Window* w = SDL_GetWindowFromEvent(&e);
        const float k = w ? SDL_GetWindowPixelDensity(w) : 1;
        if (e.type == SDL_EVENT_KEY_DOWN && e.key.key == SDLK_E) { if (!e.key.repeat) tapped_ = e.key.timestamp; return open_; }
        if (e.type == SDL_EVENT_KEY_UP && e.key.key == SDLK_E && e.key.timestamp - tapped_ < 250000000ull) { if (leaf_ >= 0) return true; if (open_ || !g.front || !g.war) toggle(); else g.books = 1; return true; }
        if (!open_) return false;
        switch (e.type) {
        case SDL_EVENT_KEY_DOWN:
            if (leaf_ >= 0) {                                   // the reckoning is turned leaf by leaf; the result is the last
                if (e.key.key == SDLK_RETURN || e.key.key == SDLK_RIGHT || e.key.key == SDLK_ESCAPE) { turn(); }
                else if (e.key.key == SDLK_LEFT && leaf_ > 0) --leaf_;
                return e.key.key != SDLK_F11;
            }
            if (e.key.key == SDLK_ESCAPE) { open_ = false; return true; }
            if (!others_.empty()) return e.key.key != SDLK_F11 && e.key.key != SDLK_SPACE;
            if (e.key.key == SDLK_RETURN) { sign(); return true; }
            if (e.key.key == SDLK_TAB || e.key.key == SDLK_RIGHT) { do tab_ = (tab_ + 1) % tabs_.size(); while (hidden(tab_)); return true; }
            if (e.key.key == SDLK_LEFT) { do tab_ = (tab_ + tabs_.size() - 1) % tabs_.size(); while (hidden(tab_)); return true; }
            return e.key.key != SDLK_F11 && e.key.key != SDLK_SPACE;
        case SDL_EVENT_MOUSE_MOTION:
            mx_ = e.motion.x * k, my_ = e.motion.y * k;
            if (!grip_.empty()) for (auto& h : hots_) if (h.dial == grip_) { h.press(mx_); break; }
            return true;
        case SDL_EVENT_MOUSE_BUTTON_DOWN: {
            mx_ = e.button.x * k, my_ = e.button.y * k, mine_ = true;
            for (size_t i = hots_.size(); i-- > 0;) if (hots_[i].r.has(mx_, my_)) {
                auto press = hots_[i].press;                    // a copy: pressing may lay out the page anew
                held_ = draft_, grip_ = hots_[i].dial, press(mx_);
                break;
            }
            return true;
        }
        case SDL_EVENT_MOUSE_BUTTON_UP: {                       // one that went down before the sheet opened belongs to the map
            const bool was = mine_;
            if (!grip_.empty()) grip_.clear(), stale_ = true;
            mine_ = false;
            return was;
        }
        case SDL_EVENT_MOUSE_WHEEL: return true;
        default: return false;
        }
    }

    void overlay(app::View& v, app::Game&) override {
        if (!open_ || !history_) return;
        hots_.clear();
        if (stale_ && grip_.empty()) forecast();
        ui::Paint p(v);
        const float s = std::min(v.scale, std::min(v.w / 1560, v.h / 960));
        p.s = s;
        p.t.box(0, 0, v.w, v.h, rgb(0x000000, 90));
        Rect r{v.w / 2 - 760 * s, v.h / 2 - 460 * s, v.w / 2 + 760 * s, v.h / 2 + 460 * s};
        p.sheet(r, 7);
        if (!others_.empty()) {
            p.type(r.x0 + 34 * s, r.y0 + 42 * s, "The war economy of " + the(others_), 24);
            float y = r.y0 + 90 * s;
            for (auto& l : p.wrap("Its ministries run it. Divisions that are at rest and in supply receive a steady flow of new men, but no new tanks, guns or aircraft. Shells and fuel reach them as far as roads and railways can carry.", 15, 700 * s)) p.type(r.x0 + 34 * s, y += 22 * s, l, 15);
            button(p, {r.x1 - 234 * s, r.y1 - 60 * s, r.x1 - 34 * s, r.y1 - 28 * s}, "Close", true, kInk, [this](float) { open_ = false; });
            return;
        }
        if (leaf_ >= 0) { year_ ? yearPage(p, r) : closing(p, r); return; }
        head(p, r);
        const float top = r.y0 + 92 * s;
        made(p, {r.x0 + 34 * s, top, r.x0 + 500 * s, r.y1 - 30 * s});
        const Rect middle{r.x0 + 536 * s, top, r.x0 + 1010 * s, r.y1 - 30 * s}, right{r.x0 + 1046 * s, top, r.x1 - 34 * s, r.y1 - 30 * s};
        shares(p, middle, right);
        ahead(p, right, tabs_[tab_].groups.empty());
        for (float x : {518.0f, 1028.0f}) p.t.line(r.x0 + x * s, top - 8 * s, r.x0 + x * s, r.y1 - 30 * s, std::max(1.0f, s), kRule);
    }

private:
    std::vector<Question> asked_;                               // on the desk, with their prices
    bool front_ = false, back2_ = false;                        // there is a page before this one (src/ui/programmes.cpp); he wants to go back to it
    bool told_ = false;                                         // the log has it that the sheet is open
    std::string others_;                                        // the player's country, if it is not the one these books are of
    static std::string upper(std::string s) { if (!s.empty()) s[0] = char(std::toupper(static_cast<unsigned char>(s[0]))); return s; }
    static std::string the(const std::string& n) { return n.starts_with("United ") || n.starts_with("Soviet ") || n == "Netherlands" ? "the " + n : n; }
    int paperDay_ = -1;
    void toggle() { open_ = !open_, mine_ = false, grip_.clear(), stale_ = true; }   // a draft stays on the table until it is signed or torn up
    uint8_t nation_ = 0, whose_ = 0;                            // whose books are open: the player's; those of the last picture
    campaign::Country& mine() const { campaign::Country* k = war_->books(nation_); return k ? *k : war_->home; }        // what is not kept is not shown either: others_
    const Names& names() const { return book().data->names; }
    std::string boats(const char* n) const { return std::string_view(n) == "U-boats" ? names().boats : n; }       // only Germany's are called so
    std::string money(double thousandMillions, int digits = 0) const { return say("%.*f", digits, thousandMillions * names().rate * 1000 / double(eco().policy.money)); }
    Economy& eco() { return war_ ? mine().economy : own_; }
    const Economy& eco() const { return war_ ? mine().economy : own_; }
    bool following() const { return war_ ? mine().following != 0 : history_->choices; }      // history's decisions are taken as they come
    void follow(bool on) { if (war_) mine().following = on; else history_->choices = on; }
    void step() {
        Demand d = history_->day(own_);
        own_.day(d);
        last_ = d;
    }
    // What the player has not touched on the sheet goes on following the plan in force: history's new decisions come in, and
    // divisions already ordered are struck off.
    void keepUp() {
        const auto was = list(seen_, *book().data), is = list(eco().policy, *book().data), drafted = list(draft_, *book().data);
        for (size_t i = 0; i < is.size(); ++i) if (drafted[i].second == was[i].second && drafted[i].second != is[i].second) set(draft_, *book().data, is[i].first, is[i].second), stale_ = true;
        for (Policy* q : {&draft_, &held_}) std::copy(std::begin(eco().policy.first), std::end(eco().policy.first), q->first);        // his programmes go first on every page: list() does not know that
        seen_ = eco().policy;
        if (const int m = int(eco().months().size()); m != month_) month_ = m, stale_ = true;
    }
    // The figures his economy is reckoned by: a war may have begun on another day than the folder this program opened with.
    const Files& book() const { return war_ ? *mine().files : files_; }
    bool changed() const { return list(draft_, *book().data) != list(eco().policy, *book().data); }
    void sign() {
        if (!changed()) return;
        eco().sign(draft_), seen_ = draft_;
        follow(false), stale_ = true;                           // from here on the player decides
    }
    void followAgain() {                                        // back to what Germany did, as of today
        Policy p = book().start;                                // but divisions once raised are not raised again
        std::fill(std::begin(p.raise), std::end(p.raise), 0), std::fill(std::begin(p.disband), std::end(p.disband), 0), std::fill(std::begin(p.convert), std::end(p.convert), 0);
        for (auto& c : book().choices) if (c.day <= eco().today() && c.key.rfind("raise.", 0) != 0 && c.key.rfind("disband.", 0) != 0 && c.key.rfind("convert.", 0) != 0) set(p, *book().data, c.key, c.value);
        eco().resume(p), draft_ = seen_ = eco().policy, follow(true), stale_ = true;
    }
    int64_t get(const Policy& p, const std::string& key) const { for (auto& x : list(p, *book().data)) if (x.first == key) return x.second; return 0; }

    void forecast() {
        stale_ = false;
        auto read = [&](const Economy& e, double* to) { const Month m = e.months().empty() ? e.now() : e.months().back(); for (int i = 0; i < kCount; ++i) value(e, m, kLines[i].series, to[i]); };
        std::fill(std::begin(now_), std::end(now_), 0.0);
        read(eco(), now_);
        const bool other = changed();
        const Demand daily = war_ ? mine().asked : last_;
        Economy a = eco(), b = eco();
        b.policy = draft_;
        for (int half = 0; half < 2; ++half) {
            for (int i = 0; i < 182; ++i) a.day(usual(a, daily));
            read(a, plan_[half]);
            if (other) for (int i = 0; i < 182; ++i) b.day(usual(b, daily));
            read(other ? b : a, change_[half]);
        }
    }

    // ---- The pages of dials ---------------------------------------------------------------------------------------
    void build() {
        tabs_.clear();
        const Data& d = *book().data;
        static const char* const use[kUses] = {"ammo", "guns", "tanks", "trucks", "planes", "ships", "rail", "civil", "building", "export"};
        static const char* const plant[kPlants + 1] = {"mines", "oremines", "steelworks", "synthetic", "refinery", "buna", "smelters", "powder", "floor"};
        static const char* const shell[kShells] = {"small", "light", "heavy", "armour", "flak", "bombs"};
        static const char* const claim[kClaims] = {"army", "air", "navy", "civil"};
        static const char* const claimName[kClaims] = {"Army", "Air force", "Navy", "Civilians"};
        static const char* const front[kFronts] = {"east", "west", "north", "south", "home"};
        static const char* const load[kLoads] = {"army", "coal", "industry", "food"};
        static const char* const mission[kMissions] = {"superiority", "support", "interdiction", "strategic"};
        auto all = [&](const char* title, const std::string& prefix, const char* const* ids, const char* const* names, int n) {
            Group g{title, true, {}};
            for (int i = 0; i < n; ++i) g.dials.push_back({names[i], prefix + ids[i]});
            return g;
        };
        auto models = [&](const char* title, std::initializer_list<Shop> shops) {
            Group g{title, true, {}};
            for (size_t i = 0; i < d.designs.size(); ++i) if (std::find(shops.begin(), shops.end(), d.designs[i].shop) != shops.end() && !d.designs[i].abroad) g.dials.push_back({d.designs[i].name, "mix." + d.designs[i].id});
            return g;
        };
        tabs_.push_back({"Allotment", "On the first of January, April, July and October the services and ministries ask for their steel for the quarter. Together they ask for more than there is. Set what one gets and the others give or take; the staff moves steel and factory space to match. The other pages have the details.", {{"Steel for the quarter", true, {}}}});
        tabs_.push_back({"Steel", "Who gets the steel. A branch that gets more than it can use gives it back; one that gets less stands idle.", {all("Steel", "steel.", use, kUseName, kUses)}});
        tabs_.push_back({"Factories", "The factory space of the metal industries, branch by branch. Space that is moved stands idle for four months, and an eighth of it is lost.", {all("Factory space", "floor.", use, kShopName, kShops)}});
        tabs_.push_back({"Tanks", "What the tank factories build. A new model means two idle months, and the first ones cost twice the work.", {models("Tank factories", {TankShop})}});
        tabs_.push_back({"Aircraft", "What the aircraft factories and the shipyards build. A ship laid down now is delivered in ten months or more.", {models("Aircraft factories", {PlaneShop}), {"In place of new ones", false, {{"Engines and spares", "spares", 300, 10, "‰"}}}, models("Shipyards", {Shipyard}), models("Railway workshops", {RailShop})}});
        tabs_.push_back({"Guns", "What the gun and vehicle factories build.", {models("Gun factories", {GunShop}), models("Vehicle factories", {TruckShop})}});
        tabs_.push_back({"Shells", "What the shell factories fill, by weight.", {all("Ammunition", "shells.", shell, kShellName, kShells)}});
        const bool own = d.names.german;
        tabs_.push_back({"Trade", !own ? "Raw materials, food and weapons are bought with what exports earn, and with gold. Dollars and gold buy everywhere; the rest comes from the empire and from those who take our money or our goods." : "Before the war raw materials and food are bought with what exports earn. There are two ways to pay: free currency buys everywhere, but there is little of it; everything else is barter, country by country. Barter can make up part of what free currency cannot buy, at a higher price.", {{"What is bought first", true, {{"Food and fodder", "abroad.food"}, {"Cotton, wool, hides, timber", "abroad.fibres"}, {"Iron ore", "abroad.ore"}, {"Oil", "abroad.oil"}, {"Copper, other metals", "abroad.metals"}, {"Rubber", "abroad.rubber"}, {"Everything else", "abroad.rest"}}}, {"What is sold", false, {{own ? "For free currency, at a loss" : "For dollars and gold", "freeexport", own ? 400 : 1000, 5, "‰"}}}}});
        if (std::any_of(d.routes.begin(), d.routes.end(), [](auto& q) { return q.design >= 0; })) tabs_.back().groups[0].dials.push_back({"Weapons", "abroad.arms"});
        tabs_.push_back({"Service", "Before the war a class is called up each October. Two years make better soldiers and half as many reservists. Short courses make men who can hold a rifle. A cadet becomes a lieutenant after two years, whatever is ordered later.", {{"A class each October, a twelfth of it", false, {{"Army", "callup.army", 60000, 500, ""}, {"Air force", "callup.air", 30000, 500, ""}, {"Navy", "callup.navy", 10000, 100, ""}}}, {"Service", false, {{"Months a class serves", "term", 36, 1, ""}, {"Taught for ten weeks, a month", "courses", 60000, 1000, ""}, {"Cadets taken in, a year", "cadets", 6000, 100, ""}}}}});
        Tab fuel{"Fuel", "Each day's issue of fuel. More for the army is less for farms and lorries at home.", {}};
        fuel.groups.push_back(all("Petrol", "fuel.petrol.", claim, claimName, kClaims));
        fuel.groups.push_back(all("Diesel oil", "fuel.diesel.", claim, claimName, kClaims));
        fuel.groups.push_back({"Synthetic oil", false, {{"Made as aviation spirit", "avgas", 600, 5, "‰"}, {"Petrol, of the rest", "petrol", 1000, 10, "‰"}, {"Days a stock must last", "release", 150, 1, ""}}});
        tabs_.push_back(fuel);
        tabs_.push_back({"Men", "Every man called up leaves a farm, a pit or a lathe. Men moved out of shops and offices need months to learn.",
            {{"Called up in a month", false, {{"Army", "callup.army", 400000, 1000, ""}, {"Air force", "callup.air", 150000, 1000, ""}, {"Navy", "callup.navy", 60000, 500, ""}}},
             {"Who is called up", false, {{"Oldest, born in (age)", "oldest", 1927, 1, "y"}, {"Youngest, born in (age)", "youngest", 1927, 1, "Y"}, {"Skilled workers kept from service", "protect", 1000, 10, "‰"}, {"Moved to arms factories", "comb", 160000, 1000, ""}}}}});
        Tab army{"Divisions", book().data->names.german ? "Raising begins on the first of the month. Security divisions come as history had them: they took part in the murder of civilians in the east and are nobody's choice here."
                                                        : "Raising begins on the first of the month.", {{"Divisions", false, {}}}};
        tabs_.push_back(army);
        tabs_.push_back({"Railway", "Who goes first when wagons are short, and which front gets what is scarce.",
            {all("Railway", "rail.", load, kLoadName, kLoads), {"Railway troops", false, {{"Builders relaying track", "railtroops", 1000, 10, "‰"}}}, all("Fronts", "front.", front, kFrontName, kFronts)}});
        Tab air{"Air", "What the squadrons fly, by front. Fuel and machines set how much.", {}};
        for (int f : {East, West, South}) air.groups.push_back(all(kFrontName[f], std::string("air.") + front[f] + ".", mission, kMissionName, kMissions));
        tabs_.push_back(air);
        tabs_.push_back({"Building", "Steel for building, by purpose. New plants take nine to eighteen months.", {all("New plants", "invest.", plant, kPlantName, kPlants)}});
        tabs_.back().groups[0].dials.push_back({"Factory space", "invest.floor"});
        tabs_.push_back({"Report", "", {}});
        draft_ = seen_ = eco().policy;
    }

    bool available(const std::string& key) const {
        if (key == "spares") return eco().fit() > 0;
        if (key.rfind("mix.", 0) != 0) return true;
        int i = book().data->design(key.substr(4));
        return i >= 0 && eco().from(size_t(i)) <= eco().today() && (get(draft_, key) > 0 || eco().from(size_t(i)) > book().data->begins - 365 * 3 || book().data->designs[size_t(i)].shop != TankShop);
    }

    // Before the war a class is called up each October, and trade is a page of its own; in a war men are called up every month.
    bool hidden(size_t tab) const { const std::string_view n = tabs_[tab].name; return eco().peace() ? n == "Men" : (n == "Trade" && !eco().trades()) || n == "Service"; }

    // The ends of a dial. Nobody is called up before his seventeenth year is over.
    static int64_t floorOf(const Dial& x) { return x.unit[0] == 'y' || x.unit[0] == 'Y' ? 1890 : 0; }
    int64_t topOf(const Dial& x) const { return x.unit[0] == 'y' || x.unit[0] == 'Y' ? std::min<int64_t>(x.most, dateOf(eco().today()).year - 17) : x.most; }

    // Move one share; the others give or take in proportion.
    void move(const Group& g, const std::string& key, double to) {
        const Data& d = *book().data;
        if (!g.shares) {
            for (auto& x : g.dials) if (x.key == key) {
                const int64_t low = floorOf(x), high = topOf(x);
                set(draft_, d, key, low + int64_t(std::llround(to * double(high - low) / double(x.step))) * x.step);
            }
            return;
        }
        double rest = 0;
        for (auto& x : g.dials) if (x.key != key) rest += double(get(draft_, x.key));
        to = std::clamp(to, 0.0, 0.98);
        const double whole = 10000;                             // finer than the thousandths of the history file, so that small shares survive
        for (auto& x : g.dials) if (x.key != key) set(draft_, d, x.key, std::llround(rest > 0 ? double(get(draft_, x.key)) / rest * (1 - to) * whole : 0));
        set(draft_, d, key, std::llround(to * whole));
    }

    // ---- Drawing --------------------------------------------------------------------------------------------------
    void button(ui::Paint& p, Rect r, const std::string& w, bool on, uint32_t c, std::function<void(float)> press) {
        const float s = p.s;
        const bool over = on && r.has(mx_, my_);
        if (over) p.t.box(r.x0, r.y0, r.x1, r.y1, alpha(c, 0.10f));
        p.t.frame(r.x0, r.y0, r.x1, r.y1, std::max(1.0f, 1.4f * s), alpha(c, on ? 0.9f : 0.3f));
        p.type((r.x0 + r.x1) / 2, (r.y0 + r.y1) / 2 + 5 * s, w, 14, alpha(c, on ? 1 : 0.35f), Centre);
        if (on) hots_.push_back({r, std::move(press), ""});
    }

    void head(ui::Paint& p, Rect r) {
        const float s = p.s, x = r.x0 + 34 * s, y = r.y0 + 42 * s;
        const Date t = dateOf(eco().today());
        p.type(x, y, (eco().peace() ? "Economy of " : "War economy of ") + names().books, 24);
        p.type(r.x1 - 34 * s, y, say("%d %s %d", t.day, kMonths[t.month - 1], t.year), 18, kInk, Right);
        p.sign(x, y + 22 * s, (following() ? "Following the decisions " + the(names().land) + " took" : "By your own plan") , 13, following() ? kFaint : kBlue);
        const auto* m = eco().months().empty() ? nullptr : &eco().months().back();
        if (m) p.sign(r.x1 - 34 * s, y + 22 * s, say("Figures of %s %d", kMonths[dateOfMonth(m->month).month - 1], dateOfMonth(m->month).year), 13, kFaint, Right);
        p.t.line(x, y + 34 * s, r.x1 - 34 * s, y + 34 * s, std::max(1.0f, 1.5f * s), kInk);
        if (war_ && front_) button(p, {r.x0 + 800 * s, y - 20 * s, r.x0 + 1010 * s, y + 10 * s}, "Back to the pages", true, kBlue, [this](float) { open_ = false, back2_ = true; });
    }

    void made(ui::Paint& p, Rect r) {
        const float s = p.s;
        float y = r.y0 + 12 * s;
        p.type(r.x0, y, "Made last month", 17);
        p.sign(r.x0 + 262 * s, y, "a year ago", 12, kFaint, Right), p.sign(r.x1, y, "held back by", 12, kFaint, Right);
        y += 8 * s;
        const auto& ms = eco().months();
        const bool first = ms.empty();                          // nothing made yet, but there are stocks, and an army
        const Month m = first ? eco().now() : ms.back();
        const Month* old = ms.size() > 12 ? &ms[ms.size() - 13] : nullptr;
        struct Item { const char* name; const char* series; Limit by; };
        const Item items[] = {{"Coal, 1,000 t", "made.coal", m.tightestPlant(Mines)}, {"Steel, 1,000 t", "steel", m.tightestPlant(Steelworks)}, {"Ammunition, 1,000 t", "ammo", m.tightest(AmmoShop)}, {"Tanks, assault guns", "tanks", m.tightest(TankShop)},
            {names().german ? "Guns, 10.5 cm" : "Field guns", "kind.field_gun", m.tightest(GunShop)}, {"Heavy flak", "kind.flak_heavy", m.tightest(GunShop)}, {"Lorries", "kind.truck", m.tightest(TruckShop)}, {"Fighters", "kind.fighter", m.tightest(PlaneShop)}, {"Bombers", "kind.bomber", m.tightest(PlaneShop)},
            {names().boats.c_str(), "kind.submarine", m.tightest(Shipyard)}, {"Locomotives", "kind.locomotive", m.tightest(RailShop)}, {"Goods wagons", "kind.wagon", m.tightest(RailShop)}};
        for (auto& i : items) {
            double v = 0, was = 0;
            value(eco(), m, i.series, v);
            y += 20 * s;
            p.sign(r.x0, y, i.name, 14);
            p.type(r.x0 + 200 * s, y, first ? "-" : thousands(v), 15, first ? kFaint : kInk, Right);
            if (first) { p.t.line(r.x0, y + 5 * s, r.x1, y + 5 * s, std::max(1.0f, 0.6f * s), alpha(kRule, 0.6f)); continue; }
            if (old && value(eco(), *old, i.series, was)) p.type(r.x0 + 262 * s, y, thousands(was), 13, kFaint, Right);
            const bool pinch = i.by != ByFloor && i.by != ByOrders;
            p.sign(r.x1, y, kLimitName[i.by], 13, pinch ? kRed : kFaint, Right);
            p.t.line(r.x0, y + 5 * s, r.x1, y + 5 * s, std::max(1.0f, 0.6f * s), alpha(kRule, 0.6f));
        }
        y += 34 * s;
        p.type(r.x0, y, "In store", 17), p.sign(r.x1, y, first ? "lasts, at this month's use" : "lasts, at last month's use", 12, kFaint, Right);
        y += 6 * s;
        for (Mat k : {Ore, Copper, Rubber, Aluminium, Petrol, Diesel, Avgas, FuelOil}) {
            y += 18.5f * s;
            const double days = m.used[k] ? double(m.stock[k]) * (first ? eco().today() : m.days) / double(m.used[k]) : first ? -1 : 999;
            p.sign(r.x0, y, kMatName[k], 14);
            p.type(r.x0 + 236 * s, y, double(m.stock[k]) < 1e8 ? say("%.1f", double(m.stock[k]) / 1e6) : thousands(double(m.stock[k]) / 1e6), 14, kInk, Right), p.sign(r.x0 + 242 * s, y, "1,000 t", 11, kFaint);
            if (days < 0) { p.type(r.x1, y, "-", 13, kFaint, Right); continue; }
            p.gauge({r.x0 + 296 * s, y - 9 * s, r.x0 + 392 * s, y}, float(days / 180), days < 30 ? kRed : alpha(kInk, 0.75f));
            p.type(r.x1, y, days > 700 ? "years" : say("%.0f days", days), 13, days < 30 ? kRed : kInk, Right);
        }
        y += 32 * s;
        p.type(r.x0, y, first ? "From the report" : m.month < kBase ? "From the record of these years" : "From the record of the war as it was", 17);
        y += 4 * s;
        auto lines = eco().report(m);
        // How people live, whose labour it is and what was done in Germany's name come first; what does not fit here is on
        // the page "Report", whole.
        std::vector<std::string> tell;
        if (!first) for (auto* f : record(*book().data, m.month)) if (f->own) tell.push_back(told(*book().data, *f));
        for (const char* w : {"Foreign exchange", "The forces cost", "Without work", "Plunder", "Forced labour", "Not counted", "Seized works", "At work", "The field army", "The fronts are", "Industry got", "The forces and", "A normal", "The army asked", "The air force asked"}) for (auto& l : lines) if (l.rfind(w, 0) == 0) tell.push_back(l);
        const float size = 11.5f;
        for (size_t i = 0; i < tell.size(); ++i) {
            const auto wrapped = p.wrap(tell[i], size, r.x1 - r.x0);
            if (y + (float(wrapped.size()) * (size + 3) + (i + 1 < tell.size() ? 16.0f : 0.0f)) * s > r.y1 + 4 * s) { p.type(r.x0, y + 15 * s, "The rest is on the page Report.", size, kBlue); break; }
            for (auto& q : wrapped) p.type(r.x0, y += (size + 3) * s, q, size, kInk);
            y += 5 * s;
        }
    }

    // Lines in columns, as large as they fit, between `most` and `least`: first measured, then written. foot: room kept below for buttons.
    // A line with '#' is a heading. What does not fit even at the smallest is written all the same, unless only the measure is asked.
    bool columns(ui::Paint& p, const std::vector<std::string>& lines, const std::vector<Rect>& in, float top, float foot, float least, bool write, float most = 12) {
        const float s = p.s;
        for (float size = most; size >= least; size -= 0.5f) for (int pass = 0; pass < 2; ++pass) {
            size_t c = 0;
            float y = top;
            bool over = false;
            auto next = [&] { if (c + 1 < in.size()) ++c, y = c == 1 && in.size() == 2 ? in[c].y0 : top; };
            for (auto& l : lines) {
                const bool title = l[0] == '#', record = l.rfind("From the record of", 0) == 0 && &l != &lines[0] && c == 0;
                const float big = title ? size + 4 : size;
                auto wrapped = p.wrap(title ? l.substr(1) : l, big, in[c].x1 - in[c].x0);
                if (record || y + float(wrapped.size() + (title ? 4 : 0)) * (size * 1.29f) * s > in[c].y1 - (foot + 4) * s) next();
                for (auto& q : wrapped) { y += big * 1.29f * s; if (pass) p.type(in[c].x0, y, q, big, kInk); }
                y += 6 * s, over |= y > in[c].y1 - foot * s;
            }
            if (over && size - 0.5f >= least) break;
            if (!write) return !over;
            if (pass) return true;
        }
        return false;
    }

    // ---- The end --------------------------------------------------------------------------------------------------
    // When the war is over a reckoning comes before any result: first what was done in it, as history has it, then this war's own figures.
    static constexpr int kLeaves = 3;
    // Without a war the account is offered in January 1942 (docs/prewar.md, section 7), and he may play on.
    bool calm() const { return eco().peace() && !(war_ && war_->nations[mine().nation].fallen); }
    bool over() const { return (calm() && dateOf(eco().today()).year == 1942 && dateOf(eco().today()).month == 1) || eco().today() > last() || fell(); }
    bool fell() const { return war_ && war_->nations[mine().nation].fallen && !war_->exileOf(uint8_t(mine().nation)); }           // while its government fights on from abroad it is not over. Then the interface's short account comes first: Game::reckoned
    static int last() {                                         // the day after which nothing more is told, whoever still fights. WW2_LAST_DAY=1939-09-06: another, for account-test
        static const int day = [] { int d = dayOf({1945, 5, 8}); if (const char* t = std::getenv("WW2_LAST_DAY")) calendar::read(t, d); return d; }();
        return day;
    }
    int leaves() const { return year_ ? 2 : calm() ? 4 : kLeaves; }        // the record of 1936 to 1939 takes two
    int leaf() const { return calm() ? std::max(0, leaf_ - 1) : leaf_; }        // 0: what Germany did, 1: what others did, 2: how it went
    void turn() { if (++leaf_ >= leaves()) open_ = false, leaf_ = -1, year_ = 0; }
    void closing(ui::Paint& p, Rect r) {
        const float s = p.s, x = r.x0 + 34 * s, y = r.y0 + 42 * s;
        const Date t = dateOf(eco().today());
        p.type(x, y, calm() ? "Six years, and no war" : "The war is over", 24);
        p.type(r.x1 - 34 * s, y, say("%d %s %d", t.day, kMonths[t.month - 1], t.year), 18, kInk, Right);
        p.sign(x, y + 22 * s, leaf() == 2 ? calm() ? "What was built, and for what" : "How this one went" : calm() ? "What was done all the same. This is the record of these years as they were" : "What was done in it. This is the record of the war as it was, whatever became of this one", 13, kFaint);
        p.t.line(x, y + 34 * s, r.x1 - 34 * s, y + 34 * s, std::max(1.0f, 1.5f * s), kInk);
        const float w = (r.x1 - r.x0 - 68 * s - 2 * 30 * s) / 3, top = r.y0 + 84 * s;
        std::vector<Rect> in;
        for (int i = 0; i < 3; ++i) in.push_back({x + float(i) * (w + 30 * s), top, x + float(i) * (w + 30 * s) + w, r.y1 - 30 * s});
        std::vector<std::string> lines = leaf() < 2 ? reckoning(eco(), leaf() == 1) : outcome();
        if (calm() && leaf_ < 2) {
            const auto half = std::find_if(lines.begin(), lines.end(), [](auto& l) { return l.rfind("January 1938", 0) == 0; });
            if (leaf_) lines.erase(lines.begin() + 1, half); else lines.erase(half, lines.end());
        }
        columns(p, lines, in, top, 40, 8, true, 17);
        const float by = r.y1 - 60 * s;
        button(p, {x, by, x + 150 * s, by + 32 * s}, "Back", leaf_ > 0, kInk, [this](float) { --leaf_; });
        button(p, {r.x1 - 234 * s, by, r.x1 - 34 * s, by + 32 * s}, calm() && !leaf_ ? "The years 1938 and 1939" : leaf() == 0 ? "What others did" : leaf() == 1 ? calm() ? "What was built" : "How this war went" : calm() ? "Continue" : "Close", true, kInk, [this](float) { turn(); });
    }
    // A year: what it brought and what it cost, beside the year before and history's; what the others have; and on the second leaf what was done in it.
    void yearPage(ui::Paint& p, Rect r) {
        const float s = p.s, x = r.x0 + 34 * s, e = r.x1 - 34 * s, l = std::max(1.0f, s);
        float y = r.y0 + 42 * s;
        p.type(x, y, say("The year %d", year_), 24);
        p.type(e, y, say("%d %s %d", dateOf(eco().today()).day, kMonths[dateOf(eco().today()).month - 1], dateOf(eco().today()).year), 18, kInk, Right);
        p.sign(x, y + 22 * s, leaf_ ? year_ < 1939 ? "What was done in it. This is the record of the year as it was" : "What was done in it. This is the record of the year as it was, whatever became of this one" : "What it brought, what it cost, and what the others have", 13, kFaint);
        p.t.line(x, y + 34 * s, e, y + 34 * s, std::max(1.0f, 1.5f * s), kInk);
        const float top = r.y0 + 84 * s, foot = r.y1 - 60 * s;
        if (leaf_) {
            std::vector<std::string> lines = {"#" + names().land}, others;
            auto told = [&d = *book().data](const Fact& f) { return std::string(kMonths[dateOfMonth(f.month).month - 1]) + ". " + (f.by.empty() ? "" : f.by + ". ") + f.text + (f.confidence.empty() || f.confidence == "high" ? "" : " (The figures are uncertain.)") + cited(d, f); };
            for (auto* f : recordOf(*book().data, year_)) (f->own ? lines : others).push_back(told(*f));
            lines.push_back("This record is not complete.");
            if (!others.empty()) lines.push_back("#Others"), lines.insert(lines.end(), others.begin(), others.end());
            const float w = (e - x - 2 * 30 * s) / 3;
            std::vector<Rect> in;
            for (int i = 0; i < 3; ++i) in.push_back({x + float(i) * (w + 30 * s), top, x + float(i) * (w + 30 * s) + w, r.y1 - 30 * s});
            columns(p, lines, in, top, 40, 8, true, 15);
        } else {
            const float wide = 760 * s;
            const auto rows = yearly(eco(), book(), year_);
            auto number = [&](const Figure& f, double v) { return v < 0 ? std::string("-") : f.digits ? say("%.1f", v) : thousands(v); };
            const float a = x + wide - 210 * s, b = x + wide - 105 * s, c = x + wide;
            const bool old = std::any_of(rows.begin(), rows.end(), [](auto& f) { return f.before >= 0; });        // before the first year nobody kept these books
            y = top + 20 * s;
            for (int cost = 0; cost < 2; ++cost) {
                p.type(x, y, cost ? "What it cost" : "What it brought", 18);
                p.sign(a, y, say("%d", year_), 13, kInk, Right), p.sign(b, y, old ? say("%d", year_ - 1) : "", 13, kFaint, Right), p.sign(c, y, "In history", 13, kFaint, Right);
                y += 8 * s, p.t.box(x, y, x + wide, y + l, alpha(kInk, 0.6f));
                for (auto& f : rows) if (f.cost == (cost == 1)) {
                    y += 30 * s;
                    p.sign(x, y, f.name, 15);
                    p.sign(x + 300 * s, y, f.unit, 12, kFaint);
                    p.type(a, y, number(f, f.now), 15, kInk, Right), p.type(b, y, old ? number(f, f.before) : "", 14, kFaint, Right), p.type(c, y, number(f, f.history), 14, kFaint, Right);
                }
                y += 48 * s;
            }
            neighbours(p, {x + wide + 60 * s, top, e, foot});
        }
        const bool more = std::any_of(eco().months().begin(), eco().months().end(), [&](auto& m) { return dateOfMonth(m.month).year == year_ - 1; });
        button(p, {x, foot, x + 150 * s, foot + 32 * s}, leaf_ ? "Back" : "The year before", leaf_ || more, kInk, [this](float) { leaf_ ? --leaf_ : --year_; });
        button(p, {e - 200 * s, foot, e, foot + 32 * s}, leaf_ ? "Close" : "What was done in it", true, kInk, [this](float) { turn(); });
    }
    // What stands on the other side of the borders, as our own staff counts it today: the same figures the governments judge by.
    void neighbours(ui::Paint& p, Rect r) {
        const float s = p.s;
        float y = r.y0 + 20 * s;
        p.type(r.x0, y, "What the others have", 18);
        if (!war_ || !war_->cabinets) { p.sign(r.x0, y + 25 * s, "Known only in a campaign.", 13, kFaint); return; }
        const auto& d = *war_->cabinets.data;
        const auto v = war_->view();
        const int me = war_->cabinets.power[mine().nation], month = monthOf(eco().today());
        std::vector<int> all;
        for (int i = 0; i < int(d.powers.size()); ++i) if (war_->cabinets.nation[size_t(i)] && (v.side[i].day30 >= 50 || (v.side[i].day30 > 0 && book().powers.at(d.powers[size_t(i)].name, "steel", month) >= 500))) all.push_back(i);      // Britain has few divisions and is no small power
        std::stable_sort(all.begin(), all.end(), [&](int a, int b) { return (a == me ? 1 << 30 : v.side[a].day30) > (b == me ? 1 << 30 : v.side[b].day30); });
        if (all.size() > 16) all.resize(16);
        const float a = r.x0 + 330 * s, b = r.x0 + 440 * s, c = r.x1;
        p.sign(a, y, "Divisions", 13, kFaint, Right), p.sign(b, y, "Tanks", 13, kFaint, Right), p.sign(c, y, "Steel, 1,000 t a month", 13, kFaint, Right);
        y += 8 * s, p.t.box(r.x0, y, r.x1, y + std::max(1.0f, s), alpha(kInk, 0.6f));
        for (int i : all) {
            y += 30 * s;
            const uint8_t n = war_->cabinets.nation[size_t(i)];
            int64_t tanks = 0;
            for (auto& u : war_->units) if (u.nation == n && !u.gone_()) tanks += u.tanks;
            for (auto& t : war_->troops) if (t.nation == n) tanks += t.tanks;
            const double steel = i == me ? double(nation::might(eco()).steel) / 1e6 : book().powers.at(d.powers[size_t(i)].name, "steel", month);
            const int eyes = i == me ? 100 : d.powers[size_t(me)].sees;
            p.sign(r.x0, y, d.powers[size_t(i)].name, 15, i == me ? kBlue : kInk);
            p.type(a, y, say("%d", war_->reckons(mine().nation, n)), 15, kInk, Right), p.type(b, y, tanks ? thousands(double(tanks * eyes / 100)) : "-", 14, kInk, Right), p.type(c, y, steel < 0 ? "-" : thousands(steel), 14, kInk, Right);
        }
        y += 14 * s;
        for (auto& q : p.wrap("Divisions of full strength that could be in the field thirty days after an order, as our staff counts them. Steel by the figures that were published.", 12, r.x1 - r.x0)) p.sign(r.x0, y += 16 * s, q, 12, kFaint);
    }
    std::vector<std::string> outcome() const {
        std::vector<std::string> out;
        double made[4] = {};
        const char* const series[4] = {"steel", "ammo", "tanks", "aircraft"};
        for (auto& m : eco().months()) for (int i = 0; i < 4; ++i) { double v = 0; value(eco(), m, series[i], v); made[i] += v; }
        if (calm()) {
            const auto m = nation::might(eco());
            out.push_back("#The forces");
            out.push_back(upper(names().land) + " has built an army of " + std::to_string(m.divisions) + " divisions, " + thousands(double(m.armour)) + " tanks and " + thousands(double(m.squadrons)) + " combat aircraft, with " + thousands(double(m.men)) + " men under arms." + (names().german ? " They were built to attack its neighbours." : ""));
            const auto& last = eco().months().empty() ? eco().now() : eco().months().back();
            out.push_back("It has cost " + thousands(double(last.debt) / 1e6 * names().rate) + " thousand million " + names().money + " of debt" + (names().german ? ", and there is no peace in which that could be paid back. This is no victory." : ".") + " You can play on.");
        } else if (war_) {
            const auto& c = *war_;
            out.push_back("#The armies");
            out.push_back(c.nations[mine().nation].fallen ? upper(names().land) + " has no army left in the field." : "On 8 May 1945 the real war in Europe ended. This one is told no further.");
            for (size_t i = 0; i < c.nations.size(); ++i) {
                auto& n = c.nations[i];
                if (n.dead + n.prisoners + n.interned <= 0) continue;
                out.push_back(n.name + (n.fallen ? ", beaten" : "") + ": " + thousands(n.dead) + " soldiers killed or wounded, " + thousands(n.prisoners) + " taken prisoner.");
            }
            out.push_back("Civilians are not counted here. The pages before this one tell of them.");
        }
        out.push_back("#What the factories made");
        out.push_back(thousands(made[0] / 1000) + " million tonnes of steel, " + thousands(made[1]) + ",000 tonnes of ammunition, " + thousands(made[2]) + " tanks and assault guns, " + thousands(made[3]) + " aircraft.");
        return out;
    }

    // The whole report of a month, in two columns, as large as it fits. One can turn back to every month there was, and on to
    // what was done in all, which is known here from the beginning.
    void words(ui::Paint& p, Rect a, Rect b, float y) {
        const float s = p.s, top = y;
        const auto& ms = eco().months();
        const int last = int(ms.size()) - 1, page = std::clamp(back_, -1, std::max(0, last));
        std::vector<std::string> lines;
        if (page < 0) {
            lines.push_back("What " + the(names().land) + (names().german ? " and its helpers did in the war, in all" : " did in these years"));
            int end = 0;
            for (auto& f : book().data->facts) end = std::max(end, f.month);
            if (names().german) { for (auto* f : record(*book().data, end)) lines.push_back(f->text + cited(*book().data, *f)); }        // its last month sums up the war
            else for (const bool others : {false, true}) for (auto& l : reckoning(eco(), others)) lines.push_back(l);
        } else lines = eco().report(ms.empty() ? eco().now() : ms[size_t(last - page)]);
        // Written as large as it fits. A month too long for one page at a size that can be read has two leaves: the record, and the figures.
        const auto record = std::find_if(lines.begin(), lines.end(), [](auto& l) { return l.rfind("From the record of", 0) == 0; });
        auto fits = [&](float least, bool write) { return columns(p, lines, {a, {b.x0, std::min(top, b.y0 + 12 * s), b.x1, b.y1}}, top, 40, least, write); };
        const bool leaves = page >= 0 && record != lines.end() && !fits(10, false);
        if (leaves) { if (figures_) lines.erase(record, lines.end()); else lines.erase(lines.begin(), record); }
        fits(8, true);
        const float by = a.y1 - 30 * s;
        button(p, {a.x0, by, a.x0 + 84 * s, by + 32 * s}, "Earlier", page < last, kInk, [this, page](float) { back_ = page + 1; });
        button(p, {a.x0 + 92 * s, by, a.x0 + 166 * s, by + 32 * s}, "Later", page > 0, kInk, [this, page](float) { back_ = page - 1; });
        button(p, {a.x0 + 174 * s, by, a.x0 + 298 * s, by + 32 * s}, figures_ ? "The record" : "The figures", leaves, kInk, [this](float) { figures_ = !figures_; });
        button(p, {a.x0 + 306 * s, by, a.x1, by + 32 * s}, page < 0 ? "The months" : eco().peace() ? "All the years" : "The whole war", true, kInk, [this, page](float) { back_ = page < 0 ? 0 : -1; });
    }

    void shares(ui::Paint& p, Rect r, Rect beside) {
        const float s = p.s;
        float x = r.x0, y = r.y0 + 10 * s;
        int row = 0;
        for (size_t i = 0; i < tabs_.size(); ++i) {             // index tabs, two rows
            const float w = p.t.width(tabs_[i].name, {14 * s, 0, 0, 0, Text::Typewriter}) + (eco().trades() ? 9 : 14) * s;
            if (hidden(i)) continue;
            if (row++ == 7) x = r.x0, y += 27 * s;
            Rect t{x, y - 15 * s, x + w, y + 7 * s};
            const bool here = i == tab_, over = t.has(mx_, my_);
            if (here || over) p.t.box(t.x0, t.y0, t.x1, t.y1, alpha(kInk, here ? 0.85f : 0.12f));
            p.type(x + 7 * s, y, tabs_[i].name, 14, here ? ui::kPaper : kInk);
            hots_.push_back({t, [this, i](float) { tab_ = i; }, ""});
            x += w + (eco().trades() ? 1 : 3) * s;
        }
        y += 28 * s;
        if (hidden(tab_)) tab_ = 0;
        const Tab& tab = tabs_[tab_];
        if (tab.groups.empty()) { words(p, r, beside, y - 10 * s); return; }
        for (auto& q : p.wrap(eco().peace() && !book().data->plan.empty() && std::string_view(tab.name) == "Divisions" ? "Raising begins on the first of the month. What the plan lists by name is below; what is ordered here comes on top of it." : tab.note, 12.5f, r.x1 - r.x0)) p.type(r.x0, y, q, 12.5f, kFaint), y += 15.5f * s;
        y += 10 * s;
        if (tab.groups[0].dials.empty()) { std::string_view(tab.name) == "Allotment" ? allotment(p, r, y) : divisions(p, r, y - 8 * s), planButtons(p, r); return; }
        size_t rows = 0;
        for (auto& g : tab.groups) { rows += 2; for (auto& d : g.dials) rows += available(d.key); }
        const float step = std::min(33.0f, float(r.y1 - 60 * s - y) / s / float(std::max<size_t>(1, rows))) * s;
        const auto drafted = list(draft_, *book().data), signedNow = list(eco().policy, *book().data);
        auto look = [](auto& l, const std::string& k) { for (auto& q : l) if (q.first == k) return double(q.second); return 0.0; };
        for (auto& g : tab.groups) {
            double all = 0, before = 0;
            if (std::none_of(g.dials.begin(), g.dials.end(), [&](auto& d) { return available(d.key); })) continue;
            for (auto& d : g.dials) all += look(drafted, d.key), before += look(signedNow, d.key);
            y += step * 0.8f;
            p.type(r.x0, y, g.title, 16);
            y += 4 * s;
            for (auto& d : g.dials) {
                if (!available(d.key)) continue;
                y += step;
                const double low = double(floorOf(d)), high = double(topOf(d)), v = look(drafted, d.key), w = look(signedNow, d.key);
                const double a = g.shares ? (all > 0 ? v / all : 0) : (v - low) / (high - low), b = g.shares ? (before > 0 ? w / before : 0) : (w - low) / (high - low);
                // Shares are drawn against 60 per cent: hardly one is larger, and the small ones can be read.
                const double full = g.shares ? 0.6 : 1;
                const Rect bar{r.x0 + 196 * s, y - 8 * s, r.x0 + 396 * s, y + 2 * s};
                const bool moved = std::fabs(a - b) > 0.002;
                p.sign(r.x0, y, d.label, std::min(14.0f, step / s * 0.62f + 4));
                p.gauge(bar, float(a / full), moved ? kBlue : alpha(kInk, 0.7f));
                const float was = bar.x0 + (bar.x1 - bar.x0) * float(std::clamp(b / full, 0.0, 1.0));
                if (moved) p.t.line(was, bar.y0 - 4 * s, was, bar.y1 + 4 * s, 2 * s, kInk);
                const float at = bar.x0 + (bar.x1 - bar.x0) * float(std::clamp(a / full, 0.0, 1.0));
                if (g.shares && d.key.rfind("floor.", 0) == 0) {            // where that branch stands today: the plan is only what it works towards
                    int i = int(&d - g.dials.data());
                    double floor = 0;
                    for (int k = 0; k < kShops; ++k) floor += double(eco().shopFloor(Shop(k)));
                    const double here = double(eco().shopFloor(Shop(i))) / std::max(1.0, floor);
                    p.sign(r.x1 - 46 * s, y, say("now %.0f", here * 100), 10.5f, kFaint, Right);
                }
                p.t.box(at - 2.5f * s, bar.y0 - 3 * s, at + 2.5f * s, bar.y1 + 3 * s, grip_ == d.key ? kRed : moved ? kBlue : kInk);
                std::string t = g.shares ? say(a < 0.0995 ? "%.1f %%" : "%.0f %%", a * 100) : low > 0 ? say("%.0f (%.0f)", v, dateOf(eco().today()).year - v) : d.most == 1 ? (v > 0 ? "yes" : "no") : std::string_view(d.unit) == "‰" ? say("%.0f %%", v / 10) : thousands(v);
                p.type(r.x1, y, t, 14, moved ? kBlue : kInk, Right);
                const Group* gp = &g;
                hots_.push_back({{bar.x0 - 6 * s, y - step * 0.5f, bar.x1 + 6 * s, y + step * 0.4f}, [this, gp, bar, full, key = d.key](float mx) { move(*gp, key, std::clamp(double((mx - bar.x0) / (bar.x1 - bar.x0)), 0.0, 1.0) * full); }, d.key});
            }
            y += step * 0.2f;
        }
        planButtons(p, r);
    }

    void planButtons(ui::Paint& p, Rect r) {
        const float s = p.s, by = r.y1 - 30 * s;
        const bool can = changed();
        button(p, {r.x0, by, r.x0 + 150 * s, by + 32 * s}, "Sign the plan", can, kRed, [this](float) { sign(); });
        button(p, {r.x0 + 162 * s, by, r.x0 + 290 * s, by + 32 * s}, "Discard", can, kInk, [this](float) { draft_ = eco().policy, stale_ = true; });
        button(p, {r.x0 + 302 * s, by, r.x1, by + 32 * s}, "As history had it", !following(), kInk, [this](float) { followAgain(); });
    }

    // The divisions by kind: what there is, what is ordered, what one of them takes. Below, those that need a rest.
    void step(ui::Paint& p, float x, float y, const std::string& key, int64_t v, int64_t most) {
        const float s = p.s;
        const bool moved = v != get(eco().policy, key);
        for (int way : {-1, 1}) {
            const Rect b{x + (way < 0 ? 0 : 42) * s, y - 11 * s, x + (way < 0 ? 16 : 58) * s, y + 5 * s};
            const bool can = way < 0 ? v > 0 : v < most;
            p.type((b.x0 + b.x1) / 2, y + 1 * s, way < 0 ? "-" : "+", 15, alpha(b.has(mx_, my_) && can ? kRed : kInk, can ? 1 : 0.3f), Centre);
            if (can) hots_.push_back({b, [this, key, to = v + way](float) { set(draft_, *book().data, key, to), stale_ = true; }, ""});
        }
        p.type(x + 29 * s, y, std::to_string(v), 14, moved ? kBlue : v ? kInk : kFaint, Centre);
    }
    void divisions(ui::Paint& p, Rect r, float y) {
        const Data& d = *book().data;
        const float s = p.s, c1 = r.x0 + 236 * s, c2 = r.x0 + 296 * s, c3 = r.x0 + 312 * s, c4 = r.x0 + 384 * s;
        p.sign(c1, y, "in the field", 11, kFaint, Right), p.sign(c2, y, "at home", 11, kFaint, Right), p.sign(c3 + 29 * s, y, "raise", 11, kFaint, Centre), p.sign(c4 + 29 * s, y, "give up", 11, kFaint, Centre);
        for (size_t i = 0; i < d.types.size(); ++i) {
            const Type& t = d.types[i];
            if (!t.division || (eco().peace() && (t.id == "garrison" || t.id == "static" || t.id == "panzer41"))) continue;
            int field = 0, home = 0;
            for (auto& f : eco().formations()) if (f.type == int(i)) field += f.stage == Formation::Field, home += f.stage == Formation::Forming || f.stage == Formation::Refit;
            y += 19 * s;
            const Rect row{r.x0, y - 14 * s, c2, y + 5 * s};
            if (row.has(mx_, my_)) kind_ = int(i);
            if (kind_ == int(i)) p.t.box(row.x0 - 4 * s, row.y0, r.x1, row.y1, alpha(kInk, 0.07f));
            p.sign(r.x0, y, t.name, 13.5f);
            p.type(c1, y, field ? std::to_string(field) : "-", 14, field ? kInk : kFaint, Right), p.type(c2, y, home ? std::to_string(home) : "-", 14, home ? kInk : kFaint, Right);
            if (t.id == "garrison" && d.names.german) continue;       // his security divisions; elsewhere the word means garrisons
            step(p, c3, y, "raise." + t.id, get(draft_, "raise." + t.id), 20);
            step(p, c4, y, "disband." + t.id, get(draft_, "disband." + t.id), field);
        }
        for (auto& t : d.types) if (t.becomes >= 0 && eco().divisions(int(&t - d.types.data())) > 0) {
            y += 19 * s;
            p.sign(r.x0, y, t.name + " into " + d.types[size_t(t.becomes)].name, 13.5f);
            step(p, c3, y, "convert." + t.id, get(draft_, "convert." + t.id), eco().divisions(int(&t - d.types.data())));
        }
        // What one of them takes, from the companies it is built of, and how many the depots would fit out today.
        const Pattern& w = d.patterns[size_t(d.pattern(kind_, eco().today()))];
        std::map<int, int64_t> have;
        for (size_t i = 0; i < d.designs.size(); ++i) have[d.designs[i].kind] += eco().depot(int(i)) / 1000;
        static const std::pair<int, const char*> goods[] = {{Rifle, "rifles"}, {MachineGun, "machine guns"}, {Mortar, "mortars"}, {AntiTank, "anti-tank guns"}, {FieldGun, "field guns"}, {HeavyHowitzer, "heavy howitzers"}, {LightTank, "light tanks"}, {MediumTank, "medium tanks"}, {SupportTank, "support tanks"}, {Carrier, "armoured cars"}, {Truck, "lorries"}};
        std::string takes, least;
        int64_t fit = 99;
        for (auto& [k, name] : goods) if (w.need[k]) {
            takes += ", " + thousands(double(w.need[k])) + " " + name;
            if (const int64_t n = have[k] / w.need[k]; n < fit) fit = n, least = name;
        }
        y += 30 * s;
        p.type(r.x0, y, d.types[size_t(kind_)].name, 16);
        std::string text = (w.name.empty() ? "Establishment" : "Built after the " + w.name) + ": " + thousands(w.men) + " men, " + (w.horses ? thousands(w.horses) + " horses" : "no horses") + takes + ". " + std::to_string(d.types[size_t(kind_)].weeks) + " weeks of training. The depots could equip "
            + (fit > 0 ? std::to_string(fit) : std::string("none")) + " today" + (least.empty() ? "." : fit < 99 ? "; " + least + " would run out first." : ".");
        for (auto& l : p.wrap(text, 11.5f, r.x1 - r.x0)) p.type(r.x0, y += 14.5f * s, l, 11.5f);
        y += 26 * s;
        auto choice = [&](const char* key, const char* name, int64_t on) {
            const bool is = get(draft_, key) > 0;
            const float w1 = p.t.width(name, {13 * s, 0, 0, 0, Text::Typewriter}) + 14 * s;
            if (is) p.t.box(choices_, y - 13 * s, choices_ + w1, y + 9 * s, alpha(kRed, 0.18f));
            button(p, {choices_, y - 13 * s, choices_ + w1, y + 9 * s}, name, true, is ? kRed : kInk, [this, key = std::string(key), to = is ? int64_t(0) : on](float) { set(draft_, *book().data, key, to), stale_ = true; });
            choices_ += w1 + 6 * s;
        };
        choices_ = r.x0;
        choice("olds", "Old ones first", 800), choice("cadre", "Cadres from old", 1), choice("half", "Half trained", 1);
        y += 24 * s;
        const char* hint = get(draft_, "olds") ? "New divisions get only what the field army can do without." : get(draft_, "cadre") ? "A tenth of a new division comes from old ones: it is ready a quarter sooner, and they lose their best men." : get(draft_, "half") ? "They leave after half their training, with half their weapons." : "New divisions and old ones share what the depots hold.";
        for (auto& l : p.wrap(hint, 11.5f, r.x1 - r.x0)) p.type(r.x0, y, l, 11.5f, kFaint), y += 14 * s;
        if (eco().peace()) { if (!book().data->plan.empty()) ahead36(p, r, y); return; }
        if (!war_) return;
        // Divisions that are worn, the worst first. Resting is an order to the troops, not a part of the plan: it goes out at once.
        std::vector<std::pair<int, int>> worn;
        for (size_t i = 0; i < war_->units.size(); ++i) {
            auto& u = war_->units[i];
            if (u.nation != mine().nation || u.formation < 0 || u.gone_()) continue;
            if (war_->resting(int(i))) { worn.push_back({-1, int(i)}); continue; }
            auto& t = war_->types[size_t(u.type)];
            const int left = std::min({u.men * 100 / std::max(1, u.start), t.tanks ? (u.tanks + u.broken) * 100 / t.tanks : 100, t.guns ? u.guns * 100 / t.guns : 100});
            if (left < 80) worn.push_back({left, int(i)});
        }
        std::sort(worn.begin(), worn.end());
        y += 14 * s;
        p.type(r.x0, y, "Worn out or resting", 16), p.sign(r.x1, y, "men, tanks, guns: %", 11, kFaint, Right);
        if (worn.empty()) p.sign(r.x0, y + 20 * s, "No division has lost a fifth of what it needs.", 12.5f, kFaint);
        for (auto& [left, i] : worn) {
            if ((y += 22 * s) > r.y1 - 44 * s) break;
            auto& u = war_->units[size_t(i)];
            auto& t = war_->types[size_t(u.type)];
            p.sign(r.x0, y, u.name, 13);
            if (left < 0) { p.sign(r.x1, y, say("back in %d days", std::max(1, (u.ready - war_->hour) / 24)), 12.5f, kBlue, Right); continue; }
            p.type(r.x0 + 282 * s, y, std::to_string(u.men * 100 / std::max(1, u.start)) + ", " + (t.tanks ? std::to_string((u.tanks + u.broken) * 100 / t.tanks) : "-") + ", " + (t.guns ? std::to_string(u.guns * 100 / t.guns) : "-"), 13, kInk, Right);
            const campaign::Reply a = war_->considerRest(i);
            if (a) button(p, {r.x1 - 150 * s, y - 13 * s, r.x1, y + 6 * s}, say("Rest %d weeks", (a.march + 84) / 168), true, kInk, [this, i = i](float) { war_->rest(i), stale_ = true; });
            else p.sign(r.x1, y, campaign::words(a.answer), 12, kFaint, Right);
        }
    }

    // The plan of the army before the war: how much of it he wants, and the divisions it begins next with what they wait for.
    void ahead36(ui::Paint& p, Rect r, float y) {
        const Data& d = *book().data;
        const float s = p.s;
        y += 8 * s;
        p.type(r.x0, y, "The army's plan", 16);
        y += 20 * s;
        p.sign(r.x0, y, "New divisions in a year, at most", 13), step(p, r.x1 - 60 * s, y, "plan.most", std::min<int64_t>(get(draft_, "plan.most"), 99), 99);
        y += 19 * s;
        p.sign(r.x0, y, "Months sooner than planned", 13), step(p, r.x1 - 60 * s, y, "plan.ahead", get(draft_, "plan.ahead"), 24);
        y += 12 * s;
        auto when = [&](int day) { const Date t = dateOf(day); return std::string(kMonths[t.month - 1]) + " " + std::to_string(t.year); };
        std::vector<std::pair<int, int>> next;
        std::map<std::string, int> waits;
        for (size_t i = 0; i < d.plan.size(); ++i) if (eco().begun(int(i)) < 0 && !d.types[size_t(d.plan[i].type)].wave) {
            const int day = eco().due(int(i), false);
            if (day >= 0) { next.push_back({day, int(i)}); continue; }
            for (int c : d.plan[i].causes) if (eco().known(c) < 0) { ++waits[d.causes[size_t(c)].word]; break; }
        }
        std::sort(next.begin(), next.end());
        static const std::map<std::string, const char*> words = {{"augustprogramme", "the great programme, not decided"}, {"held:rhineland", "the Rhineland is closed to troops"}};
        if (next.empty()) p.sign(r.x0, y += 16 * s, "Nothing more is due.", 12.5f, kFaint);
        for (auto& [day, i] : next) {
            if ((y += 16 * s) > r.y1 - 62 * s) break;
            const Planned& q = d.plan[size_t(i)];
            p.sign(r.x0, y, q.name + (q.turns ? " gets lorries" : ""), 12.5f), p.sign(r.x1, y, day <= eco().today() ? "next month" : when(day), 12.5f, kFaint, Right);
        }
        for (auto& [word, n] : waits) if (const auto w = words.find(word); w != words.end() && (y += 16 * s) < r.y1 - 46 * s) p.sign(r.x0, y, std::to_string(n) + " more wait: " + w->second, 12.5f, kRed);
    }

    // The steel conference on one page: what each office asks, what the plan on the table gives it, and what it then cannot do.
    void allotment(ui::Paint& p, Rect r, float y) {
        const float s = p.s;
        const Conference c = conference(eco(), draft_), was = conference(eco(), eco().policy);
        int64_t asked = 0;
        for (auto& o : c.office) asked += o.asks;
        auto kt = [](int64_t kg) { return thousands(double(kg) / 1e6); };
        p.type(r.x0, y += 12 * s, "Requested " + kt(asked) + ", available " + kt(c.steel), 16);
        if (!eco().rationed()) p.type(r.x0, y += 15 * s, "Not rationed yet: half of it goes to whoever orders it.", 11.5f, kRed);
        p.sign(r.x1, y, "1,000 t of steel a month", 12, kFaint, Right);
        y += 22 * s;
        const Rect bar{r.x0 + 92 * s, 0, r.x0 + 330 * s, 0};
        p.sign(bar.x1 + 72 * s, y, "gets", 12, kFaint, Right), p.sign(r.x1, y, "asks", 12, kFaint, Right);
        // All bars on one scale, so that they can be compared: the largest wish fills it.
        int64_t most = 1;
        for (auto& o : c.office) most = std::max({most, o.asks, o.gets});
        for (int o = 0; o < kOffices; ++o) {
            const auto& q = c.office[o];
            y += 25 * s;
            const bool moved = std::llabs(q.gets - was.office[o].gets) * 200 > c.steel;
            auto at = [&](int64_t kg) { return bar.x0 + (bar.x1 - bar.x0) * float(std::clamp(double(kg) / double(most), 0.0, 1.0)); };
            const std::string key = std::string("allot.") + kOfficeName[o];
            p.sign(r.x0, y, kOfficeName[o], 14);
            p.gauge({bar.x0, y - 8 * s, bar.x1, y + 2 * s}, float(double(q.gets) / double(most)), moved ? kBlue : alpha(kInk, 0.7f));
            p.t.line(at(q.asks), y - 12 * s, at(q.asks), y + 6 * s, 2 * s, kRed);           // what it asks
            if (moved) p.t.line(at(was.office[o].gets), y - 12 * s, at(was.office[o].gets), y + 6 * s, 2 * s, kInk);
            p.t.box(at(q.gets) - 2.5f * s, y - 11 * s, at(q.gets) + 2.5f * s, y + 5 * s, grip_ == key ? kRed : moved ? kBlue : kInk);
            p.type(bar.x1 + 72 * s, y, kt(q.gets), 14, moved ? kBlue : kInk, Right), p.type(r.x1, y, kt(q.asks), 14, kFaint, Right);
            hots_.push_back({{bar.x0 - 6 * s, y - 14 * s, bar.x1 + 6 * s, y + 8 * s}, [this, bar, most, o](float mx) { grant(o, int64_t(std::clamp(double((mx - bar.x0) / (bar.x1 - bar.x0)), 0.0, 1.0) * double(most))); }, key});
            // Two lines are always kept free: a dial must not slip from under the hand that moves it.
            float under = y + 3 * s;
            for (auto& l : p.wrap(q.without + (q.owed * 5 > q.gets ? " Owed from before: " + kt(q.owed) + "." : ""), 11.5f, r.x1 - bar.x0)) p.type(bar.x0, under += 14 * s, l, 11.5f, kFaint);
            y += 28 * s;
        }
        p.type(r.x0, y += 34 * s, "Urgent programme", 16);
        for (auto& l : p.wrap("One programme can be declared urgent. It is served first and its factory space grows faster; all others slip. A second one halves the effect of both.", 11.5f, r.x1 - r.x0)) p.type(r.x0, y += 15 * s, l, 11.5f, kFaint);
        y += 12 * s;
        float x = r.x0;
        for (int i = 0; i < kProgrammes; ++i) {
            const float w = p.t.width(boats(kProgrammeName[i]), {14 * s, 0, 0, 0, Text::Typewriter}) + 16 * s;
            const Rect b{x, y, x + w, y + 26 * s};
            const bool on = draft_.urgent >> i & 1;
            if (on) p.t.box(b.x0, b.y0, b.x1, b.y1, alpha(kRed, 0.18f));
            button(p, b, boats(kProgrammeName[i]), true, on ? kRed : kInk, [this, i](float) { draft_.urgent ^= 1 << i, stale_ = true; });
            x += w + 6 * s;
        }
    }
    // One office gets this much; the others share the rest as they did.
    void grant(int office, int64_t kg) {
        const Conference c = conference(eco(), held_);
        kg = std::min(kg, c.steel / 10 * 9);
        int64_t rest = 0, give[kOffices];
        for (int o = 0; o < kOffices; ++o) if (o != office) rest += c.office[o].gets;
        for (int o = 0; o < kOffices; ++o) give[o] = o == office ? kg : int64_t(double(c.office[o].gets) * double(c.steel - kg) / double(std::max<int64_t>(1, rest)));
        draft_ = allot(eco(), held_, give);
    }

    void ahead(ui::Paint& p, Rect r, bool covered) {
        const float s = p.s, c0 = r.x0 + 236 * s, c1 = r.x0 + 332 * s, c2 = r.x1;
        float y = r.y0 + 12 * s;
        const bool other = changed();
        if (covered) { buttons(p, r); return; }
        p.type(r.x0, y, "What it would do", 17);
        y += 20 * s;
        for (auto& q : p.wrap(!grip_.empty() ? "..." : other && eco().peace() ? "The draft compared with the plan now signed, if peace lasts." : eco().peace() ? "The plan now signed, if peace lasts. Move a dial to see what changes." : other ? "The draft compared with the plan now signed, if the fronts keep asking for what they ask for today." : "The plan now signed, if the fronts keep asking for what they ask for today. Move a dial to see what changes.", 12.5f, r.x1 - r.x0)) p.type(r.x0, y, q, 12.5f, kFaint), y += 15.5f * s;
        y = r.y0 + 82 * s;
        p.sign(c0, y, eco().months().empty() ? "now" : "last month", 12, kFaint, Right), p.sign(c1, y, "in 6 months", 12, kFaint, Right), p.sign(c2, y, "in 12 months", 12, kFaint, Right);
        y += 6 * s;
        for (int i = 0; i < kCount; ++i) {
            if (!names().german && std::string_view(kLines[i].series) == "people.foreign") continue;
            y += (other ? 34 : 27) * s;
            p.sign(r.x0, y, boats(kLines[i].name), 13.5f);
            p.type(c0, y, i < kFlows && eco().months().empty() ? "-" : figure(kLines[i], now_[i]), 14, kInk, Right);
            for (int h = 0; h < 2; ++h) {
                const double a = plan_[h][i], b = change_[h][i], d = b - a;
                p.type(h ? c2 : c1, y, figure(kLines[i], b), 14, kInk, Right);
                const double shown = std::fabs(d) / std::max(1e-9, std::fabs(a));
                if (other && shown > 0.004) p.type(h ? c2 : c1, y + 14 * s, (d > 0 ? "+" : "-") + figure(kLines[i], std::fabs(d)), 12, d > 0 ? kBlue : kRed, Right);
            }
            p.t.line(r.x0, y + (other ? 18 : 7) * s, r.x1, y + (other ? 18 : 7) * s, std::max(1.0f, 0.6f * s), alpha(kRule, 0.6f));
        }
        y = r.y1 - 66 * s;
        p.sign(r.x0, y, eco().peace() ? "Seasons and the markets of the world as history had them," : names().german ? "Losses as today. Seasons, trade and the forced workers as history" : "Losses as today. Seasons and markets as history had them, and the", 12, kFaint);
        p.sign(r.x0, y + 14 * s, eco().peace() ? "whatever others decide." : names().german ? "had them, people not yet deported among them." : "sea as it is.", 12, kFaint);
        buttons(p, r);
    }
    void buttons(ui::Paint& p, Rect r) {
        const float s = p.s;
        if (!war_) button(p, {r.x1 - 160 * s, r.y1 - 30 * s, r.x1, r.y1 + 2 * s}, "Next month", true, kInk, [this](float) { const int m = monthOf(own_.today()); while (monthOf(own_.today()) == m) step(); keepUp(); });
        button(p, {r.x0, r.y1 - 30 * s, r.x0 + 110 * s, r.y1 + 2 * s}, "Close", true, kInk, [this](float) { open_ = false; });
    }
};
}  // namespace

namespace app {
std::unique_ptr<Layer> makeEconomy() { return std::make_unique<EconomyLayer>(); }
}
