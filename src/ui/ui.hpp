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
    void overlay(app::View&, app::Game&) override;

private:
    // ui.cpp: input and state
    enum class Tool { None, Move, Attack, PlanAttack, PlanHold, PlanReserve };
    enum Grip { NoGrip, Objective, Start, Width };
    struct Hot { Rect r; std::function<void()> click; std::function<void(int)> wheel; };     // live places on the papers, made as they are drawn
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
    void watch(app::Game&);
    void speed(app::Game&, int step);

    // Plans. A draft is the player's pencil copy; nothing changes until it is approved.
    using Plan = std::vector<sim::Task>;
    int openBattalion(const app::Game&) const;                 // the one whose companies are selected, all of them
    const Plan& plan(const app::Game&, int battalion) const;   // the draft, else what is on its way, else the plan
    Plan& draft(const app::Game&, int battalion);
    bool locked(const app::Game&, int battalion, int task) const;       // over, or too far gone to change
    void shiftTime(app::Game&, bool end, int minutes);
    void sortPlan(const app::Game&, int battalion);
    void addTask(app::Game&, sim::Mission, Spot from, Spot to);
    void removeTask(app::Game&);
    void approve(app::Game&);
    int earliest(const app::Game&, int battalion) const;       // when new orders can be there
    Grip gripAt(app::View&, const app::Game&, float x, float y, int& task) const;
    void drag(app::Game&, Spot);

    // marks.cpp: drawn on the map
    void drawPlans(Paint&, app::Game&);
    void drawTask(Paint&, app::Game&, int battalion, int index, bool chosen);
    void drawOrders(Paint&, app::Game&);
    void drawSelection(Paint&, app::Game&);
    // sheets.cpp: the papers
    void layout(app::View&, app::Game&);
    void clockSheet(Paint&, app::Game&);
    void forceSheet(Paint&, app::Game&);
    void unitSheet(Paint&, app::Game&);
    void companySheet(Paint&, app::Game&, int company);
    void groupSheet(Paint&, app::Game&);
    void buttons(Paint&, app::Game&, Rect r);
    void diarySheet(Paint&, app::Game&);
    void planSheet(Paint&, app::Game&);
    void daySheet(Paint&, app::Game&);
    void leaveSheet(Paint&, app::Game&);
    void tag(Paint&, app::Game&);
    bool button(Paint&, Rect r, const char* word, char key, bool on, std::function<void()> click, uint32_t colour = kInk);
    bool over(Rect r) const { return r.has(mx_, my_) && !busy(); }
    bool busy() const { return boxing_ || grip_ || rightDown_ || drawing_; }

    Words words_;
    std::vector<Hot> hots_;
    float mx_ = -1, my_ = -1, pressX_ = 0, pressY_ = 0;
    uint16_t mod_ = 0;
    bool boxing_ = false, onPaper_ = false, rightDown_ = false, moved_ = false, drawing_ = false, inside_ = false;
    Tool tool_ = Tool::None;
    int group_ = -1;                                            // battalion last picked as a whole
    std::vector<int> groups_[10];

    std::map<int, Plan> drafts_;
    int task_ = -1;                                             // the line of the plan being looked at
    int planOf_ = -1;                                           // and whose it is
    Grip grip_ = NoGrip;
    Spot from_{}, to_{};                                        // an attack being drawn
    bool plans_ = true, papers_ = true;

    struct Note { int tick; std::string text; int mark; Spot at; };     // mark: 1 good, 2 bad, 3 seen
    std::vector<Note> notes_;
    size_t heard_ = 0;
    std::vector<int16_t> known_;
    int scroll_ = 0;
    std::string refusal_;                                       // a word at the pointer, for a moment
    double refusedAt_ = -10;
    int lastTick_ = -1;
    bool day_ = false, dayShown_ = false, leave_ = false, crossed_ = false;
    Rect force_{}, unit_{}, diary_{}, slip_{};
    std::vector<Rect> taken_;                                   // by labels on the map
};
}  // namespace ui
