// What osm.cpp keeps of the OpenStreetMap extracts, and net.cpp reads. Everything here is under the ODbL.
#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>
#include <fcntl.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>

namespace osm {
enum Kind : uint8_t { Way, Water, Rail, Spot };
// Way: road classes, most important first.
enum Class : uint8_t { Motorway, Trunk, Primary, Secondary, Tertiary, Minor, Street, Track, kClasses };
enum WaterClass : uint8_t { River, Canal, Stream };
enum SpotClass : uint8_t { City, Town, Village, Hamlet, Church, Mosque, Synagogue, Windmill, Watermill, Castle, Airfield, Fort, Bunker, Works };
enum Flag : uint32_t {
    OneWay = 1, MotorRoad = 2, Bridge = 4, Tunnel = 8, Lanes3 = 16, Roundabout = 32, Embankment = 64, Cutting = 128, Ford = 256,
    TreeLined = 512, Link = 1024, Paved = 2048, Unpaved = 4096, Stone = 8192, Fast = 16384, Lit = 32768, Pedestrian = 65536,
    LayerUp = 1 << 17, LayerDown = 1 << 18, Narrow = 1 << 19, Gone = 1 << 20, Intermittent = 1 << 21, Sidewalk = 1 << 22,
};
// ways.bin: records one after another: this, then `n` node numbers, then `text` bytes: name \0 ref \0.
struct Way_ { int64_t id; uint32_t flags, n; uint16_t year, width, text; uint8_t kind, cls; };       // width in decimetres, 0 unknown
static_assert(sizeof(Way_) == 24);
// nodes.bin: longitude and latitude in 1e-7 degrees by node number. spots.bin: Spot records.
struct Node { int32_t lon, lat; };
struct SpotRec { int32_t lon, lat; uint32_t people; uint16_t year; uint8_t cls, pad; char name[48]; };
static_assert(sizeof(SpotRec) == 64);

struct Mapped {
    const uint8_t* p = nullptr;
    size_t n = 0;
    explicit Mapped(const std::string& f) {
        int fd = ::open(f.c_str(), O_RDONLY);
        struct stat s{};
        if (fd < 0 || fstat(fd, &s)) { perror(f.c_str()); std::exit(1); }
        n = size_t(s.st_size);
        if (n) p = static_cast<const uint8_t*>(mmap(nullptr, n, PROT_READ, MAP_SHARED, fd, 0));
        ::close(fd);
    }
};
}  // namespace osm
