// The player's table: the map with orders and plans drawn on it, and the papers around it.
#pragma once
#include "paint.hpp"
#include "words.hpp"
#include <functional>
#include <map>

namespace ui {

class Ui : public app::Layer {
public:
    void init(app::View&, app::Game&) override;
    bool event(const SDL_Event&, app::View&, app::Game&) override;
    void update(app::View&, app::Game&) override;
    void under(app::View&, app::Game&) override;
    void overlay(app::View&, app::Game&) override;

private:
    // ui.cpp: input and state
    enum class Tool { None, Move, Attack, PlanAttack, PlanHold, PlanReserve, Shells, Smoke };
    enum Grip { NoGrip, Objective, Start, Width, Watch, Fire };
    struct Hot { Rect r; std::function<void()> click; std::function<void(int)> wheel; std::string name = {}; };     // live places on the papers, made as they are drawn
    void reset(app::View&, app::Game&);
    bool down(float x, float y, int button, app::View&, app::Game&);
    bool up(float x, float y, int button, int clicks, app::View&, app::Game&);
    bool key(int scancode, int key, app::View&, app::Game&);
    const Hot* hot(float x, float y) const;
    std::vector<int> unitsAt(app::View&, const app::Game&, float x, float y) const;        // one, or all that share a counter
    static bool marked(const app::Game&, int company);        // shown by a counter now
    Spot where(const app::Game&, int company) const;           // now, between two ticks
    bool visible(const app::Game&, const sim::Company&) const;
    std::vector<int> able(const app::Game&) const;             // of those selected, the ones that can take an order
    void command(app::Game&, sim::Order, Spot);
    void halt(app::Game&);
    void fallBack(app::Game&);
    void release(app::Game&);
    void select(app::Game&, std::vector<int> who, bool add);
    void selectBattalion(app::Game&, int battalion, bool add);
    void note(int tick, std::string text, int mark, Spot at);
    // What may hold the clock: nothing, slower, stop.
    enum Happening { AttackBegins, ObjectiveTaken, ThrownBack, CompanyBreaks, EnemySeen, NothingToDo, kHappenings };
    void happens(app::Game&, Happening, const std::string& text, Spot at);
    void publish(app::View&, app::Game&);                       // names of places on the screen, for tests
    void watch(app::Game&);
    void speed(app::Game&, int step);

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
    void unitSheet(Paint&, app::Game&);
    void companySheet(Paint&, app::Game&, int company);
    void groupSheet(Paint&, app::Game&);
    void buttons(Paint&, app::Game&, Rect r);
    void diarySheet(Paint&, app::Game&);
    void eventsPage(Paint&, app::Game&);                       // which events hold the clock
    void telegram(Paint&, app::Game&);
    void planSheet(Paint&, app::Game&);
    void fireSheet(Paint&, app::Game&);
    void staffSheet(Paint&, app::Game&);                       // what the staff proposes, if it does
    void daySheet(Paint&, app::Game&);
    void leaveSheet(Paint&, app::Game&);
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
    int holds_[kHappenings] = {0, 1, 1, 0, 0, 0};                // 0 go on, 1 slow down, 2 stop
    bool choosing_ = false;                                     // the diary shows the page for that
    std::vector<uint8_t> idle_;
    std::string wire_;                                          // why the clock was held
    Spot wireAt_{};
    double wiredAt_ = -100, time_ = 0;
    int wireTick_ = 0;
    std::string refusal_;                                       // a word at the pointer, for a moment
    double refusedAt_ = -10;
    int lastTick_ = -1;
    bool day_ = false, dayShown_ = false, leave_ = false, crossed_ = false;
    Rect force_{}, unit_{}, diary_{}, slip_{};
    std::vector<Rect> taken_;                                   // by labels on the map
};
}  // namespace ui
