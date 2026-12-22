// Mokra, 1 September 1939: the 4th Panzer Division against the Volhynian Cavalry Brigade.
//
// Known from published accounts: the units, the railway and its viaduct, the times and directions of the attacks, the
// sectors of the Polish squadrons and batteries, when the reserves and the train came up. Estimated: each company's exact
// place, the make-up of companies, and which German battalion made which attack. Left out: the detachment at Dankow
// (cyclists and a platoon of tankettes) and machine-gun battalion 7. A proper history
// (Wilczkowski, "Anatomia boju"; Bielski and Wroblewski on the brigade) should replace the encyclopaedias used here.
#include "field.hpp"
#include <algorithm>

namespace scenario {
using namespace sim;
int32_t railAt(const Battle& b, int32_t y) {
    for (size_t k = 0; k + 3 < b.rail.size(); k += 2) {
        int32_t y0 = b.rail[k + 1], y1 = b.rail[k + 3];
        if (y0 <= y && y <= y1 && y0 != y1) return b.rail[k] + int32_t(int64_t(b.rail[k + 2] - b.rail[k]) * (y - y0) / (y1 - y0));
    }
    return b.rail.empty() ? 1 << 30 : y < b.rail[1] ? b.rail[0] : b.rail[b.rail.size() - 2];
}

bool mokra(map::World& world, Battle& b, Scene& scene, const Options& opt) {
    const int day = opt.day * 24 * 60;
    const auto at = [day](int h, int m = 0) { return day + h * 60 + m; };
    Field f(world, b, scene);
    f.cut(50.965, 18.905, 3, 3);                                // 24.6 by 24.6 km
    // The Coal Trunk Line runs north to south behind Mokra, on a bank two metres high; its cuttings stop vehicles too.
    if (!f.railway(18.915, 18.960)) return false;
    for (auto [lat, lon] : {std::pair{50.963, 18.932}, {50.986, 18.938}, {51.022, 18.945}, {51.040, 18.941}, {50.919, 18.923}, {50.905, 18.924}}) f.crossing(lat, lon);
    b.ground.prepare();
    const double viaLat = 50.9630, viaLon = 18.9320;
    const Side D = Side::Germany, P = Side::Poland;
    b.tick = day + kStart, b.begins = day, b.scene = "mokra";
    b.weather.mist = 900, b.weather.clears = 7 * 60 + 30;         // assumed: mist was common over Poland that dawn, no source for Mokra
    b.weather.windX = 25, b.weather.windY = 5;

    // ---- 4th Panzer Division. Tanks by company, see src/sim/data.cpp ----
    int recce = f.unit("Reconnaissance Battalion 7", D, 50.955, 18.850, 10);
    f.stand(recce, "armoured car company", "1./AA 7", 50.957, 18.822, 600, 0), f.stand(recce, "armoured car company", "2./AA 7", 50.960, 18.826, 600, 0);
    f.stand(recce, "motorcycle company", "3./AA 7", 50.954, 18.820, 600, 0);
    // 06:30: motorcyclists and a few armoured cars against the seam of the 21st Uhlans and IV/84.
    f.plan(recce, {f.task(at(6, 20), Mission::Attack, 50.952, 18.898, 50.950, 18.868, 2000, at(7, 45)), f.task(at(8), Mission::Reserve, 50.955, 18.850, 1500)});

    int p35[2], p36[2];
    const char* names[4][4] = {{"1./Pz 35", "2./Pz 35", "3./Pz 35", "4./Pz 35"}, {"5./Pz 35", "6./Pz 35", "7./Pz 35", "8./Pz 35"},
                               {"1./Pz 36", "2./Pz 36", "3./Pz 36", "4./Pz 36"}, {"5./Pz 36", "6./Pz 36", "7./Pz 36", "8./Pz 36"}};
    for (int k = 0; k < 4; ++k) {
        int n = f.unit(k == 0 ? "I./Panzer 35" : k == 1 ? "II./Panzer 35" : k == 2 ? "I./Panzer 36" : "II./Panzer 36", D, 50.953 + 0.004 * (k % 2), 18.858 - 0.006 * (k / 2), 15);
        (k < 2 ? p35 : p36)[k % 2] = n;
        for (int c = 0; c < 4; ++c)
            f.stand(n, c == 3 ? "mixed tank company" : "light tank company", names[k][c], 50.950 + 0.003 * c, 18.800 - 0.012 * k, 500, 0);
    }
    int rifle[2];
    for (int k = 0; k < 2; ++k) {
        rifle[k] = f.unit(k ? "II./Rifle 12" : "I./Rifle 12", D, k ? 50.944 : 50.984, 18.862, 20);
        const char* c[2][5] = {{"1./Rifle 12", "2./Rifle 12", "3./Rifle 12", "4./Rifle 12", "5./Rifle 12"}, {"6./Rifle 12", "7./Rifle 12", "8./Rifle 12", "9./Rifle 12", "10./Rifle 12"}};
        for (int i = 0; i < 5; ++i)
            f.stand(rifle[k], i < 4 ? "motorised rifle company" : "German machine-gun company", c[k][i], (k ? 50.940 : 50.976) + 0.002 * i, 18.812, 500, 0);
    }
    const double go = 18.872;
    if (opt.round) {
        // Round the open flank: tanks and a rifle battalion by Rebielice for the level crossing at Izbiska, the rest hold the
        // brigade fast at Mokra, and then both close on the viaduct from two sides.
        f.plan(rifle[0], {f.task(at(8, 15), Mission::Attack, 50.996, 18.880, 50.990, 18.850, 1500, at(10)), f.task(at(10, 45), Mission::Attack, 50.9865, 18.9425, 50.992, 18.895, 1000, at(14)),
                          f.task(at(14, 30), Mission::Attack, 50.970, 18.944, 50.984, 18.944, 1200, at(18, 30))});
        f.plan(p36[1], {f.task(at(8, 35), Mission::Attack, 50.996, 18.880, 50.990, 18.848, 1200, at(10)), f.task(at(11, 10), Mission::Attack, 50.9865, 18.9445, 50.992, 18.890, 900, at(14)),
                        f.task(at(14, 45), Mission::Attack, 50.970, 18.944, 50.984, 18.946, 1200, at(18, 30))});
        f.plan(rifle[1], {f.task(at(10), Mission::Attack, 50.958, 18.905, 50.950, go, 1500, at(13)), f.task(at(14, 30), Mission::Attack, 50.963, 18.936, 50.959, 18.908, 1200, at(18, 30))});
        f.plan(p35[0], {f.task(at(10, 20), Mission::Attack, 50.960, 18.910, 50.956, go, 1200, at(13)), f.task(at(14, 50), Mission::Attack, viaLat, viaLon + 0.004, 50.959, 18.905, 1200, at(18, 30))});
        f.plan(p35[1], {f.task(at(10, 20), Mission::Attack, 50.966, 18.910, 50.962, go, 1200, at(13)), f.task(at(14, 50), Mission::Attack, 50.966, 18.929, 50.964, 18.905, 1200, at(18, 30))});
        f.plan(p36[0], {f.task(at(9), Mission::Reserve, 50.957, 18.875, 1000), f.task(at(15, 10), Mission::Attack, viaLat, viaLon + 0.004, 50.957, 18.905, 1200, at(18, 30))});
    } else if (!opt.together) {
        // Eight o'clock: tanks out of Wilkowiecko feel their way forward. Ten: the 36th against Mokra. Noon: the 35th with
        // riflemen. Three: everything. Five: the 35th once more, for the viaduct.
        f.plan(p36[1], {f.task(at(8), Mission::Attack, 50.966, 18.897, 50.962, 18.866, 1300, at(9, 15)), f.task(at(10), Mission::Attack, 50.969, 18.912, 50.962, go, 1200, at(11, 40)),
                        f.task(at(15), Mission::Attack, 50.970, 18.928, 50.962, go, 1200, at(16, 45)), f.task(at(17), Mission::Reserve, 50.957, 18.860, 1000)});
        f.plan(p36[0], {f.task(at(10), Mission::Attack, 50.963, 18.910, 50.956, go, 1200, at(11, 40)), f.task(at(15), Mission::Attack, viaLat, viaLon, 50.956, go, 1200, at(16, 45)),
                        f.task(at(17), Mission::Reserve, 50.953, 18.860, 1000)});
        f.plan(p35[0], {f.task(at(12), Mission::Attack, viaLat, viaLon, 50.957, go, 1200, at(14)), f.task(at(15, 10), Mission::Attack, 50.966, 18.928, 50.959, go, 1200, at(16, 45)),
                        f.task(at(17, 5), Mission::Attack, viaLat, viaLon, 50.957, go + 0.012, 1000, at(18, 30))});
        f.plan(p35[1], {f.task(at(12), Mission::Attack, 50.957, 18.907, 50.955, go, 1200, at(14)), f.task(at(15, 10), Mission::Attack, viaLat, viaLon, 50.955, go, 1200, at(16, 45)),
                        f.task(at(17, 5), Mission::Attack, 50.966, 18.928, 50.963, go + 0.012, 1000, at(18, 30))});
        // The riflemen: one battalion round the north by Rebielice for the crossing at Izbiska, one against IV/84 in the south.
        f.plan(rifle[0], {f.task(at(8, 15), Mission::Attack, 50.996, 18.880, 50.990, 18.850, 1500, at(11)), f.task(at(12, 30), Mission::Attack, 50.988, 18.934, 50.992, 18.890, 1500, at(15)),
                          f.task(at(15, 30), Mission::Attack, 50.988, 18.941, 50.989, 18.910, 1500, at(17, 30))});
        f.plan(rifle[1], {f.task(at(10), Mission::Attack, 50.946, 18.904, 50.943, 18.874, 1500, at(11, 30)), f.task(at(12), Mission::Attack, 50.954, 18.907, 50.950, 18.876, 1500, at(14)),
                          f.task(at(15), Mission::Attack, 50.948, 18.922, 50.946, 18.880, 1500, at(17))});
    } else {
        // What Reinhardt could have done: everything at once, with the riflemen beside the tanks.
        f.plan(p36[1], {f.task(at(10), Mission::Attack, 50.974, 18.914, 50.968, go, 1200, at(13)), f.task(at(14, 15), Mission::Attack, 50.970, 18.928, 50.962, go, 1200, at(18, 30))});
        f.plan(p36[0], {f.task(at(10), Mission::Attack, 50.967, 18.914, 50.962, go, 1200, at(13)), f.task(at(14, 15), Mission::Attack, viaLat, viaLon + 0.004, 50.956, go, 1200, at(18, 30))});
        f.plan(p35[0], {f.task(at(10), Mission::Attack, 50.962, 18.914, 50.956, go, 1200, at(13)), f.task(at(14, 15), Mission::Attack, viaLat, viaLon + 0.004, 50.957, go, 1200, at(18, 30))});
        f.plan(p35[1], {f.task(at(10), Mission::Attack, 50.957, 18.910, 50.951, go, 1200, at(13)), f.task(at(14, 15), Mission::Attack, 50.966, 18.928, 50.955, go, 1200, at(18, 30))});
        f.plan(rifle[0], {f.task(at(9, 40), Mission::Attack, 50.972, 18.910, 50.968, go + 0.004, 1300, at(13, 30)), f.task(at(14), Mission::Attack, 50.968, 18.9365, 50.970, 18.905, 1200, at(18, 30))});
        f.plan(rifle[1], {f.task(at(9, 40), Mission::Attack, 50.956, 18.908, 50.950, go + 0.004, 1300, at(13, 30)), f.task(at(14), Mission::Attack, 50.958, 18.9365, 50.955, 18.905, 1200, at(18, 30))});
    }
    for (int k = 0; k < 2; ++k) {
        int n = f.unit(k ? "II./Artillery 103" : "I./Artillery 103", D, 50.955, 18.820, 20);
        const char* c[2][3] = {{"1./Art 103", "2./Art 103", "3./Art 103"}, {"4./Art 103", "5./Art 103", "6./Art 103"}};
        for (int i = 0; i < 3; ++i) f.stand(n, "105 mm battery", c[k][i], (k ? 50.946 : 50.962) + 0.004 * i, 18.840, 550, 100);
        f.plan(n, {f.task(at(5), Mission::Support, 50.955, 18.840, 1500)});
    }
    int pak = f.unit("Anti-tank Battalion 49", D, 50.953, 18.840, 20), pio = f.unit("Engineer Battalion 79", D, 50.950, 18.830, 20);
    for (int i = 0; i < 3; ++i) f.stand(pak, "German anti-tank company", i == 0 ? "1./Pak 49" : i == 1 ? "2./Pak 49" : "3./Pak 49", 50.945 + 0.010 * i, 18.855, 500, 200);
    for (int i = 0; i < 2; ++i) f.stand(pio, "German engineer company", i ? "2./Eng 79" : "1./Eng 79", 50.950 + 0.004 * i, 18.832, 500, 0);
    f.plan(pak, {f.task(at(5), Mission::Hold, 50.955, 18.855, 2500)}), f.plan(pio, {f.task(at(5), Mission::Reserve, 50.950, 18.832, 1000)});
    // Fifteen raids of 9 to 26 Ju 87s over the day (en.wikipedia.org/wiki/Battle_of_Mokra). Hours from the histories of the
    // Polish regiments; numbers and exact aim points ours. The other raids fell on the rear and are left out.
    f.strike(D, at(7), 50.962, 18.905, 9), f.strike(D, at(8), 50.957, 18.905, 12), f.strike(D, at(10), 50.985, 18.890, 18), f.strike(D, at(10, 5), 50.962, 18.914, 12);
    f.strike(D, at(12), 50.960, 18.903, 18), f.strike(D, at(14, 50), 50.963, 18.933, 24), f.strike(D, at(15, 20), 50.990, 18.940, 12), f.strike(D, at(17), 50.965, 18.945, 9);

    // ---- The Volhynian Cavalry Brigade, dug in overnight, front to the west ----
    // Squadrons by the regimental histories: pl.wikipedia.org, 19/21/12 Pulk Ulanow, 2 Dywizjon Artylerii Konnej.
    int u19 = f.unit("19th Uhlans", P, 51.000, 18.944, 12);
    f.stand(u19, "uhlan squadron", "4/19 Uhlans", 50.996, 18.884, 680, 650), f.stand(u19, "uhlan squadron", "2/19 Uhlans", 51.012, 18.880, 680, 600);
    // Captain Skiba's mounted group, the 1st and 3rd squadrons, drove the Germans back from the level crossing at Izbiska after
    // noon (history of the 19th Uhlans, as above); that it waited there from the start is ours.
    int skiba = f.unit("Skiba's group, 19th Uhlans", P, 51.004, 18.950, 8);
    f.stand(skiba, "uhlan squadron", "3/19 Uhlans", 51.003, 18.932, 680, 300), f.stand(skiba, "uhlan squadron", "1/19 Uhlans", 51.036, 18.922, 680, 600);
    f.plan(skiba, {f.task(at(5), Mission::Reserve, 51.003, 18.934, 1500), f.task(at(10, 30), Mission::Reserve, 50.996, 18.944, 800)});
    Trigger ride{0, 0, 900, f.task(0, Mission::Attack, 50.987, 18.940, 50.996, 18.945, 700, at(24))};
    f.place(50.986, 18.938, ride.x, ride.y);
    b.battalions[size_t(skiba)].triggers.push_back(ride);
    f.stand(u19, "cavalry machine-gun squadron", "MG/19 Uhlans", 50.998, 18.890, 680, 600), f.stand(u19, "cavalry anti-tank platoon", "AT/19 Uhlans", 50.993, 18.888, 680, 600);
    f.plan(u19, {f.task(at(5), Mission::Hold, 51.000, 18.900, 4000), f.task(at(12, 45), Mission::Withdraw, 50.990, 18.942, 1800)});
    int u21 = f.unit("21st Uhlans", P, 50.965, 18.938, 12);
    f.stand(u21, "uhlan squadron", "3/21 Uhlans", 50.958, 18.888, 680, 550), f.stand(u21, "uhlan squadron", "1/21 Uhlans", 50.980, 18.892, 680, 550);
    f.stand(u21, "uhlan squadron", "2/21 Uhlans", 50.966, 18.901, 680, 800), f.stand(u21, "uhlan squadron", "4/21 Uhlans", 50.958, 18.900, 680, 800);
    f.stand(u21, "cavalry machine-gun squadron", "MG/21 Uhlans", 50.962, 18.902, 680, 800), f.stand(u21, "cavalry anti-tank platoon", "AT/21 Uhlans", 50.961, 18.901, 680, 800);
    f.plan(u21, {f.task(at(5), Mission::Hold, 50.9645, 18.903, 1800)});
    // Moved up from reserve to the railway at half past eight; one squadron lent to the 21st, forward at Mokra III.
    int u12 = f.unit("12th Uhlans", P, 50.962, 18.952, 12);
    f.stand(u12, "uhlan squadron", "1/12 Uhlans", 50.960, 18.952, 680, 0), f.stand(u12, "uhlan squadron", "2/12 Uhlans", 50.964, 18.952, 680, 0), f.stand(u12, "uhlan squadron", "3/12 Uhlans", 50.968, 18.952, 680, 0);
    f.stand(u12, "cavalry machine-gun squadron", "MG/12 Uhlans", 50.964, 18.955, 680, 0), f.stand(u12, "cavalry anti-tank platoon", "AT/12 Uhlans", 50.962, 18.955, 680, 0);
    f.plan(u12, {f.task(at(5), Mission::Reserve, 50.964, 18.952, 1000), f.task(at(8, 30), Mission::Hold, 50.9635, 18.9345, 1700)});
    f.stand(u21, "uhlan squadron", "4/12 Uhlans", 50.957, 18.9055, 680, 500);
    int psk = f.unit("2nd Mounted Rifles", P, 50.958, 18.968, 12);
    const char* rn[] = {"1/2 Mtd Rifles", "2/2 Mtd Rifles", "3/2 Mtd Rifles", "4/2 Mtd Rifles"};
    for (int i = 0; i < 4; ++i) f.stand(psk, "uhlan squadron", rn[i], 50.953 + 0.0033 * i, 18.958, 680, 300);
    f.stand(psk, "cavalry machine-gun squadron", "MG/2 Mtd Rifles", 50.959, 18.960, 680, 300), f.stand(psk, "cavalry anti-tank platoon", "AT/2 Mtd Rifles", 50.957, 18.960, 680, 300);
    f.plan(psk, {f.task(at(5), Mission::Reserve, 50.958, 18.958, 1400)});
    Trigger gap{0, 0, 700, f.task(0, Mission::Hold, viaLat - 0.004, viaLon + 0.0045, 1500)};
    f.place(viaLat, viaLon - 0.006, gap.x, gap.y);
    b.battalions[size_t(psk)].triggers.push_back(gap);

    int inf = f.unit("IV/84th Infantry", P, 50.947, 18.938, 15), rif = f.unit("11th Rifle Battalion", P, 50.945, 18.965, 15);
    const char* ic[2][4] = {{"10/84", "11/84", "12/84", "MG/84"}, {"1/11 Rifles", "2/11 Rifles", "3/11 Rifles", "MG/11 Rifles"}};
    for (int k = 0; k < 2; ++k) for (int i = 0; i < 4; ++i)
        f.stand(k ? rif : inf, i < 3 ? "Polish rifle company" : "Polish machine-gun company", ic[k][i], (k ? 50.945 : 50.944) + (i < 3 ? (i - 1) * 0.006 : 0.001), k ? 18.960 : 18.902, 600, k ? 300 : 700);
    int guns = f.stand(inf, "cavalry anti-tank platoon", "AT/84", 50.947, 18.902, 600, 700);
    b.companies[size_t(guns)].arms[1] = 2;                      // 18 guns in all
    f.plan(inf, {f.task(at(5), Mission::Hold, 50.944, 18.902, 1800)}), f.plan(rif, {f.task(at(5), Mission::Reserve, 50.945, 18.960, 1500)});
    Trigger south{0, 0, 900, f.task(0, Mission::Hold, 50.948, 18.936, 1600)};
    f.place(50.948, 18.922, south.x, south.y);
    b.battalions[size_t(rif)].triggers.push_back(south);

    // Three batteries of four, in and between Mokra II and Mokra III.
    int art = f.unit("2nd Horse Artillery", P, 50.962, 18.965, 15);
    f.stand(art, "horse artillery battery", "1st battery", 50.9705, 18.9205, 750, 750), f.stand(art, "horse artillery battery", "2nd battery", 50.9640, 18.9135, 750, 700);
    f.stand(art, "horse artillery battery", "3rd battery", 50.9575, 18.9130, 750, 700);
    f.plan(art, {f.task(at(5), Mission::Support, 50.964, 18.915, 2000)});
    int arm = f.unit("21st Armoured Group", P, 50.966, 18.952, 8);
    f.stand(arm, "tankette squadron", "Tankettes/21", 50.967, 18.950, 650, 0), f.stand(arm, "Polish armoured car squadron", "Cars/21", 50.965, 18.952, 650, 0);
    f.plan(arm, {f.task(at(5), Mission::Reserve, 50.966, 18.951, 800)});
    Trigger charge{0, 0, 450, f.task(0, Mission::Attack, 50.964, 18.922, viaLat, viaLon + 0.003, 600, at(24))};
    f.place(viaLat, viaLon - 0.003, charge.x, charge.y);
    b.battalions[size_t(arm)].triggers.push_back(charge);
    if (opt.train) {                                            // left Rudniki, 25 km up the line, about nine
        int tr = f.unit("Armoured train", P, 51.035, 18.941, 5);
        int32_t x, y;
        f.place(51.035, 18.941, x, y);
        int c = b.add("armoured train", "Smialy", tr, railAt(b, y), y, 750, 0);
        b.companies[size_t(c)].wait = int16_t(at(9, 15) - b.tick);
        f.plan(tr, {f.task(at(5), Mission::Support, 50.99, 18.938, 0)});
        // No. 52 came over from the neighbouring sector in the afternoon and covered it (same page); the hour is ours.
        tr = f.unit("Armoured train 52", P, 51.050, 18.941, 5);
        f.place(51.050, 18.941, x, y);
        c = b.add("armoured train", "Pilsudczyk", tr, railAt(b, y), y, 700, 0);
        b.companies[size_t(c)].wait = int16_t(at(15) - b.tick);
        f.plan(tr, {f.task(at(5), Mission::Support, 50.99, 18.938, 0)});
    }

    // ---- Headquarters ----
    // Reinhardt did not know that a whole brigade stood in front of him (pl.wikipedia.org/wiki/Bitwa_pod_Mokra).
    int hd = f.headquarters("4th Panzer Division", D, Mission::Attack, viaLat, viaLon + 0.004, at(7), at(18, 30), 35, opt.germanStaff);
    f.guess(hd, "uhlan squadron", 50.965, 18.905, 500), f.guess(hd, "uhlan squadron", 50.957, 18.905, 500), f.guess(hd, "uhlan squadron", 50.998, 18.880, 400);
    f.guess(hd, "cavalry anti-tank platoon", 50.962, 18.907, 500), f.guess(hd, "Polish rifle company", 50.945, 18.903, 500), f.guess(hd, "horse artillery battery", 50.963, 18.925, 400);
    int hp = f.headquarters("Volhynian Cavalry Brigade", P, Mission::Hold, viaLat, viaLon + 0.004, at(5), at(18, 40), 20, opt.polishStaff);
    f.line(hp, 50.940, 18.902, 50.985, 18.898), f.line(hp, 50.944, 18.9340, 50.990, 18.9415);
    f.place(50.967, 19.050, b.headquarters[size_t(hp)].awayX, b.headquarters[size_t(hp)].awayY);
    if (opt.germanStaff) for (int n : b.headquarters[size_t(hd)].battalions) {
        auto& p = b.battalions[size_t(n)].plan;
        if (p[0].mission != Mission::Support && p[0].mission != Mission::Hold) p.resize(n == recce ? 1 : 0);
        if (n == recce) p = {f.task(at(5, 30), Mission::Scout, 50.963, 18.885, 3500 )}, p[0].end = at(7, 30);
        else if (p.empty()) p = {Task{at(5), Mission::Reserve, b.battalions[size_t(n)].rallyX, b.battalions[size_t(n)].rallyY, 0, 0, 1000, 0}};
    }
    // Its staff in command: everybody where he stood in the morning, and nothing written beforehand. That the 12th moves up to the
    // railway, that the 19th goes back at noon and that Skiba rides against the crossing it must find for itself, or not.
    if (opt.polishStaff) for (int n : b.headquarters[size_t(hp)].battalions) {
        Battalion& u = b.battalions[size_t(n)];
        u.triggers.clear();
        if (u.plan.size() > 1) u.plan.resize(1);
    }
    // Patrols of the night before found the positions, and the gunners marked them on their maps.
    if (opt.scouting) for (auto& c : b.companies) if (c.side == P && c.type != typeByName("armoured train")) c.knownX = c.x, c.knownY = c.y, c.knownTick = b.tick, c.knownAs = c.type;
    return true;
}

void watch(const Battle& b, Result& r) {
    // The viaduct is the headquarters' goal; Izbiska lies 2.5 km up the line.
    for (const Company& c : b.companies)
        if (c.side == Side::Germany && !c.gone() && c.state != State::Routed && c.x / 10 > railAt(b, c.y / 10) + 120) (c.y / 10 > b.headquarters[0].goalY + 1500 ? r.north : r.crossed) = true;
}
void finish(const Battle& b, Result& r) {
    r.held = true;
    for (const Company& c : b.companies) {
        int lost = c.start - c.men;
        if (c.side == Side::Poland) r.prisoners += c.captured;
        if (c.side == Side::Germany) {
            r.germanLost += lost;
            if (types[c.type].branch == Branch::Tank) for (int k = 0; k < kKinds; ++k) r.tanksOut += c.broken[k] + c.wrecked[k], r.tanksWrecked += c.wrecked[k];
            if (!c.gone() && (c.state == State::Ready || c.state == State::Stalled) && c.x / 10 > railAt(b, c.y / 10) + 120) r.held = false, ++r.across;
        } else {
            r.polishLost += lost;
            const CompanyType& t = types[c.type];
            if (t.branch == Branch::Artillery) r.polishGuns += t.group[0].count - c.arms[0];
        }
    }
}
}  // namespace scenario
