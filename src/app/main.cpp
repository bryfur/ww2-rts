// The game's window, camera and main loop. Without a window it takes screenshots or runs the benchmark.
#include "render/marks.hpp"
#include "game.hpp"
#include "calendar.hpp"
#include "campaign/campaign.hpp"
#include "labels.hpp"
#include "map/memory.hpp"
#include "map/whole.hpp"
#include "play.hpp"
#include "sharp.hpp"
#include "where.hpp"
#include <SDL3/SDL.h>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <future>
#include <stb_image_write.h>
#include <thread>
#ifdef __EMSCRIPTEN__
#include <emscripten.h>
void ww2Device(void (*then)());
#endif
#ifdef _WIN32
#include <SDL3/SDL_main.h>
#endif
#include "full_vert.h"
#include "post_frag.h"

namespace {
using Clock = std::chrono::steady_clock;
double seconds(Clock::duration d) { return std::chrono::duration<double>(d).count(); }

double kField[2] = {18.9203, 50.9699};            // open fields south of Mokra, where --view shows models; --field LON:LAT for another place, ships at sea
struct Shot { std::string file; double lon, lat, dist, yaw = 0, tilt = 0; };
struct Options {
    std::string data;
    int width = 1920, height = 1080, samples = -1;       // -1: as the settings have it, else 4
    bool validate = false, trace = false, staff = false, front = false, bench = false, hud = true, bare = false, names = true, still = false, windowed = false, battle = true;
    double rain = -1;                                   // so many mm an hour from a low sky, whatever the weather is, for pictures
    double hour = -1;                                   // light and weather of this hour since midnight before the war's first day, for pictures; -2: a fair afternoon
    std::string start;                                  // an id of data/starts.tsv
    std::string country;                                // whose player, by the map's name; empty: Germany
    int owners = -1;                                    // whose land it is, as history had it on this day (see src/calendar.hpp); -1: as the map has it
    bool companies = std::getenv("WW2_COMPANIES") != nullptr;      // the whole war as battles of companies
    bool hashes = false;                                // print the war's hash hour by hour
    double advance = 0;                                 // minutes to run the battle before a screenshot
    double seconds = 0;                                 // close the window by itself after this long
    std::vector<Shot> shots, look;                      // look: where to begin, one at most
    int after = 90;                                     // with --still: frames drawn after everything has come in
    double share = 1;                                   // of the screen's pixels each way, for the land; 0: as many as the card can do in time
    double tell = 0;                                    // print how long frames take, every so many seconds
    std::string chart;                                  // look at this chart of the world alone (map::charts): its land and names, no globe, no war; for tools
    std::string view;                                   // show these models instead of the war; see src/app/viewer.cpp
    std::string play, targets;                          // a script to play without a window; a file to keep the names of places on the screen in
};

class App {
public:
    int run(const Options& o);
private:
    void targets();
    void render(float dt, bool text);
    void hud(float w, float h);
    void corner(const app::View& v, float dt);          // what the picture still waits for, or will never have
    double waited_ = 0;                                 // seconds the land has been on its way
    void events(bool& quit);
    void event(const SDL_Event& e, bool& quit, bool usual = false);     // usual: the key is named as the program knows it, not as it lies on the player's board
    void move(double dt);
    void go(double dt);
    bool fly(double dt);                                // of Game::flyTo and the title: the camera is led
    struct { double t = 0, secs = 0, x0 = 0, y0 = 0, d0 = 1, yaw0 = 0, tilt0 = 0; bool stage = false; } flight_;       // stage: from the title or to it, and its light goes with it as far as the land is no map
    double day_ = 0;                                    // 1: the light is that of eleven in the morning, at any hour
    double staged_ = 0;                                 // seconds the title has been there
    void zoom(double factor, double sx, double sy);
    // Asia, the second chart: read in the background once the picture stands, and again when a day has come from which its lines are others.
    void further(bool now = false);                     // now: whether anybody looks there or not
    void await() { for (further(true); coming_.valid(); further(true)) coming_.wait(); }
    void cross(double dt);                              // the camera to the chart whose land it is over
    std::future<std::shared_ptr<map::World>> coming_;
    std::shared_ptr<map::Weather> farSky_;              // of that chart
    struct { int to = -1; double t = 0; } change_;
    bool none_ = false;                                 // it cannot be read
    int shots();
    int bench();
    bool flight();
    std::vector<double> parts_;                         // milliseconds of the last frame: the land's streaming, each layer's update, shadows, the picture, the text
    int play();
    bool step();
    void finish();
    void save(const std::string& file, const Image* page = nullptr);
    bool settled() const { return change_.to < 0 && terrain_.settled() && models_.settled() && labels_.settled(); }       // everything in the picture has come in

    Options opt_;
    SDL_Window* window_ = nullptr;
    map::World world_;
    std::shared_ptr<map::Weather> weather_ = std::make_shared<map::Weather>();         // before there is a war, and where a war has none
    std::shared_ptr<const map::Weather> sky_;           // of the war on the table: the one its armies feel
    int skyFrom_ = -1;                                  // the day the weather was begun for
    Gpu gpu_;
    Terrain terrain_;
    render::Models models_;
    render::Planting planting_;
    Text text_;
    Labels labels_;
    Camera cam_;
    app::Game game_;
    std::vector<std::unique_ptr<app::Layer>> layers_;
    app::View view(float dt) {
        float w = float(gpu_.target.width), h = float(gpu_.target.height);
        return {gpu_, terrain_, models_, text_, cam_, world_, w, h, std::max(1.0f, std::min(w / 1520, h / 860)) * game_.paper, time_, dt, Format::Hdr, Format::Depth, opt_.samples};
    }
    app::Sharp sharp_;
    double share() const { return opt_.share > 0 ? opt_.share : sharp_.share(); }
    Image colour_, depth_, hdr_;                        // the land's, `share` of the screen's size
    Textures postSet_;
    Pipeline post_;
    std::thread later_;                                 // fetches what a server has and nobody has asked for yet
    struct { double dist = 0; int hands = 0; } wish_;   // a height over Asia that waits for its land
    double time_ = 0, goal_ = 5.2e6, cpuMs_ = 0, frameMs_ = 16, wholeMs_ = 0;
    double turnHeld_ = 0;                                       // seconds E has been down
    double anchorX_ = 0, anchorY_ = 0;                  // where the pointer was when the zoom began, -1..1
    bool details_ = false, shown_ = false;
    bool blind_ = false;                                        // a script goes on without a new picture of the land; the interface over it is drawn all the same
    Clock::time_point last_{};
    double told_ = 0;                                   // when `targets` was written
    void tell();
    std::vector<double> spent_[3];                      // of the frames since the last report: from one to the next, processor, graphics card; ms
    double toldAt_ = 0;
};

void App::targets() {
    auto part = [&](uint32_t n) { return std::max(1u, uint32_t(std::lround(n * share()))); };
    const uint32_t w = part(gpu_.target.width), h = part(gpu_.target.height);
    if (hdr_.width == w && hdr_.height == h) return;
    for (auto* i : {&colour_, &depth_, &hdr_}) gpu_.destroy(*i);
    gpu_.destroy(postSet_);
    if (opt_.samples > 1) colour_ = gpu_.image({.width = w, .height = h, .format = Format::Hdr, .samples = opt_.samples, .target = true});
    depth_ = gpu_.image({.width = w, .height = h, .format = Format::Depth, .samples = opt_.samples, .target = true});
    hdr_ = gpu_.image({.width = w, .height = h, .format = Format::Hdr, .target = true});
    postSet_ = gpu_.textures({&hdr_});
}

// Milliseconds this thread has worked itself. On a machine with others at work the clock on the wall says more about them than about us.
static double worked() {
#if defined(__linux__) || defined(__APPLE__)
    timespec t;
    clock_gettime(CLOCK_THREAD_CPUTIME_ID, &t);
    return double(t.tv_sec) * 1000 + double(t.tv_nsec) / 1e6;
#else
    return seconds(Clock::now() - Clock::time_point()) * 1000;
#endif
}
void App::render(float dt, bool text) {
    auto t0 = Clock::now();
    double wait = 0;
    if (!gpu_.begin()) { SDL_Delay(10); return; }
    wait = seconds(Clock::now() - t0);
    targets();
    const float w = float(gpu_.target.width), h = float(gpu_.target.height);
    double ex, ey, ez;
    cam_.ground = terrain_.groundAt(cam_.x, cam_.y) * cam_.exaggeration();
    cam_.eye(ex, ey, ez);
    double floor = terrain_.groundAt(ex, ey) * cam_.exaggeration() + Camera::kHigh + (Camera::kHigh < 6 ? 0 : cam_.dist * 0.05);      // never inside a hill
    if (ez < floor) cam_.ground += floor - ez;
    if (const int day = game_.begins / 1440; day != skyFrom_) weather_->start(1, 14, day), skyFrom_ = day;     // a war of another start has been begun or opened
    if (auto w = game_.war && game_.war->sky ? game_.war->sky : std::shared_ptr<const map::Weather>(weather_); w != sky_) sky_ = std::move(w), game_.weather = sky_.get();
    const int before = terrain_.chart();
    further(), terrain_.turn(cam_.x);
    const int chart = map::chartOf(cam_.x);
    if (terrain_.chart() != before) game_.report(chart ? "over Asia" : "over Europe");
    const bool stage = game_.stage.on || (flight_.stage && cam_.dist < 250e3);
    const double hours = stage ? game_.begins / 60 + game_.stage.hour : opt_.hour >= 0 ? game_.begins / 60 + opt_.hour : game_.pace.light(game_.minutes() / 60, dt);
    if (const bool on = !stage && opt_.hour == -1 && opt_.shots.empty() && game_.daylight(); true) day_ = time_ < 1 ? on : std::clamp(day_ + (on ? 1.5 : -1.5) * double(dt), 0.0, 1.0);
    const double lit = hours + (std::floor(hours / 24) * 24 + 11 - hours) * day_ * day_ * (3 - 2 * day_);
    world_.setDay(opt_.owners >= 0 ? opt_.owners : int(std::floor(hours / 24)));                 // motorways, bunkers and works as far as they are built
    const map::Weather& sky = chart && farSky_ ? *farSky_ : *sky_;
    if (opt_.hour != -2) terrain_.fair = false, terrain_.sky = sky.at(lit + campaign::Campaign::skyShift * 24, cam_.x, cam_.y), terrain_.skies(sky, hours + campaign::Campaign::skyShift * 24), terrain_.season = map::Weather::month(hours + campaign::Campaign::skyShift * 24);
    if (opt_.hour != -2 && opt_.rain >= 0) terrain_.sky.rain = float(opt_.rain), terrain_.sky.cloud = std::max(terrain_.sky.cloud, 0.9f), terrain_.sky.base = 500, terrain_.sky.mud = std::max(terrain_.sky.mud, 0.5f);
    terrain_.hazy = 1, terrain_.cast = {};
    if (stage) {                                        // the same fair morning every time
        auto& k = terrain_.sky;
        k.cloud = game_.stage.cloud, k.rain = 0, k.snow = 0, k.mud = 0, k.windX = 3, k.windY = 1.5f, terrain_.hazy = game_.stage.haze;
        terrain_.mist = {game_.stage.mist.much, game_.stage.mist.floor, game_.stage.mist.deep};
        terrain_.cast = {{1.45f, 1.12f, 0.92f}, {0.98f, 0.92f, 1.0f}, {1.22f, 0.98f, 0.84f}, {0.92f, 0.95f, 1.08f}};         // gold on the side of the sun, blue above
    }
    if (game_.war) {                                    // who is at war has his lamps covered
        static std::vector<uint8_t> dark;
        dark.assign(game_.war->nations.size(), 0);
        if (!stage) for (size_t i = 0; i < dark.size(); ++i) dark[i] = bool(game_.war->nations[i].foes);
        terrain_.blackout(dark);
    }
    terrain_.patient = game_.patient;
    terrain_.globe.setEra((opt_.owners >= 0 ? opt_.owners : game_.bordersOf >= 0 ? game_.bordersOf : game_.begins / 1440) >= 1339);     // 1 September 1939; the world beyond the chart stands as it did at the start
    parts_.clear();
    auto part = [&, last = worked()]() mutable { const double now = worked(); parts_.push_back(now - last), last = now; };
    terrain_.prepare(cam_, w, h, float(hdr_.height) / h, time_, dt), part();
    gpu_.stamp("stream");
    app::View v = view(dt);
    models_.begin(float(Camera::pixel(h)));
    for (auto& l : layers_) l->update(v, game_), part();
    render::marks(models_, terrain_, world_, cam_, float(Camera::pixel(h)));
    models_.end();
    if (!blind_) terrain_.shadows([&] { models_.draw(terrain_.land(), true); for (auto& l : layers_) l->shadow(v, game_); });
    gpu_.stamp("shadows"), part();

    const bool many = opt_.samples > 1;
    if (!blind_) {
        gpu_.pass({.colour = many ? &colour_ : &hdr_, .resolve = many ? &hdr_ : nullptr, .depth = &depth_, .far = 0});
        terrain_.draw([&] { models_.draw(terrain_.land()); for (auto& l : layers_) l->draw(v, game_); });
        gpu_.endPass();
    }
    gpu_.stamp("land"), part();

    gpu_.pass({.colour = &gpu_.target, .clear = false});
    gpu_.use(post_, {}, {postSet_});
    gpu_.constants(hdr_.height < gpu_.target.height ? 1.0f : 0.0f);           // fewer pixels than the screen has: draw them out finely
    gpu_.draw(3);
    if (text) {
        labels_.follow(game_.bordersOf >= 0 ? nullptr : game_.war, game_.wars);
        if (!stage && opt_.names) labels_.draw(text_, terrain_, cam_, w, h, dt, !game_.hushed);
        else labels_.none();
        game_.names.clear();
        for (auto& t : labels_.taken()) game_.names.push_back({t.x0, t.y0, t.x1, t.y1, t.great});
        for (auto& l : layers_) if (!opt_.bare) l->under(v, game_);
        for (auto l = layers_.rbegin(); l != layers_.rend() && !opt_.bare; ++l) (*l)->overlay(v, game_);          // the interface goes on top
        if (opt_.hud && window_) corner(v, dt);
        if (opt_.hud) hud(w, h);                // after the layers: counters must not cover the clock
    }
    const bool keep = !game_.keep.file.empty();             // a page he wants to have as a picture: once more, by itself
    Image page;
    text_.draw(w, h, keep);
    gpu_.endPass();
    if (keep) {
        page = gpu_.image({.width = gpu_.target.width, .height = gpu_.target.height, .format = gpu_.target.format, .target = true});
        gpu_.pass({.colour = &page}), text_.draw(w, h), gpu_.endPass();
    }
    gpu_.stamp("post and text"), part();
    cpuMs_ = (seconds(Clock::now() - t0) - wait) * 1000;
    gpu_.end();
    if (keep) save(game_.keep.file, &page), gpu_.destroy(page), game_.keep = {};
}

void App::hud(float w, float h) {
    if (!details_) return;                              // the clock and the scale belong to the interface
    const float s = std::max(1.0f, h / 1080);
    Text::Style small{13 * s, 0xc8d8dfe4u, 0, 0};
    char b[96];
    float ly = 80 * s, lx = w / 2 - 160 * s;
    auto line = [&](const char* t) { text_.box(lx, ly - 15 * s, lx + 314 * s, ly + 6 * s, 0x90201c18u), text_.add(lx + 10 * s, ly, t, small), ly += 21 * s; };
    double lon, lat;
    map::unproject(cam_.x, cam_.y, lon, lat);
    snprintf(b, sizeof b, "%.4f° %s  %.4f° %s", std::fabs(lat), lat < 0 ? "S" : "N", std::fabs(lon), lon < 0 ? "W" : "E"), line(b);
    snprintf(b, sizeof b, "frame %.1f ms   cpu %.2f   gpu %.2f   land at %.0f %%", frameMs_, cpuMs_, gpu_.gpuMs, share() * 100), line(b);
    for (auto& t : gpu_.timings) snprintf(b, sizeof b, "   %s %.2f ms", t.name, t.ms), line(b);
    auto& st = terrain_.stats;
    snprintf(b, sizeof b, "tiles %d of %d, waiting for %d", st.tiles, st.resident, st.pending), line(b);
    snprintf(b, sizeof b, "trees and houses %d", st.things), line(b);
    snprintf(b, sizeof b, "models %d in %d draws, %.2f million triangles", models_.stats.things, models_.stats.draws, models_.stats.triangles / 1e6), line(b);
    snprintf(b, sizeof b, "map: %d draws, %.2f million triangles", models_.stats.mapDraws, models_.stats.mapTriangles / 1e6), line(b);
}

void App::corner(const app::View& v, float dt) {
    const bool land = terrain_.stats.pending > 0, houses = models_.awaited();
    waited_ = land || houses ? waited_ + dt : 0;
    const char* t = !world_.hasNet() ? "There are no roads: the file europe.net is missing" : models_.pack().models.empty() ? "Houses, men and vehicles are plain shapes: their models cannot be read"
                  : waited_ > 2 ? land ? "Loading the land" : "Loading the houses" : nullptr;
    if (t) text_.add(16 * v.scale, v.h - 14 * v.scale, t, {13 * v.scale, 0xffe4efF4u, 0xb0201c18u});
}

void App::zoom(double factor, double sx, double sy) {
    goal_ = std::clamp(goal_ * factor, std::min(goal_, lowest(cam_.x, cam_.y, map::openCharts() > 1)), Camera::highest()), anchorX_ = sx, anchorY_ = sy, game_.look.wanted = false, ++game_.look.hands;
}

// The title's slow drift, and flights from one place to another: at rest at both ends, and quick in between. True while it leads the camera.
bool App::fly(double dt) {
    auto& s = game_.stage;
    if (s.on) {
        staged_ += dt, flight_ = {.stage = true};
        const double turn = staged_ * 6.2831853 / 300, on = std::sin(turn) * s.wander;       // there and back in five minutes: nothing new has to be fetched for it
        cam_.x = s.x + std::sin(s.yaw) * on, cam_.y = s.y + std::cos(s.yaw) * on, cam_.yaw = s.yaw + 0.05 * std::sin(turn * 0.7), cam_.tilt = s.tilt, cam_.dist = goal_ = s.dist;
        game_.look.wanted = false;
        return true;
    }
    staged_ = 0;
    auto& l = game_.look;
    if (l.wanted && map::chartOf(l.x) != map::chartOf(cam_.x)) l.fly = std::max(l.fly, l.fly > 0 && l.fly < 0.1 ? 0.01 : 3.2);         // to another chart one goes over the ball of the earth
    if (l.wanted && l.fly > 0) flight_ = {0, l.fly, cam_.x, cam_.y, cam_.dist, cam_.yaw, cam_.tilt, flight_.stage || l.home}, l.fly = 0, goal_ = l.dist = l.dist > 0 ? l.dist : cam_.dist;
    if (flight_.secs <= 0 || !l.wanted) { flight_.secs = 0, flight_.stage &= cam_.dist < 250e3 && l.wanted; return false; }
    flight_.t = std::min(1.0, flight_.t + dt / flight_.secs);
    const double t = flight_.t, k = t < 0.5 ? 4 * t * t * t : 1 - std::pow(2 - 2 * t, 3) / 2, d1 = goal_, d0 = flight_.d0;
    cam_.dist = std::exp(std::log(d0) + (std::log(d1) - std::log(d0)) * k);
    if (map::chartOf(l.x) != map::chartOf(flight_.x0)) {         // up until the earth is round, along the shortest way, and down
        const double high = Camera::ease(0, 0.36, t) * (1 - Camera::ease(0.64, 1, t)), s = Camera::ease(0.30, 0.70, t);
        namespace b = map::ball;
        const b::Dir from = b::fromChart(flight_.x0, flight_.y0), to = b::fromChart(l.x, l.y);
        const double all = std::acos(std::clamp(b::dot(from, to), -1.0, 1.0)), sin = std::max(1e-9, std::sin(all));
        cam_.dist = std::exp(std::log(cam_.dist) + (std::log(1.3e7) - std::log(cam_.dist)) * high);
        b::toChart(map::chartOf(t < 0.5 ? flight_.x0 : l.x), b::unit(from * (std::sin((1 - s) * all) / sin) + to * (std::sin(s * all) / sin)), cam_.x, cam_.y);
    } else {
        const double w = std::fabs(d1 / d0 - 1) > 0.05 ? (cam_.dist - d0) / (d1 - d0) : k;       // the ground runs away as fast as the height grows: the way looks straight
        cam_.x = flight_.x0 + (l.x - flight_.x0) * w, cam_.y = flight_.y0 + (l.y - flight_.y0) * w;
    }
    cam_.yaw = flight_.yaw0 + (l.yaw - flight_.yaw0) * k, cam_.tilt = flight_.tilt0 + (l.tilt - flight_.tilt0) * k;
    if (t >= 1) flight_.secs = 0, flight_.stage = l.home, l.wanted = false, l.dist = 0, s.on = std::exchange(l.home, false);
    return true;
}
void App::move(double dt) {
    for (SDL_Keycode k : std::exchange(game_.press, {})) for (const bool down : {true, false}) {        // a button on the table that stands for a key
        SDL_Event e{};
        bool quit = false;                                      // none of them leaves the game
        e.type = down ? SDL_EVENT_KEY_DOWN : SDL_EVENT_KEY_UP, e.key.key = k, e.key.down = down, e.key.timestamp = SDL_GetTicksNS();
        event(e, quit, true);
    }
    game_.landsShown = terrain_.tint > 0 && !terrain_.going, game_.groundShown = terrain_.going, terrain_.lands(game_.lands), terrain_.globe.taken(game_.taken), terrain_.globe.scheme(game_.realms.empty() ? game_.beyond : game_.realms, !game_.realms.empty());
    const bool asia = map::openCharts() > 1;
    auto above = [&](double& dist, double x, double y) {
        if (const double low = lowest(x, y, asia); dist < low) { if (!asia) wish_ = {dist, game_.look.hands}; dist = low; }
    };
    if (auto& l = game_.look; l.wanted && l.dist > 0) above(l.dist, l.x, l.y);
    if (fly(dt)) return;
    if (asia && wish_.dist > 0) { if (wish_.hands == game_.look.hands) goal_ = wish_.dist, anchorX_ = anchorY_ = 0; wish_.dist = 0; }      // Asia's land has come: down to where he was going
    above(goal_, cam_.x, cam_.y);
    if (game_.look.wanted) {                            // sent somewhere: go there, unless the wheel or the keys take over
        double k = 1 - std::exp(-dt * 6);
        if (game_.look.dist > 0) goal_ = game_.look.dist, anchorX_ = anchorY_ = 0, game_.look.dist = 0;
        cam_.x += (game_.look.x - cam_.x) * k, cam_.y += (game_.look.y - cam_.y) * k;
        if (std::hypot(game_.look.x - cam_.x, game_.look.y - cam_.y) < cam_.dist * 1e-3 && std::fabs(goal_ / cam_.dist - 1) < 0.01) game_.look.wanted = false;
    }
    // Glide towards the wanted height, keeping the land under the pointer where it is.
    double k = 1 - std::exp(-dt * 9), aspect = double(gpu_.target.width) / std::max(1u, gpu_.target.height);
    double next = std::exp(std::log(cam_.dist) + (std::log(goal_) - std::log(cam_.dist)) * k);
    if (std::fabs(next / cam_.dist - 1) > 1e-5) {
        map::ball::Dir a, b;
        const bool on = Bend(cam_).pick(cam_, anchorX_, anchorY_, aspect, a);
        cam_.dist = next;
        if (on && Bend(cam_).pick(cam_, anchorX_, anchorY_, aspect, b)) carry(cam_, a, b);
        keepOnEarth(cam_);
    }
    if (game_.sheet) { turnHeld_ = 0; return; }         // the keys belong to the paper
    const bool* keys = SDL_GetKeyboardState(nullptr);
    using K = app::Keys;
    auto down = [&](int does) { return game_.keys.down(does, keys); };
    double fwd = down(K::Forward) + keys[SDL_SCANCODE_UP] - down(K::Backward) - keys[SDL_SCANCODE_DOWN];
    double side = down(K::Right) + keys[SDL_SCANCODE_RIGHT] - down(K::Left) - keys[SDL_SCANCODE_LEFT];
    double lean = down(K::LeanUp) - down(K::LeanDown);
    // A tap of E opens the economy's sheet, so it turns the map only once it is held.
    turnHeld_ = down(K::TurnRight) ? turnHeld_ + dt : 0;
    double turn = (turnHeld_ > 0.25) - down(K::TurnLeft);
    if (fwd != 0 || side != 0) game_.look.wanted = false, ++game_.look.hands;
    double v = cam_.dist * 0.9 * game_.travel * dt * (keys[SDL_SCANCODE_LSHIFT] ? 2.5 : 1), s = std::sin(cam_.yaw), c = std::cos(cam_.yaw);
    slide(cam_, (s * fwd + c * side) * v, (c * fwd - s * side) * v);
    cam_.yaw += turn * dt * 1.2, cam_.tilt = std::clamp(cam_.tilt + lean * dt * 0.8, -1.2, 1.2);
    keepOnEarth(cam_);
}

// Beyond 60 E begins the other chart. The one is let go of first: its land fades into the globe, which rolls up to a ball; a ball is the same from either; then it rolls
// down on the other plane, and that chart's land comes in. From where the earth is a ball anyway nobody sees anything of it.
void App::cross(double dt) {
    const int now = map::chartOf(cam_.x);
    if (change_.to >= 0 && now != (change_.t < 0.5 ? 1 - change_.to : change_.to)) change_.to = -1;       // somebody has set the camera down elsewhere meanwhile
    if (change_.to < 0) {
        Camera::held = Camera::shown = 1;
        if (map::openCharts() < 2) return;
        double lon, lat;
        map::ball::lonLat(map::ball::fromChart(cam_.x, cam_.y), lon, lat);
        const int whose = map::whose(now ? lon + 1 : lon - 1, lat);         // only a degree beyond the line, or one would go to and fro on it
        if (whose == now || flight_.secs > 0) return;
        if (cam_.flat() <= 0) { map::ball::onto(whose, cam_.x, cam_.y); return; }
        change_ = {whose, cam_.dist < 6.3e6 ? 0 : 0.2};
    }
    const double before = std::exchange(change_.t, change_.t + dt / 1.4);
    if (before < 0.5 && change_.t >= 0.5) map::ball::onto(change_.to, cam_.x, cam_.y);
    if (change_.t > 0.8 && before <= 0.9 && cam_.dist < 6.3e6 && !terrain_.settled() && change_.t < 3) change_.t = std::min(change_.t, 0.8 + (change_.t - 0.8) * 0.1);          // the new land waits a little until it is there
    const double t = change_.t;
    Camera::shown = t < 0.2 ? 1 - t / 0.2 : t > 0.8 ? std::min(1.0, (t - 0.8) / 0.2) : 0;
    Camera::held = 1 - Camera::ease(0.2, 0.5, t) * (1 - Camera::ease(0.5, 0.8, t));
    if (t >= 0.5 && before < 0.5) Camera::held = 0;
    if (t >= 1) change_.to = -1, Camera::held = Camera::shown = 1;
}

void App::further(bool now) {
    if (!opt_.chart.empty() || !world_.globe || !terrain_.globe.there()) return;
    const auto& old = game_.worlds[1];
    if (coming_.valid() && coming_.wait_for(std::chrono::seconds(0)) == std::future_status::ready) {
        auto w = coming_.get();
        if (!w) { none_ = true; return; }
        const bool first = !old;
        if (auto p = std::make_shared<render::Planting>(); first && terrain_.planting() && p->init(models_.pack(), *w, {"data/map/plants.tsv", "data/map/plants_asia.tsv"})) terrain_.plant(1, p);
        game_.worlds[1] = w, map::openCharts(2), terrain_.join(w), labels_.join(*w);
        game_.report("Asia as on " + calendar::words(w->linesOf) + (w->until < 5000 ? ", until " + calendar::words(w->until) : ""));
        std::string error;
        if (first && !(farSky_ = map::Weather::of(w->folder + "asia.sky", error))) fprintf(stderr, "%s: the sky stays clear there\n", error.c_str());
    }
    const int day = opt_.owners >= 0 ? opt_.owners : int(std::floor(game_.minutes() / 1440));
    if (farSky_ && !farSky_->like(1, 14, game_.begins / 1440)) farSky_->start(1, 14, game_.begins / 1440);
    if (old) old->setDay(day), old->take(game_.taken), old->hold(game_.heldFar);
    if (none_ || coming_.valid()) return;
    if (!now && !old) {
#ifdef __EMSCRIPTEN__                                   // some twelve megabytes over a line, and as much memory: when somebody comes near it
        double lon, lat;
        map::ball::lonLat(map::ball::fromChart(cam_.x, cam_.y), lon, lat);
        bool looks = lon > 48;
        if (game_.look.wanted) map::ball::lonLat(map::ball::fromChart(game_.look.x, game_.look.y), lon, lat), looks |= lon > 48;
        if (!looks) return;
#else
        if (gpu_.frame < 30) return;                    // first the picture he waits for
#endif
    }
    if ((old && day >= old->since && day < old->until && old->era == terrain_.globe.era())) return;
    coming_ = std::async(std::launch::async, [data = opt_.data, globe = world_.globe, day, era = terrain_.globe.era(), epoch = old ? old->epoch + (1u << 20) : 0u]() -> std::shared_ptr<map::World> {
        auto w = std::make_shared<map::World>();
        std::string error;
        w->chart = 1, w->linesOf = day, w->era = era, w->epoch = epoch, w->globe = globe;
        if (w->open(data + "/asia.map", data + "/asia.vec", error)) return w;
        return fprintf(stderr, "%s\n", error.c_str()), nullptr;
    });
}

// One frame of time: the camera glides, and the clock goes as fast as it may from there.
void App::go(double dt) {
    move(dt), cross(dt);
    if (game_.quality >= 0) models_.fine = game_.quality == 0 ? 0.6f : game_.quality == 1 ? 1.0f : 1.6f;
    game_.pace.step(dt, std::min(cam_.dist, goal_)), game_.speed = game_.pace.times() / 60;
    game_.advance(dt);
}

void App::events(bool& quit) {
    for (SDL_Event e; SDL_PollEvent(&e);) event(e, quit);
}
void App::event(const SDL_Event& given, bool& quit, bool usual) {
    SDL_Event e = given;
    if ((e.type == SDL_EVENT_KEY_DOWN || e.type == SDL_EVENT_KEY_UP) && !game_.asksKey && !usual) e.key.key = game_.keys.known(e.key.key);
    double aspect = double(gpu_.target.width) / std::max(1u, gpu_.target.height);
    int ww = int(gpu_.target.width), wh = int(gpu_.target.height);
    if (window_) SDL_GetWindowSize(window_, &ww, &wh);
    auto nx = [&](float x) { return 2.0 * x / std::max(1, ww) - 1; };
    auto ny = [&](float y) { return 2.0 * y / std::max(1, wh) - 1; };
    app::View v = view(0);
    const auto was = game_.look;
    bool taken = false;
    for (auto& l : layers_) if ((taken = l->event(e, v, game_))) break;
    if (game_.look.wanted && (!was.wanted || game_.look.x != was.x || game_.look.y != was.y)) ++game_.look.sent;
    if (taken) return;
    if (e.type == SDL_EVENT_QUIT) quit = true;
    else if (e.type == SDL_EVENT_MOUSE_WHEEL) zoom(std::pow(0.80, e.wheel.y * game_.travel), nx(e.wheel.mouse_x), ny(e.wheel.mouse_y));
    else if (e.type == SDL_EVENT_MOUSE_MOTION && (e.motion.state & (SDL_BUTTON_RMASK | (game_.now() ? 0 : SDL_BUTTON_LMASK)))) {
        game_.look.wanted = false, ++game_.look.hands;
        const Bend k(cam_);                         // drag the land, or turn the globe
        map::ball::Dir a, b;
        if (k.pick(cam_, nx(e.motion.x - e.motion.xrel), ny(e.motion.y - e.motion.yrel), aspect, a) && k.pick(cam_, nx(e.motion.x), ny(e.motion.y), aspect, b) &&
            map::ball::metres(a, b) < cam_.dist) carry(cam_, a, b), keepOnEarth(cam_);
    } else if (e.type == SDL_EVENT_MOUSE_MOTION && (e.motion.state & SDL_BUTTON_MMASK))
        cam_.yaw += e.motion.xrel * 0.005, cam_.tilt = std::clamp(cam_.tilt + e.motion.yrel * 0.004, -1.2, 1.2);
    else if (e.type == SDL_EVENT_KEY_DOWN && !e.key.repeat) {
        if (e.key.key == SDLK_ESCAPE && !game_.now()) quit = true;    // in a battle the interface asks first
        if (e.key.key == SDLK_SPACE) game_.paused = !game_.paused;
        if (e.key.key == SDLK_F1) details_ = !details_;
#ifndef __EMSCRIPTEN__                                  // there the page does it: a browser asks for the player's own hand
        if (e.key.key == SDLK_F11 && window_) SDL_SetWindowFullscreen(window_, !(SDL_GetWindowFlags(window_) & SDL_WINDOW_FULLSCREEN));
#endif
        if (e.key.key == SDLK_P) terrain_.tint = terrain_.tint > 0 && !terrain_.going ? 0.0f : 1.0f, terrain_.going = false;      // politics on or off
        if (e.key.key == SDLK_F4) game_.daylight() = !game_.daylight(), game_.keepSettings = true, game_.report(game_.daylight() ? "daylight" : "the light of the hour");
        if (e.key.key == SDLK_F5) terrain_.going = !terrain_.going;     // the ground as an army finds it
        if (e.key.key == SDLK_HOME) goal_ = 5.2e6, cam_.yaw = cam_.tilt = 0, anchorX_ = anchorY_ = 0, game_.look.wanted = false, ++game_.look.hands;
    }
}

void App::save(const std::string& file, const Image* page) {
    gpu_.waitIdle();
    auto px = gpu_.readBack(page);
    const app::Game::Keep* part = page ? &game_.keep : nullptr;
    for (size_t i = 3; i < px.size(); i += 4) px[i] = 255;
    const int w = int(gpu_.target.width), h = int(gpu_.target.height);
    int x0 = 0, y0 = 0, x1 = w, y1 = h;
    if (part) x0 = std::clamp(int(part->x0), 0, w - 1), y0 = std::clamp(int(part->y0), 0, h - 1), x1 = std::clamp(int(part->x1), x0 + 1, w), y1 = std::clamp(int(part->y1), y0 + 1, h);
    stbi_write_png(file.c_str(), x1 - x0, y1 - y0, 4, px.data() + (size_t(y0) * size_t(w) + size_t(x0)) * 4, w * 4);
}

int App::play() {                                       // sixty frames to the second, however long they take
    app::Play p;
    bool quit = false;
    auto frame = [&](bool on) {
        time_ += 1 / 60.0;
        if (on) go(1 / 60.0);
        else move(1 / 60.0), cross(1 / 60.0);
        render(1 / 60.0f, true);
    };
    // WW2_EVERY=10: while a script lets time go by, the land is drawn every tenth time only. For machines with a small graphics chip; every picture it takes is whole.
    const int every_ = std::max(1, std::atoi(std::getenv("WW2_EVERY") ? std::getenv("WW2_EVERY") : "1"));
    p.run = [&, every_, k = 0](double s) mutable { for (int i = 0; i < std::max(1, int(s * 60 + 0.5)); ++i) blind_ = k++ % every_ != 0, frame(true); blind_ = false; };
    auto come = [&, every_] { for (int i = 0; i < 3000 && (i < 4 || !settled() || game_.loading); ++i) blind_ = i % every_ != 0, frame(false); blind_ = false; };
    p.send = [&](const SDL_Event& e) { event(e, quit); };
    p.shot = [&](const std::string& n) {
        come();                                         // the land may take a while to come in
        for (int i = 0; i < 2; ++i) frame(false);
        save("shots/" + n + ".png");
    };
    p.sky = [&](const std::string& day) { int to = 0; campaign::Campaign::skyShift = calendar::read(day.c_str(), to) ? to - int(std::floor(game_.minutes() / 1440)) : 0; };
    p.light = [&](double hour) { opt_.hour = hour < 0 ? -1 : std::floor(game_.minutes() / 1440) * 24 + hour - game_.begins / 60; };
    p.look = [&](double x, double y, double dist, double yaw, double tilt) {
        cam_.x = x, cam_.y = y, cam_.dist = goal_ = dist, cam_.yaw = yaw * 0.0174533, cam_.tilt = tilt * 0.0174533, anchorX_ = anchorY_ = 0, game_.look.wanted = false;
        game_.pace.snap(dist), game_.speed = game_.pace.times() / 60;
        come();
    };
    p.project = [&](double x, double y, float& sx, float& sy) { app::View v = view(0); return v.project(x, y, v.terrain.groundAt(x, y), sx, sy); };
    p.rooms = [&](int& a, int& b, int& c) { a = models_.stats.pieces, b = models_.stats.pages, c = models_.stats.starved; };
    p.zoom = [&](double dist) { goal_ = dist, anchorX_ = anchorY_ = 0; };
    p.film = [&](const std::string& name, int n, int every, double dx, double dy) {      // and flies so many metres east and north meanwhile
        std::filesystem::create_directories("shots/film");
        for (int i = 0; i < n * every; ++i) {
            cam_.x += dx / (n * every), cam_.y += dy / (n * every);
            frame(true);
            char at[160];
            snprintf(at, sizeof at, "%.2f s, from %.0f m: %.1f times, %02d:%05.2f, screen %.2f, cpu %.2f gpu %.2f ms", time_, cam_.dist, game_.pace.times(), int(game_.minutes()) / 60 % 24, std::fmod(game_.minutes(), 60.0), game_.reel.now(), cpuMs_, gpu_.gpuMs);
            puts(at);
            if (i % every == 0) snprintf(at, sizeof at, "shots/film/%s.%03d.png", name.c_str(), i / every), save(at);
        }
    };
    p.arrive = [&](const std::string& name, double x, double y, double dist, double yaw, double tilt, double from) {
        if (from > 0) p.look(x, y, from, yaw, tilt), goal_ = dist;
        else cam_.x = x, cam_.y = y, cam_.dist = goal_ = dist, cam_.yaw = yaw * 0.0174533, cam_.tilt = tilt * 0.0174533, anchorX_ = anchorY_ = 0, game_.look.wanted = false;
        game_.pace.snap(cam_.dist), game_.speed = game_.pace.times() / 60;
        static constexpr double kAt[] = {0, 0.1, 0.25, 0.5, 1, 1.5, 2, 3, 4, 5, 8};
        struct Seen { double at; std::vector<uint8_t> px; };
        std::vector<Seen> seen;                         // written when all is over: that takes longer than a picture may
        std::filesystem::create_directories("shots/film");
        const bool patient = std::exchange(game_.patient, false);      // scripts wait for ruins and craters; a player does not, and it is his picture that is wanted
        const auto begin = Clock::now();
        double last = 0, still = -1, worst = 0, before = 0;
        std::vector<double> parts;                      // of the longest frame, as WW2_SLOW prints them
        for (size_t k = 0; k < std::size(kAt);) {
            const double now = seconds(Clock::now() - begin), dt = std::max(0.001, now - last);
            if (dt < 1 / 60.0 && last > 0) { std::this_thread::sleep_for(std::chrono::duration<double>(1 / 60.0 - dt)); continue; }
            last = now, time_ += dt, go(std::min(dt, 0.1));
            const double gone = seconds(Clock::now() - begin) - now;
            render(float(std::min(dt, 0.1)), true);
            if (const double all = seconds(Clock::now() - begin) - now; all > worst) worst = all, before = gone, parts = parts_;
            if (!settled() || game_.loading) still = -1; else if (still < 0) still = now;
            if (now < kAt[k]) continue;
            printf("%s %.2f s, from %.0f m: %s%s, %d tiles, %d things, %.2f + %.2f million triangles, longest frame %.0f ms, %.0f of it before drawing\n", name.c_str(), now, cam_.dist, settled() ? "settled" : "land coming in", game_.loading ? ", troops being worked out" : "", terrain_.stats.tiles, terrain_.stats.things, models_.stats.triangles / 1e6, models_.stats.mapTriangles / 1e6, worst * 1000, before * 1000);
            gpu_.waitIdle(), seen.push_back({now, gpu_.readBack()}), ++k;
        }
        game_.patient = patient;
        printf("%s: at rest after %.2f s; parts of the longest frame, ms worked", name.c_str(), still);
        for (double q : parts) printf(" %.1f", q);
        puts("");
        for (auto& s : seen) {
            char at[160];
            snprintf(at, sizeof at, "shots/film/%s.%04d.png", name.c_str(), int(s.at * 100));
            for (size_t i = 3; i < s.px.size(); i += 4) s.px[i] = 255;
            stbi_write_png(at, int(gpu_.target.width), int(gpu_.target.height), 4, s.px.data(), int(gpu_.target.width) * 4);
        }
    };
    const bool ok = p.play(opt_.play, game_);
    puts(ok ? "passed" : "FAILED");
    return !ok;
}

int App::shots() {
    for (auto& s : opt_.shots) {
        map::project(s.lon, s.lat, cam_.x, cam_.y);
        game_.pace.snap(s.dist), game_.speed = game_.pace.times() / 60;
        cam_.dist = s.dist, cam_.yaw = s.yaw * 0.0174533, cam_.tilt = s.tilt * 0.0174533;
        auto t0 = Clock::now();
        int n = 0;
        double used = 0;
        for (; n < 6000 && (n < 40 || !settled() || game_.loading) && (used = seconds(Clock::now() - t0)) < (opt_.still ? 150 : 25); ++n) {        // a still picture is for comparing: on a busy machine it needs its time
            time_ += 1 / 60.0, render(opt_.still ? 0 : 1 / 60.0f, true);
            if (n > 40 && game_.loading) std::this_thread::sleep_for(std::chrono::milliseconds(15));       // leave the processor to those who are being waited for: drawing may be in software
        }
        std::vector<double> ms;                                             // of the last sixty frames: one alone says little
        if (opt_.still) { time_ = std::ceil(time_ / 1000) * 1000; for (int i = 0; i < opt_.after; ++i) { time_ += 1 / 60.0, render(1 / 60.0f, true); if (i >= opt_.after / 3) ms.push_back(gpu_.gpuMs); } }     // the same moment however long the land took to come in
        save(s.file);
        printf("%s: %d frames in %.2f s%s, gpu %.2f ms (", s.file.c_str(), n, used, settled() ? "" : " (NOT SETTLED)", gpu_.gpuMs);
        if (!ms.empty()) std::sort(ms.begin(), ms.end()), printf("median %.2f, least %.2f; ", ms[ms.size() / 2], ms[0]);
        for (auto& t : gpu_.timings) printf("%s %.2f  ", t.name, t.ms);
        printf(") cpu %.2f ms, %d tiles, %d things, models %.2f + %.2f million triangles in %d + %d draws, %d pieces and %d pages wanted, %d without room\n", cpuMs_, terrain_.stats.tiles, terrain_.stats.things, models_.stats.triangles / 1e6, models_.stats.mapTriangles / 1e6, models_.stats.draws, models_.stats.mapDraws, models_.stats.pieces, models_.stats.pages, models_.stats.starved);
        if (!terrain_.fair) printf("   sun %.0f degrees, cloud %.0f%%, rain %.1f mm/h, snow %.0f cm\n", terrain_.sky.sun * 57.3f, terrain_.sky.cloud * 100, terrain_.sky.rain, terrain_.sky.snow);
        fflush(stdout);
    }
    return 0;
}

// From all of Europe down to the field at Mokra, along the ground, and out again, at a steady 60 frames a second.
int App::bench() {
    double mx, my;
    map::project(18.905, 50.975, mx, my);
    struct Leg { const char* name; double secs, d0, d1, dx, dy; } legs[] = {
        {"Europe to a field", 9, 5.0e6, 500, 0, 0}, {"along the front, 500 m up", 5, 500, 500, 1200, 600},
        {"sweep at 20 km", 4, 2.0e4, 2.0e4, 60000, 20000}, {"out to Europe", 5, 500, 5.0e6, 0, 0}};
    printf("%s, %ux%u, %dx samples\n", gpu_.name.c_str(), gpu_.target.width, gpu_.target.height, opt_.samples);
    bool ok = true;
    for (auto& l : legs) {
        cam_.x = mx, cam_.y = my, cam_.dist = l.d0;
        for (int i = 0; i < 1500 && (i < 10 || !settled()); ++i) time_ += 1 / 60.0, render(1 / 60.0f, true);
        std::vector<double> gpu, cpu;
        int n = int(l.secs * 60), waiting = 0, late = 0;
        auto next = Clock::now();
        for (int i = 0; i < n; ++i) {
            double k = double(i) / n, e = k * k * (3 - 2 * k);
            cam_.dist = std::exp(std::log(l.d0) + (std::log(l.d1) - std::log(l.d0)) * e), cam_.x = mx + l.dx * k, cam_.y = my + l.dy * k;
            time_ += 1 / 60.0;
            render(1 / 60.0f, true);
            cpu.push_back(cpuMs_);
            if (i > 2) gpu.push_back(gpu_.gpuMs);
            waiting += terrain_.stats.pending > 0;
            next += std::chrono::microseconds(16667);
            if (Clock::now() > next) ++late, next = Clock::now();
            else std::this_thread::sleep_until(next);
        }
        std::sort(gpu.begin(), gpu.end()), std::sort(cpu.begin(), cpu.end());
        auto at = [](std::vector<double>& v, double q) { return v[size_t(q * double(v.size() - 1))]; };
        printf("%-28s gpu median %5.2f  99%% %5.2f  worst %5.2f | cpu median %5.2f  99%% %5.2f | %d of %d frames late, %d waiting for detail\n",
               l.name, at(gpu, .5), at(gpu, .99), gpu.back(), at(cpu, .5), at(cpu, .99), late, n, waiting);
        fflush(stdout);
        ok &= at(gpu, .99) < 16.6;
    }
    if (opt_.advance > 0) ok &= flight();
    return !ok;
}

// --bench --advance MINUTES: low over the roads from Łódź to Warsaw, or the way of WW2_FLIGHT, while the war goes on, an hour of it every six seconds. New troops, columns and
// land all the way, and nothing may make a frame late. The time the war itself takes in a frame counts as well.
bool App::flight() {
    double x0, y0, x1, y1;
    double from[2] = {19.46, 51.77}, to[2] = {20.90, 52.20};
    const char* way = std::getenv("WW2_FLIGHT");              // another way: LONGITUDE:LATITUDE:LONGITUDE:LATITUDE
    if (way) std::sscanf(way, "%lf:%lf:%lf:%lf", &from[0], &from[1], &to[0], &to[1]);
    map::project(from[0], from[1], x0, y0), map::project(to[0], to[1], x1, y1);
    cam_.x = x0, cam_.y = y0, cam_.dist = 900;
    for (int i = 0; i < 1500 && (i < 10 || !settled() || game_.loading); ++i) time_ += 1 / 60.0, render(1 / 60.0f, true);
    game_.patient = false, game_.paused = false;
    std::vector<double> war, all, own;
    int late = 0;
    const int n = 20 * 60;
    auto next = Clock::now();
    for (int i = 0; i < n; ++i) {
        const double k = double(i) / n;
        cam_.x = x0 + (x1 - x0) * k, cam_.y = y0 + (y1 - y0) * k, time_ += 1 / 60.0;
        const auto t = Clock::now();
        const double w = worked();
        game_.speed = 10, game_.paused = false, game_.advance(1 / 60.0);
        war.push_back(seconds(Clock::now() - t) * 1000);
        render(1 / 60.0f, true);
        all.push_back(war.back() + cpuMs_), own.push_back(worked() - w);
        if (own.back() > 10 && std::getenv("WW2_SLOW")) {
            printf("  frame %d, %s: worked %.1f ms of %.1f; the war %.1f, parts", i, std::to_string(int(game_.minutes())).c_str(), own.back(), all.back(), war.back());
            for (double q : parts_) printf(" %.1f", q);
            puts("");
        }
        next += std::chrono::microseconds(16667);
        if (Clock::now() > next) ++late, next = Clock::now();
        else std::this_thread::sleep_until(next);
    }
    game_.paused = true;
    const int over = int(std::count_if(all.begin(), all.end(), [](double v) { return v > 16.6; }));
    std::sort(war.begin(), war.end()), std::sort(all.begin(), all.end()), std::sort(own.begin(), own.end());
    auto at = [](std::vector<double>& v, double q) { return v[size_t(q * double(v.size() - 1))]; };
    printf("%-28s cpu median %5.2f  99%% %5.2f  worst %5.2f, of it the war worst %5.2f | %d of %d frames late, %d by the cpu alone\n", way ? way : "Lodz to Warsaw, the war on", at(all, .5), at(all, .99), all.back(), war.back(), late, n, over);
    printf("%-28s     median %5.2f  99%% %5.2f  worst %5.2f\n", "  this thread's own work", at(own, .5), at(own, .99), own.back());
    return at(own, .99) < 16.6;
}

int App::run(const Options& o) {
    opt_ = o;
    std::string error, why;
    // The models take as long to read as the map, and nobody else needs that thread or that line meanwhile.
    const char* other = std::getenv("WW2_MODELS");               // another file of models: tools/assets/make leaves one in out/assets
    const std::string models = other ? other : o.data + "/models.pack";
    auto loaded = std::async(std::launch::async, [&] { return models_.load(models, why); });
    const bool screen = o.shots.empty() && !o.bench && o.play.empty();
    if (o.owners >= 0) world_.linesOf = o.owners;
    world_.chart = map::chart();
    if (!o.chart.empty()) { if (!world_.open(o.data + "/" + o.chart + ".map", o.data + "/" + o.chart + ".vec", error)) { fprintf(stderr, "%s\n", error.c_str()); return 1; } }
    else if (!world_.open(o.data + "/europe.map", o.data + "/europe.vec", error) && !world_.open(o.data + "/europe8.map", o.data + "/europe.vec", error)) {
        fprintf(stderr, "%s\n", error.c_str());
        return 1;
    }
    if (o.chart.empty()) terrain_.globe.start(o.data + "/world.globe", world_);
    else Camera::whole = true, terrain_.margin = false;                               // margin.glsl knows the frame of Europe's chart only
    if (auto w = map::Weather::of(world_.folder + (o.chart.empty() ? "europe" : o.chart) + ".sky", error)) weather_ = std::move(w); else fprintf(stderr, "%s: the sky stays clear\n", error.c_str());
    if (screen) {
        if (!SDL_Init(SDL_INIT_VIDEO)) { fprintf(stderr, "SDL: %s\n", SDL_GetError()); return 1; }
        window_ = SDL_CreateWindow("ww2", 1600, 900, Gpu::windowFlags() | SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY | (o.windowed ? 0 : SDL_WINDOW_MAXIMIZED));
        if (!window_) { fprintf(stderr, "SDL: %s\n", SDL_GetError()); return 1; }
    }
    gpu_.init(window_, uint32_t(o.width), uint32_t(o.height), o.validate);
    if (!text_.init(gpu_, o.data + "/font.bin", gpu_.target.format, error)) { fprintf(stderr, "%s\n", error.c_str()); return 1; }
    targets();
    PipelineInfo p{.vert = full_vert, .frag = post_frag, .textures = {postSet_}, .colour = gpu_.target.format};
    post_ = gpu_.pipeline(p);
    terrain_.init(gpu_, world_, Format::Hdr, Format::Depth, o.samples);
    {
        if (loaded.get() && models_.init(gpu_, models, terrain_.land(), Format::Hdr, Format::Depth, o.samples, gpu_.small, why)) printf("%zu models of our own, %u texture pages to come\n", models_.pack().models.size(), models_.pack().pages);
        else fprintf(stderr, "%s: drawn with the simple shapes\n", why.c_str());
        models_.fine = gpu_.small ? 0.6f : 1.6f;                    // finer levels reach further on a real graphics card
        if (planting_.init(models_.pack(), world_, {"data/map/plants.tsv"}) && !std::getenv("WW2_OLD_TREES")) terrain_.plant(&models_, &planting_);
    }
    game_.music = models.substr(0, models.rfind('/') + 1) + "music";        // the score's files, or the repository's own; without either there is no music
#ifndef __EMSCRIPTEN__
    if (!std::ifstream(game_.music + "/title.ogg") && std::ifstream("assets/music/title.ogg")) game_.music = "assets/music";
#endif
    game_.staff = o.staff, game_.companies = o.companies, game_.hashes = o.hashes;
    game_.trace = o.trace || !o.play.empty() || !o.targets.empty();
    if (o.battle) scenario::villages(world_);
    labels_.init(world_, terrain_.globe);
    if (o.owners >= 0) world_.setOwners(world_.ownersOn(o.owners));
    {
        const auto all = campaign::readStarts(campaign::findFiles("."));
        campaign::Start s = all[0];
        if (!o.start.empty() && std::none_of(all.begin(), all.end(), [&](auto& x) { return x.id == o.start; })) {      // never another war than the one asked for
            fprintf(stderr, "no such start: %s. There are:", o.start.c_str());
            for (auto& x : all) fprintf(stderr, " %s", x.id.c_str());
            return fprintf(stderr, "\n"), 2;
        }
        for (auto& x : all) if (x.id == o.start) s = x;
        game_.start = s.id == all[0].id ? "" : s.id, game_.eve(s.day * 24 + s.hour), weather_->start(1, 14, s.day);
    }
    game_.country = o.country == "Germany" ? "" : o.country;
    if (o.battle && game_.start.empty() && game_.country.empty() && !game_.startMokra(world_)) fprintf(stderr, "no battle: the map has no railway at Mokra\n");
    if (o.chart.empty()) {                                       // the browser has none so far, nor has whoever plays with an older set of files: then the globe stands there as before
        none_ = std::getenv("WW2_NO_ASIA") || !terrain_.globe.there() || !map::openSource(o.data + "/asia.map");
        printf("Asia: %s\n", none_ ? "no asia.map in this folder, the globe stands for it" : "asia.map is there and is read when the picture stands");
    }
    if (!o.view.empty()) layers_.push_back(app::makeViewer(o.view));
    else if (!o.chart.empty()) {}
    else layers_.push_back(app::makeCover()), layers_.push_back(app::makeEconomy()), layers_.push_back(app::makeFleet()), layers_.push_back(app::makeWorld()), layers_.push_back(app::makeUi()), layers_.push_back(app::makePhysics()), layers_.push_back(app::makePall()), layers_.push_back(app::makeUnits()), layers_.push_back(app::makeSound()), layers_.push_back(app::makeCampaign());
    for (auto& l : layers_) game_.layers.push_back(l.get());
    game_.world = &world_, game_.worlds[0] = std::shared_ptr<map::World>(&world_, [](map::World*) {}), sky_ = weather_, game_.weather = sky_.get(), game_.front = o.front || (screen && !o.trace && o.advance <= 0);
    { app::View v = view(0); for (auto& l : layers_) l->init(v, game_); }
    if (!game_.broken.empty()) {                                 // a file of data/ that somebody has written wrongly: never a game without politics, books or ships. In the browser the page shows what begins with "ww2: "
        fprintf(stderr, "ww2: The game cannot begin. %s\n", game_.broken.c_str());
        if (screen) SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "WW2", ("The game cannot begin.\n\n" + game_.broken).c_str(), window_);
        return 1;
    }
    if (!screen && (std::getenv("WW2_ASIA") || std::any_of(o.shots.begin(), o.shots.end(), [](const Shot& s) { return s.lon >= 60; }))) await();         // pictures wait for it, if they are of it
    game_.patient = o.advance > 0 || !o.play.empty() || !o.shots.empty();
    if (o.advance > 0) { game_.paused = false; for (int i = 0; i < int(o.advance * 4); ++i) game_.advance(0.25); game_.paused = true; }
    map::project(map::charts[map::chart()].lon, map::charts[map::chart()].lat, cam_.x, cam_.y);
    cam_.dist = goal_ = 5.2e6;
    if (!o.look.empty()) {
        const Shot& s = o.look[0];
        map::project(s.lon, s.lat, cam_.x, cam_.y), cam_.dist = goal_ = s.dist, cam_.yaw = s.yaw * 0.0174533, cam_.tilt = s.tilt * 0.0174533;
        game_.pace.snap(s.dist), game_.speed = game_.pace.times() / 60;
    }
    if (!o.view.empty()) map::project(kField[0], kField[1], cam_.x, cam_.y), cam_.dist = goal_ = 120;

    int result = 0;
    if (!o.shots.empty()) result = shots();
    else if (o.bench) result = bench();
    else if (!o.play.empty()) result = play();
    else {
#ifdef __EMSCRIPTEN__
        puts("playing");
        // The browser calls us for each frame, so that it can show the last one and hand over keys and clicks between them.
        emscripten_set_main_loop_arg([](void* a) { if (static_cast<App*>(a)->step()) emscripten_cancel_main_loop(), puts("over"); }, this, 0, false);
        return 0;
#else
        while (!step()) {}
#endif
    }
    finish();
    return result;
}

bool App::step() {                                      // of the real game, with its window; true when it is over
    const auto t = Clock::now();
    const double dt = last_ == Clock::time_point{} ? 0 : std::min(0.1, seconds(t - last_));
    bool quit = false;
    wholeMs_ = seconds(t - last_) * 1000, last_ = t, time_ += dt, frameMs_ += (dt * 1000 - frameMs_) * 0.05;
    events(quit);
    quit |= game_.quit;
    go(dt);
    render(float(dt), true);
    if (!shown_ && gpu_.frame > 3 && (terrain_.settled() || time_ > 15)) {
        shown_ = true;
#ifdef __EMSCRIPTEN__
        puts("shown"), fflush(stdout);                  // the page takes its curtain away
#endif
    }
    if (opt_.share <= 0 && shown_ && time_ > 2 && sharp_.step(wholeMs_ / 1000, gpu_.gpuMs / 1000, cpuMs_ / 1000) && opt_.tell > 0) printf("%.1f s: the land at %.0f %%\n", time_, share() * 100);
    if (!opt_.targets.empty() && time_ > told_ + 0.1) {
        told_ = time_;
        if (FILE* f = fopen((opt_.targets + ".new").c_str(), "w")) {
            for (auto& t : game_.targets) fprintf(f, "%s %.0f %.0f\n", t.name.c_str(), t.x, t.y);
            fclose(f), rename((opt_.targets + ".new").c_str(), opt_.targets.c_str());
        }
    }
    if (!later_.joinable() && gpu_.frame > 30 && weather_->far()) later_ = std::thread([this] { map::later = true, weather_->rest(); });
    if (opt_.tell > 0) tell();
    if (opt_.seconds > 0 && time_ > opt_.seconds) quit = true, printf("%llu frames in %.1f s, %d tiles, %d places waiting, %s video\n", (unsigned long long)gpu_.frame, time_, terrain_.stats.tiles, terrain_.stats.pending, SDL_GetCurrentVideoDriver());
    return quit;
}

void App::tell() {
    spent_[0].push_back(wholeMs_), spent_[1].push_back(cpuMs_), spent_[2].push_back(gpu_.gpuMs);
    if (time_ < toldAt_ + opt_.tell) return;
    auto at = [](std::vector<double>& v, double q) { std::sort(v.begin(), v.end()); return v[size_t(q * double(v.size() - 1))]; };
    printf("%.0f s, from %.0f m, %ux%u, land at %.0f %%: %.1f frames a second; frame median %.1f ms, 99%% %.1f; processor %.1f, %.1f; graphics card %.1f, %.1f (", time_, cam_.dist, gpu_.target.width, gpu_.target.height, share() * 100, double(spent_[0].size()) / (time_ - toldAt_),
           at(spent_[0], .5), at(spent_[0], .99), at(spent_[1], .5), at(spent_[1], .99), at(spent_[2], .5), at(spent_[2], .99));
    for (auto& t : gpu_.timings) printf("%s %.1f  ", t.name, t.ms);
    printf(") %d tiles, waiting for %d; %.0f MB in use\n", terrain_.stats.tiles, terrain_.stats.pending, memoryInUse()), fflush(stdout);
    for (auto& v : spent_) v.clear();
    toldAt_ = time_;
}

void App::finish() {
    if (later_.joinable()) later_.join();
    if (coming_.valid()) coming_.wait();
    gpu_.waitIdle();
    for (auto& l : layers_) l->shutdown(gpu_);
    layers_.clear();
    models_.shutdown(), terrain_.shutdown(), text_.shutdown();
    for (auto* i : {&colour_, &depth_, &hdr_}) gpu_.destroy(*i);
    gpu_.destroy(post_), gpu_.destroy(postSet_);
}
}  // namespace

int main(int argc, char** argv) {
    Options o;
    bool shared = false, check = false;
    const char* home = std::getenv("HOME");
    const char* data = std::getenv("WW2_DATA");
    o.data = data ? data : std::string(home ? home : ".") + "/ww2-data";
#ifdef CLICKED
    app::settle(o.data, data);
#endif
    for (int i = 1; i < argc; ++i) {
        std::string a = argv[i];
        auto value = [&] { return i + 1 < argc ? argv[++i] : ""; };
        if (a == "--data") o.data = value();
        else if (a == "--check-map") check = true;
        else if (a == "--size") sscanf(value(), "%dx%d", &o.width, &o.height);
        else if (a == "--samples") o.samples = std::atoi(value());
        else if (a == "--validate") o.validate = true;
        else if (a == "--trace") o.trace = true;
        else if (a == "--staff") o.staff = true;
        else if (a == "--front") o.front = true;
        else if (a == "--play") o.play = value();
        else if (a == "--targets") o.targets = value();
        else if (a == "--bench") o.bench = true;
        else if (a == "--seconds") o.seconds = std::atof(value());
        else if (a == "--no-hud") o.hud = false;
        else if (a == "--start") o.start = value();
        else if (a == "--country") o.country = value();             // "France": as the map calls it
        else if (a == "--owners") { if (!calendar::read(value(), o.owners) || o.owners < 0) { fprintf(stderr, "--owners 1938-10-15\n"); return 2; } }        // borders as they were that day
        else if (a == "--bare") o.hud = false, o.bare = true;          // the land and its names, nothing of the interface
        else if (a == "--chart") { o.chart = value(), o.hud = o.battle = false, o.bare = true; if (o.hour == -1) o.hour = -2; if (!map::useChart(o.chart)) { fprintf(stderr, "no such chart: %s\n", o.chart.c_str()); return 2; } }
        else if (a == "--no-names") o.hud = o.names = false, o.bare = true;       // the land alone: photographs
        else if (a == "--hour") o.hour = std::atof(value());
        else if (a == "--fair") o.hour = -2;
        else if (a == "--stand") Camera::kHigh = std::max(0.5, std::atof(value())), Camera::kLeast = -0.15;       // for photographs: the eye so many metres above the ground at least, and it may look up a little
        else if (a == "--lens") Camera::kFov = 2 * std::atan(12 / std::max(10.0, std::atof(value())));      // of a camera with a frame of 24 x 36 mm; the game's own is one of 33
        else if (a == "--rain") o.rain = std::atof(value());
        else if (a == "--advance") o.advance = std::atof(value());
        else if (a == "--companies") o.companies = true;
        else if (a == "--hashes") o.hashes = true;
        else if (a == "--no-battle") o.battle = false;
        else if (a == "--still") o.still = true;                       // pictures that can be compared bit by bit
        else if (a == "--windowed") o.windowed = true;
        else if (a == "--after") o.after = std::max(1, std::atoi(value()));
        else if (a == "--share") o.share = std::clamp(std::atof(value()) / 100, 0.25, 1.0), shared = true;
        else if (a == "--tell") o.tell = std::atof(value());
        else if (a == "--look") {
            Shot s;
            if (sscanf(value(), "%lf:%lf:%lf:%lf:%lf", &s.lon, &s.lat, &s.dist, &s.yaw, &s.tilt) < 3) { fprintf(stderr, "--look LON:LAT:DISTANCE[:YAW[:TILT]]\n"); return 2; }
            o.look = {s};
        }
        else if (a == "--field") { if (sscanf(value(), "%lf:%lf", &kField[0], &kField[1]) != 2) { fprintf(stderr, "--field LON:LAT\n"); return 2; } }
        else if (a == "--view") { o.view = value(), o.battle = false; if (o.hour == -1) o.hour = -2; }
        else if (a == "--shot") {
            Shot s;
            char file[256] = "";
            const char* say = value();
            std::string drive;                          // of a file on Windows, "C:": that colon parts nothing
#ifdef _WIN32
            if (say[0] && say[1] == ':') drive.assign(say, 2), say += 2;
#endif
            if (!o.view.empty()) {                      // --view NAMES --shot FILE:DISTANCE[:YAW[:TILT]]
                if (sscanf(say, "%255[^:]:%lf:%lf:%lf", file, &s.dist, &s.yaw, &s.tilt) < 2) { fprintf(stderr, "--view NAMES --shot FILE:DISTANCE[:YAW[:TILT]]\n"); return 2; }
                s.lon = kField[0], s.lat = kField[1];
            } else if (sscanf(say, "%255[^:]:%lf:%lf:%lf:%lf:%lf", file, &s.lon, &s.lat, &s.dist, &s.yaw, &s.tilt) < 4) { fprintf(stderr, "--shot FILE:LON:LAT:DISTANCE[:YAW[:TILT]]\n"); return 2; }
            s.file = drive + file, o.shots.push_back(s);
        } else {
            fprintf(stderr, "ww2 "
                "[--data DIR] [--check-map] "
                "[--size WxH] "
                "[--samples 1|2|4] "
                "[--share PERCENT] "
                "[--windowed] "
                "[--bench] "
                "[--shot FILE:LON:LAT:DISTANCE[:YAW[:TILT]]]... "
                "[--look LON:LAT:DISTANCE[:YAW[:TILT]]] "
                "[--tell SECONDS] "
                "[--seconds N] "
                "[--advance MINUTES] "
                "[--hashes] "
                "[--companies] "
                "[--start YYYY-MM-DD] [--country NAME] "
                "[--no-battle] "
                "[--chart NAME] "
                "[--no-hud] "
                "[--bare | --no-names] "
                "[--owners DATE] "
                "[--hour N | --fair] [--rain MM] [--stand METRES] [--lens MM] "
                "[--still "
                "[--after FRAMES]] "
                "[--validate] "
                "[--trace] "
                "[--staff] "
                "[--front] "
                "[--play SCRIPT] "
                "[--targets FILE]\n");
            return 2;
        }
    }
    if (check) return printf("%s\n", o.data.c_str()), !map::intact(o.data, [](const std::string& f, const char* how) { printf("%-20s %s\n", f.c_str(), how), fflush(stdout); });
#ifdef CLICKED
    if (o.shots.empty() && !o.bench && o.play.empty() && !app::askForMap(o.data)) return 1;
#endif
    if (!shared && o.shots.empty() && !o.bench && o.play.empty()) o.share = 0;       // on a screen it goes by the card
    if (o.samples < 0 && o.play.empty() && o.shots.empty() && !o.trace && !o.bench)
        if (std::ifstream in(app::Game().folder() + "/settings.txt"); in) {             // edges cannot be smoothed otherwise once the pictures are laid out
        std::string what;
        for (std::string v; in >> what >> v;) if (what == "quality") { const int q = std::atoi(v.c_str()); if (q >= 0) o.samples = q == 0 ? 1 : q == 1 ? 2 : 4; }
    }
    if (o.samples != 1 && o.samples != 2 && o.samples != 4) o.samples = 4;
#ifdef __EMSCRIPTEN__
    // Asking for the graphics card takes turns of the browser's loop, so the game begins when it has come: src/web/device.cpp.
    static App app;
    static const Options given = o;
    ww2Device([] { app.run(given); });
    emscripten_exit_with_live_runtime();
#else
    App app;
    return app.run(o);
#endif
}
