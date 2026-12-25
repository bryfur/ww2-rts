// The player's table: the map with orders and plans drawn on it, and the papers around it.
#pragma once
#include "campaign/aims.hpp"
#include "blueprint.hpp"
#include "paint.hpp"
#include "words.hpp"
#include "account.hpp"
#include "stroke.hpp"
#include "slips.hpp"
#include "foresee.hpp"
#include "quiet.hpp"
#include "campaign/battlefield.hpp"
#include "campaign/campaign.hpp"
#include "campaign/chancellery.hpp"
#include "campaign/design.hpp"
#include "campaign/diplomacy.hpp"
#include "navy/layer/sea.hpp"
#include "nation/build.hpp"
#include "render/photos.hpp"
#include <array>
#include <unordered_map>
#include <functional>
#include <map>
#include <set>

namespace ui {
std::string odds(int percent);                                  // of our strength against his, in words
std::string hours(int h);
Spot midway(Spot a, Spot b, int seed);                          // of an arrow that is bent a little
// data/countries/<ID> of a country, for what it says of itself; WW2_COUNTRIES names another folder than data/countries.
std::string countries();
std::string idOf(const campaign::Campaign&, uint8_t nation);          // "FR"; empty if it has no government here
std::string english(std::string text);                         // "Warsaw falls", where the map has Warszawa
std::string pictureFolder();                                   // data/pictures
std::string office(const app::Game&, const char* key, const char* other);          // who writes to him: "Quai d'Orsay"; `other` if his country has no such word
void menuShade(Paint& p, float veil, float strong);             // title.cpp: the land behind the words of a menu
std::string the(const std::string& name);                       // "the Netherlands"
std::string people(const std::string& nation);                 // "German", "French": whose army it is
std::string thousands(int64_t n);                               // 12,345
std::string cut(Paint& p, std::string t, float size, float room);           // no longer than that, with three dots where there was more
std::string fitting(Paint& p, std::string t, float size, float room);       // an order on one line: shorter words first, then no more of them

// hud.cpp: small signs drawn with the pen, and the height of the row of buttons at the top, in units of layout
enum class Sign { Flag, Aircraft, Anchor, Works, Flask, Aim, Ways, Troops, Page, Moon, Bars, Europe, Lorry, Lands, Arrow, Papers, Spade, Stones, Eye, Cloud, Recruit, Barrel, Swap, Hall, Sun };
void glyph(Paint&, float x, float y, Sign what, uint32_t ink, uint32_t ground);
constexpr float kSaved = 60;                                    // a saved war on the page that opens them
constexpr float kHud = 54;
constexpr float kClock = 446;                                   // width of the paper with the clock

class Ui : public app::Layer {
public:
    void init(app::View&, app::Game&) override;
    bool event(const SDL_Event&, app::View&, app::Game&) override;
    void update(app::View&, app::Game&) override;
    void under(app::View&, app::Game&) override;
    void overlay(app::View&, app::Game&) override;
    void take(app::Game&, const app::Opening&) override;
    void save(app::Game&, savefile::File&) override;

private:
    // ui.cpp: input and state
    enum class Tool { None, Move, Attack, PlanAttack, PlanHold, PlanReserve, Shells, Smoke, Rail, WarAttack, WarLine, WarFront, Air, Raid, SendIn, GunsOn, SmokeOn, DiveOn, Stretch, Sea };      // Stretch: a place of our front for an ally's army, could.cpp
    enum Grip { NoGrip, Objective, Start, Width, Watch, Fire, Via, LineStart, LineEnd, LineBend, ArrowEnd };
    struct Hot { Rect r; std::function<void()> click; std::function<void(int)> wheel; std::string name = {}; int hq = -1; };     // hq: whose line on the paper of the armies. Live places on the papers, made as they are drawn
    void reset(app::View&, app::Game&);
    bool down(float x, float y, int button, app::View&, app::Game&);
    bool up(float x, float y, int button, int clicks, app::View&, app::Game&);
    bool key(int scancode, int key, app::View&, app::Game&);
    const Hot* hot(float x, float y) const;
    std::vector<int> unitsAt(app::View&, const app::Game&, float x, float y) const;        // one, or all that share a counter
    static bool marked(const app::Game&, int company);        // shown by a counter now
    Spot where(const app::Game&, int company) const;           // now, between two ticks
    bool visible(const app::Game&, const sim::Company&) const;
    // A side of a battle is not a country: whoever fights Poland stands on Germany's side there, the Red Army too. Selected,
    // ordered and written about as ours are only those of the player's own country.
    static bool own(const app::Game&, int company);
    static bool ownBattalion(const app::Game&, int battalion);
    static bool ownStaff(const app::Game&, int headquarters);
    static bool ownFight(const app::Game&, const app::Game::Fight&);
    std::vector<int> able(const app::Game&) const;             // of those selected, the ones that can take an order
    void command(app::Game&, sim::Order, Spot);
    void halt(app::Game&);
    void fallBack(app::Game&);
    void release(app::Game&);
    void select(app::Game&, std::vector<int> who, bool add);
    void selectBattalion(app::Game&, int battalion, bool add);
    struct Sighted { int tick; Spot at; std::map<std::string, int> kinds; std::string text; };
    std::vector<Sighted> sighted_;                              // whom one has made out in the last minutes, as the diary has it
    static std::string rollOf(const std::map<std::string, int>& kinds);
    void typed();                                              // the typewriter, now and then
    double typedAt_ = -10;
    void note(int tick, std::string text, int mark, Spot at);
    // What may hold the clock: nothing, slower, stop.
    enum Happening { AttackBegins, ObjectiveTaken, ThrownBack, CompanyBreaks, EnemySeen, NothingToDo, kHappenings };
    void happens(app::Game&, Happening, const std::string& text, Spot at, int battalion = -1);
    void publish(app::View&, app::Game&);                       // names of places on the screen, for tests
    void watch(app::Game&);
    void speed(app::Game&, int step);
    void lock_(app::Game&);
    static std::string paceWords(double times);

    // Plans. A draft is the player's pencil copy; nothing changes until it is approved.
    struct Line : sim::Task { bool cued = false; sim::Cue cue{}; };                 // at a time, or once something has happened; then `end` is minutes
    using Plan = std::vector<Line>;                             // lines with a time first
    int openBattalion(const app::Game&) const;                 // the one whose companies are selected, all of them
    Plan plan(const app::Game&, int battalion) const;   // the draft, else what is on its way, else the plan
    Plan& draft(const app::Game&, int battalion);
    bool locked(const app::Game&, int battalion, int task) const;       // over, or too far gone to change
    void setCue(app::Game&, int kind);                         // -1: at a time
    void shiftTime(app::Game&, bool end, int minutes);
    void sortPlan(const app::Game&, int battalion);
    void addTask(app::Game&, sim::Mission, Spot from, Spot to);
    bool removeTask(app::Game&);
    bool approve(app::Game&);
    int earliest(const app::Game&, int battalion) const;       // when new orders can be there
    Grip gripAt(app::View&, const app::Game&, float x, float y, int& task) const;
    void drag(app::Game&, Spot);

    // The guns' fire plan, on the slip of any artillery battalion.
    bool artillery(const app::Game&) const;                    // that is what is selected
    std::vector<sim::FireTask> guns(const app::Game&) const;    // ours, to come or going on, in order of time
    void setGuns(app::Game&, std::vector<sim::FireTask>, int chosen);
    void addFire(app::Game&, Spot, bool smoke);
    void shiftFire(app::Game&, bool end, int minutes);

    // war.cpp: the war above the battles. The same table, other papers.
    struct News { int hour; std::string text; int mark, weight; bool placed; Spot at; bool small = false; int country = 0; bool others = false, day = false; int afar = 0, town = -1; };       // weight: 1 for those near, 2 for the theatre, 3 for all Europe; small: a skirmish at sea or in the air, for whoever looks closely. afar: of the powers beyond the chart, for whoever looks from high above; 2: how a war there stands, a line a month for everybody
    struct Morning { int hour; std::vector<campaign::Nation> nations; std::vector<int32_t> frozen; };                        // the books as they stood
    enum WarHappening { WarDeclared, TownTaken, TownLost, FormationLost, EnemyLost, OrderDone, StaffAsks, MorningReport, kWarHappenings };
    void warBegin(app::Game&);
    void warUpdate(app::Game&);
    void hear(app::Game&, const campaign::Event&);
    void warHappens(app::Game&, WarHappening, const std::string& text, Spot at, const std::string& why = {});
    bool warDown(float x, float y, int button, app::View&, app::Game&);
    bool warUp(float x, float y, int button, int clicks, app::View&, app::Game&);
    bool letGo(app::Game&);
    bool warKey(int code, int key, app::View&, app::Game&);
    int counterAt(const app::Game&, float x, float y) const;   // index into Game::counters, or -1
    bool commanded(const app::Game&, int key) const;           // ours, and still there
    std::string near(const app::Game&, double x, double y) const;               // "Radom", "30 km W of Radom"
    std::string doing(const app::Game&, const campaign::Unit&) const;
    std::string doing(const app::Game&, int hq) const;
    std::vector<int> under(const app::Game&, int hq) const;    // its divisions, at any depth
    Spot middle(const app::Game&, const std::vector<int>& units) const;
    void warOverlay(Paint&, app::Game&);
    void armySheet(Paint&, app::Game&);
    void warDiary(Paint&, app::Game&);
    void lossesPage(Paint&, app::Game&);
    void fightsPage(Paint&, app::Game&);
    void warEventsPage(Paint&, app::Game&);
    void formationSheet(Paint&, app::Game&);
    void morningSheet(Paint&, app::Game&);
    void endSheet(Paint&, app::Game&);
    // moments.cpp: the front page of a newspaper for the great events, and the photographs
    struct Story { std::string key; std::vector<int> who, more; int whom = 0; int hour = 0, rank = 0, town = -1, shows = 0; std::string townName, picture, caption, head, brief, means, go; std::vector<std::string> text, also; std::map<std::string, std::string> known;
        std::set<std::string> facts; Spot at{}; double far = 0; bool many = false, open = false, drawn = false, ran = false, review = false; int lab = -1; };       // whom: a country, 0 nobody; more: others who are attacked in the same hour by the same; shows: whose troops the photograph may show; ran: the clock did, before it came
    bool great(app::Game&, const campaign::Event&, const std::string& why);        // it has gone on the front page
    static bool follows(const campaign::Campaign&, const campaign::Event&);
    bool tellStory(app::Game&, Story);
    void pictureFor(app::Game&, Story&, const std::string& wants, uint8_t shown);
    void storyPaths(app::Game&);
    void storyTry(app::Game&), storyHour(app::Game&), storyLay(app::Game&), storyClose(app::Game&, bool go), storySheet(Paint&, app::Game&), storyPage(Paint&, app::Game&, Story&);
    bool storyKey(app::Game&, int key);
    // review.cpp: the end of a campaign and of a war, one sheet for every country
    struct Review { struct Thought { int hour = 0, of = 0, thought = 0, were = 0, placed = 0, right = 0; }; std::vector<Thought> thoughts; std::string deceived; struct Price { int nation = 0; int64_t dead = 0, taken = 0, tanks = 0, planes = 0; bool ours = true; }; struct Turn { int hour; std::string text; int mark; }; struct Army { int hq = -1, divisions = 0, lost = 0, fought = 0; int64_t men = 0; std::string name, commander; };
        int foe = 0, from = -1, until = -1, end = 0; bool whole = true; std::string title, dates, what, picture; std::vector<std::string> story; std::vector<Price> prices; std::vector<std::pair<int64_t, int64_t>> daily; std::vector<Turn> turns; std::vector<Army> armies; std::vector<std::pair<std::string, std::string>> aims; } review_;
    std::string kept_;                                          // the picture of it he has saved
    void reviewOpen(app::Game&, int foe), reviewClose(app::Game&);
    void photograph(Paint&, Rect, const std::string& name, uint32_t ink, uint32_t paper, bool print = false);        // print: with a white border, lying by itself
    void pictured(Paint&, app::Game&, Rect, const std::string& key);           // a print of the photograph that the rows "picture" of this key in pages.tsv ask for; nothing if there is none
    void clipped(Paint&, app::Game&, Rect sheet, const std::string& id);       // a photograph half behind a paper of state, for those that have one
    std::map<std::string, std::string> clips_;                  // [paper]: which
    Photos photos_;
    std::vector<Story> stories_;                                // the first lies there, if it is open; the others wait
    std::vector<std::string> shownLately_;                      // photographs
    std::vector<std::pair<std::string, std::pair<int, int>>> told_;      // armies lost and shut in: what, hour, square
    double storyAt_ = 0;
    int unseen_ = 0, seenFrame_ = 0;                            // steps of the game since the interface was last drawn
    void warTag(Paint&, app::Game&);
    void division(Paint&, float x, float y, float h, int unit, const app::Game&, uint32_t c) const;          // its sign
    const campaign::Sighting* sighted(int unit) const { auto it = seen_.find(unit); return it == seen_.end() ? nullptr : &it->second; }       // all we know of a foreign division
    std::unordered_map<int, campaign::Sighting> seen_;
    int seenHour_ = -2;
    // command.cpp: orders to divisions, corps, armies and army groups; the same hands as a battalion's plan
    using Directive = campaign::Directive;
    using Campaign = campaign::Campaign;
    int openHq(const app::Game&) const;                        // the one headquarters of ours that is selected, or -1
    Directive directive(const app::Game&, int hq) const;       // the player's pencil copy, else his order, else what its staff is about
    Directive& pencil(const app::Game&, int hq);
    struct Base { Spot at{}; double wide = 0; int divisions = 0; };
    Base base(const app::Game&, int hq) const;                 // the middle of its troops, and how widely they stand
    Spot spot(const app::Game&, int cell) const;
    int square(const app::Game&, Spot) const;                  // land only, else -1
    void bounds(const app::Game&, int hq, Directive&, double width) const;      // boundaries that far apart; 0 takes them away
    double width(const app::Game&, const Directive&) const;
    void setStance(app::Game&, campaign::Stance);
    std::string sentence(const app::Game&, const Directive&) const;
    const std::vector<campaign::Hq::Option>& options(const app::Game&, int hq);
    bool sign(app::Game&);                                     // send the pencilled directive, or approve the option looked at
    Grip warGripAt(app::View&, const app::Game&, float x, float y);
    void warDrag(app::Game&, Spot);
    void sendDivisions(app::Game&, campaign::Mission, Spot, bool rail);
    void haltDivisions(app::Game&);
    // station.cpp: another garrison in peace, and how thin a front of peace is
    struct Lodge { bool open = false; std::vector<int> hand; std::map<std::string, int> others; int32_t to = -1, hour = -1; std::vector<int> units, stay; std::vector<int32_t> cells; int first = 0, last = 0, trains = 0, wagons = 0, walk = 0, barracks = 0, later = 0; std::string seen, why; } lodge_;
    bool lodge(app::Game&, Spot, bool again = false), signLodge(app::Game&);
    // landing.cpp: a landing on an enemy's shore, and divisions taken off by sea
    struct BeachWords { struct Row { std::string head, text; bool bad; }; std::string verdict, fails; int mood = 0; std::vector<Row> rows; size_t main = 0, day = 99; };       // mood: 1 good, 0 even, -1 bad; fails: what comes of it if it does not succeed; main: rows shown without "More"; day: which of them is the day
    struct Beach { bool open = false, more = false; std::vector<int> units; int cell = -1, day = -1, hour = -1; Campaign::Sketch s; } beach_;
    BeachWords beachWords(const app::Game&, const Campaign::Sketch&) const;
    bool landPoint(app::Game&, Spot at), landOpen(app::Game&, std::vector<int> units, int cell, bool away, int day = -1), landSign(app::Game&);
    void landClose(app::Game&), beachSheet(Paint&, app::Game&), landStatus(Paint&, app::Game&), drawLandings(Paint&, app::Game&);
    const campaign::Landing* landShown(const app::Game&) const;       // the one whose state lies in the place of the orders: its staff is in hand, and it is not ashore yet
    bool landAway(const app::Game&, const std::vector<int>& units);         // whether these are pressed or cut off, and could come down to the sea
    std::pair<int, std::vector<int>> awayFor_;                  // hour, units: for whom that was worked out last
    bool awayCan_ = false;
    std::vector<std::string> landState(const app::Game&, const campaign::Landing&) const;
    // bouts.cpp: the fights of the war as marks on the map: how each goes, and what came of it
    struct Bout { int key = -1, cell = -1, since = 0, lost = 0; std::map<int, std::pair<int, int>> men; bool attack = false; float us = 1, them = 1, us0 = 1, them0 = 1, lean = 0; double born = 0; Spot at{}; std::vector<int> ours, theirs; };       // men: of each of ours, when it came and when it was last there; us, them: what each has left until it gives way, 0..1; lean: from -1, they win, to 1
    struct BoutEnd { Spot at; double time; int hour, lost; bool won, attack; };
    std::vector<Bout> bouts_;
    std::vector<BoutEnd> ends_;                                 // of the last seven days
    int boutOver_ = -1, boutMany_ = 1, boutLost_ = 0;           // under the pointer
    void boutsHour(app::Game&), boutEnds(app::Game&, const Bout&, bool won), boutOver(app::Game&, const campaign::Event&), drawBouts(Paint&, app::Game&), boutGo(app::Game&, size_t);
    void boutTag(const app::Game&, std::string& a, std::string& b, uint32_t& ink) const;
    std::string weekSays(const app::Game&, float& lean) const;          // "5 fights won, 2 lost, 1,200 men"
    struct March { int hq = -1, goal = -1; std::string line, why, brief; bool stuck = false; };      // line: "8 km to go, 640 lost"; why: what holds it up, as its divisions report it
    March advance(const app::Game&, int hq) const;              // empty line: nothing of his is under way there
    mutable std::map<int, std::pair<int, int>> needs_;          // [army]: of this hour, so many divisions more it would take
    std::vector<March> marches(const app::Game&) const;         // of all his armies, those that are stuck first
    std::vector<March> marches_;                                // of this picture
    float marchRows(Paint&, app::Game&, float y);               // at the head of the diary; where it ends
    void dayDone(app::Game&, int hour);                         // the day that has gone by, in one line of the diary
    std::vector<uint8_t> groundWas_;                            // who held each square a day ago
    // The slips that stop the clock, slips.hpp: which lies on top, who may start it again, what Return signs. Whoever adds one: a name here, slips_.lay() where it comes,
    // slips_.shows() before it is drawn, slips_.close() when it is answered, and signs() before Return does anything.
    enum : int { kGarrison, kGroup, kQuestion, kNewDivisions, kLull, kRaid, kResearch, kLanding };
    Slips slips_;
    Slips::Table around(app::Game& g) { return {g.paused, papers_, g.formations, g.minutes(), tool_ != Tool::None || drawing_, modal()}; }
    void closeLodge(app::Game&);
    void lodgeSheet(Paint&, app::Game&), drawLodge(Paint&, app::Game&);
    const std::vector<std::string>& thinness(const app::Game&, const std::vector<int>& staffs, const Directive&);
    std::vector<std::string> thin_;
    std::vector<int64_t> thinFor_;
    void drawWar(Paint&, app::Game&);
    void drawDirective(Paint&, app::Game&, int hq, const Directive&, int weight, bool running);
    void drawDivisions(Paint&, app::Game&);
    void drawWarGrips(Paint&, app::Game&);
    void orderSheet(Paint&, app::Game&);
    const battlefield::Clash* fight(const app::Game&, int unit) const;     // the one it is in, or will be within hours
    std::vector<battlefield::Clash> clashes_;
    std::map<int, Directive> pencils_;
    // brush.cpp: orders painted for all armies in hand
    struct Share { int hq = -1; double from = 0, to = 0; Directive order; };        // of a stroke, and what it became for that army
    struct Painted { Stroke::Kind kind = Stroke::Goal; std::vector<Spot> line; std::vector<Share> parts; std::string say = {}, why = {}; int joins = -1; };      // say: for the pointer; why: what is wrong with it
    std::vector<Corps> inHand(const app::Game&) const;
    Field field(const app::Game&) const;
    Painted propose(const app::Game&, const std::vector<Spot>& raw, bool holds, double metresPerPixel) const;
    // front.cpp: Z, a front that is theirs from then on, wherever it moves
    Painted proposeFront(const app::Game&, const std::vector<Spot>& raw, double metresPerPixel) const;
    bool onFront(const app::Game&, const std::vector<Spot>& raw) const;
    Painted meaning(const app::Game&, const std::vector<Spot>& raw, double metresPerPixel) const;       // of the stroke with the tool in hand
    void catchUp(const app::Game&, int hq, Directive&);
    std::map<int, std::pair<int, Directive>> joins_;           // whose front an army in hand is to share, and as it was then
    const campaign::FrontView& frontOf(const app::Game&, int hq);
    void drawFront(Paint&, app::Game&, const Directive&, const campaign::FrontView*, float ink, bool pencil), drawFronts(Paint&, app::Game&), drawWorks(Paint&, app::Game&);
    struct DugIn { std::vector<Spot> line; int made = 0; std::string name; };     // a stretch of field works of ours, per cent
    std::vector<DugIn> dugIn_;
    struct Stronghold { Spot at; int made = 0; std::string name; bool marked = false; };          // works round a place that is not at a border: a harbour, a town, a pass behind one
    std::vector<Stronghold> strongholds_;
    int worksDay_ = -1;
    const campaign::Campaign* worksOf_ = nullptr;
    std::map<int, campaign::FrontView> fronts_;                 // as they were at that hour, for the picture
    int frontsAt_ = -1;
    int32_t frontsOf_ = -1;
    void remember();                                            // before a pencil mark is made or rubbed out
    bool undo();
    void paintBegin(app::View&, app::Game&, Spot), paintOn(app::View&, app::Game&, Spot), paintEnd(app::Game&);
    bool signHand(app::Game&), dropHand(const app::Game&);
    std::string stretch(const app::Game&, const Painted&) const;        // "Attack to the line from Lodz to Tarnow."
    const Painted* paintedFor(const app::Game&, int hq) const;
    void drawPainted(Paint&, app::Game&, const Painted&, bool live);
    void brushStrip(Paint&, app::Game&), handSheet(Paint&, app::Game&);
    // strike.cpp: how hard, when, Stop and Start, and the slip when it has stopped
    bool holdsFront(const app::Game&, int hq) const;            // or is about to: an attack leaves it manned
    std::vector<int> attackers(const app::Game&) const;         // of those in hand: with an attack, in pencil or signed
    struct StrikeWords { std::string verdict; int mood = 0; std::vector<std::string> heads, facts; std::vector<bool> red; int main = -1; int limit = 0, men = 0, go = 0, fronts = 0; bool told = false; };         // fronts: how many of them hold one; told: who goes is settled; verdict: the staff's opinion in one line, mood 1 good, 0 even, -1 bad; heads: what stands before each fact
    bool counts(const app::Game&, const std::vector<int>& hqs) const;
    std::string priceWords(const std::vector<int>& hqs, const app::Game&, const StrikeWords&) const;
    const StrikeWords& strikeWords(Paint&, const app::Game&, const std::vector<int>& hqs, float width);
    float strikeHeight(Paint&, const app::Game&, const std::vector<int>& hqs, float width);
    float strikeRows(Paint&, app::Game&, const std::vector<int>& hqs, float x, float r, float y);           // where it ends
    bool strikeButton(Paint&, app::Game&, const std::vector<int>& hqs, Rect);       // Stop, or Start again
    // What helps an attack: aircraft that nobody has told what to do, and the heavy guns of quiet fronts. They come unless he says no.
    int airFor(const app::Game&, campaign::Role, campaign::Role, int cell, int more) const;           // the air command for it, -1
    const std::string& helpWords(const app::Game&, int hq, bool air) const;     // "72 aircraft of the 1st Air Army"; empty: there is none
    std::string helpFor(const app::Game&, int hq, bool air) const;
    mutable std::map<std::pair<int, bool>, std::pair<int, std::string>> help_;
    void helpAttack(app::Game&, const std::vector<int>& hqs);     // the order is signed: they get theirs
    std::set<int> noAir_, noGuns_;                              // [army]: he keeps them out of it
    void strikeSheet(Paint&, app::Game&);
    std::string strikeState(const app::Game&, int hq) const;
    void strikeAnswer(app::Game&, int hq, Campaign::After);
    StrikeWords strikeWords_;
    bool strikeMore_ = false;                                   // all the facts, not the first `main` of them
    size_t shownFacts(const StrikeWords&) const;
    std::vector<int64_t> strikeFor_;
    Directive::Price price_ = Directive::Steady;                // as he set it last
    void savePencils(std::ostream&) const, readPencil(std::istream&, bool stroke), provePencils(const app::Game&);
    Stroke stroke_;
    Painted live_;                                              // what it would be if he let go now
    std::vector<Painted> painted_;                              // the strokes, as long as somebody follows them
    std::vector<std::pair<std::map<int, Directive>, std::vector<Painted>>> undo_;
    int course_ = -1, courseOf_ = -1;                          // the staff's option being looked at, and whose
    campaign::Hq::Option courseCopy_;                          // as the player has changed it
    std::vector<campaign::Hq::Option> weighed_;
    int weighedFor_ = -1, weighedAt_ = -1, arrowEnd_ = -1;
    int asking_ = -1;                                          // the headquarters the slip under the clock speaks for
    int previewCell_ = -1, previewUnit_ = -1;
    int livesCell_ = -1, livesHour_ = -1;
    campaign::Campaign::Living lives_;                          // of the place he points at in the desert
    std::string livesAt(const app::Game&, int cell, int hq = -1);
    campaign::Reply preview_;
    app::Crossing oversea_;                                     // what it would be by sea, where no way leads by land
    int crisisWas_ = -1;                                       // the speed he had set for peace before a crisis of ours began
    int warScroll_ = 0, page_ = 0;                             // of the diary: 0 news, 1 losses, 2 the clock, 3 the fights
    bool aloft_ = false;                                       // the papers are the war's, not the battle's
    std::vector<News> news_;
    size_t warHeard_ = 0;
    std::vector<Morning> mornings_;
    int morningAt_ = 6, warHour_ = -1;
    int warHolds_[kWarHappenings] = {2, 0, 0, 1, 0, 0, 1, 0};
    enum Open { Nothing, DayReport, MorningPaper, EndPaper, StaffPaper, DeskPaper, BuildingPage, LandPage, LabPage, TablePage } wireOpens_ = Nothing;             // what the slip under the clock leads to
    bool morning_ = false, end_ = false, endShown_ = false;
    size_t warOld_ = 0;                                         // so many of the war's events had happened when it was opened
    Account account_;                                          // of the war he fights, or the last one he fought
    bool accountDue_ = false;                                   // it has just ended, and he has not been told
    void fromStarts(app::Game&);
    void toStarts(app::Game&);                                  // the front page, from inside a war
    bool over_all_ = false;                                    // the review speaks of his whole war, not of one campaign
    Rect army_{};

    // crisis.cpp: governments: what the Chancellery asks, and a crisis while it lasts
    static bool decides();                                     // whether war and peace are the player's to decide: Campaign::playerDecides
    static bool calm(const app::Game&);                        // no war of ours, and nobody pressed by us or pressing us
    void governments(app::Game&);
    std::vector<std::string> reported(const campaign::Campaign&, int question) const;
    void crisisSheet(Paint&, app::Game&, const app::Paper&);
    std::map<int, int> turns_;                                  // [question]: the stage and the day it was last told of
    int forcing_ = -1;                                         // asked once whether to march now

    // choose.cpp: the front page: when one begins, and as whom
    void choosePage(Paint&, app::Game&);
    // title.cpp: the title, and the column of words it shares with the menu over a war
    struct Way { const char* word; std::string small; std::function<void()> click; };
    void stage(app::Game&), saveNow(app::Game&);
    bool sight(app::Game&, const std::string& country, int day);        // behind the first page of a war: its capital at dawn; false: none (scripts look at the map)
    std::vector<Way> ways(app::Game&);
    bool waysKey(int key, app::Game&);
    float wayColumn(Paint&, app::Game&, float x, float y, float w, float s, float alpha);
    int wayAt_ = 0;                                             // the word that is lit, by the pointer or the keys
    float wayMx_ = -1, wayMy_ = -1;                             // where the pointer lay when the keys moved it
    std::map<std::string, float> wayLit_;
    void stamp(Paint&, Rect, std::string_view word, uint32_t ink);       // the same on a slip: ink not quite opaque: it cannot be done yet
    void ticket(Paint&, Rect, const char* word, float s, std::function<void()> click, const std::string& name);
    double titleAt_ = -1, landAt_ = -1;                         // since when the words stand there, and the land behind them
    void chooseYear(int year);
    bool chooseKey(int key, app::Game&);
    void beginAs(app::Game&);
    void overOwn(app::Game&) const, overFront(app::Game&, double x, double y, double dist) const;
    bool fronts() const { return !begun_ ? menu_ == Menu || menu_ == Starts : menu_ == Starts; }        // it lies there now
    int year_ = 1, who_ = 0;
    bool wide_ = false;                                         // the list of all the other countries instead of the six
    double choseAt_ = -10, leftX_ = 0, leftY_ = 0, leftDist_ = 1e6;        // where one looked before beginning anew
    void tonightSheet(Paint&, app::Game&);                     // tonight.cpp: what could march, F8
    bool tonight_ = false;

    // aims.cpp: the aims he has set himself, I. The war does not know of them
    void aimsBegin(app::Game&);
    void aimsHour(app::Game&);
    bool aimsLine(const app::Game&) const;                     // there is something to say on the paper of his armies
    void drawAimsLine(Paint&, app::Game&, Rect);
    void aimsSheet(Paint&, app::Game&), drawAims(Paint&, app::Game&), drawExercises(Paint&, app::Game&);
    void drawLetters(Paint&, app::Game&);                       // letters.cpp: where the trouble is that somebody writes of
    std::vector<std::pair<std::string, std::string>> aimsAccount(const app::Game&) const;
    aims::Book book_;
    std::vector<aims::Offer> aimOffers_;                       // of this hour
    std::set<std::string> aimsSeen_;                           // those he has had before him
    bool about_ = false;                                        // of the first page: the long text about the country lies over it
    bool firstPage(Paint&, app::Game&, const app::Paper&);      // choose.cpp; false: there are no words for this start
    static std::vector<std::string> askedOf(const std::string& country, int day);           // the three things asked of him there
    // propose.cpp: the staffs' proposals take turns in one place, and pages hold the clock while they are read
    struct Bid { std::string key, who, text, what, id; std::function<void()> go; std::string word = "Look at it"; int page = -1; };       // key: sea, front, air, books, lab, intel, paths, aims, could; its button has the blue point
    Bid proposalOf(app::Game&, const std::string& key), turn_;
    void propose(app::Game&), proposeSheet(Paint&, app::Game&);
    std::map<std::string, int> heardOut_;                       // [staff]: the hour he has looked at what it said, or put it off
    int turnHour_ = -1, turnWar_ = -1, turnSince_ = 0, turnFrom_ = 0, turnFor_ = -1;      // turnFor_: for whom, and whether at peace
    float turnHigh_ = 0, stepsEnd_ = 0, stepsHigh_ = 0;          // what lies below the paper of the army, and how high it is: the list leaves room for the tasks, or for the proposal once they are done
    std::set<std::string> couldSeen_;                           // decisions he has had before him
    bool pageLies() const;
    void holdPages(app::Game&);
    bool labIdea(const app::Game&, std::string& text, std::string& what, int& programme) const;        // research.cpp: what the laboratories would begin
    // abroad.cpp: divisions over the sea, ours for an ally and an ally's for us
    struct { uint8_t ally = 0; bool ours = true, led = false, said = false; int many = 0, most = 0, hour = -1; campaign::Campaign::Weighed weigh; std::string front; } abroad_;        // led: by their own commander; said: something was asked, reckon anew
    uint8_t theirLead_ = 0;
    void abroadOpen(app::Game&, uint8_t ally), abroadSheet(Paint&, app::Game&), abroadHour(app::Game&);
    bool abroadIs(const app::Game&, uint8_t ally) const;
    int warWord_ = -1;                                          // the hour he signed that we go to war
    bool pageLay_ = false, pageRan_ = false, ranLast_ = false;
    // steps.cpp: these as a list beside the map, until they are done
    struct Step { std::string text, to; std::vector<std::pair<std::string, int>> done; bool over = false; };
    std::vector<Step> steps_;
    std::map<std::string, int> did_;                            // what he has done in this war, and how often
    double stepsOver_ = -1;
    void did(const char* what) { ++did_[what]; }
    void stepsBegin(app::Game&), stepGo(app::Game&, const std::string& to), stepsSheet(Paint&, app::Game&);
    void firstAway(app::Game&, std::string id);
public:
    static bool spokenOf(const std::string& country, int day);  // there are words for the first page of its war of this day
private:
    std::string sightOf_;                                       // the first page whose sight is being shown; since when it is wanted, and there
    double sightFrom_ = 0, sightAt_ = -1;
    bool sources_ = false;                                      // record.cpp: the pages that are read show where it is told
    bool aims_ = false, aimsCame_ = false;                     // the page lies there; it came by itself, and goes when he starts the clock
    int aimsAt_ = -1, aimTop_ = 0;                             // the hour of the offers; the piece the page begins with

    // orders.cpp: his armies wait for him: what they ask, what he has ordered, and new divisions
    std::vector<int> askers(const app::Game&) const;            // armies that want something of him, the most pressing first
    void staffsAsk(app::Game&);                                 // lays a slip before him when there is something new
    void askAnswer(app::Game&, int hq, int what, const campaign::Hq::Option* course = nullptr);         // 0 wait here, 1 by its staff's plan, 2 this course
    void askOpen(app::Game&, int hq), askClose(app::Game&), askLook(app::Game&);         // hq -1: the new divisions
    const std::vector<campaign::Hq::Option>& coursesOf(const app::Game&, int hq);
    std::string courseFacts(const app::Game&, int hq, const campaign::Hq::Option&) const;       // how far, who has been seen on the way, how strong
    std::string stateOf(const app::Game&, int hq) const;       // of an order: pencil, on its way, running, held up by what
    struct Aside { std::string word, hint; std::function<void()> click; std::string name; };
    float choiceRow(Paint&, Rect, const std::string& number, const std::string& word, const std::vector<std::string>& facts, bool lit, std::function<void()> click, const std::string& name);         // orders.cpp: one of several answers; its height
    void asideRow(Paint&, Rect, std::vector<Aside>), turnRow(Paint&, float right, float y, int at, int many, std::function<void(int)> go);
    void askSheet(Paint&, app::Game&), poolSheet(Paint&, app::Game&), ordersPage(Paint&, app::Game&), drawCourses(Paint&, app::Game&);
    bool waitsOrRuns(const app::Game&, int hq) const;          // an army without his order that is not led by its staff either: it waits, or is on a course
    int waitingFor(const app::Game&) const;                    // how many matters wait for his word
    std::vector<int> forgotten(const app::Game&) const;        // divisions he has sent somewhere, there for a day or more
    bool waitOn_ = true, ask_ = false, pool_ = false, ordersOpen_ = false;         // the setting, for wars from now on; the slips; the page
    int askAt_ = -1, askOver_ = -1, askHour_ = -1000, poolHour_ = -1000, poolMany_ = 0, ordersTop_ = 0;
    // What he has answered is not asked again until something has changed that he can name; and what waits comes in the evening, all of it together: slips.hpp
    struct WentOn { int goal = -1, hour = 0, cost = 0; std::string said; };
    std::map<std::pair<int, bool>, WentOn> wentOn_;            // [army, whether it was about a pocket beside its way]: he has said "Go on" when it was held up before that place, or saw that chance: one does not answer the other
    void settle(app::Game&);
    Evening evening_;
    double clockRan_ = 0;                                        // seconds the clock has run at this table
    std::set<int> asked_;                                       // whoever has asked since the slip came
    void seeOrders(app::Game&);                                 // the map goes to where his arrows are
    bool toStaffs_ = false;                    // new divisions go where the staffs want them from now on; the tick on the slip
    void sendPencils(app::Game&), pencilSlip(Paint&, app::Game&);
    double newsAt_ = -1;                                        // the minute at which news stopped the clock that ran: a slip that comes with it may start it again
    std::set<std::pair<int, int>> calledFor_;                   // [army, the hour it asked]: he was told so where he is, at a battle or behind a page
    double nowAt_ = -1;
    void tellNow(app::Game&, const std::string& text, const std::string& why, Spot at);
    std::vector<std::pair<int, std::string>> owed_;             // hour, words: news that stops the clock and has not been seen on the screen yet
    int stoodStill_ = -1;                                       // pictures since the clock was stopped, and not by his hand
    void audit(app::Game&);                                     // whether kHeed holds, in every game that a script plays
    double inputAt_ = -1e9;                                     // seconds of the program: his hand on the mouse or a key
    bool ranBefore_ = false;
    int warOldHour_ = -1;                                       // the hour this war was begun or opened
    void wireAside(const app::Game& g) { if (nowAt_ != g.minutes()) wire_.clear(); }        // for a slip that comes: the news that has stopped the clock in this very hour stays, he reads both
    void newsDone(app::Game&);
    void hush(app::Game&);                                      // news stops the clock
    double leadRan_ = -1e9, leadWait_ = 0;                      // lead.cpp: seconds of the clock when a battle was last offered, and until the next may be
    std::map<int, campaign::Duty> dutyOf_;                      // lull.cpp: [army]: what he has last told it to do with quiet weeks
    bool paperRan_ = false;                                     // the clock ran when a paper was laid on the table
    double paperAt_ = -1;                                       // and the minute
    void paperDone(app::Game&);
    std::set<std::pair<int, int>> askLater_;                    // [army, the hour it asked]: seen, and put off
    std::map<int, std::vector<campaign::Hq::Option>> courses_;
    int coursesAt_ = -1;

    // lull.cpp: fronts on which nothing moves: what each army does with the weeks, and raids
    std::vector<int> lulls(const app::Game&) const;             // his armies whose front is quiet, those that ask first, then those with the enemy before them
    const campaign::Campaign::Calm& calmOf(const app::Game&, int hq) const;
    mutable std::map<int, campaign::Campaign::Calm> calms_;     // of this hour
    mutable int calmsAt_ = -1, calmsWar_ = -1;
    void lullHour(app::Game&), lullHear(app::Game&, const campaign::Event&), lullClose(app::Game&), lullTell(app::Game&, int hq, campaign::Duty);          // hq -1: all of them
    void lullSheet(Paint&, app::Game&), raidSheet(Paint&, app::Game&), foundSheet(Paint&, app::Game&), drawLull(Paint&, app::Game&);
    bool lullLies(const app::Game&) const;
    void lullOpen(app::Game&), lullLay(app::Game&, bool came);
    std::set<int> lullShown_;                                   // armies he has had before him since the sheet came
    void raidPoint(app::Game&, Spot), raidSign(app::Game&, bool big);
    struct Found { int hour = 0, cell = -1, hq = -1; bool warned = false, thin = false; std::string text; };       // thin: a thin place in their line: no news once it is no longer theirs
    std::vector<Found> found_;                                  // what patrols and raids have brought, until he has read it; the newest last
    bool lull_ = false, lullCame_ = false;                      // the sheet lies on the table of slips; it came by itself, and goes when nobody asks any more
    int lullTop_ = 0, raidAt_ = -1, lullSeen_ = -1, lullAt_ = -1000;             // the square a raid is weighed for; the last hour looked at

    // groups.cpp: armies of his own, J; pins and hollow posts; who stands idle
    struct Band { enum : int { New = -1, Home = -2, Dissolve = -3 }; bool open = false, back = false; int to = New, name = 0, hour = -1; std::vector<int> hand, all, near; std::vector<std::string> names; } band_;       // to: one of those, or the army they are to join; near: those it offers; back: some have an old staff to go back to
    struct Stood { int32_t cell; std::vector<int> units; };
    struct HollowPost { Rect r; int unit; };
    static uint32_t hue(const campaign::Hq&);
    std::vector<int> bandOf(const app::Game&) const;
    std::vector<std::string> bandNames(const app::Game&, const std::vector<int>& units) const, bandWords(const app::Game&) const;
    void bandOpen(app::Game&, int to), bandChoices(const app::Game&), bandClose(app::Game&), bandSheet(Paint&, app::Game&);
    bool hollow(const app::Game&, const campaign::Unit&) const;
    bool bandSign(app::Game&), joinsAt(app::Game&, int hq), noOrder(const app::Game&, int hq) const;
    void groupMarks(Paint&, app::Game&), drawPosts(Paint&, app::Game&);
    const std::vector<Stood>& stoodIdle(const app::Game&);
    std::vector<Stood> stoodThere_;
    std::vector<HollowPost> posts_;
    int stoodAt_ = -1, armyTop_ = 0, memberTop_ = 0;            // the first rows on the paper of the armies, and of the divisions of one
    int32_t stoodOf_ = -1;

    // people.cpp: commanders. The plate on a card, a man's sheet, and who could take a post
    struct { bool open = false, list = false; int man = -1, hq = -1, unit = -1, top = 0; bool back = false, roll = false; int tab = 0, rollTop = 0; } person_;      // list: the page of a post; back: his sheet was opened from there; roll: the page of all of them, a man's sheet at its right
    std::map<int, int> postSeen_;                               // [staff]: the hour he last looked for a man for it
    int plateMan(const app::Game&, int hq, int unit) const, vacancy(const app::Game&) const;
    bool plated(const app::Game&, int hq, int unit) const, personKey(int key);
    void rollOpen(app::Game&), rollSheet(Paint&, app::Game&), personBody(Paint&, app::Game&, Rect paper, int man, int hq);
    void plate(Paint&, app::Game&, Rect, int hq, int unit), personOpen(app::Game&, int man, int hq, int unit), postOpen(app::Game&, int hq), personSheet(Paint&, app::Game&), postSheet(Paint&, app::Game&);
    std::vector<std::string> deedsOf(const app::Game&, int man) const;
    std::string spoken(const app::Game&, int hq, std::string text) const;       // what an army asks, with the name of whoever leads it

    // could.cpp: what he could begin by himself, U
    void coulds(app::Game&);
    std::string pointing_;                                      // what he has to point at a place for: a Could::id
    int stretchCell_ = -2;                                      // where the pencil points, and what that is
    std::string stretchSays_;
    void stretchPoint(app::Game& g, Spot at);
    void couldList(Paint&, Rect), couldDetail(Paint&, app::Game&, Rect);           // on the page of the government
    std::vector<campaign::Could> could_;
    int couldDay_ = -1, couldAt_ = 0, couldTop_ = 0, couldRead_ = 0;
    bool couldOpen_ = false;
    std::string couldSaid_;                                    // what was begun last, while nothing is looked at
    // paths.cpp: the long aims of his country, F2
    void pathsOpen(app::Game&), pathsTell(app::Game&), governmentSheet(Paint&, app::Game&), laneDetail(Paint&, app::Game&, Rect);
    static std::string pathNames(const std::string& id, bool war);
    // Of a country that has no paths of its own: who governs it and what binds it, what can be decided today, and what others would agree to if they were asked.
    struct Consent { uint8_t nation = 0; campaign::Deed deed; };
    void bareTell(app::Game&), bareSheet(Paint&, app::Game&, Rect), consentDetail(Paint&, app::Game&, Rect);
    campaign::CountryPage bare_;
    std::vector<Consent> consents_;
    std::string bareState_, barePicture_;                       // what kind of state it is, and its capital
    int bareDay_ = -1, consentAt_ = -1, consentTop_ = 0;
    bool pathsKey(app::Game&, int k), pathsFresh(const app::Game&);         // fresh: a step can be begun on the path he is on, or he has not seen the page yet
    struct Said { std::string who, why; int yes = 0; uint8_t sure = 0; };       // what somebody who has to be asked would say
    struct Stone { int step = -1, due = -1, from = -1, odds = 100; bool done = false, next = false, asked = false, lost = false; std::string shut, word; std::vector<std::pair<std::string, bool>> gives, takes, needs; std::vector<std::pair<std::string, int>> more; std::vector<Said> says; };
    struct Lane { int path = -1; states::States::Walk::State_ state = {}; std::string barred; std::vector<Stone> stones; std::vector<std::string> ends; };
    std::vector<Lane> lanes_;
    int pathsDay_ = -1, laneAt_ = 0, stoneAt_ = -1;
    bool pathsOpen_ = false, pathsCall_ = false;
    int freshDay_ = -1;
    const void* pathsSeen_ = nullptr;                           // of which war he has seen the page
    std::map<int, std::string> helps_;                         // [country]: who would fight for it
    int helpsAt_ = -1, musterAt_ = -1;
    std::map<int, std::array<float, 4>> muster_;                // [country]: what it could field tonight, in 4, 14 and 30 days (tonight.cpp)

    // economy.cpp: the economy in four menus: Production E, Recruitment R, Supply F, Trade F7. What they lay before him is reckoned by the economy itself, a year run on with and
    // without (nation::foresee), one matter in a picture. programmes.cpp: what he has begun, and what can be. The thirteen books lie behind it (src/nation/layer)
    enum EcoPage : int { Production, Recruitment, Supplies, Trade, kDesks };
    struct Trial { std::function<int(nation::Economy&)> what; bool known = false, seen = false; int id = -1, day = -1, alone = -1; std::string takes; nation::Outlook then; };       // what: does it to a copy, and gives the id of a Work or -1
    struct Lever {                                              // something he can have more or less of, in five steps; the middle one is what would hold without him
        std::string id, title, note, idle = "Nothing noticeable within a year";       // idle: said when neither way changes anything within a year
        struct Key { std::string key; std::array<int, 5> per; std::array<int64_t, 5> value; };         // per: in a hundred of the plan; 0: `value` holds
        std::vector<Key> keys;
        std::array<const char*, 5> words = {"half as much", "a quarter less", "as planned", "a third more", "three quarters more"};
        int aim = -1;                                           // the line of kGains he is after: said first
    };
    struct Offer { uint8_t from = 0; std::string id, name, word, why; std::vector<std::string> gives, takes; bool yes = false; int sum = 0; };         // what another country would sell us; id: campaign::undertake()
    struct Held { std::string what, text; double share = 1; };          // share: how much there is of what holds us back; above 1: nothing does
    struct Programmes {
        bool open = false;
        EcoPage page = Production;
        int day = -1, war = -1;                                 // what the rest was reckoned for
        nation::Outlook as;                                     // a year ahead as things stand
        std::vector<nation::Month> course;                      // its months
        int sheet = 0;                                          // a second one over the page
        std::string good, said;                                 // the line of Supply or Trade he looks at; why something could not be signed
        std::vector<Offer> offers;                              // of the good he looks at: trade.cpp
        int offersDay = -1, offersFor = -1, offersWar = -1;
        int armsSort = -1;                                      // of weapons abroad: small arms, guns, against aircraft, tanks, aircraft, lorries; -1: what the troops lack most
        std::map<int, std::string> takes;                       // [Work::id]: what it takes from everything else
        std::map<std::string, Trial> trials;                    // what would come of one thing more
        std::map<std::string, nation::Work> orders;             // on the table, not begun: with the number he has set
        std::vector<int> towns;
        int group = 6, kind = -1, shop = 2, top = 0;            // what is looked at on a page: a sort, a kind of division, a shop
        std::map<int, int> model;                               // [group]: the design
        design::Yard yard;                                      // what a division can be built of
        bool drawing = false, naming = false;                   // a kind of division lies on the drawing board; he writes its name
        int from = -1;                                          // the type of the war it is made from
        design::Count count{};
        std::string name;
    } works_;
    campaign::Country* booksOf(const app::Game&) const;         // his country's; null while nobody keeps them
    nation::Outlook ahead(const campaign::Country&, const nation::Economy&, int days, std::vector<nation::Month>* course = nullptr) const;
    void worksOpen(app::Game&, EcoPage page = Production), worksSheet(Paint&, app::Game&), worksAnew(app::Game&), worksReckon(app::Game&), withoutBooks(Paint&, app::Game&, Rect);          // worksOpen: again on the same page: closes it
    const nation::Month& monthShown(const nation::Economy&) const;
    Rect second(Paint&, Rect page, const char* title, float w, float h);
    bool worksKey(int key);
    void turnTo(EcoPage page);
    void changed() { works_.day = -1, weeksAt_ = -1, did("economy"); }          // something was ordered: all is reckoned anew
    const Trial& trial(const std::string& id, std::function<int(nation::Economy&)> what);
    float begunRows(Paint&, app::Game&, float x, float y, float e, float foot, bool divisions);        // what he has begun: his divisions, or everything else
    struct Tip { Rect at{}; std::string head; std::vector<app::Paper::Sign> signs; bool known = true, on = false; } tip_;       // what a click would do, at the pointer
    void tip(Rect at, const std::string& head, const std::vector<app::Paper::Sign>&, bool known = true), drawTip(Paint&);
    void drawingBoard(Paint&, app::Game&, Rect r);
    void worth(Paint&, app::Game&, float x, float& y, float e, const campaign::Type& t, const campaign::Type* beside, const int* need);          // what a division of that type can do, as bars
    void nib(Paint&, Rect r, int way, std::function<void()> click, const std::string& name, const char* hint);        // a small sign to press: -1 up, 1 down, 0 stop, 2 less, 3 more, 4 before, 5 next
    std::string fits(Paint&, std::string text, float size, float room, bool typed = false) const;       // cut at a letter
    float orderRow(Paint&, app::Game&, float x, float y, float e, const std::string& id, nation::Work start, const std::string& word = "Begin");       // one thing that can be begun: how many, its day, its price
    float leverRow(Paint&, app::Game&, float x, float y, float e, const Lever&);
    std::string pictured(const app::Game&, const std::string& what, int kind = -1) const;             // which photograph that would be; empty: we have none
    bool portrait(Paint&, const app::Game&, Rect room, const std::string& what, int kind = -1);         // the photograph of a weapon or of what we live on, at the foot of the room; what: "arm-fr-" goes before it; kind: another of its sort will do
    void stepper(Paint&, app::Game&, float x, float my, const Lever&, bool small, const std::string& mark);           // my: its middle; mark: before the names for scripts
    static Lever leverOf(const std::string& id, const std::string& title, std::vector<std::string> keys, int aim);
    const Trial& leverTrial(const Lever&, int to);
    std::vector<app::Paper::Sign> leverSigns(const nation::Data&, const Trial&, int aim) const;
    void productionPage(Paint&, app::Game&, Rect), productionDetail(Paint&, app::Game&, Rect, int64_t need, int64_t have, int64_t store, int64_t made), steelSheet(Paint&, app::Game&, Rect page), factorySheet(Paint&, app::Game&, Rect page);
    Held heldBack(const nation::Economy&) const;
    Lever leverFor(const app::Game&, int sort) const;
    void recruitmentPage(Paint&, app::Game&, Rect), peopleSheet(Paint&, app::Game&, Rect page);
    std::vector<Lever> laws(const app::Game&) const;
    void supplyPage(Paint&, app::Game&, Rect), tradePage(Paint&, app::Game&, Rect), offersTell(app::Game&, int mat);
    // research.cpp: what our laboratories develop and how the army learns to fight (src/research); sketch.cpp: the drawing of a programme
    struct { bool open = false; int tab = 0, chosen = -1, arm = 0; } lab_;
    int labFree(const app::Game&) const;                       // teams without work; -1: his country develops nothing
    void labOpen(app::Game&, int programme = -1), labSheet(Paint&, app::Game&), labBegin(app::Game&, int programme);
    bool labKey(int key, app::Game&);
    void labOverview(Paint&, app::Game&, Rect), labField(Paint&, app::Game&, Rect, int field), labDetail(Paint&, app::Game&, Rect, int programme), labDoctrine(Paint&, app::Game&, Rect), labAbroad(Paint&, app::Game&, Rect);
    void labBar(Paint&, Rect, const research::Research&, const research::Run&), labPace(Paint&, app::Game&, Rect, const research::Run&);
    float sketch(Paint&, Rect, const std::string& what, uint32_t ink, bool sheet);          // sheet: on squared paper, with its length
    void blueprint(Paint&, Rect, const Outline&, uint32_t ink, bool sheet, const Outline* was = nullptr);         // blueprint.cpp: one of his own
    void board(Paint&, Rect, const std::string& way, uint32_t ours, uint32_t theirs);          // a way to fight, as on a blackboard
    bool labLies(const app::Game&) const { return !labSlips_.empty() && slips_.top(kResearch) && tool_ == Tool::None && !drawing_ && papers_ && !modal(); }         // the slip of a programme lies there to be seen
    void labTell(app::Game&), labSlip(Paint&, app::Game&), labOrder(app::Game&, int design);
    bool labStory(app::Game&, const research::Event&);         // a great one goes on the front page
    int labDesign(const app::Game&, int programme) const;      // the model of the economy that it has brought and that can be ordered today; -1
    std::vector<research::Event> labSlips_;                     // what his teams have brought, until he has read it
    uint32_t labTold_ = 0;
    int labWar_ = -1;
    // arsenal.cpp: tanks, aircraft and ships of his own on the drawing board (src/arsenal), a part of Research
    struct Drafting {
        bool open = false, naming = false, instead = true, own = false;         // own: he has written the name himself
        int sort = 0, war = -1, nation = 0;                     // campaign::Drawing::Sort
        arsenal::TankDraft tank;
        arsenal::PlaneDraft plane;
        arsenal::ShipDraft ship;
        std::string name;
        Outline shown;                                          // it follows what he chooses
        bool fresh = true;                                      // and is there at once when the page is opened
        int metres = 500;                                       // of the duel
        struct Idea { bool known = false; int day = -1; arsenal::TankDraft tank; arsenal::PlaneDraft plane; std::string text; } idea, flies;
    } draft_;
    void draftOpen(app::Game&, int sort), draftSheet(Paint&, app::Game&, Rect), draftTank(Paint&, app::Game&, Rect), draftShip(Paint&, app::Game&, Rect), draftPlane(Paint&, app::Game&, Rect), rangeMap(Paint&, const app::Game&, Rect, int cell, int far, int was), draftFoot(Paint&, app::Game&, Rect, const std::string& no, int from, const std::vector<std::string>& needs, int days, int risk, const std::string& base, std::function<int()> sign);
    bool draftKey(int key);
    bool chip(Paint&, Rect, const std::string& text, const std::string& right, bool on, int state, std::function<void()> click, const std::string& name, const std::string& hint = "");      // one of a few choices. state: 0 to be had, 1 not yet, 2 it does not go with the rest
    struct Whence { bool now = true; int waits = 0, early = 0; std::string text; };       // whether something can be had today; else until when his laboratories have to wait for another programme, by how many days it is before its time, and either in words
    Whence whence(const app::Game&, const std::vector<std::string>& needs, int from) const;
    void draftThink(const app::Game&), draftThinkAir(const app::Game&);
    std::vector<const arsenal::Frame*> framesOf(const app::Game&) const;       // that he can start from: those his factories know, and of these not what is long outclassed
    // yards.cpp: the slips and what lies on them, a page of the Navy (Campaign::docks)
    struct Yards {
        int day = -1, foreseen = -1, war = -1, kind = arsenal::Destroyer, plan = 0, many = 1, ready = -1;          // many: ships of a class laid down together; foreseen: the day on which `ahead` was reckoned
        bool dirty = true, touched = false, lays = false, naming = false;
        campaign::Docks docks;
        std::vector<campaign::Campaign::Forecast> ahead;        // of each of its keels
        std::vector<campaign::ShipPlan> plans;
        std::vector<std::pair<int, int>> rows;                  // of each of its rows: when the first and the last still to come are ready
        int order[2] = {50, 6}, share = 25;                     // landing craft, transports: how many more, and with how much of the work
        int64_t pot = 0, ask = 0;                               // what the yards do in a day, and what is asked of them
        int last = -1;                                          // of several: when the last of them is ready
        std::string chosen, name, asked, later;                 // the ship he looks at; the name of the next; what was reckoned last, and whom she makes wait
    } yards_;
    std::string yardIdea(const app::Game&, int& kind) const;    // what the admirals would lay down, and why; "": nothing presses
    void yardsNow(const app::Game&, bool ahead), yardsPage(Paint&, app::Game&, Rect), yardLay(Paint&, app::Game&, Rect), yardRow(Paint&, app::Game&, Rect, int kind), yardDo(app::Game&, const campaign::Keel&, const std::function<void(int ship)>& what);
    std::string keelName(const app::Game&, const campaign::Keel&) const;
    bool yardKey(int key);
    // intelligence.cpp: what we know of each country, and what one can do to know more
    enum class Pointing : uint8_t { None, Photograph, Camp, Rumour };         // he is pointing at a place on its map
    struct Gap { enum What : uint8_t { Nothing, Photograph, Plant, Envoy } what = Nothing; uint8_t of = 0; int cell = -1; std::string text, answer; };
    struct {
        bool open = false;
        uint8_t of = 0, drawn = 0;
        Pointing picks = Pointing::None;
        int at = -1, x0 = 0, y0 = 0, x1 = 0, y1 = 0;            // the hour and the squares its map is of
        std::string said;                                       // why something could not be done
        Gap gap;                                                // of this hour
        campaign::Campaign::Venture raid;                       // the one that has the best chances today
        int gapAt = -1;
        std::vector<campaign::Campaign::Seen> seen_;
        std::vector<campaign::Sighting> cards;
    } intel_;
    std::vector<uint8_t> intelCountries(const app::Game&) const;
    Gap intelGap(const app::Game&) const;
    void intelDo(app::Game&, const Gap&), intelOpen(app::Game&, int nation = 0), intelSheet(Paint&, app::Game&), intelMap(Paint&, app::Game&, Rect);
    bool intelKey(int key, app::Game&);
    // weeks.cpp: the next weeks, under the clock: his own dates, and a slip when one has come
    struct Date_ { int day = 0; Sign sign = Sign::Page; std::string text; Spot at{}; std::string paper; bool works = false, great = false; };
    std::vector<Date_> weeks_;                                  // of this day, by date
    int weeksAt_ = -1, weeksWar_ = -1;                          // the day the forecast is of
    nation::Outlook weeksAhead_;
    size_t weeksSeen_ = 0;                                      // hour, papers and orders of the last time the dates were gathered
    mutable std::vector<nation::Demand> early_;                              // nation::soon() of a day
    mutable int earlyDay_ = -1;
    static std::string townOf(const app::Game&, const nation::Work&);           // "" when it is lost
    std::map<int, int> finished_;                               // [Work::id]: the day it was finished, as far as he has been told
    void weeks(app::Game&), weeksSlip(Paint&, app::Game&), weeksTell(app::Game&);
    float under_ = 0;                                           // height of that strip: what else hangs under the clock hangs below it

    // sea.cpp: the navy: its harbours and squadrons, and their orders
    int tapped_ = 0;                                           // the key that went down last, and when: R and F tilt the view while they are held, and a tap opens a menu
    uint64_t tappedAt_ = 0;
    bool tapped(app::Game&);
    EcoPage wirePage_ = Production;                             // where the slip under the clock leads, if to one of the four menus
    float barEnd_ = 0;                                         // where the buttons end: the clock stands in the middle, or right of them where there is no room for that
    float clockLeft(const Paint&) const;
    Rect skyStrip(const Paint&) const;                          // at top right, over the diary: the weather, and the papers that wait
    void governmentOpen(app::Game&);                            // its page: the paths, and the decisions beside them
    int openSea(const app::Game&) const;                       // the squadron that is chosen, or -1; Game::squadron
    int seaAt(const app::Game&, float x, float y, bool pick = false) const;       // pick: the next of several on one counter
    void chooseSea(app::Game&, int squadron);
    bool seaPoint(app::Game&, float x, float y);
    bool signSea(app::Game&);
    std::vector<app::SeaRow> seaList(const app::Game&) const;
    void seaRowsPage(Paint&, app::Game&, Rect);
    void seaSheet(Paint&, app::Game&);
    void seaOrderSheet(Paint&, app::Game&);
    void drawSea(Paint&, app::Game&);
    bool waters_ = false;                                      // the left paper shows the navy
    std::string harbour_;                                       // the one whose squadrons are listed
    int seaTop_ = 0, offer_ = 0;
    std::vector<app::SeaOrder> offers_;                         // what the place pointed at may mean; offer_ is the pencilled one

    // fleets.cpp: his fleets, the task and the sea of each, and what the war at sea is about
    int openFleet(const app::Game&) const;                     // the one in hand, or -1
    void takeFleet(app::Game&, int fleet);
    void seaNow(const app::Game&);
    navy::Standing fleetOrder(const app::Game&, int fleet) const;               // in pencil, else as it is ordered
    void giveSeaTo(app::Game&, const navy::Waters&);
    bool fleetPoint(app::Game&, float x, float y), signFleet(app::Game&), leaveFleet(app::Game&);
    void giveShips(app::Game&, int to);
    float layFleets(Paint&, app::Game&, float width, float most);               // the height it takes, in pixels
    struct Figure { std::string number, what; bool bad = false; };
    void figures(Paint&, Rect, const std::vector<Figure>&, std::function<void()> click, const std::string& name, const std::string& hint);         // the answer of a page, in two or three numbers
    void photoItem(Paint&, app::Game&, float room, const std::string& what, int kind = -1);          // at the foot of the left paper, if there is that much room, pixels
    void drawFleetItems(Paint&, Rect), linkRow(Paint&, Rect, const std::string& text, std::function<void()> click, const std::string& name);
    void fleetSlip(Paint&, app::Game&), drawFleets(Paint&, app::Game&), drawOceans(Paint&, app::Game&);
    void drawWaters(Paint&, const navy::Waters&, uint32_t ink, float strength, bool pencil, const std::string& name);
    void seaBooksSheet(Paint&, app::Game&);                     // the page: what comes by sea, sunk and built, warships lost
    struct SeaWatch { int hour = -1, from = -1; bool open = false, asks = false, ran = false, over = false, dirty = false; double ended = -1; std::string said; app::SeaFight shows; } fight_;        // a fight of ours at sea: the slip while it goes on; ran: the clock did, before it was asked
    int seaMinute_ = -1;
    std::set<std::pair<int, int>> seaAsked_;                    // [hour, second]: fights he has been asked about
    void seaWatch(app::Game&), seaDecide(app::Game&, bool away), seaFightSlip(Paint&, app::Game&);
    void seaBegin(Spot at), seaOn(Spot at, double least), seaEnd(app::Game&);
    int fleet_ = -1, fleetsAt_ = -1, fleetsWar_ = -1, seaTab_ = 0, seaGroup_ = -1;      // seaGroup_: the kind of ship whose squadrons are listed
    void gaugeOf(Paint&, Rect, float share) const;                // how much of something there is: a thin grey line when all is well, colour for what is short
    std::map<int, navy::Standing> standings_;                   // [fleet]: in pencil
    std::set<int> seaPick_, shipPick_;                          // squadrons ticked, to be given away; single ships of the open one, to be taken out
    bool giving_ = false, harbours_ = false, seaPage_ = false, seaDraws_ = false, seaBad_ = false, seaWhole_ = false;
    navy::Charge seaWhat_ = navy::Charge::None;                 // what is being pointed for
    std::vector<Spot> seaStroke_, seaWay_;
    std::string seaMeans_, seaMeansFor_;
    struct SeaItem { float h; std::function<void(float x, float y, float r)> draw; };
    std::vector<SeaItem> seaItems_;
    std::vector<app::FleetRow> fleetRows_;                      // of this hour, with what follows:
    app::SeaBooks seaBooks_;
    std::vector<app::SeaLane> seaLanes_;
    std::vector<app::SeaConvoy> seaConvoys_;
    std::vector<app::FleetIdea> seaIdeas_;
    std::map<std::string, int> notNow_, noes_;                  // ideas he has put off, and when; how often each
    std::vector<std::pair<Spot, bool>> sunkAt_;                 // merchant ships of the last days; whether it was one of our side

    // air.cpp: the air force: its commands, their orders, and where they fly
    struct AirRow { int hq, depth, ready, planes, start; };
    struct AirReach { int fit = 0, near = 0; };
    bool flies(const app::Game&, const campaign::Wing&, int hq) const;
    int openAir(const app::Game&) const;                       // the command that is chosen, or -1
    campaign::AirOrder flight(const app::Game&, int hq) const;                  // the player's pencil copy, else the order it has
    std::vector<AirRow> airRows(const app::Game&) const;
    AirReach airReach(const app::Game&, int hq, const campaign::AirOrder&) const;
    std::string sentence(const app::Game&, const campaign::AirOrder&) const;
    bool aim(const app::Game&, int hq, float x, float y, campaign::Sortie, campaign::AirOrder&) const;       // Rest: whatever makes sense there
    bool airPoint(app::Game&, float x, float y, campaign::Sortie);
    bool signAir(app::Game&);
    float layAir(Paint&, app::Game&, float width, float most);  // the left paper; its lines are drawn by drawFleetItems()
    void airNow(const app::Game&), takeAir(app::Game&, int hq, double view), giveWings(app::Game&, int to), airStroke(app::Game&, const std::vector<Spot>& raw);
    std::string airDoing(const app::Game&, int hq) const;
    void airBillSheet(Paint&, app::Game&);                      // the page: aircraft and crews, and what the bombs did
    struct AirBill {
        struct Kind { int start = 0, now = 0, ready = 0, lost = 0; double men = 0; } kinds[5];       // [campaign::Role]
        struct Week { int day, ours, theirs; };
        std::vector<Week> weeks;
        std::vector<std::pair<Spot, int>> sky;                  // stretches of 128 km that somebody holds: 1 ours, 2 theirs, 3 fought for
        int ours = 0, theirs = 0, open = 0, flown = 0;
        int64_t killed = 0, suffered = 0;                       // people of towns
    } airBill_;
    struct AirIdea { int hq = -1; campaign::AirOrder order; std::string why; } airIdea_;            // one thing worth doing in the air
    void airThink(const app::Game&);
    int airAt_ = -1, airWar_ = -1, airTop_ = 0, airTab_ = 0, airKind_ = -1;      // airKind_: the campaign::Role whose groups are listed
    bool airPage_ = false;
    std::set<int> airPick_;                                     // groups ticked, to be given away
    void flightSheet(Paint&, app::Game&);
    void drawAir(Paint&, app::Game&);
    void airTag(const app::Game&, std::string& a, std::string& b) const;
    bool skies_ = false;                                       // the left paper shows the air force
    int airHq_ = -1;
    std::map<int, campaign::AirOrder> flights_;                // pencilled
    campaign::Sortie airWhat_ = campaign::Sortie::Rest;         // what is being pointed for
    struct Airfield { float x, y; int cell; };
    std::vector<Airfield> airfields_;                           // on the screen now
    app::View* view_ = nullptr;                                 // of this frame
    float lookScale_ = 1;

    // marks.cpp: drawn on the map
    void drawFires(Paint&, app::Game&);
    void drawStrikes(Paint&, app::Game&);
    void drawProposal(Paint&, app::Game&);
    int proposing(const app::Game&) const;                     // the headquarters with options on the table, or -1
    void drawPlans(Paint&, app::Game&);
    void drawTask(Paint&, app::Game&, int battalion, const Plan&, int index, int weight);      // 0 faint, 1 plain, 2 the line in hand
    void drawGrips(Paint&, app::Game&);
    void label(Paint&, std::initializer_list<Pixel> places, const std::string& words, uint32_t colour, bool always);
    void drawOrders(Paint&, app::Game&);
    void drawSelection(Paint&, app::Game&);
    // sheets.cpp: the papers
    void layout(app::View&, app::Game&);
    void scaleBar(Paint&);
    void clockSheet(Paint&, app::Game&);
    void forceSheet(Paint&, app::Game&);
    void tile(Paint&, app::Game&, int battalion, Rect, bool on);
    Rect diaryPaper(Paint&);                                   // draws its sheet, as long as it has to be
    float diaryNeed_ = 0, diaryShown_ = 0, morningNeed_ = 1e9f;
    // motion.cpp: papers slide in and settle, and are drawn off when they go; a pencil line takes a moment to draw
    struct Laid { Ui& ui; Paint& p; int id; float dx, dy; size_t from; ~Laid(); };
    Laid lay(Paint&, int id);                                   // everything painted until it goes out of scope is this paper
    float pencilled(const std::string& what);                  // 0..1: how much of it is drawn
    void leaving(Paint&);                                      // those that are no longer laid
    struct Lain { double born = 0; int frame = -10; Text::Piece last; double gone = -1; float dx = 0, dy = 0; };
    std::map<int, Lain> lain_;
    std::unordered_map<std::string, std::pair<double, int>> strokes_;
    int frame_ = 0;
    Rect pressed_{};                                            // the button last pressed, and when
    double pressedAt_ = -10;
    bool moves_ = true;                                         // papers slide and settle
    void unitSheet(Paint&, app::Game&);
    void companySheet(Paint&, app::Game&, int company);
    void groupSheet(Paint&, app::Game&);
    void buttons(Paint&, app::Game&, Rect r);
    void diarySheet(Paint&, app::Game&);
    void eventsPage(Paint&, app::Game&);                       // which events hold the clock
    void telegram(Paint&, app::Game&);
    // hud.cpp: a button for every page, and for what the map shows
    struct Button { Sign sign; std::string word, hint, name, why, count; SDL_Keycode key = 0; bool live = true, on = false; std::function<void()> click = {}; float size = 10; };      // why: it cannot be pressed; count: a number at its corner
    // ground.cpp: the forecast beside the weeks, the key of the ground view, and what ground and season mean for an attack
    void skyTicket(Paint&, app::Game&), groundKey(Paint&, app::Game&);
    struct GroundWords { std::string text, more; bool bad = false; };
    GroundWords groundWords(const app::Game&, const std::vector<int>& who, int goal, int days) const;
    int skyFor_[3] = {-1, -1, -1};                              // the hour, the war and the square of 256 km the forecast was worked out for
    campaign::Campaign::Outlook sky_[4];
    std::string skyAt_;
    void hudButton(Paint&, app::Game&, Rect, const Button&), hudBar(Paint&, app::Game&), hudViews(Paint&, app::Game&);
    int armyWaits(const app::Game&) const;                      // matters of the army that wait for his word
    void putDown(app::Game&);                                   // the fleet, the squadron, the air command and the tool in his hand: another page is another matter
    void deskRow(Paint&, app::Game&, Rect);                     // orders, quiet fronts, readiness, on the paper of the army
    bool pageIcon(Paint&, float x, float y, int icon, bool on, std::function<void()> click, const std::string& name);
    void holdRow(Paint&, float& y, const char* what, int& level, const std::string& name);
    void planSheet(Paint&, app::Game&);
    void fireSheet(Paint&, app::Game&);
    void staffSheet(Paint&, app::Game&);                       // what the staff proposes, if it does
    void daySheet(Paint&, app::Game&);
    // brief.cpp: what a battle is for
    void briefSheet(Paint&, app::Game&);
    void drawGoals(Paint&, app::Game&);
    int briefed(const app::Game&) const;                       // the headquarters it speaks of, or -1
    std::string task(const app::Game&, const sim::Headquarters&) const;         // "Take Mokra II by 18:30."
    bool briefing_ = false;
    int brief_ = -1;
    void tag(Paint&, app::Game&);
    bool button(Paint&, Rect r, const char* word, char key, bool on, std::function<void()> click, uint32_t colour = kInk, const std::string& name = {});
    bool over(Rect r) const { return r.has(mx_, my_) && !busy(); }
    bool busy() const { return boxing_ || grip_ || rightDown_ || drawing_; }

    Words words_;
    std::vector<Hot> hots_;
    float mx_ = -1, my_ = -1, pressX_ = 0, pressY_ = 0;
    uint16_t mod_ = 0;
    bool boxing_ = false, onPaper_ = false, rightDown_ = false, moved_ = false, drawing_ = false, inside_ = false, mine_ = false;       // mine_: this press is the interface's
    Tool tool_ = Tool::None;
    std::vector<int> groups_[10];

    std::map<int, Plan> drafts_;
    int task_ = -1;                                             // the line of the plan being looked at
    int planOf_ = -1;                                           // and whose it is
    int option_ = 0, declined_ = -1;                            // the staff's option being looked at; the round that was put aside
    bool proposal_ = false;                                     // drawTask() is drawing one of them
    int fire_ = -1;                                             // the line of the fire plan being looked at
    Grip grip_ = NoGrip;
    Spot from_{}, to_{};                                        // an attack being drawn
    int plans_ = 0;                                             // the others' plans: 0 faintly, 1 all, 2 none
    int pointed_ = -1;                                          // battalion under the pointer, on the map or in the list
    bool papers_ = true;

    struct Note { int tick; std::string text; int mark; Spot at; };     // mark: 1 good, 2 bad, 3 seen
    std::vector<Note> notes_;
    size_t heard_ = 0;
    std::vector<int16_t> known_;
    int scroll_ = 0;
    // The ground of a battle: it may be cut anew, larger and with another corner, while the battle goes on.
    struct Extent { double x = 0, y = 0, w = 0, h = 0; bool operator==(const Extent&) const = default; };       // map metres
    // What lay on the table for the battles one is not looking at now, by key: many go on at once.
    struct Desk { int key = -1, into = -1; std::vector<Note> notes; size_t heard = 0; std::vector<int16_t> known; std::vector<uint8_t> idle; std::map<int, Plan> drafts; std::map<int, int> first; std::vector<int> groups[10]; bool dayShown = false, crossed = false, briefed = false; Extent extent{}; std::vector<int32_t> ids; int heardTick = -1; };
    std::map<int, Desk> desks_;
    bool late_ = false;                                         // what is being read out happened a while ago
    bool briefed_ = false;                                      // this one has shown its paper
    static int table(const app::Game& g) { return g.now() && !g.stands.empty() && g.stands[0].now.get() == g.now() ? g.stands[0].key : -1; }       // the one that lies there, not the one asked for
    static Extent extent(const app::Game&);
    static bool atTable(const app::Game&, const Camera&);      // the camera is down at the battle on the table
    void moved(app::View&, app::Game&);                        // the same battle on other ground, or with others in it
    void adopt(app::Game&, Desk&);                             // its battle has become part of the one on the table: the papers go over
    void gather(app::Game&);
    static void shift(std::map<int, Plan>&, double x, double y);
    std::map<int, int> first_;                                  // one company of every battalion with a draft, to find it again among others
    Extent extent_{};
    std::vector<int32_t> ids_;                                  // Stand::ids of the battle these papers are about
    int heardTick_ = -1;                                        // of the last event read out
    int picked_ = -1;                                           // the battle he went to by hand, and where the camera was then
    Spot pickedAt_{};
    int landing_ = -1;                                          // on its way there: once it is on the table, to where its troops are
    void land(app::Game&);
    std::vector<int> selection_;                                // as it was when the papers were last looked after
    size_t tableSize_ = 0;                                      // companies of the battle these papers are about
    std::string tableName_;
    std::string tableFirst_;                                    // the name of its first company
    void focus(app::View&, app::Game&);                        // the battle one is at, on the table
    void goTo(app::Game&, const app::Game::Fight&);
    const app::Game::Fight* battle(const app::Game&, int unit) const;           // the open one a division is in
    const app::Game::Fight* battle(const app::Game&) const;    // the one on the table
    int holds_[kHappenings] = {};                // 0 go on, 1 slow down, 2 stop
    bool choosing_ = false;                                     // the diary shows the page for that
    std::vector<uint8_t> idle_;
    // stands.cpp: companies outside the battle on the table
    struct Other { int stand = -1, company = -1; };            // a Stand::key, and its number there
    const app::Stand* stand(const app::Game&, int key) const;
    int divisionOf(const app::Game&, const app::Stand&, int company) const;     // of the war, or -1
    Other otherAt(app::View&, const app::Game&, float x, float y) const;
    bool takeOther(app::Game&, Other, bool add);
    void wanted(app::Game&);
    std::string standing(const app::Game&, int unit) const;
    bool unfought(const app::Game&, int unit) const;           // in touch with the enemy, and the theatre decides it by the hour
    void otherTag(const app::Game&, Other, std::string& a, std::string& b, uint32_t& ink) const;
    void drawOthers(Paint&, const app::Game&);
    // bridges.cpp: charges laid, fired and held back, in a battle he leads
    struct Span { Rect r; uint64_t id; size_t bridge; };
    std::vector<Span> spans_;                                   // the signs as they were last drawn
    int spanSent_ = -1;                                         // who was on his way to the open one
    std::string scrolled_;                                      // which paper readTop_ belongs to, of those with answers
    uint64_t span_ = 0;                                         // whose slip is open
    int spanAt_ = -1, spanWas_ = 0;                             // the minute in which its consequences were asked for; the state it had then
    sim::Battle::Charging charging_;
    sim::Battle::Firing firing_;
    int sappers(const app::Game&, size_t bridge, bool chosen) const;
    bool layCharges(app::Game&, size_t bridge, int company), bridgeOrder(app::Game&, float x, float y), bridgeOpen(float x, float y);
    void drawBridges(Paint&, app::Game&), bridgeSlip(Paint&, app::Game&);
    Other over_, stood_;                                        // pointed at, clicked
    int want_ = -1;                                             // Stand::ids of the company to choose once its battle is on the table
    bool apart_ = false;                                        // beside the battle, looking at a division that is not in it: the war's papers
    // lesson.cpp: the first quarter of an hour
    void teach(app::Game&, int step);                          // -1: that is enough
    bool learnt(const app::Game&) const;
    void lessonSlip(Paint&, app::Game&);
    int pupil(const app::Game&) const;                         // the army it is shown with
    bool lessonDue(const app::Game&) const, teaching(const app::Game&) const;                                      // whoever asks waits until he has been shown how to answer
    bool strikes(const app::Game&) const;
    void lessonSave(std::ostream&) const;                       // that the attack is still to come
    int lessonWaits_ = -1;                                      // read from there
    void stripSlip(Paint&, app::Game&);                        // the strip of a battle, once
    int step_ = -1, pupil_ = -1, target_ = -1;                 // target_: the square of a town that his first attack can take
    int lessonGoal(const app::Game&) const;
    bool lessonAsked_ = false;                                  // in this war
    bool taught_ = false, stripTaught_ = false, clockTaught_ = false, struck_ = false;
    double stripAt_ = -1;
    int approved_ = 0, ran_ = 0, seenOn_ = 0;      // plans signed, and N pressed, so far
    double stepAt_ = 0, seenMinute_ = 0;
    // lead.cpp: a battle worth seeing, and the way down to it and back
    struct Flight { Spot a{}, b{}; double w0 = 1, w1 = 1, far = 0, r0 = 0, all = 0, begun = 0, lasts = 1; bool on = false; static constexpr double kBend = 1.3; void go(Spot, double, Spot, double, double now), where(double now, Spot&, double& high) const; };
    struct Leading {
        enum Stage { Quiet, Asked, Called, Coming, There, Over } stage = Quiet;         // Called: he comes, the battle is being opened; Coming: the clock runs on to its hour
        Meeting meeting;
        std::string say, below, who, place;
        double since = 0, from = 0, high = 0;                   // seconds of the program; the minute he came
        int table = -1, men = 0, tanks = 0, prisoners = 0, company = -1;        // company: the one the map goes with
        Flight flight;
        int tour = 0;                                           // the first half minute there: 1 the ground, 2 his men, 3 the enemy; 0 over, or he has taken the map
        double next = 0;                                        // when it goes on
        Spot him{};                                             // where of the enemy somebody is known, and who
        std::string foe;
        Spot eye{};
        int hands = 0, sent = 0;                                // Game::look.hands and .sent when he said yes
        std::shared_ptr<sim::Battle> fought;                    // the battle as it was last seen: what decided it is read from it when it is over
        int told = 0, asked = -1;                               // sim::Decided::Turn: what he has been told of already; the minute it was last looked at
        int threw = 0, threwAt = -10000, hq = -1;               // times he was asked whether all are to go in, and the minute he was asked last; his division's staff in this battle
        std::vector<int> thrown;                                // the battalions he sent, as long as he has not heard what became of them
        int lost[2] = {};                                       // men of both sides, when he sent them
        int32_t aim[2][2] = {};                                 // where the two answers send them, metres of the ground; and whom he was asked about
        std::vector<int> asks;
        std::string where[2];                                   // the places he may send them to; the second empty if there is but one
        bool offer = false;                                     // the slip asks that
        bool open = false;                                      // the slip says how it stands, and the battle goes on
        bool flown = false, free = false, handed = false;       // free: he has taken the map into his own hand; handed: and given the battle back before its end
    } lead_;
    void leadSlip(Paint&, app::Game&), leadWatch(app::View&, app::Game&), leadNo(app::Game&), leadShow(app::View&, app::Game&, Spot ours), leadTour(app::View&, app::Game&);
    bool leadYes(app::View&, app::Game&), leadTo(app::Game&, int unit, int foe, int cell, bool attacked);
    Spot leadPlace(const app::Game&, int& company) const;
    std::vector<int32_t> leadWas_;                              // [division]: the square it attacked an hour ago
    int leadHour_ = 0, leadGap_ = 0, leadSeen_ = -1, leadWar_ = -1;
    int leadTable_ = -1;                                        // the battle he has been taken for the leader of without a slip
    bool leadOn_ = true;                                        // he wants to be asked
    // fight.cpp: the strip at the foot of a battle
    struct Moment {                                             // something that happens, or is about to
        enum Kind { Attack, Next, Forming, Shaking, Broken, Coming, Raid, Fire } kind;
        int at = -1;                                            // the minute; -1: now
        std::string text;
        Spot place;                                             // where to look, on the map
        int company = -1;                                       // whom the map goes with
        int32_t x = 0, y = 0;                                   // where the enemy is, or the place it goes against: metres of the ground
        int weight = 0;
        uint64_t key = 0;                                       // the same matter from minute to minute
        int more = 0, coming = 0, metres = 0;                               // battalions that go with it; companies of theirs that come
        std::vector<int> who = {};                              // the battalions it is about
        bool open = false;                                      // of one that has run: nobody of ours stands near there
    };
    struct Choice { std::string word, name; std::function<void()> act; };
    struct Quest {
        bool on = false;
        std::string say, below, lapse;                          // lapse: what is written in the diary if he says nothing; true then
        Spot at;
        int company = -1, until = 0;
        double since = 0;
        std::vector<Choice> choices;
        std::function<bool(const sim::Battle&)> holds;          // is it still about something? If not it goes without a word
    };
    // aim.cpp: what he has told companies himself, until its end; and who fires at whom
    struct Errand {
        enum Kind : uint8_t { Strike, Go, Guns, Smoke } kind = Go;
        std::vector<int> who;                                   // companies
        int foe = -1, since = 0, until = 0, called = 0, lastSeen = -1, told = -1;       // minutes; told: when it was over
        Spot at;                                                // on the map
        std::string what, says, help;                           // the order; how it stands; what they cannot do
        int aid = -1;                                           // a company that could help
        bool smoke = false, shells = false, over = false;       // these would help too
        int mark = 0, men = 0, machines = 0;                    // 1 well, 2 badly; ours when it began
        std::map<int, int> under = {};                          // of guns: the enemies there, and their men
        double shown = 0;
    };
    struct Shots { float much = 0; int tick = 0, beat = -1; double when = 0; int32_t x = 0, y = 0; };
    struct Effect { std::string word; int much; };              // 0 none .. 4 gone
    struct Advice { enum Kind : uint8_t { None, Shell, Help, Reserve, Back } kind = None; std::string word = {}; int32_t x = 0, y = 0; int company = -1, foe = -1; };       // metres of the ground
    struct Watching {
        int table = -1, tick = -1, hq = -1;                     // hq: the staff he speaks to
        sim::Battle::Outlook look;                              // all that is said of it below the lines: src/sim/outlook.cpp
        int left = -1;                                          // the minute he left the field for the map
        std::vector<Moment> all;                                // those that go on first, then by the hour
        struct Ran { int tick, company; Spot at; };
        std::vector<Ran> ran;                                   // ours that have run, and where they stood
        struct Passed { int at, seen; };
        std::map<uint64_t, Passed> passed;                      // what N has stopped for: the hour it had, and when it was last on the strip
        double ranAt = 0;                                       // when N was last pressed
        // The map goes with a company, until he takes it.
        bool follow = false, arm = false;
        int company = -1, hands = 0, sent = 0, begun = -1;
        uint64_t key = 0;
        Spot eye;
        double since = 0, quiet = 0, last = 0, high = 0;
        std::map<uint64_t, double> been = {};                   // where the map has gone by itself, and when: not to and fro between two places
        Quest quest;
        int asked = -1000, looked = -1, offered = -1000;        // minutes
        int later = -1;                                         // he has put off the attack on this place until then
        int32_t laterX = 0, laterY = 0;
        std::set<std::pair<int, int>> told;
        std::map<int, int> came;
        std::vector<Errand> errands;                                // the last one behind
        std::map<std::pair<int, int>, Shots> aims;                // who fires at whom: companies; a target below 0 is a place
        std::map<int, int> were;                                // vehicles that ran when the fire on them began
        int reserved = -10000;                                  // when a reserve was last sent on the staff's word
        int shotAt = -1, first = -1, errandsAt = -1;              // first: the company that has just met him, for N
        Advice advice;                                          // about the worst of the lines
        std::map<int, int> shot;                                // battalions, and when one of theirs last fired at somebody or was fired at
    } watching_;
    std::string names(const app::Game&, const std::vector<int>& companies) const, foeName(const app::Game&, int company) const;
    Effect effect(const app::Game&, int company) const;
    int helper(const app::Game&, int foe, const std::vector<int>& but, bool against) const;       // the nearest of ours that could go in beside them; against: that has something against him
    void strikeAt(app::Game&, std::vector<int> who, int foe, bool more = false), sendTo(app::Game&, Spot), errand(app::Game&, Errand), errands(app::Game&), stay();
    Advice remedy(const app::Game&, const Moment&) const;
    bool helps(const app::Game&, int company, int foe) const, shelled(const app::Game&, int company) const;
    void follow(app::Game&, const Advice&), drawPointing(Paint&, app::Game&);
    bool smokeOn(app::Game&, int32_t x, int32_t y), diveOn(app::Game&, int32_t x, int32_t y);
    int allowed(const app::Game&, int32_t& x, int32_t& y) const;    // moves the place away from our own men, half a kilometre at most; how far, -1: there is none
    void fireHour(const app::Game&), drawFire(Paint&, app::Game&);
    bool aimTag(const app::Game&, std::string& a, std::string& b, uint32_t& ink);
    bool aimKey_ = false, aimsOn_ = false;                      // X is held; the sign at the foot is pressed
    struct { int foe = -1; std::vector<int> who; double at = 0; std::string says; } aimed_;
    void moments(const app::Game&), watchMoment(app::Game&, const Moment&, bool back), fightFollow(app::Game&), fightAsk(app::Game&), fightStrip(Paint&, app::Game&), drawMoments(Paint&, app::Game&);
    bool fightRuns(app::Game&, double gone);
    void fightOff(app::Game&, int hq), fightStand(app::Game&, int hq, bool yes), fightBack(app::Game&, int hq);
    int staffHere(const app::Game&) const;
    void fightAway(app::Game&);
    sim::Battle* tell(app::Game&);
    void fightReset(const app::Game&);                          // another battle, another war, or this one as it was before: nothing of what the strip knows holds
    std::string place(const app::Game&, int32_t x, int32_t y) const, name_(const app::Game&, int battalion) const;
    std::string shoots(const app::Game&, int minutes) const;   // what is left after this shoot, and what a night brings
    sim::Battle::Shoot shootAt(const app::Game&, int32_t x, int32_t y) const;     // twenty minutes on this place, if he says so now
    bool gunsOn(app::Game&, int32_t x, int32_t y), sendReserve(app::Game&, int32_t x, int32_t y);
    // calls.cpp
    void call(app::Game&, const std::string& what, const std::string& answer, Spot at, Open opens = Nothing);
    std::string follows(const app::Game&, int battalion) const;                 // "It tries again at 10:20."
    bool goToCall(app::View&, app::Game&);
    bool goBack(app::Game&);
    bool toFront(app::Game&);
    int fightTop_ = 0;                                          // of the list of fights: the first that is shown
    void runOn(app::Game&);
    void stopRun(app::Game&, const std::string& why);
    void watchRun(app::Game&);
    // quiet.cpp: N on the map, days and weeks until something needs him
    struct Run {
        bool on = false, byDay = false;                         // byDay: a front of his moves, or one of his divisions attacks: no more than a day at a time
        int from = 0, until = 0, seen = -1;                     // hours of the calendar: begun, at most, last looked at
        size_t news = 0;                                        // news_ before it began
        std::set<std::string> asked;                            // questions that lay open then
        std::map<int, int> marks;                               // [day]: the weight of what it brought
        size_t lines = 0;                                       // of the diary, on the paper
        double shown = 0;                                       // the day on the paper: it follows the clock, which goes by jerks
    } run_;
    Quiet quiet_;
    std::set<std::string> signed_;                              // what the answers to the questions he had read like as news
    int savedAt_ = -1;                                          // the hour of the last save by itself while the days go by
    void runDays(app::Game&), everyHour(app::Game&), endDays(app::Game&, const std::string& why, int cell = -1, bool said = false);
    bool stayHand(app::Game&, const SDL_Event&);
    bool daysSlip(Paint&, app::Game&);
    void daysTab(Paint&, app::Game&);
    int rings_ = 0;                                             // calls so far
    double calledAt_ = -100;                                    // the last slip from the field that did not hold the clock
    std::string wireSays_;                                      // who does what about it
    Spot callAt_{}, back_{};                                    // of the last call; where one was before following it
    double backDist_ = 0, onFrom_ = -1;                         // onFrom_: the minute N was pressed
    size_t onNotes_ = 0, onPapers_ = 0;
    int onOrders_ = 0, onLosses_ = 0, onTable_ = -1;
    size_t onSize_ = 0;
    std::string wire_;                                          // why the clock was held
    Spot wireAt_{};
    double wiredAt_ = -100, time_ = 0;
    int wireTick_ = 0;
    double paceWas_ = 1;
    std::string paceSaid_;                                      // for tests
    std::string hint_;                                         // what a button would do besides; for one frame
    std::string refusal_;                                       // a word at the pointer, for a moment
    double refusedAt_ = -10;
    int lastTick_ = -1;
    bool fought_ = false;
    // desk.cpp: the front page, saving and opening, settings, and decisions of state
    enum Page { NoPage, Menu, Saves, Settings, Credits, KeyPage, Starts };
    void modals(Paint&, app::Game&);                           // whatever waits for an answer, on top of everything
    void menuSheet(Paint&, app::Game&);
    void savesPage(Paint&, app::Game&, Rect);
    void settingsPage(Paint&, app::Game&, Rect);
    void keysPage(Paint&, app::Game&, Rect);
    int asks_ = -1;                                            // the key that waits for a new place
    bool fresh_ = false;                                       // a setting that needs a new start has been changed
    void creditsPage(Paint&, Rect);                            // data/CREDITS.md: whoever's licence asks to be named
    std::vector<std::string> credits_;
    int creditsTop_ = 0;
    void openMenu() { menu_ = Menu, saved_.clear(), savesTop_ = 0, saidSaved_.clear(); }        // over a war: what was read of the disk may be old
    bool menuKey(int key, app::Game&);
    bool modal() const { return menu_ || seat_.open || seaPage_ || airPage_ || (!stories_.empty() && stories_[0].open) || works_.open || lab_.open || intel_.open || tonight_ || person_.open || couldOpen_ || pathsOpen_ || abroad_.ally || ordersOpen_ || day_ || morning_ || end_ || !open_.empty() || attack_ > 0; }
    void opened(app::Game&);                                    // the view after a war has been read from a file
    std::string summary(const app::Game&) const;               // of this moment, for the list of saves
    bool autosave(app::Game&, const std::string& name);         // false: it could not be written
    bool parting(app::Game&), leave(app::Game&);                // false: not yet, he is told why
    bool warned_ = false;
    void readSettings(app::Game&);
    void writeSettings(const app::Game&) const;
    void decisions(app::Game&);                                // the papers the interface writes itself, out of the war's timeline
    app::Paper attackPaper(app::Game&, const std::vector<int>& turns) const;
    app::Paper westPaper(app::Game&);
    bool westOpen(const app::Game&) const, westAgain(const app::Game&) const;        // whether there is still anything to ask; he left it for the spring, and it is spring, or he asks for it
    bool westWant_ = false;                                    // he has: it opens as soon as it is written
    int westFrom_ = -1;                                        // the hour the paper first lay there; saved
    int westAt_ = -1, west_[2] = {}, westThere_[2] = {}, westAll_ = 0;       // the days it offers, and how many divisions are there by then
    void desk(app::Game&);                                     // Game::papers: what is new, what is due
    void traySheet(Paint&, app::Game&);
    // record.cpp: papers that are only read
    void records(app::Game&), foundThere(app::Game&);
    void readSheet(Paint&, app::Game&, const app::Paper&);
    void drawRecord(Paint&, app::Game&);
    void recordTag(const app::Game&, std::string& a, std::string& b) const;
    int readTop_ = 0, remembered_ = -1;                         // the first line shown; the entry of the record under the pointer
    void paperSheet(Paint&, app::Game&);
    std::string open_, wirePaper_;                             // the paper being read; the one the slip under the clock leads to
    std::map<std::string, int> put_;                           // seen: 1 heard of, 2 told that it is due
    int wroteAt_ = -1;                                         // the hour
    int choice_ = -1;                                          // the answer pointed at
    static constexpr int kWestDecided = 1 << 20;               // in decided_, beside the timeline's numbers; and with a day added: put off again on that day
    void attackSheet(Paint&, app::Game&);
    // diplomacy.cpp: the other countries, the page of one of them, and the map as a picture of who stands how to it
    void countriesPage(Paint&, app::Game&, Rect), landSheet(Paint&, app::Game&), landsTell(app::Game&);
    void landShow(app::Game&, int country);                     // turns the earth to it, if it lies beyond the chart
    bool landFar_ = false;                                      // it has been
    void openLand(app::Game&, int country);                     // his own: 0
    bool landAt(app::View&, app::Game&, float x, float y, int& country) const;
    bool landTag(Paint&, app::Game&);                           // under the pointer: who that is, how it stands, and why
    int landOf(const app::Game&) const;                         // whose page lies there
    double landBack_[3] = {};                                   // where the map was before all of Europe was shown
    int landHands_ = -1, landRows_ = 12;                        // rows of the list
    int land_ = 0, landsAt_ = -1, landsFor_ = -1, landTop_ = 0; // country; the hour and the country for which this was made:
    std::string landShort_;                                     // of a land under another: whose it is, in two words
    int landLines_ = 0;                                         // of the record that are about it
    void landDress(const app::Game& g);                // record.cpp
    void landRecord(app::Game& g);
    campaign::CountryPage landPage_;
    std::vector<campaign::Deed> deeds_;                         // what he can do with it
    std::string deedGroup_;                                     // whose deeds lie open: Deed::group
    int deed_ = -1;                                             // the one he looks at
    std::string deedSaid_;                                      // what came of the last
    bool landAll_ = false;                                      // the list shows those too with whom it has nothing
    int wireLand_ = 0;                                          // whose page the slip leads to
    std::string couldWant_;                                     // which one lies open when "What we could do" is opened from a page
    std::set<int> landHeard_;                                   // answers he has had a slip for
    void landsHear(app::Game&);
    std::vector<states::Tie> ties_;                             // [country]
    // table.cpp: the peace table. `ours` is the draft in his hand, `laid` what lies there; the others' answers are to his.
    struct Plot { int land = -1; std::vector<int> cells; std::vector<std::vector<Spot>> rings; Spot mid; };
    struct Seat {
        bool open = false, aside = false, sure = false, sail = false;         // aside: he looks at the map, and a slip leads back
        int id = 0, round = -1, about = -1, who = -1, land = -1, over = -1, top = 0, read = 0;       // about, who: powers; whose terms, whose page; land, over: rows of lands.tsv; chosen, under the pointer
        peace::Table t;
        peace::Draft ours, laid;
        std::vector<peace::Answer> answers;
        std::vector<Plot> plots;
        std::vector<uint8_t> zone;                              // [square]: where foreign troops would stay
        uint8_t zoneOf = 0;
        Rect at{};                                              // where the slip of a land lies
    } seat_;
    int ourPower(const app::Game&) const;
    void seatTell(app::Game&), seatThink(const app::Game&), seatLands(const app::Game&), seatColours(app::Game&), seatChange(app::Game&, const peace::Article&, bool gone);
    void seatPage(Paint&, app::Game&), seatMap(Paint&, app::Game&, Rect map), seatList(Paint&, app::Game&, Rect), seatPaper(Paint&, app::Game&, Rect), seatLand(Paint&, app::Game&, Rect map);
    int menu_ = NoPage;
    bool begun_ = true, countries_ = false;                    // a war is under way behind the menu; the left paper shows countries
    int attack_ = 0;                                           // the country asked about
    std::vector<int> decided_;
    std::vector<app::Game::Saved> saved_;
    std::string saidSaved_;
    int savesTop_ = 0, countryTop_ = 0;
    int arrived_ = -1;                                         // the battle that came with an opened file: the view is the file's
    double lookX_ = 0, lookY_ = 0, lookDist_ = 1e6;            // where the camera is
    int battle_ = 0;                                            // Game::battles, of the one these papers are about
    int forceTop_ = 0;                                          // first line of the order of battle that is shown
    scenario::Result result_{};                                 // of the day at Mokra
    bool day_ = false, dayShown_ = false, crossed_ = false;
    Rect force_{}, unit_{}, diary_{}, slip_{};
    float unitLeast_ = 0;                                       // the height the sheet of what is in hand needs without its list, last frame: the list of armies ends above it
    std::vector<Rect> taken_;                                   // by labels on the map
};
}  // namespace ui
