// Weather, season and light over Europe: what the sky does at a place and hour, and what it has done to the ground.
//
// The days come from a reanalysis of the real weather of 1939 to 1945 (tools/map/weather.py). The first two weeks of a war
// are the real ones. Then the seed picks other years' weeks of the same season, so nobody can plan by hindsight; the
// climate, and how wet and cold belong together, stay true. The state of the ground is worked out from those days.
// Same seed, same weather, whoever asks and in whatever order. Any thread.
#pragma once
#include "net.hpp"
#include "source.hpp"
#include <array>
#include <atomic>
#include <cstdint>
#include <memory>
#include <mutex>
#include <string>
#include <vector>

namespace map {

struct Sky {
    float celsius = 18;
    float rain = 0;                     // mm an hour, as water; it falls as snow below about half a degree
    float cloud = 0;                    // share of the sky under low cloud
    float base = 9999;                  // height of that cloud over the ground, metres; 9999: none to speak of
    float windX = 0, windY = 0;         // metres a second, towards the east and north
    // The ground, a mean over some 250 km: low places are worse, sand is better.
    float mud = 0;                      // 0 firm to 1 bottomless, for bare earth
    float frost = 0;                    // cm the soil is frozen
    float snow = 0;                     // cm lying
    float ice = 0;                      // cm on still water and slow rivers: 5 carries a man, 15 a lorry, 40 a medium tank
    // Light
    float sun = 0.5f, sunTurn = 0;      // height of the sun, radians, below 0 at night; its direction, radians from north through east
    bool snowing() const { return rain > 0 && celsius < 0.6f; }
    bool day() const { return sun > -0.05f; }       // light enough to aim by, a little beyond sunrise and sunset
    bool flying() const { return day() && base > 600 && rain < 2.5f; }      // for dive bombers and close support; high bombers care less
};
enum class Mover : uint8_t { Foot, Horse, Wheels, Tracks, Count };

class Weather {
public:
    static constexpr int kSide = 32;                    // squares of 256 km along the map
    // Or, where there is no such file, path.parts: the same days sixty-four at a time, each piece read when somebody asks for a day in it.
    bool open(const std::string& path, std::string& error);
    static bool split(const std::string& path, const std::string& parts, std::string& error);       // makes the one from the other
    bool far() const { return file_ && file_->far(); }
    void rest() const;                                  // reads all pieces that are still missing, one after the other; for a thread with nothing better to do
    bool ready() const { return days_ > 0; }
    // day: of the calendar (src/calendar.hpp), on which the war begins. real: so many days from then on are as they were, if the table has
    // them. A large number keeps history throughout.
    void start(uint32_t seed, int real, int day);
    // hours: on the calendar, by German time. x, y: map metres.
    Sky at(double hours, double x, double y) const;
    Sky broad(double hours, double x, double y) const;  // the same, but the rain as a mean over some hundred kilometres: for maps
    // What the weather men say at `now` about a later hour. About four in five first days come out right, half of the third.
    Sky forecast(double now, double then, double x, double y) const;
    // How fast somebody gets on, per cent of dry summer ground. Surface::Count: across country.
    static int going(const Sky& s, Surface on, Mover who);
    static float month(double hours);                   // 1 to 13 through the year: 9.0 at the start of September
    static void sunAt(double hours, double lon, double lat, float& height, float& turn);

private:
    enum Field { Mean, Least, Rain, Cloud, WindX, WindY, Snow, Soil, kFields };
    struct Ground { std::array<float, size_t(kSide) * kSide> mud, frost, snow, ice; };
    float value(Field f, int day, int cell) const;      // day: of the calendar, after the seed has had its say
    float raw(Field f, int day, int cell) const;        // day: of the table
    int source(int day, int& other, float& mix) const;  // the table's day behind a day of the war, and one to blend in
    std::shared_ptr<const Ground> ground(int day) const;
    Sky look(double hours, double x, double y, int slip, bool bands = true) const;
    mutable std::vector<uint8_t> data_;
    static constexpr int kPart = 64;                    // days
    struct Part { uint64_t at; uint32_t packed, pad; };
    std::unique_ptr<Source> file_;                      // of parts, if it comes in such
    std::vector<Part> parts_;
    mutable std::unique_ptr<std::atomic<bool>[]> here_;
    void need(int part) const;
    int days_ = 0, first_ = 0;                          // first_: day 0 of the calendar in the table, which may begin later
    uint32_t seed_ = 1;
    int real_ = 14, begin_ = 0;
    mutable std::mutex mutex_;
    mutable std::vector<std::pair<int, std::shared_ptr<const Ground>>> grounds_;
};

}  // namespace map
