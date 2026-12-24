// Help without war: guns and aircraft for another, given, sold or for bases; volunteers; goods that are bought by treaty and come over real lanes; and trade that is stopped. What is agreed leaves the
// one country's stores and arrives in the other's. docs/peace.md, section 5
#include "campaign.hpp"
#include <algorithm>

namespace campaign {
using states::bit;
const char* words(Help::Goods g) { static const char* const w[] = {"guns", "aircraft", "volunteers", "goods"}; return w[int(g)]; }

// The way for what one sends the other: days, and how much of it comes through, thousandths. 0 days: there is none.
Campaign::Lane Campaign::laneTo(uint8_t from, uint8_t to) const {
    Lane l;
    const int a = seat(from), b = seat(to);
    if (const bool x = beyondOf(from) != nullptr, y = beyondOf(to) != nullptr; x || y) {          // over an ocean: as safe as the seas are for the one that lies on the chart
        if ((!x && a < 0) || (!y && b < 0) || !(l.days = voyage(from, to))) return {};
        l.sea = true, l.safe = 1000;
        if (x && y) return l;
        const uint8_t near = x ? to : from;
        bool shore = false;
        for (int c : ground->landCells) if (owner[size_t(c)] == near && !shore) for (int d : {0, 2, 4, 6}) if (const int o = ground->step(c, d); o >= 0 && !ground->land[size_t(o)]) shore = true;
        if (!shore) return {};
        int64_t all = 0, open = 0;
        if (sea.book) for (size_t k = 0; k < sea.book->routes.size() && k < sea.traffic.size(); ++k) if (const auto& r = sea.book->routes[k]; r.nations[0] == near || r.nations[1] == near) {
            const auto& t = sea.traffic[k];
            all += r.ships, open += int64_t(r.ships) * (t.why == uint8_t(navy::Stop::Ice) ? 1000 : t.open) / 1000 * (t.passed + t.sunk > 20 ? t.passed * 1000 / (t.passed + t.sunk) : 1000) / 1000;
        }
        if (all) l.safe = int(open * 1000 / all);
        return l;
    }
    if (a < 0 || b < 0) return l;
    // Over land, if everybody between lets it pass: nobody who is at war himself, none who fights one of the two or is on bad terms with him, unless he is their friend. A walk over the squares.
    // Polish coal for France does not cross Germany on the morning of the first of September 1939, though nobody has declared war yet: it goes by Gdynia.
    if (ground->byLand(a, b)) {
        states::States s;                                       // as everybody can see it today: also in a war that was opened from a file a moment ago
        std::vector<int8_t> bars(nations.size(), -1);           // [country]: worked out when the walk first comes to its border
        auto shut = [&](uint8_t n) {
            if (!n || n == from || n == to) return n && enemies(from, to);
            int8_t& v = bars[n];
            if (v >= 0) return v > 0;
            v = enemies(from, n) || enemies(to, n);
            if (v || friends(from, n) || friends(to, n)) return v > 0;
            if (nations[n].foes) return (v = 1) > 0;
            if (const int p = cabinets ? cabinets.power[n] : -1; p >= 0 && !nations[n].fallen) for (uint8_t of : {from, to}) if (const int q = cabinets.power[of]; q >= 0) {
                if (!s.data) s = cabinets.states, s.show(view());
                if (const auto bond = s.tie(p, q).bond; bond == states::Bond::Hostile || bond == states::Bond::War) v = 1;
            }
            return v > 0;
        };
        std::vector<int16_t> far(ground->size(), -1);
        std::vector<int> now{a}, next;
        far[size_t(a)] = 0;
        for (int step = 1; !now.empty() && far[size_t(b)] < 0 && step < 280; ++step, now.swap(next)) {          // round half of Europe by rail, 2,200 km and more, nobody sends ore: that goes by ship
            next.clear();
            for (int c : now) for (int d : {0, 2, 4, 6}) if (const int o = ground->step(c, d); o >= 0 && ground->land[size_t(o)] && far[size_t(o)] < 0) {
                if (shut(owner[size_t(o)])) continue;
                far[size_t(o)] = int16_t(step), next.push_back(o);
            }
        }
        if (far[size_t(b)] >= 0) { l.days = 3 + far[size_t(b)] * 8 / 300, l.safe = 1000; return l; }
    }
    // By sea: along the way of the ships between the two if they have one, else as safe as the seas are for the sender.
    auto coast = [&](uint8_t n) { for (int c : ground->landCells) if (owner[size_t(c)] == n) for (int d : {0, 2, 4, 6}) if (const int o = ground->step(c, d); o >= 0 && !ground->land[size_t(o)]) return true; return false; };
    if (!coast(from) || !coast(to)) return l;
    l.days = 12, l.sea = true, l.safe = 1000;
    int64_t all = 0, open = 0;
    if (sea.book) for (size_t k = 0; k < sea.book->routes.size() && k < sea.traffic.size(); ++k) {
        const auto& r = sea.book->routes[k];
        const bool his = (r.nations[0] == from && r.nations[1] == to) || (r.nations[0] == to && r.nations[1] == from), one = r.nations[0] == from || r.nations[1] == from || r.nations[0] == to || r.nations[1] == to;
        if (!one) continue;
        const int w = r.ships * (his ? 20 : 1), sails = sea.traffic[k].why == uint8_t(navy::Stop::Ice) ? 1000 : sea.traffic[k].open;
        const auto& t = sea.traffic[k];
        all += w, open += int64_t(w) * sails / 1000 * (t.passed + t.sunk > 20 ? t.passed * 1000 / (t.passed + t.sunk) : 1000) / 1000;
    }
    if (all) l.safe = int(open * 1000 / all);
    return l;
}

// What speaks for it in the eyes of whoever would give, tenths of points; from 0 on he gives. The same scales as in Diplomacy.
std::vector<states::Cause> Campaign::wouldGive(uint8_t from, uint8_t to, Help::Goods what, Help::Price price) const {
    std::vector<states::Cause> l;
    const int p = cabinets.power[from], o = cabinets.power[to];
    if (p < 0 || o < 0) return l;
    states::States s = cabinets.states;
    const states::View w = view();
    s.show(w);
    auto add = [&](int weight, std::string text) { if (weight) l.push_back({weight, std::move(text), false}); };
    const bool me = from == player;
    const std::string it = me ? "we" : "it", its = me ? "our" : "its", him = s.us(o), The = me ? "We" : "It";
    int foe = -1;
    for (size_t q = 0; q < cabinets.nation.size(); ++q) if (const uint8_t n = cabinets.nation[q]; n && enemies(to, n) && !nations[n].fallen && (foe < 0 || w.side[q].day30 > w.side[foe].day30)) foe = int(q);
    if (foe < 0 && (foe = s.dreads(o)) >= 0 && friends(to, cabinets.nation[size_t(foe)])) foe = -1;
    add(s.word(p, o, foe) * 10, (o == s.player ? std::string("Our fate") : "The fate of " + him) + " matters to " + (me ? "us" : "it"));
    if (foe >= 0) add(s.alarm(p, foe) / 4, The + (me ? " do" : " does") + " not trust " + s.us(foe));
    int beside = -1;                                            // whom it fears most of those he fights beside
    for (size_t q = 0; q < cabinets.nation.size(); ++q) if (const uint8_t n = cabinets.nation[q]; n && n != to && n != from && friends(to, n) && !friends(from, n) && !nations[n].fallen && (nations[to].foes & nations[n].foes) && (beside < 0 || s.alarm(p, int(q)) > s.alarm(p, beside))) beside = int(q);
    if (beside >= 0) add(-s.alarm(p, beside) / 3, (o == s.player ? std::string("We fight") : s.The(o) + " fights") + " beside " + s.us(beside));
    add(cabinets.data->powers[size_t(p)].abroad * 2, The + (me ? " are" : " is") + " readier than most to help others");
    if (nations[from].foes) { const bool same = bool(nations[from].foes & nations[to].foes); add(same ? -90 : -280, same ? The + (me ? " need" : " needs") + " " + its + " weapons in the same war" : The + (me ? " have" : " has") + " " + its + " own war"); }
    else if (what == Help::Volunteers) add(-60, "Men who go are missing at home");
    for (auto& g : cabinets.data->grounds) if (g.power == p && g.about == p && s.holds(g.needs)) add(-g.size * (price == Help::Sold ? 1 : 3), g.text);
    if (what != Help::Volunteers) add(price == Help::Sold ? 90 : price == Help::Bases ? 130 : 0, price == Help::Sold ? The + (me ? " are" : " is") + " paid for it" : The + (me ? " get" : " gets") + " bases for it");
    if (foe >= 0 && !nations[from].foes.has(cabinets.nation[size_t(foe)]) && w.side[foe].day30 > 2 * w.side[p].day30 && w.near[p].has(foe)) add(-60, The + (me ? " do" : " does") + " not want to anger " + s.us(foe));
    if (s.trusts(p, o) < 0) add(s.trusts(p, o) / 2, The + (me ? " do" : " does") + " not rely on " + him);
    add(-170, "Nobody gives his weapons away gladly");
    if (what != Help::Volunteers) if (const Trade t = armsLaw(from, to); t != Trade::Free) {
        const bool needs = s.word(p, o, foe) >= 12;             // whose fate matters to it
        add(t == Trade::Never || (t == Trade::Cash && price != Help::Sold) ? -900 : t == Trade::Credit ? needs ? 220 : -300 : 0,
            t == Trade::Never ? "Its law forbids it to sell arms to whoever is at war" : t == Trade::Cash ? "Its law asks for cash, and for the buyer's own ships" : needs ? "Its parliament has voted arms for those whose fall it cannot afford" : "Its arms go to those whose fall it cannot afford");
    }
    std::stable_sort(l.begin(), l.end(), [](auto& a, auto& b) { return std::abs(a.weight) > std::abs(b.weight); });
    return l;
}
bool Campaign::mayHelp(uint8_t from, uint8_t to, Help::Goods what, std::string* why) const {
    auto no = [&](const char* w) { if (why) *why = w; return false; };
    if (from == to || !affairs || enemies(from, to) || nations[from].fallen || nations[to].fallen) return no("That is not possible today");
    for (auto& h : affairs.help) if (h.from == from && h.to == to && h.what == what && h.until > hour / 24) return no("It is on its way already");
    if (const Beyond* w = beyondOf(from); w && !w->arms && what != Help::Volunteers) return no("It makes no arms of its own");
    if (what == Help::Volunteers && !nations[to].foes) return no("It is not at war");
    if (what == Help::Volunteers && nations[from].foes & nations[to].foes) return no("The two fight the same war already");
    if (!laneTo(from, to).days) return no("There is no way there");
    return true;
}
bool Campaign::help(uint8_t from, uint8_t to, Help::Goods what, Help::Price price) {
    if (!mayHelp(from, to, what)) return false;
    const auto& k = cabinets;
    Help h;
    h.from = from, h.to = to, h.what = what, h.price = price, h.since = hour / 24, h.until = h.since + (what == Help::Volunteers ? 40 : 360);
    affairs.help.push_back(h);
    states::States& s = cabinets.states;
    for (size_t q = 0; q < k.nation.size(); ++q) if (const uint8_t n = k.nation[q]; n && enemies(to, n) && !enemies(from, n) && !nations[n].fallen) s.anger(int(q), k.power[from], what == Help::Volunteers ? 60 : price == Help::Sold ? 20 : 40);
    s.anger(k.power[to], k.power[from], price == Help::Given ? -60 : -30);
    if (price == Help::Bases) allow(to, from, true);
    static const char* const how[] = {" sends ", " sells ", " sends "};
    say(Event::Note, from, -1, from == player || to == player ? 2 : 1, s.The(k.power[from]) + (what == Help::Volunteers ? std::string(" lets volunteers go to ") + s.the(k.power[to]) : how[int(price)] + std::string(words(what)) + " to " + s.the(k.power[to]) + (price == Help::Bases ? ", and may use its harbours and airfields for it" : ""))).other = to;
    return true;
}

// Once a day: what leaves, what arrives, and what lies at the bottom of the sea.
void Campaign::helpers() {
    const int today = hour / 24;
    for (size_t i = 0; i < affairs.help.size(); ++i) {
        Help& h = affairs.help[i];
        if (nations[h.from].fallen || nations[h.to].fallen || enemies(h.from, h.to)) h.until = std::min(h.until, today);
        const int age = today - h.since;
        if (today < h.until && age % 10 == 3) {
            const Lane l = laneTo(h.from, h.to);
            int n = 0;
            if (!l.days) { h.until = today; continue; }
            if (h.what == Help::Guns) {                          // out of the batteries that stand at no front, a few from each
                if (Country* b = books(h.from); b && b->guns >= 40000) n = 40, b->guns -= 40000;
                else {
                    int all = 0;
                    for (Unit& u : units) if (u.nation == h.from && !u.gone_()) { all += types[size_t(u.type)].guns; if (n < 40 && u.guns > types[size_t(u.type)].guns * 6 / 10 && u.guns > 4 && u.assault < 0) --u.guns, ++n; }
                    if (const Beyond* w = beyondOf(h.from)) n = std::clamp(w->men / 5000, 4, 40);
                    else if (!n && h.from != player) n = std::clamp(all / 150, 4, 40);       // whose army is at home on its peace footing has them in its depots
                }
            } else if (h.what == Help::Aircraft) {
                for (Wing& w : wings) if (n < 12 && w.nation == h.from && (w.role == Role::Fighter || w.role == Role::Bomber) && w.ready > 8) { const int out = std::min(3, 12 - n); w.planes = int16_t(w.planes - out), w.ready = int16_t(w.ready - out), n += out; }
                if (const Beyond* w = beyondOf(h.from); w && w->planes >= 200) n = 12;
            } else if (h.what == Help::Volunteers && !h.sent) {     // men out of the depots: a brigade
                n = std::clamp(nations[h.from].start / 60, 1500, 9000);
            }
            if (!n) continue;
            h.sent += n;
            const int through = h.what == Help::Volunteers ? n : n * l.safe / 1000;
            h.lost += n - through;
            h.way.push_back({today + l.days, through});
            if (h.price == Help::Sold) {
                const int64_t price = int64_t(n) * (h.what == Help::Guns ? 40 : 180);          // thousands of Reichsmark, about: a field gun, an aircraft
                if (Country* b = books(h.from)) b->economy.gain(price);
                if (Country* b = books(h.to)) b->economy.gain(-price);
            }
        }
        for (auto& w : h.way) if (w.day <= today && w.n > 0) {
            int n = w.n;
            h.arrived += n, w.n = 0;
            if (h.what == Help::Guns) {
                if (Country* b = books(h.to)) b->guns += int64_t(n) * 1000;
                else {
                    std::vector<int> need;
                    for (size_t u = 0; u < units.size(); ++u) if (const Unit& q = units[u]; q.nation == h.to && !q.gone_() && q.guns < types[size_t(q.type)].guns) need.push_back(int(u));
                    std::stable_sort(need.begin(), need.end(), [&](int a, int b) { return units[size_t(a)].guns * std::max(1, types[size_t(units[size_t(b)].type)].guns) < units[size_t(b)].guns * std::max(1, types[size_t(units[size_t(a)].type)].guns); });
                    for (int round = 0; round < 6 && n > 0; ++round) for (int u : need) if (n > 0 && units[size_t(u)].guns < types[size_t(units[size_t(u)].type)].guns) ++units[size_t(u)].guns, --n;
                }
            } else if (h.what == Help::Aircraft) {
                for (int round = 0; round < 6 && n > 0; ++round) for (Wing& q : wings) if (n > 0 && q.nation == h.to && (q.role == Role::Fighter || q.role == Role::Bomber) && q.planes > 0) ++q.planes, --n;
            } else if (h.what == Help::Volunteers) {
                int like = -1;
                for (size_t u = 0; u < units.size() && like < 0; ++u) if (units[u].nation == h.to && !units[u].gone_() && types[size_t(units[u].type)].kind == Type::Infantry && !types[size_t(units[u].type)].local && types[size_t(units[u].type)].men >= 6000) like = int(u);
                const int cell = seat(h.to) >= 0 ? room(seat(h.to), h.to) : -1;
                if (like >= 0 && cell >= 0) {
                    Unit u;
                    const Type& t = types[size_t(units[size_t(like)].type)];
                    u.id = "volunteers-" + std::to_string(h.from) + "-" + std::to_string(h.since), u.name = "Volunteers from " + cabinets.states.the(cabinets.power[h.from]), u.nation = h.to, u.type = units[size_t(like)].type;
                    u.men = u.start = std::min(n, t.men), u.guns = int16_t(int64_t(t.guns) * u.men / std::max(1, t.men)), u.cell = u.target = cell, u.hq = units[size_t(like)].hq, u.state = State::Ready, u.mission = Mission::Reserve, u.ready = hour, u.experience = 480;
                    nations[h.to].start += u.men;
                    units.push_back(u);
                    for (auto& q : known) if (!q.empty()) q.resize(units.size());
                    say(Event::Arrives, h.to, cell, h.to == player || h.from == player ? 2 : 1, u.name + ", " + std::to_string(u.men / 100 * 100) + " men, have come").other = h.from;
                    rebuild();
                }
            }
        }
        std::erase_if(h.way, [](auto& w) { return !w.n; });
        if (today == h.until && h.what != Help::Volunteers && (h.from == player || h.to == player) && h.arrived) say(Event::Note, h.to, -1, 1, std::to_string(h.arrived) + " " + words(h.what) + " from " + cabinets.states.the(cabinets.power[h.from]) + " have arrived" + (h.lost ? ", and " + std::to_string(h.lost) + " were lost on the way" : "") + ". What was agreed has run out").other = h.from;
    }
    std::erase_if(affairs.help, [&](auto& h) { return today > h.until + 60 && h.way.empty(); });
    // Governments led by the computer: whoever fights an attacker finds out once a month who would give him something, and takes the best of it.
    if (today % 5 == 0) for (size_t q = 0; q < cabinets.nation.size(); ++q) if (const uint8_t to = cabinets.nation[q]; to && nations[to].foes && !nations[to].fallen && (today / 5 + int(q)) % 6 == 0 && (cabinets.states.view().side[q].lost >= 30 || cabinets.states.view().side[q].land >= 10)) {
        int best = 0;
        uint8_t from = 0;
        Help::Goods what = Help::Guns;
        for (size_t p = 0; p < cabinets.nation.size(); ++p) if (const uint8_t n = cabinets.nation[p]; n && n != to && n != player && !nations[n].fallen && !enemies(n, to)) for (auto g : {Help::Guns, Help::Volunteers}) {
            int s = 0;
            if (g == Help::Volunteers && nations[n].foes) continue;
            // In the same war the greater one gives to the smaller, as long as it is not bled itself.
            if (const auto& side = cabinets.states.view().side; (nations[n].foes & nations[to].foes) && (side[p].lost >= 60 || side[q].day30 * 10 > side[p].day30 * 6)) continue;
            for (auto& c : wouldGive(n, to, g, Help::Given)) s += c.weight;
            if (s > best && mayHelp(n, to, g)) best = s, from = n, what = g;
        }
        if (from) help(from, to, what, Help::Given);
    }
    // Goods by treaty come once a month, as far as the ships and trains bring them, and are paid for.
    if (calendar::dateOf(today).day == 1) for (auto& d : affairs.deals) {
        const Lane l = laneTo(d.from, d.to);
        if (!l.days || nations[d.from].fallen || enemies(d.from, d.to)) { d.over = true; continue; }
        const auto& g = affairs.data->goods[size_t(d.good)];
        const int64_t kg = int64_t(g.tons) * l.safe;
        if (Country* b = books(d.to)) { b->economy.seize(nation::Mat(g.mat), kg), b->economy.gain(-kg * g.price / 1000000); d.brought += int32_t(kg / 1000000); }
        if (Country* b = books(d.from)) b->economy.gain(kg * g.price / 1000000);
    }
    std::erase_if(affairs.deals, [](auto& d) { return d.over; });
    // Trade that one of the two has stopped: what comes from there comes no more.
    for (Country* b : {&home}) shutRoutes(*b);
    for (Country& b : lands) shutRoutes(b);
}
void Campaign::shutRoutes(Country& b) {
    if (!b || !b.files || !affairs.data) return;
    for (auto& s : affairs.data->sources) if (const uint8_t from = size_t(s.power) < cabinets.nation.size() ? cabinets.nation[size_t(s.power)] : uint8_t(0); from && s.books == b.id) if (const int r = b.files->data->route(s.route); r >= 0) {
        const bool shut_ = std::any_of(affairs.embargoes.begin(), affairs.embargoes.end(), [&](auto& x) { return (x.by == from && x.on == b.nation) || (x.by == b.nation && x.on == from); });
        if (shut_) b.economy.flow(r, 0); else if (b.files->data->routes[size_t(r)].sea.empty() && b.economy.sailed(r)) b.economy.flow(r, 1000);
    }
}
std::vector<states::Cause> Campaign::wouldSell(int good, uint8_t to) const {
    std::vector<states::Cause> l;
    const auto& g = affairs.data->goods[size_t(good)];
    const uint8_t from = cabinets.nation[size_t(g.from)];
    states::States s = cabinets.states;
    s.show(view());
    const int p = g.from, o = cabinets.power[to];
    auto add = [&](int weight, std::string text) { if (weight) l.push_back({weight, std::move(text), false}); };
    add(120, "It is paid for, and its trade needs the money");
    add(-s.alarm(p, o) / 3, "It is wary of " + s.us(o));
    if (nations[from].foes & nations[to].foes) add(80, "The two fight the same war");
    else if (nations[from].foes) add(-90, "It needs what it has for its own war");
    for (size_t n = 1; n < nations.size(); ++n) if (enemies(to, uint8_t(n)) && cabinets.power[n] >= 0 && !nations[n].fallen && s.word(p, cabinets.power[n], o) >= 12) { add(-300, "It has given " + s.the(cabinets.power[n]) + " its word"); break; }
    if (s.trusts(p, o) < 0) add(s.trusts(p, o) / 3, "It does not rely on " + s.us(o));
    std::stable_sort(l.begin(), l.end(), [](auto& a, auto& b) { return std::abs(a.weight) > std::abs(b.weight); });
    return l;
}
bool Campaign::buy(int good, uint8_t to) {
    if (!affairs || good < 0 || size_t(good) >= affairs.data->goods.size()) return false;
    const auto& g = affairs.data->goods[size_t(good)];
    const uint8_t from = cabinets.nation[size_t(g.from)];
    if (!from || enemies(from, to) || embargoed(from, to) || embargoed(to, from) || std::any_of(affairs.deals.begin(), affairs.deals.end(), [&](auto& d) { return d.good == good && d.to == to && !d.over; }) || !laneTo(from, to).days) return false;
    affairs.deals.push_back({from, to, int16_t(good), hour / 24, 0, false});
    say(Event::Note, from, -1, 1, cabinets.states.The(g.from) + " and " + cabinets.states.the(cabinets.power[to]) + " sign a trade agreement. " + g.text + ", " + std::to_string(g.tons) + " tonnes a month").other = to;
    return true;
}
bool Campaign::embargoed(uint8_t by, uint8_t on) const { return std::any_of(affairs.embargoes.begin(), affairs.embargoes.end(), [&](auto& x) { return x.by == by && x.on == on; }); }
void Campaign::embargo(uint8_t by, uint8_t on, bool yes) {
    std::erase_if(affairs.embargoes, [&](auto& x) { return x.by == by && x.on == on; });
    const auto& s = cabinets.states;
    if (yes) {
        affairs.embargoes.push_back({by, on, hour / 24}), cabinets.states.anger(cabinets.power[on], cabinets.power[by], 50);
        std::erase_if(affairs.deals, [&](auto& d) { return (d.from == by && d.to == on) || (d.from == on && d.to == by); });
    }
    say(Event::Note, by, -1, by == player || on == player ? 2 : 1, s.The(cabinets.power[by]) + (yes ? " stops all trade with " : " trades again with ") + s.the(cabinets.power[on])).other = on;
}
}  // namespace campaign
