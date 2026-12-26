#pragma once
#include <array>
#include <cmath>
#include <numbers>
#include <vector>

namespace roids {
struct vec {
    double x{}, y{};
    constexpr vec operator+(vec b) const { return {x + b.x, y + b.y}; }
    constexpr vec operator-(vec b) const { return {x - b.x, y - b.y}; }
    constexpr vec operator*(double s) const { return {x * s, y * s}; }
    double length() const { return ::std::hypot(x, y); }
};
inline vec forward(double a) { return {::std::sin(a), -::std::cos(a)}; }
inline constexpr double dt = 1. / 240, tau = 2 * ::std::numbers::pi, turn_rate = tau / 1.5;
struct flight_rules {
    double gravity;
};
inline constexpr flight_rules novoids{30};
inline constexpr double radius = 13, width = 2400;
// Positive turn is clockwise. Turn spans [-1,1], thrust [0,1]. Upright is a pulse.
struct controls {
    double turn{}, thrust{};
    bool fire{}, upright{}, shield{}, recharge{};
};
enum class target_id { west, east };
struct turret {
    target_id id;
    vec pos;
    bool alive = true;
    double cooldown = 1;
};
struct projectile {
    vec pos, vel;
    double ttl;
    bool hostile;
};
struct pad {
    double x, y;
};
inline constexpr pad home{310, 480}, prison{1960, 520};
inline constexpr double half_pad = 96;
inline constexpr ::std::array terrain{
    vec{0, 375},    vec{120, 540},  vec{214, 480},  vec{406, 480},  vec{550, 595},
    vec{710, 545},  vec{850, 405},  vec{920, 405},  vec{1100, 585}, vec{1250, 598},
    vec{1400, 465}, vec{1510, 490}, vec{1610, 388}, vec{1680, 388}, vec{1800, 570},
    vec{1864, 520}, vec{2056, 520}, vec{2240, 580}, vec{width, 340}};
double floor_at(double x);
enum class phase { deploying, flying, crashed, collecting, rescued };
struct world {
    flight_rules rules = novoids;
    static world launch(flight_rules rules = novoids);
    // The arm tip attaches at the nose. Both lengths use world units.
    static constexpr unsigned capacity = 8;
    unsigned passengers{}, waiting{};
    bool cleared() const { return freed && waiting == 0; }
    bool pickup_ready() const { return passengers == capacity || cleared(); }
    double carrier_x = home.x, carrier_y = -32, arm = 0;
    vec pos{home.x, home.y - radius}, vel{};
    double angle{}, fuel = 100, charge = 100, cooldown{}, loading{}, throttle{};
    bool landed = true, leveling{}, shield{}, freed{};
    phase status = phase::flying;
    ::std::array<turret, 2> guns{{{target_id::west, {885, 390}}, {target_id::east, {1645, 373}}}};
    ::std::vector<projectile> shots;
    const turret *find(target_id id) const;
    void step(controls input);

  private:
    void rendezvous();
    void weapons(bool fire);
    void contact();
};
} // namespace roids
