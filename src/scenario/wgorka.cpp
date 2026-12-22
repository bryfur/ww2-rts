// Węgierska Górka, the evening of 2 September and 3 September 1939: four works of concrete across the valley of the Soła, held by the 151st fortress company, with two companies of the
// Berezwecz battalion of the frontier corps between them, against the 7th Division coming up from Milówka. Written to try the rules for works (src/sim/works.cpp) at a second
// place: nothing in them was fitted to it.
//
// The course (pl.wikipedia, Bitwa pod Węgierską Górką, after Komorowski, Miniewicz and Woźniak): bombardment, a first storm that the machine guns beat off, then the works one by one with
// engineers, until late at night. The brigade withdrew in the dark; the order did not reach everybody. Waligóra was left for want of ammunition after some eight hours, Włóczęga gave up on the
// 3rd at 08:30, Wędrowiec at 17:00. Poles: 11 dead and 20 wounded, 7 shot after they had given up. Germans: 200 to 300 in the older books; data/oob/battles.tsv has 30 to 80 dead and 60 to 150
// wounded, for the whole campaign cost the division 175 dead.
//
// Where things stand: Wędrowiec, Waligóra and Wąwóz as OpenStreetMap has them; Włóczęga beside Waligóra by the sketch on Wikimedia Commons (Wegierska gorka fort.png). Crews and weapons: some 75 men
// in the four and three guns of 37 mm (data/oob/positions_forts.tsv); how they were shared out is ours. The works are heavy ones, Polish class D, 220 mm. Who attacked is known only as the division: one
// regiment with a company of engineers, two battalions of light howitzers and one of heavy ones is ours, and so is where they form up and who goes against which work.
#include "field.hpp"
#include "westerplatte.hpp"
#include <string_view>

namespace scenario {
using namespace sim;

bool wgorka(map::World& world, Battle& b, Scene& scene, const Options& opt) {
    const int day = opt.day * 24 * 60;
    const auto at = [day](int d, int h, int m = 0) { return day + (d - 1) * 1440 + h * 60 + m; };       // of September
    Field f(world, b, scene);
    f.cut(49.590, 19.115, 2, 2);
    b.ground.prepare();
    const Side D = Side::Germany, P = Side::Poland;
    b.tick = at(2, 16, 30), b.begins = day, b.scene = "wgorka";

    const int works = f.unit("151st Fortress Company", P, 49.6200, 19.1300, 3), kop = f.unit("Battalion Berezwecz", P, 49.6200, 19.1300, 15);
    auto work = [&](const char* name, double lat, double lon, int men, int heavy, int light, int guns) {
        const int i = f.stand(works, "Polish fortress company", name, lat, lon, 600, 1000);
        if (i < 0) return;
        Company& c = b.companies[size_t(i)];
        const CompanyType& t = types[c.type];
        c.men = c.start = int16_t(men);
        for (int g = 0; g < kGroups; ++g) if (t.group[g].weapon >= 0) {
            const std::string_view n = weapons[t.group[g].weapon].name;
            c.arms[g] = int16_t(n.find("rifle") != n.npos ? men / 2 : n.find("heavy") != n.npos ? heavy : n.find("light") != n.npos ? light : n.find("37") != n.npos ? guns : 0);
        }
        shelter(c, 220, 1);
    };
    work("Waligora", 49.60511, 19.10327, 18, 3, 1, 0), work("Wloczega", 49.6038, 19.1037, 18, 2, 2, 1), work("Wedrowiec", 49.59791, 19.12080, 20, 3, 2, 1), work("Wawoz", 49.59509, 19.12746, 19, 2, 2, 1);
    f.plan(works, {f.task(b.tick, Mission::Hold, 49.6000, 19.1130, 2500)});
    f.stand(kop, "Polish rifle company", "1st company, Berezwecz", 49.6010, 19.1140, 500, 500), f.stand(kop, "Polish rifle company", "2nd company, Berezwecz", 49.5962, 19.1240, 500, 500);
    f.stand(kop, "Polish machine-gun company", "Machine guns, Berezwecz", 49.6005, 19.1180, 500, 500);
    f.plan(kop, {f.task(b.tick, Mission::Hold, 49.5990, 19.1180, 1500), f.task(at(2, 23), Mission::Withdraw, 49.6300, 19.1500, 1500)});

    for (int n = 0; n < 3; ++n) {
        static const char* const names[] = {"I Battalion", "II Battalion", "III Battalion"};
        const double lat = 49.578 - (n == 2) * 0.006, lon = n == 0 ? 19.098 : n == 1 ? 19.118 : 19.108;
        const int u = f.unit(names[n], D, lat - 0.006, lon, 20);
        for (int k = 0; k < 3; ++k) f.stand(u, "German rifle company", "rifle company", lat, lon + (k - 1) * 0.004, 500, 0);
        f.stand(u, "German machine-gun company", "machine guns", lat - 0.002, lon, 500, 0);
        // The engineers go with the second. Each battalion against the works before it, again and again until the evening of the 3rd: which of them it was is not told, and a staff of ours
        // would wait for the morning, aim at one point between them all and leave the engineers behind (that is a matter of src/sim/staff.cpp, not of the works).
        if (n == 1) f.stand(u, "German engineer company, on foot", "engineer company", 49.576, 19.114, 550, 0);
        const double to[3][2] = {{49.6044, 19.1035}, {49.5979, 19.1208}, {49.5951, 19.1275}};
        f.plan(u, {f.task(at(2, 17, 30 + n * 15), Mission::Attack, to[n][0], to[n][1], to[n][0] - 0.012, to[n][1] - 0.002, 700, at(3, 19))});
    }
    const int guns = f.unit("Artillery", D, 49.562, 19.105, 15);
    for (int k = 0; k < 6; ++k) f.stand(guns, "105 mm battery, horse-drawn", "105 mm battery", 49.562 + (k / 3) * 0.004, 19.098 + (k % 3) * 0.007, 500, 0);
    for (int k = 0; k < 3; ++k) f.stand(guns, "150 mm battery, horse-drawn", "150 mm battery", 49.560, 19.098 + k * 0.007, 500, 0);
    f.plan(guns, {f.task(b.tick, Mission::Support, 49.562, 19.105, 2000)});
    const int hd = f.headquarters("7th Division", D, Mission::Attack, 49.6000, 19.1130, at(2, 17), at(3, 20), 30, false);
    f.guess(hd, "Polish rifle company", 49.6000, 19.1130, 300);
    f.headquarters("1st Mountain Brigade", P, Mission::Hold, 49.6000, 19.1130, b.tick, at(3, 20), 15, false);
    return true;
}
}  // namespace scenario
