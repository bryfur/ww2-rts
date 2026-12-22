// Life behind the front: the columns that carry bread, shells and petrol from the railhead to a division and go back empty,
// ambulances, wounded on foot, prisoners, and in an invaded country the people on the roads. All of it follows from the war's
// state and changes nothing in it: it is there to be seen, by whoever comes near enough.
//
//   auto s = behind(war, layout, losses, x, y, reach);  // who goes where within reach of a place; once an hour
//   Rear r(chart, war.ground);
//   r.hear(s, minute), r.to(minute), r.place(x, y, reach);      // then r.parties()
//
// Refugees are shown because they were there, in great number, and because aircraft attacked them. No order, bonus or goal in the
// game has anything to do with them.
#pragma once
#include "deploy.hpp"

namespace deploy {

// What goes on foot or on wheels behind the front, always in the same small groups.
enum Folk : uint8_t { Wagons, Lorries, Ambulances, Carts, Walking, Captives, Guards, People, kFolk };
struct Dress { const char* name; const char* weapons; const char* vehicles; const char* service; int men; };
extern const Dress folk[kFolk];

struct Stream {
    enum Kind : uint8_t { Supply, Ambulance, Wounded, Prisoners, Refugees } kind = Supply;
    uint32_t id = 0;                                            // the same as long as it is the same stream
    std::vector<int32_t> cells;                                 // squares, from where they set out to where they go
    std::vector<uint8_t> harm;                                  // of each square: how much enemy aircraft do there now, per cent
    double every = 0;                                           // minutes from one departure to the next; 0: nobody sets out any more
    int together = 1;                                           // groups that march one behind the other
    int from = 0, until = 1 << 30;                              // minutes: nobody sets out before or after
    Folk folk = People;
    uint8_t nation = 0, guards = 0;                             // guards: whose men march beside them
    double pace = 75, length = 100;                             // metres a minute; metres on the road of one group
    bool rail = false, returns = false;                         // begins at the station; comes back empty
    int unit = -1;                                              // whose
};
// What each division has lost of late, men an hour: a wounded man is on his way for some hours. Hears of the war once an hour.
struct Losses {
    std::vector<float> lately;
    std::vector<int32_t> toll;
    void hear(const campaign::Campaign& c);
};
std::vector<Stream> behind(const campaign::Campaign& c, const battlefield::Layout& l, const Losses& losses, double x, double y, double reach);

class Rear {
public:
    Rear(Chart& chart, std::shared_ptr<const campaign::Ground> ground) : chart_(chart), ground_(std::move(ground)) {}
    // What the war says from now on. Whoever is on the road goes on to where he was going; of a stream not known before, those are
    // there who would have set out in time.
    void hear(std::vector<Stream> streams, int minute);
    void to(int minute);                                        // forwards
    void place(double x, double y, double reach);               // works out where those within reach are: Party::at
    struct Party {
        uint64_t id = 0;
        std::shared_ptr<const Stream> stream;                   // as it was when they set out
        Folk folk = People;                                     // guards are not what their prisoners are
        uint8_t nation = 0;
        double gone = 0;                                        // metres, as squares count them: see leg()
        int wait = 0;                                           // minutes more at the end of the road
        bool back = false, over = false, slow = false;          // slow: somebody is close in front
        // By place():
        bool here = false, moving = false, down = false;        // down: aircraft are over the road, and they have thrown themselves beside it
        Point at, face{1, 0};
    };
    const std::vector<Party>& parties() const { return parties_; }
    void ahead(const Party& p, double metres, std::vector<Point>& out);      // the way it goes on
    static bool walks(const Stream& s, uint32_t id, int minute);      // or rests
private:
    double leg(const Stream& s, size_t i) const;                // what the way from its i-th square to the next is reckoned to be
    double length(const Stream& s) const;
    size_t where(const Party& p, double& t) const;
    bool attacked(const Party& p, int minute) const;
    void queue(int minute, bool now);
    std::shared_ptr<const Way> way(const Stream& s, size_t i);
    void set(const std::shared_ptr<const Stream>& s, int minute, int64_t number, int now);
    Chart& chart_;
    std::shared_ptr<const campaign::Ground> ground_;
    struct Known { std::shared_ptr<const Stream> stream; double next = 0; int64_t number = 0; };
    std::unordered_map<uint32_t, Known> known_;
    std::vector<Party> parties_;
    int minute_ = -1;
};
}  // namespace deploy
