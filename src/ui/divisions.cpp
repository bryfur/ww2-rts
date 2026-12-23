// The kinds of division: what each is made of and worth, side by side; a new one raised, one that is there turned into it (economy.cpp).
#include "ui.hpp"
#include "campaign/campaign.hpp"
#include "sound/cue.hpp"
#include "words.hpp"
#include <algorithm>
#include <cmath>

namespace ui {
using namespace nation;

void Ui::divisionsPage(Paint& p, app::Game& g, Rect r) {
    campaign::Country* k = booksOf(g);
    const Economy& eco = k->economy;
    const Data& d = *k->files->data;
    const float s = p.s, l = std::max(1.0f, s), mid = std::floor(r.x0 + (r.x1 - r.x0) * 0.5f), wide = mid - 24 * s;
    std::vector<int> kinds, raise;
    for (auto& w : wants(eco)) for (auto& o : w.of) if (o.kind == Work::Raise) raise.push_back(o.what);
    for (size_t i = 0; i < d.types.size(); ++i) if (d.types[i].division && d.types[i].id != "garrison" && (eco.divisions(int(i)) > 0 || std::find(raise.begin(), raise.end(), int(i)) != raise.end())) kinds.push_back(int(i));
    if (std::find(kinds.begin(), kinds.end(), works_.kind) == kinds.end()) works_.kind = raise.empty() ? kinds.empty() ? -1 : kinds[0] : raise[0];
    if (works_.kind < 0) return;
    p.sign(r.x0 + 330 * s, r.y0 + 10 * s, "we have", 12, kFaint, Right), p.sign(wide, r.y0 + 10 * s, "being made up", 12, kFaint, Right);
    float y = r.y0 + 18 * s;
    for (int i : kinds) {
        const Rect at{r.x0 - 8 * s, y, wide + 6 * s, y + 38 * s};
        if (works_.kind == i) p.t.box(at.x0, at.y0, at.x1, at.y1, kWash); else if (over(at)) p.t.box(at.x0, at.y0, at.x1, at.y1, alpha(kInk, 0.07f));
        int home = 0;
        for (auto& f : eco.formations()) home += f.type == i && (f.stage == Formation::Forming || f.stage == Formation::Refit) && !(eco.peace() && d.types[size_t(i)].wave);
        p.type(r.x0, y + 24 * s, noun(d, i), 15, works_.kind == i ? kBlue : kInk);
        p.type(r.x0 + 330 * s, y + 24 * s, std::to_string(eco.divisions(i)), 15, kInk, Right), p.type(wide, y + 24 * s, home ? std::to_string(home) : "-", 15, kInk, Right);
        hots_.push_back({at, [this, i] { works_.kind = i, sound::play(sound::Cue::Paper); }, {}, "kind:" + d.types[size_t(i)].id});
        y += 40 * s;
    }
    p.t.box(mid - 10 * s, r.y0, mid - 10 * s + l, r.y1, alpha(kInk, 0.25f));
    const float x = mid + 6 * s, e = r.x1;
    y = r.y0 + 18 * s;
    const int t = works_.kind;
    p.type(x, y, noun(d, t), 20), y += 24 * s;
    const Pattern& w = d.patterns[size_t(d.coming(t, eco.today()))];
    p.sign(x, y, thousands(w.men) + " men, " + outfit(d, t, eco.today()) + say(". %d weeks to train", d.types[size_t(t)].weeks), 13.5f), y += 24 * s;
    if (std::find(raise.begin(), raise.end(), t) != raise.end()) {
        Work v;
        v.kind = Work::Raise, v.what = t, v.place = works_.towns.empty() ? -1 : works_.towns[0];
        y += orderRow(p, g, x, y, e, "raise", v, "Raise") + 14 * s;
    }
    for (auto& u : g.war->turnable(g.nation)) if (u.what == t) { y += orderRow(p, g, x, y, e, "turn", u, "Turn") + 14 * s; break; }
}
}  // namespace ui
