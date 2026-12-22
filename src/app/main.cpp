// The game's window, camera and main loop. Without a window it takes screenshots or runs the benchmark.
#include "game.hpp"
#include "labels.hpp"
#include "play.hpp"
#include <SDL3/SDL.h>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <stb_image_write.h>
#include <thread>
#include "full_vert.h"
#include "post_frag.h"

namespace {
using Clock = std::chrono::steady_clock;
double seconds(Clock::duration d) { return std::chrono::duration<double>(d).count(); }

constexpr double kField[2] = {18.9203, 50.9699};        // open fields south of Mokra, where --view shows models
struct Shot { std::string file; double lon, lat, dist, yaw = 0, tilt = 0; };
struct Options {
    std::string data;
    int width = 1920, height = 1080, samples = 4;
    bool validate = false, trace = false, staff = false, front = false, bench = false, hud = true, bare = false, windowed = false, battle = true;
    double hour = -1;                                   // light and weather of this hour since midnight before 1 September 1939, for pictures; -2: a fair afternoon
    double advance = 0;                                 // minutes to run the battle before a screenshot
    double seconds = 0;                                 // close the window by itself after this long
    std::vector<Shot> shots;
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
    void events(bool& quit);
    void event(const SDL_Event& e, bool& quit);
    void move(double dt);
    void go(double dt);
    void zoom(double factor, double sx, double sy);
    int shots();
    int bench();
    int play();
    void save(const std::string& file);

    Options opt_;
    SDL_Window* window_ = nullptr;
    map::World world_;
    map::Weather weather_;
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
        return {gpu_, terrain_, models_, text_, cam_, world_, w, h, std::max(1.0f, h / 1080) * game_.paper, time_, dt, kHdr, kDepth, VkSampleCountFlagBits(opt_.samples)};
    }
    Image colour_, depth_, hdr_;
    VkDescriptorSetLayout postSetLayout_ = VK_NULL_HANDLE;
    VkDescriptorSet postSet_ = VK_NULL_HANDLE;
    VkPipelineLayout postLayout_ = VK_NULL_HANDLE;
    VkPipeline post_ = VK_NULL_HANDLE;
    double time_ = 0, goal_ = 5.2e6, cpuMs_ = 0, frameMs_ = 16;
    double turnHeld_ = 0;                                       // seconds E has been down
    double anchorX_ = 0, anchorY_ = 0;                  // where the pointer was when the zoom began, -1..1
    bool details_ = false;
    static constexpr VkFormat kHdr = VK_FORMAT_B10G11R11_UFLOAT_PACK32, kDepth = VK_FORMAT_D32_SFLOAT;
};

void App::targets() {
    if (hdr_.width == gpu_.target.width && hdr_.height == gpu_.target.height) return;
    gpu_.waitIdle();
    for (auto* i : {&colour_, &depth_, &hdr_}) gpu_.destroy(*i);
    uint32_t w = gpu_.target.width, h = gpu_.target.height;
    auto s = VkSampleCountFlagBits(opt_.samples);
    if (opt_.samples > 1) colour_ = gpu_.image(w, h, 1, kHdr, VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSIENT_ATTACHMENT_BIT, s);
    depth_ = gpu_.image(w, h, 1, kDepth, VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT, s);
    hdr_ = gpu_.image(w, h, 1, kHdr, VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT);
    gpu_.write(postSet_, 0, hdr_, Gpu::Linear);
}

void App::render(float dt, bool text) {
    auto t0 = Clock::now();
    double wait = 0;
    if (!gpu_.begin()) { SDL_Delay(10); return; }
    wait = seconds(Clock::now() - t0);
    if (hdr_.width != gpu_.target.width || hdr_.height != gpu_.target.height) {
        // The descriptor may not change while a frame uses it; begin() has waited for this one, targets() for the rest.
        targets();
    }
    const float w = float(gpu_.target.width), h = float(gpu_.target.height);
    double ex, ey, ez;
    cam_.ground = terrain_.groundAt(cam_.x, cam_.y) * cam_.exaggeration();
    cam_.eye(ex, ey, ez);
    double floor = terrain_.groundAt(ex, ey) * cam_.exaggeration() + 6 + cam_.dist * 0.05;      // never inside a hill
    if (ez < floor) cam_.ground += floor - ez;
    const double hours = opt_.hour >= 0 ? opt_.hour : game_.minutes() / 60;
    if (opt_.hour != -2) terrain_.fair = false, terrain_.sky = weather_.at(hours, cam_.x, cam_.y), terrain_.skies(weather_, hours), terrain_.season = map::Weather::month(hours);
    terrain_.prepare(cam_, w / h, h, time_, dt);
    gpu_.stamp("stream");
    app::View v = view(dt);
    models_.begin(terrain_.frame.pixel);
    for (auto& l : layers_) l->update(v, game_);
    models_.end();
    terrain_.shadows([&] { models_.draw(terrain_.frameAddress, terrain_.set(), true); for (auto& l : layers_) l->shadow(v, game_); });
    gpu_.stamp("shadows");

    VkCommandBuffer c = gpu_.cmd;
    if (opt_.samples > 1) gpu_.toGeneral(colour_);
    gpu_.toGeneral(depth_), gpu_.toGeneral(hdr_);
    VkRenderingAttachmentInfo col{VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO}, dep{VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO};
    col.imageView = opt_.samples > 1 ? colour_.view : hdr_.view, col.imageLayout = VK_IMAGE_LAYOUT_GENERAL;
    col.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR, col.storeOp = opt_.samples > 1 ? VK_ATTACHMENT_STORE_OP_DONT_CARE : VK_ATTACHMENT_STORE_OP_STORE;
    if (opt_.samples > 1) col.resolveMode = VK_RESOLVE_MODE_AVERAGE_BIT, col.resolveImageView = hdr_.view, col.resolveImageLayout = VK_IMAGE_LAYOUT_GENERAL;
    dep.imageView = depth_.view, dep.imageLayout = VK_IMAGE_LAYOUT_GENERAL;
    dep.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR, dep.storeOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;           // far is 0
    VkRenderingInfo ri{VK_STRUCTURE_TYPE_RENDERING_INFO};
    ri.renderArea = {{0, 0}, {uint32_t(w), uint32_t(h)}}, ri.layerCount = 1, ri.colorAttachmentCount = 1, ri.pColorAttachments = &col, ri.pDepthAttachment = &dep;
    VkViewport vp{0, 0, w, h, 0, 1};
    vkCmdSetViewport(c, 0, 1, &vp), vkCmdSetScissor(c, 0, 1, &ri.renderArea);
    vkCmdBeginRendering(c, &ri);
    terrain_.draw([&] { models_.draw(terrain_.frameAddress, terrain_.set()); for (auto& l : layers_) l->draw(v, game_); });
    vkCmdEndRendering(c);
    gpu_.stamp("land");

    gpu_.barrier(VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT, VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT, VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT, VK_ACCESS_2_SHADER_READ_BIT);
    col = {VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO};
    col.imageView = gpu_.target.view, col.imageLayout = VK_IMAGE_LAYOUT_GENERAL, col.loadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE, col.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
    ri.pDepthAttachment = nullptr;
    vkCmdBeginRendering(c, &ri);
    vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, post_);
    vkCmdBindDescriptorSets(c, VK_PIPELINE_BIND_POINT_GRAPHICS, postLayout_, 0, 1, &postSet_, 0, nullptr);
    vkCmdDraw(c, 3, 1, 0, 0);
    if (text) {
        labels_.follow(game_.war);
        labels_.draw(text_, terrain_, cam_, w, h, dt);
        for (auto& l : layers_) if (!opt_.bare) l->under(v, game_);
        for (auto l = layers_.rbegin(); l != layers_.rend() && !opt_.bare; ++l) (*l)->overlay(v, game_);          // the interface goes on top
        if (opt_.hud) hud(w, h);                // after the layers: counters must not cover the clock
    }
    text_.draw(w, h);
    vkCmdEndRendering(c);
    gpu_.stamp("post and text");
    cpuMs_ = (seconds(Clock::now() - t0) - wait) * 1000;
    gpu_.end();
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
    snprintf(b, sizeof b, "frame %.1f ms   cpu %.2f   gpu %.2f", frameMs_, cpuMs_, gpu_.gpuMs), line(b);
    for (auto& t : gpu_.timings) snprintf(b, sizeof b, "   %s %.2f ms", t.name, t.ms), line(b);
    auto& st = terrain_.stats;
    snprintf(b, sizeof b, "tiles %d of %d, waiting for %d", st.tiles, st.resident, st.pending), line(b);
    snprintf(b, sizeof b, "trees and houses %d", st.things), line(b);
    snprintf(b, sizeof b, "models %d in %d draws, %.2f million triangles", models_.stats.things, models_.stats.draws, models_.stats.triangles / 1e6), line(b);
    snprintf(b, sizeof b, "map: %d draws, %.2f million triangles", models_.stats.mapDraws, models_.stats.mapTriangles / 1e6), line(b);
}

void App::zoom(double factor, double sx, double sy) {
    goal_ = std::clamp(goal_ * factor, 120.0, 7.0e6), anchorX_ = sx, anchorY_ = sy, game_.look.wanted = false;
}

void App::move(double dt) {
    if (game_.look.wanted) {                            // sent somewhere: go there, unless the wheel or the keys take over
        double k = 1 - std::exp(-dt * 6);
        if (game_.look.dist > 0) goal_ = game_.look.dist, anchorX_ = anchorY_ = 0, game_.look.dist = 0;
        cam_.x += (game_.look.x - cam_.x) * k, cam_.y += (game_.look.y - cam_.y) * k;
        if (std::hypot(game_.look.x - cam_.x, game_.look.y - cam_.y) < cam_.dist * 1e-3 && std::fabs(goal_ / cam_.dist - 1) < 0.01) game_.look.wanted = false;
    }
    // Glide towards the wanted height, keeping the land under the pointer where it is.
    double k = 1 - std::exp(-dt * 9), aspect = double(gpu_.target.width) / std::max(1u, gpu_.target.height), ax, ay, bx, by;
    double next = std::exp(std::log(cam_.dist) + (std::log(goal_) - std::log(cam_.dist)) * k);
    if (std::fabs(next / cam_.dist - 1) > 1e-5) {
        bool a = cam_.pick(anchorX_, anchorY_, aspect, ax, ay);
        cam_.dist = next;
        if (a && cam_.pick(anchorX_, anchorY_, aspect, bx, by)) cam_.x += ax - bx, cam_.y += ay - by;
    }
    if (game_.sheet) { turnHeld_ = 0; return; }         // the keys belong to the paper
    const bool* keys = SDL_GetKeyboardState(nullptr);
    double fwd = keys[SDL_SCANCODE_W] + keys[SDL_SCANCODE_UP] - keys[SDL_SCANCODE_S] - keys[SDL_SCANCODE_DOWN];
    double side = keys[SDL_SCANCODE_D] + keys[SDL_SCANCODE_RIGHT] - keys[SDL_SCANCODE_A] - keys[SDL_SCANCODE_LEFT];
    double lean = keys[SDL_SCANCODE_R] - keys[SDL_SCANCODE_F];
    // A tap of E opens the economy's sheet, so it turns the map only once it is held.
    turnHeld_ = keys[SDL_SCANCODE_E] ? turnHeld_ + dt : 0;
    double turn = (turnHeld_ > 0.25) - keys[SDL_SCANCODE_Q];
    if (fwd != 0 || side != 0) game_.look.wanted = false;
    double v = cam_.dist * 0.9 * dt * (keys[SDL_SCANCODE_LSHIFT] ? 2.5 : 1), s = std::sin(cam_.yaw), c = std::cos(cam_.yaw);
    cam_.x += (s * fwd + c * side) * v, cam_.y += (c * fwd - s * side) * v;
    cam_.yaw += turn * dt * 1.2, cam_.tilt = std::clamp(cam_.tilt + lean * dt * 0.8, -1.2, 1.2);
    cam_.x = std::clamp(cam_.x, -3.9e6, 3.5e6), cam_.y = std::clamp(cam_.y, -2.0e6, 2.7e6);
}

// One frame of time: the camera glides, and the clock goes as fast as it may from there.
void App::go(double dt) {
    move(dt);
    game_.pace.step(dt, std::min(cam_.dist, goal_)), game_.speed = game_.pace.times() / 60;
    game_.advance(dt);
}

void App::events(bool& quit) {
    for (SDL_Event e; SDL_PollEvent(&e);) event(e, quit);
}
void App::event(const SDL_Event& e, bool& quit) {
    double aspect = double(gpu_.target.width) / std::max(1u, gpu_.target.height);
    int ww = int(gpu_.target.width), wh = int(gpu_.target.height);
    if (window_) SDL_GetWindowSize(window_, &ww, &wh);
    auto nx = [&](float x) { return 2.0 * x / std::max(1, ww) - 1; };
    auto ny = [&](float y) { return 2.0 * y / std::max(1, wh) - 1; };
    app::View v = view(0);
    for (auto& l : layers_) if (l->event(e, v, game_)) return;
    if (e.type == SDL_EVENT_QUIT) quit = true;
    else if (e.type == SDL_EVENT_MOUSE_WHEEL) zoom(std::pow(0.80, e.wheel.y), nx(e.wheel.mouse_x), ny(e.wheel.mouse_y));
    else if (e.type == SDL_EVENT_MOUSE_MOTION && (e.motion.state & (SDL_BUTTON_RMASK | (game_.now() ? 0 : SDL_BUTTON_LMASK)))) {
        game_.look.wanted = false;
        double ax, ay, bx, by;                      // drag the land
        if (cam_.pick(nx(e.motion.x - e.motion.xrel), ny(e.motion.y - e.motion.yrel), aspect, ax, ay) && cam_.pick(nx(e.motion.x), ny(e.motion.y), aspect, bx, by) &&
            std::hypot(ax - bx, ay - by) < cam_.dist)
            cam_.x += ax - bx, cam_.y += ay - by;
    } else if (e.type == SDL_EVENT_MOUSE_MOTION && (e.motion.state & SDL_BUTTON_MMASK))
        cam_.yaw += e.motion.xrel * 0.005, cam_.tilt = std::clamp(cam_.tilt + e.motion.yrel * 0.004, -1.2, 1.2);
    else if (e.type == SDL_EVENT_KEY_DOWN && !e.key.repeat) {
        if (e.key.key == SDLK_ESCAPE && !game_.now()) quit = true;    // in a battle the interface asks first
        if (e.key.key == SDLK_SPACE) game_.paused = !game_.paused;
        if (e.key.key == SDLK_F1) details_ = !details_;
        if (e.key.key == SDLK_F11 && window_) SDL_SetWindowFullscreen(window_, !(SDL_GetWindowFlags(window_) & SDL_WINDOW_FULLSCREEN));
        if (e.key.key == SDLK_P) terrain_.tint = terrain_.tint > 0 ? 0.0f : 1.0f;      // politics on or off
        if (e.key.key == SDLK_HOME) goal_ = 5.2e6, cam_.yaw = cam_.tilt = 0, anchorX_ = anchorY_ = 0, game_.look.wanted = false;
    }
}

void App::save(const std::string& file) {
    gpu_.waitIdle();
    auto px = gpu_.readBack();
    for (size_t i = 3; i < px.size(); i += 4) px[i] = 255;
    stbi_write_png(file.c_str(), int(gpu_.target.width), int(gpu_.target.height), 4, px.data(), int(gpu_.target.width) * 4);
}

int App::play() {                                       // sixty frames to the second, however long they take
    app::Play p;
    bool quit = false;
    auto frame = [&](bool on) {
        time_ += 1 / 60.0;
        if (on) go(1 / 60.0);
        else move(1 / 60.0);
        render(1 / 60.0f, true);
    };
    p.run = [&](double s) { for (int i = 0; i < std::max(1, int(s * 60 + 0.5)); ++i) frame(true); };
    p.send = [&](const SDL_Event& e) { event(e, quit); };
    p.shot = [&](const std::string& n) {
        for (int i = 0; i < 3000 && (i < 4 || !terrain_.settled() || game_.loading); ++i) frame(false);      // the land may take a while to come in
        save("shots/" + n + ".png");
    };
    p.look = [&](double x, double y, double dist, double yaw, double tilt) {
        cam_.x = x, cam_.y = y, cam_.dist = goal_ = dist, cam_.yaw = yaw * 0.0174533, cam_.tilt = tilt * 0.0174533, anchorX_ = anchorY_ = 0, game_.look.wanted = false;
        game_.pace.snap(dist), game_.speed = game_.pace.times() / 60;
        for (int i = 0; i < 3000 && (i < 4 || !terrain_.settled() || game_.loading); ++i) frame(false);
    };
    p.zoom = [&](double dist) { goal_ = dist, anchorX_ = anchorY_ = 0; };
    p.film = [&](const std::string& name, int n, int every) {
        std::filesystem::create_directories("shots/film");
        for (int i = 0; i < n * every; ++i) {
            frame(true);
            char at[160];
            snprintf(at, sizeof at, "%.2f s, from %.0f m: %.1f times, %02d:%05.2f, screen %.2f", time_, cam_.dist, game_.pace.times(), int(game_.minutes()) / 60 % 24, std::fmod(game_.minutes(), 60.0), game_.reel.now());
            puts(at);
            if (i % every == 0) snprintf(at, sizeof at, "shots/film/%s.%03d.png", name.c_str(), i / every), save(at);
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
        for (; n < 6000 && (n < 40 || !terrain_.settled() || game_.loading) && (used = seconds(Clock::now() - t0)) < 25; ++n) time_ += 1 / 60.0, render(1 / 60.0f, true);
        save(s.file);
        printf("%s: %d frames in %.2f s%s, gpu %.2f ms (", s.file.c_str(), n, used, terrain_.settled() ? "" : " (NOT SETTLED)", gpu_.gpuMs);
        for (auto& t : gpu_.timings) printf("%s %.2f  ", t.name, t.ms);
        printf(") cpu %.2f ms, %d tiles, %d things, models %.2f + %.2f million triangles in %d + %d draws\n", cpuMs_, terrain_.stats.tiles, terrain_.stats.things, models_.stats.triangles / 1e6, models_.stats.mapTriangles / 1e6, models_.stats.draws, models_.stats.mapDraws);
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
        for (int i = 0; i < 1500 && (i < 10 || !terrain_.settled()); ++i) time_ += 1 / 60.0, render(1 / 60.0f, true);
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
    return !ok;
}

int App::run(const Options& o) {
    opt_ = o;
    std::string error;
    namespace fs = std::filesystem;
    std::string terrain = o.data + "/europe.map";
    if (!fs::exists(terrain)) terrain = o.data + "/europe8.map";
    if (!world_.open(terrain, o.data + "/europe.vec", error)) { fprintf(stderr, "%s\n", error.c_str()); return 1; }
    if (!weather_.open(o.data + "/europe.sky", error)) fprintf(stderr, "%s: the sky stays clear\n", error.c_str());
    bool screen = o.shots.empty() && !o.bench && o.play.empty();
    if (screen) {
        if (!SDL_Init(SDL_INIT_VIDEO)) { fprintf(stderr, "SDL: %s\n", SDL_GetError()); return 1; }
        window_ = SDL_CreateWindow("ww2", 1600, 900, SDL_WINDOW_VULKAN | SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY | (o.windowed ? 0 : SDL_WINDOW_MAXIMIZED));
        if (!window_) { fprintf(stderr, "SDL: %s\n", SDL_GetError()); return 1; }
    }
    gpu_.init(window_, uint32_t(o.width), uint32_t(o.height), o.validate);
    if (!text_.init(gpu_, o.data + "/font.bin", gpu_.target.format, error)) { fprintf(stderr, "%s\n", error.c_str()); return 1; }
    postSetLayout_ = gpu_.setLayout(1), postSet_ = gpu_.set(postSetLayout_), postLayout_ = gpu_.layout(0, postSetLayout_);
    PipelineInfo p{full_vert, post_frag, postLayout_, gpu_.target.format};
    post_ = gpu_.pipeline(p);
    terrain_.init(gpu_, world_, kHdr, kDepth, VkSampleCountFlagBits(o.samples));
    {
        const char* file = std::getenv("WW2_MODELS");               // another file of models: tools/assets/make leaves one in out/assets
        const auto t = Clock::now();
        if (models_.init(gpu_, file ? file : o.data + "/models.pack", terrain_.setLayout(), kHdr, kDepth, VkSampleCountFlagBits(o.samples), gpu_.small, error))
            printf("%zu models of our own, %u texture pages, in %.0f ms\n", models_.pack().models.size(), models_.pack().pages, seconds(Clock::now() - t) * 1000);
        else fprintf(stderr, "%s: drawn with the simple shapes\n", error.c_str());
        if (gpu_.small) models_.fine = 0.6f;
        if (planting_.init(models_.pack(), world_, "data/map/plants.tsv") && !std::getenv("WW2_OLD_TREES")) terrain_.plant(&models_, &planting_);
    }
    game_.staff = o.staff;
    game_.trace = o.trace || !o.play.empty() || !o.targets.empty();
    if (o.battle) scenario::villages(world_);
    labels_.init(world_);
    targets();
    if (o.battle && !game_.startMokra(world_)) fprintf(stderr, "no battle: the map has no railway at Mokra\n");
    if (!o.view.empty()) layers_.push_back(app::makeViewer(o.view));
    else layers_.push_back(app::makeEconomy()), layers_.push_back(app::makeUi()), layers_.push_back(app::makeUnits()), layers_.push_back(app::makeSound()), layers_.push_back(app::makeCampaign());
    for (auto& l : layers_) game_.layers.push_back(l.get());
    game_.world = &world_, game_.front = o.front || (screen && !o.trace && o.advance <= 0);
    { app::View v = view(0); for (auto& l : layers_) l->init(v, game_); }
    if (o.advance > 0) { game_.paused = false; for (int i = 0; i < int(o.advance * 4); ++i) game_.advance(0.25); game_.paused = true; }
    map::project(20, 52, cam_.x, cam_.y);
    cam_.dist = goal_ = 5.2e6;
    if (!o.view.empty()) map::project(kField[0], kField[1], cam_.x, cam_.y), cam_.dist = goal_ = 120;

    int result = 0;
    if (!o.shots.empty()) result = shots();
    else if (o.bench) result = bench();
    else if (!o.play.empty()) result = play();
    else {
        bool quit = false;
        double told = 0;
        for (auto last = Clock::now(); !quit;) {
            auto t = Clock::now();
            double dt = std::min(0.1, seconds(t - last));
            last = t, time_ += dt, frameMs_ += (dt * 1000 - frameMs_) * 0.05;
            events(quit);
            quit |= game_.quit;
            go(dt);
            render(float(dt), true);
            if (!o.targets.empty() && time_ > told + 0.1) {
                told = time_;
                if (FILE* f = fopen((o.targets + ".new").c_str(), "w")) {
                    for (auto& t : game_.targets) fprintf(f, "%s %.0f %.0f\n", t.name.c_str(), t.x, t.y);
                    fclose(f), rename((o.targets + ".new").c_str(), o.targets.c_str());
                }
            }
            if (o.seconds > 0 && time_ > o.seconds) quit = true, printf("%llu frames in %.1f s, %d tiles, %d places waiting, %s video\n", (unsigned long long)gpu_.frame, time_, terrain_.stats.tiles, terrain_.stats.pending, SDL_GetCurrentVideoDriver());
        }
    }
    gpu_.waitIdle();
    for (auto& l : layers_) l->shutdown(gpu_);
    layers_.clear();
    models_.shutdown(), terrain_.shutdown(), text_.shutdown();
    for (auto* i : {&colour_, &depth_, &hdr_}) gpu_.destroy(*i);
    vkDestroyPipeline(gpu_.device, post_, nullptr), vkDestroyPipelineLayout(gpu_.device, postLayout_, nullptr), vkDestroyDescriptorSetLayout(gpu_.device, postSetLayout_, nullptr);
    return result;
}
}  // namespace

int main(int argc, char** argv) {
    Options o;
    const char* home = std::getenv("HOME");
    const char* data = std::getenv("WW2_DATA");
    o.data = data ? data : std::string(home ? home : ".") + "/ww2-data";
    for (int i = 1; i < argc; ++i) {
        std::string a = argv[i];
        auto value = [&] { return i + 1 < argc ? argv[++i] : ""; };
        if (a == "--data") o.data = value();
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
        else if (a == "--bare") o.hud = false, o.bare = true;          // the land and its names, nothing of the interface
        else if (a == "--hour") o.hour = std::atof(value());
        else if (a == "--fair") o.hour = -2;
        else if (a == "--advance") o.advance = std::atof(value());
        else if (a == "--no-battle") o.battle = false;
        else if (a == "--windowed") o.windowed = true;
        else if (a == "--view") { o.view = value(), o.battle = false; if (o.hour == -1) o.hour = -2; }
        else if (a == "--shot") {
            Shot s;
            char file[256] = "";
            if (!o.view.empty()) {                      // --view NAMES --shot FILE:DISTANCE[:YAW[:TILT]]
                if (sscanf(value(), "%255[^:]:%lf:%lf:%lf", file, &s.dist, &s.yaw, &s.tilt) < 2) { fprintf(stderr, "--view NAMES --shot FILE:DISTANCE[:YAW[:TILT]]\n"); return 2; }
                s.lon = kField[0], s.lat = kField[1];
            } else if (sscanf(value(), "%255[^:]:%lf:%lf:%lf:%lf:%lf", file, &s.lon, &s.lat, &s.dist, &s.yaw, &s.tilt) < 4) { fprintf(stderr, "--shot FILE:LON:LAT:DISTANCE[:YAW[:TILT]]\n"); return 2; }
            s.file = file, o.shots.push_back(s);
        } else {
            fprintf(stderr, "ww2 [--data DIR] [--size WxH] [--samples 1|2|4] [--windowed] [--bench] [--shot FILE:LON:LAT:DISTANCE[:YAW[:TILT]]]... [--seconds N] [--advance MINUTES] [--no-battle] [--no-hud] [--bare] [--hour N | --fair] [--validate] [--trace] [--staff] [--front] [--play SCRIPT] [--targets FILE] [--view MODELS]\n");
            return 2;
        }
    }
    if (o.samples != 1 && o.samples != 2 && o.samples != 4) o.samples = 4;
    App app;
    return app.run(o);
}
