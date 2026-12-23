// Westerplatte, 1 to 7 September 1939: the transit depot in the harbour of Danzig against the sailors landed from the Schleswig-Holstein,
// the SS home guard and the police of Danzig. Everybody stands where he stood at 04:48; what comes of it is fought out. The German
// staff attacks as it sees fit, the garrison holds.
//
// Where things stand: the ruins and the preserved guardhouse as OpenStreetMap has them (guardhouses 3 and 5, barracks, power
// station, Fort, railway station and gate), good to some 10 m. Guardhouse 1 was moved inland in 1967 when the canal was widened; its old place, some 80 m to the
// south-east, and the places of guardhouses 2 and 4, Prom, Przystan, Lazienki, Wal and the railway post are ours, by accounts of the fighting, perhaps 100 m out.
//
// The garrison: some 210, about 180 soldiers and 30 workers in uniform (Drzycimski, as told by historia.org.pl; 182 to 217 in others), with a
// 75 mm gun, two 37 mm guns, four 81 mm mortars, 18 heavy and some 25 light machine guns, 160 rifles (pl.wikipedia, Obrona Westerplatte).
// Who commanded each post is known (list of the garrison, westerplatte-1939.blogspot.com, after the regiment's association). Of the crews only guardhouse 5 with
// 12 (Dziewanowski and others, Badania archeologiczne wartowni nr 5 na Westerplatte, Lodz 2024, after Drozdz) and guardhouse 1 with about 15 (pl.wikipedia); the others are ours, so that
// the sum comes right.
// Walls: guardhouses of reinforced concrete, 45 cm on the side of the fight and 30 elsewhere, meant to stop rifle fire and splinters and no more
// (same excavation report). Number 3 lay under the sergeants' villa, number 6 in the cellar of the barracks. Bathing house and power station were
// brick, the other posts earth and logs. What each stands is src/sim/works.cpp: 45 cm of concrete one shell of 57 mm, a brick wall 28, earth and logs 40; the last two are ours.
// Two bombs of 50 kg took corners off number 5 (same report, from the craters and the splinters; elsewhere it is one of 500 kg).
// Wire and mines lay before Prom (en.wikipedia, Battle of Westerplatte), and a fence of rails and mesh ran between guardhouses 1 and 5. A fence counts for half of the wire, ours.
//
// The Germans: the naval assault company, 225 men; a company and machine guns of the SS home guard; a company of the Danzig police; a platoon of pioneers;
// machine guns on the other bank (1939.pl, Obrona Westerplatte: "at least 650 to 700 soldiers"); a 105 mm battery. 58 Ju 87 and 3 He 111 with 258
// bombs on the 2nd at 18:05 (same excavation report). The 210 mm howitzers of the 4th and the pioneer company of the 6th are named without a place.
//
// Losses that history counts, for the comparison: Germans 31 to 50 dead and 105 to 150 wounded; 16 to 20 dead and 65 to 140 wounded of them on the first day.
// We take 40 and 130 (Komorowski 2009 has 50 and 150, 1939.pl at least 31 and 105). The 300 to 400 dead of older books come from the defenders'
// own guesses and are not believed any more. Garrison: 15 to 20 dead, 39 to 50 wounded, the rest prisoners on the 7th at 10:15.
#include "field.hpp"
#include "westerplatte.hpp"
#include <string_view>

namespace scenario {
using namespace sim;

bool westerplatte(map::World& world, Battle& b, Scene& scene, const Options& opt) {
    const int day = opt.day * 24 * 60;
    const auto at = [day](int d, int h, int m = 0) { return day + (d - 1) * 1440 + h * 60 + m; };       // of September
    Field f(world, b, scene);
    f.cut(54.400, 18.675, 2, 2);
    b.ground.prepare();
    const Side D = Side::Germany, P = Side::Poland;
    b.tick = at(1, 4, 45), b.begins = day, b.scene = "westerplatte";
    b.weather.mist = 1500, b.weather.clears = 6 * 60;           // a clear morning with haze over the water; the numbers are ours

    // A post with its true men and weapons, which are fewer than those of a company of its kind.
    struct Arms { const char* weapon; int count; };
    auto post = [&](int unit, const char* type, const char* name, double lat, double lon, int men, std::initializer_list<Arms> arms, int experience, int dug, int stands = 0, int posts = 0, int wire = 0, int mines = 0) {
        const int i = f.stand(unit, type, name, lat, lon, experience, dug);
        if (i < 0) return i;
        Company& c = b.companies[size_t(i)];
        const CompanyType& t = types[c.type];
        c.men = c.start = int16_t(men);
        for (int g = 0; g < kGroups; ++g) if (t.group[g].weapon >= 0) {
            c.arms[g] = 0;
            for (auto& a : arms) if (std::string_view(weapons[t.group[g].weapon].name).find(a.weapon) != std::string_view::npos) c.arms[g] = int16_t(a.count);
        }
        if (stands) shelter(c, stands, posts);
        // A company in the field has two loads more with its column; what lay in a depot that was to hold out alone we have found nowhere. Five is ours, chosen because they fought on to the 7th.
        if (c.side == P) c.wire = int16_t(wire), c.mines = int16_t(mines), c.reserve = 5000;
        return i;
    };
    constexpr int kConcrete = 57, kLogs = 40, kBrick = 28;

    // ---- The depot ----
    // The ring of guardhouses round the barracks, and in front of it the posts dug in August.
    const int ring = f.unit("Guardhouses", P, 54.4065, 18.6717, 3), front = f.unit("Outposts", P, 54.4065, 18.6717, 3), reserve = f.unit("Barracks", P, 54.4065, 18.6717, 3);
    const char* crew = "Polish fortress company";               // rifles, heavy and light machine guns
    post(ring, crew, "Guardhouse 1", 54.4055, 18.6768, 13, {{"rifle", 9}, {"heavy", 2}, {"light", 1}}, 650, 1000, kConcrete, 1, 500);
    post(ring, crew, "Guardhouse 2", 54.4060, 18.6728, 10, {{"rifle", 6}, {"heavy", 2}, {"light", 1}}, 650, 1000, kConcrete, 1);
    post(ring, crew, "Guardhouse 3", 54.4064, 18.6707, 9, {{"rifle", 5}, {"heavy", 2}, {"light", 1}}, 650, 1000, kConcrete, 1);
    post(ring, crew, "Guardhouse 4", 54.4077, 18.6732, 9, {{"rifle", 5}, {"heavy", 1}, {"light", 2}}, 650, 1000, kConcrete, 1);
    post(ring, crew, "Guardhouse 5", 54.4071, 18.6754, 12, {{"rifle", 7}, {"heavy", 1}, {"light", 2}}, 650, 1000, kConcrete, 1, 500);
    post(ring, crew, "Guardhouse 6", 54.4065, 18.6720, 10, {{"rifle", 6}, {"heavy", 2}, {"light", 1}}, 650, 1000, kConcrete, 1);
    post(front, crew, "Prom", 54.4048, 18.6795, 28, {{"rifle", 20}, {"heavy", 2}, {"light", 4}}, 650, 850, kLogs, 3, 1000, 1000);
    post(front, crew, "Railway post", 54.4056, 18.6790, 9, {{"rifle", 6}, {"light", 2}}, 650, 750, kLogs, 1, 500);
    post(front, crew, "Wal", 54.4070, 18.6800, 8, {{"rifle", 6}, {"light", 1}}, 650, 750, kLogs, 1);
    post(front, crew, "Fort", 54.4076, 18.6770, 9, {{"rifle", 6}, {"heavy", 1}, {"light", 1}}, 650, 900, kLogs, 1);
    post(front, crew, "Lazienki", 54.4080, 18.6715, 8, {{"rifle", 6}, {"light", 1}}, 650, 750, kBrick, 1);
    post(front, crew, "Power station", 54.4077, 18.6676, 13, {{"rifle", 9}, {"heavy", 1}, {"light", 1}}, 650, 800, kBrick, 1);
    post(front, crew, "Przystan", 54.4062, 18.6690, 17, {{"rifle", 12}, {"heavy", 1}, {"light", 2}}, 650, 800, kLogs, 2);
    post(reserve, crew, "Barracks", 54.4066, 18.6717, 25, {{"rifle", 20}, {"heavy", 1}, {"light", 3}}, 600, 900, kConcrete, 2);
    post(reserve, "Polish reserve anti-tank platoon", "37 mm guns", 54.4060, 18.6740, 10, {{"rifle", 6}, {"37 mm", 2}}, 650, 800);
    post(reserve, "horse artillery battery", "75 mm gun", 54.4075, 18.6690, 8, {{"75 mm", 1}}, 650, 600);
    post(reserve, "Polish machine-gun company", "Mortars", 54.4068, 18.6712, 18, {{"81 mm", 4}, {"rifles", 8}, {"heavy", 0}}, 650, 800);
    f.plan(ring, {f.task(at(1, 4, 45), Mission::Hold, 54.4065, 18.6735, 700)});
    f.plan(front, {f.task(at(1, 4, 45), Mission::Hold, 54.4060, 18.6760, 1300)});
    f.plan(reserve, {f.task(at(1, 4, 45), Mission::Hold, 54.4066, 18.6717, 400)});

    // ---- The attackers ----
    const int navy = f.unit("Naval Assault Company", D, 54.4005, 18.6850, 15);
    const char* rifles = "German rifle company";
    const std::initializer_list<Arms> platoon = {{"rifles", 40}, {"light machine", 4}, {"mortar", 1}};
    post(navy, rifles, "1st platoon, naval assault", 54.4022, 18.6836, 60, platoon, 700, 0), post(navy, rifles, "2nd platoon, naval assault", 54.4026, 18.6828, 60, platoon, 700, 0);
    post(navy, rifles, "3rd platoon, naval assault", 54.4016, 18.6842, 60, platoon, 700, 0);
    post(navy, "German machine-gun company, on foot", "Machine guns, naval assault", 54.4024, 18.6845, 45, {{"rifles", 20}, {"heavy machine", 4}, {"mortar", 0}}, 700, 0);
    const int home = f.unit("SS Home Guard Danzig", D, 54.3990, 18.6840, 25);
    post(home, rifles, "Company, SS home guard", 54.4000, 18.6850, 170, {{"rifles", 120}, {"light machine", 9}, {"heavy machine", 0}, {"mortar", 3}}, 450, 0);
    post(home, "German machine-gun company, on foot", "Machine-gun platoon, SS home guard", 54.4012, 18.6856, 40, {{"rifles", 15}, {"heavy machine", 4}, {"mortar", 0}}, 450, 0);
    const int police = f.unit("Danzig police", D, 54.3980, 18.6830, 30);
    post(police, rifles, "Company, Danzig police", 54.3988, 18.6835, 150, {{"rifles", 120}, {"light machine", 6}}, 400, 0);
    post(police, "German engineer company, on foot", "Pioneer platoon", 54.4006, 18.6840, 40, {{"rifles", 30}, {"light machine", 3}}, 550, 0);
    const int bank = f.unit("Other bank", D, 54.4020, 18.6690, 20);
    post(bank, "German machine-gun company, on foot", "Machine guns at Neufahrwasser", 54.4030, 18.6745, 40, {{"rifles", 10}, {"heavy machine", 6}, {"mortar", 0}}, 400, 300);
    f.plan(bank, {f.task(at(1, 4, 45), Mission::Support, 54.4030, 18.6745, 500)});
    const int guns = f.unit("Artillery", D, 54.3900, 18.6700, 20);
    const int howitzers = post(guns, "105 mm battery, horse-drawn", "105 mm battery", 54.3915, 18.6590, 120, {{"105 mm", 4}, {"light machine", 2}}, 550, 200);
    if (howitzers >= 0) b.companies[size_t(howitzers)].wait = int16_t(12 * 60);       // there on the 2nd; the hour is ours
    f.plan(guns, {f.task(at(1, 4, 45), Mission::Support, 54.3915, 18.6590, 500)});
    f.strike(D, at(2, 18, 5), 54.4068, 18.6735, 58);

    // Kleikamp thought of some hours. He knew the buildings, not that there were machine guns in them.
    const int hd = f.headquarters("Group Eberhardt", D, Mission::Attack, 54.4065, 18.6717, at(1, 4, 48), at(7, 12), 10, true);
    f.guess(hd, "Polish rifle company", 54.4066, 18.6717, 300);
    const int hp = f.headquarters("Westerplatte", P, Mission::Hold, 54.4065, 18.6717, at(1, 4, 45), at(7, 12), 3, false);
    f.place(54.4080, 18.6660, b.headquarters[size_t(hp)].awayX, b.headquarters[size_t(hp)].awayY);
    return true;
}

// The Schleswig-Holstein in her berth across the canal, four guns of 28 cm and ten of 15, five of them to a side. Rounds of the first day: 90 heavy and some 400 of the others, from a page of the
// Military Wiki that navy saw only in part (src/sim/outside.cpp has the guns); when in the day, and all that she fired later, is ours. English Wikipedia says that the first salvoes were fired too near to
// burst, Polish Wikipedia that they did; here they do.
void battleship(map::World& world, Battle& b, Scene& scene) {
    Field f(world, b, scene);
    const auto at = [&](int d, int h, int m = 0) { return b.begins + (d - 1) * 1440 + h * 60 + m; };
    int32_t x, y, ax, ay;
    f.place(54.403660, 18.672230, x, y), f.place(54.4062, 18.6705, ax, ay);
    uint32_t n = 0;
    auto fire = [&](int calibre, int guns, int rounds, int from, int to) { b.outside.push_back({kOutside + ++n, Side::Germany, shipGun(calibre), guns, x, y, rounds, from, to, ax, ay, 150}); };
    fire(280, 4, 8, at(1, 4, 47), at(1, 4, 55)), fire(150, 5, 59, at(1, 4, 47), at(1, 4, 55));
    fire(280, 4, 60, at(1, 7, 40), at(1, 8, 55)), fire(150, 5, 280, at(1, 7, 40), at(1, 8, 55));
    fire(280, 4, 22, at(1, 9), at(1, 21)), fire(150, 5, 61, at(1, 9), at(1, 21));
    for (int d = 2; d <= 7; ++d) {
        const bool last = d == 7;                               // the morning they gave up
        fire(280, 4, last ? 40 : 8, at(d, last ? 4 : 6, 30), at(d, last ? 7 : 20)), fire(150, 5, last ? 200 : 40, at(d, last ? 4 : 6, 30), at(d, last ? 7 : 20));
    }
}

Depot depot(const Battle& b) {
    Depot r;
    for (const Company& c : b.companies) {
        const int lost = c.start - c.men;
        if (c.side == Side::Germany) { r.germans += lost; continue; }
        r.poles += lost - c.captured, r.prisoners += c.captured;
        if (!c.gone() && c.state != State::Routed) ++r.posts, r.men += c.men;
    }
    return r;
}
}  // namespace scenario
