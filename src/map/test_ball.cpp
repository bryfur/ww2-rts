// The ball and the chart agree with map::project, and the camera's picking finds back what it shows, flat, bent and round. A few milliseconds.
#include "world.hpp"
#include "render/view.hpp"
#include <cstdio>
#include <cstdlib>

int main() {
    namespace b = map::ball;
    int bad = 0;
    double worst = 0, back = 0;
    for (double lon = -175; lon < 180; lon += 10) for (double lat = -80; lat <= 85; lat += 7.5) {
        double x, y, u, v, lo, la;
        map::project(lon, lat, x, y), b::toChart(b::at(lon, lat), u, v), b::lonLat(b::fromChart(u, v), lo, la);
        if (std::hypot(x, y) < 1.15e7) worst = std::max(worst, std::hypot(x - u, y - v));
        back = std::max(back, std::hypot((lo - lon) * std::cos(lat * b::kDeg), la - lat));
    }
    printf("chart against project(): %.2f m at most; there and back %.7f degrees\n", worst, back);
    bad += worst > 60 || back > 1e-5;
    Camera::world = true;
    for (const double dist : {2.0e6, 5.5e6, 7.0e6, 8.5e6, 1.0e7, 1.3e7, 1.75e7}) for (const double lon : {20.0, -60.0, 139.0, 179.0}) for (const double lat : {52.0, 0.0, -35.0}) {
        Camera cam;
        cam.dist = dist, cam.yaw = 0.4, b::toChart(b::at(lon, lat), cam.x, cam.y);
        const Bend k(cam);
        Mat4 m, inv;
        cam.matrices(1.6f, m, inv);
        int found = 0, tried = 0;
        double off = 0;
        for (double sx = -0.9; sx < 1; sx += 0.3) for (double sy = -0.9; sy < 1; sy += 0.3) {
            b::Dir u;
            ++tried;
            if (!k.pick(cam, sx, sy, 1.6, u)) continue;
            ++found;
            const b::Dir p = k.place(u);
            const double q[3] = {p.x - k.eye[0], p.y - k.eye[1], p.z - k.eye[2]};
            auto row = [&](int r) { return m.m[r] * q[0] + m.m[4 + r] * q[1] + m.m[8 + r] * q[2]; };
            off = std::max(off, std::hypot(row(0) / row(3) - sx, row(1) / row(3) - sy));
        }
        const bool ok = off < 5e-4 && (dist > 1.1e7 ? found >= 20 : dist > 7.5e6 ? found >= 30 : k.flat < 1 || found == tried);
        if (!ok) printf("from %.0f km over %.0f %.0f, flat %.2f: %d of %d found, off by %.5f\n", dist / 1000, lon, lat, k.flat, found, tried, off), ++bad;
    }
    // A drag: the place under the pointer comes along.
    Camera cam;
    cam.dist = 1.4e7;
    b::Dir a, z;
    Bend(cam).pick(cam, 0.1, 0.1, 1.6, a), Bend(cam).pick(cam, 0.25, -0.05, 1.6, z), carry(cam, a, z);
    Bend(cam).pick(cam, 0.25, -0.05, 1.6, z);
    printf("dragged: %.1f km from the pointer\n", b::metres(a, z) / 1000);
    bad += b::metres(a, z) > 150000;
    puts(bad ? "FAILED" : "passed");
    return bad > 0;
}
