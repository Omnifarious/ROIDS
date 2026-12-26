#include "flight.hpp"
#include <algorithm>
#include <cstdlib>
#include <iostream>
#include <source_location>
using namespace roids;
namespace {
void check(bool ok, ::std::source_location where = ::std::source_location::current()) {
    if (!ok) {
        ::std::cerr << "Failed at line " << where.line() << '\n';
        ::std::exit(1);
    }
}

void tick(world &w, int count, controls c = {}) {
    while (count-- > 0)
        w.step(c);
}

void steering() {
    world w;
    tick(w, 1, {.turn = .5});
    check(w.angle > 0 && w.angle < turn_rate * dt);
    tick(w, 20, {.turn = 1, .thrust = 1});
    check(!w.landed && w.vel.x > 0 && w.vel.y < 0);
    double vx = w.vel.x;
    w.step({.upright = true});
    tick(w, 25);
    check(w.angle == 0 && !w.leveling && w.vel.x == vx);
    w.angle = -.2;
    w.step({.upright = true});
    check(w.angle < 0 && w.angle > -.2);
    w.step({.turn = -1});
    check(!w.leveling);
    w.step({.fire = true});
    check(w.shots.size() == 1);
    check((w.shots[0].vel - w.vel - forward(w.angle) * 540).length() < 1e-9);
}

phase landing(double dx, double dy, double tilt) {
    world w;
    w.landed = false;
    w.pos.y -= .01;
    w.angle = tilt;
    w.vel = {dx, dy};
    w.step({});
    return w.status;
}

void combat() {
    world w;
    auto id = target_id::west;
    w.shots.push_back({w.find(id)->pos, {}, 1, false});
    w.step({});
    check(!w.find(id) && w.find(target_id::east));
    w.shots.push_back({w.pos, {}, 1, true});
    w.step({.shield = true});
    check(w.status == phase::flying && w.shots.empty());
    w.shots.push_back({w.pos, {}, 1, true});
    w.step({});
    check(w.status == phase::crashed);
}

// Fly using only digital controls, including tick-length thrust pulses.
void fly(world &w, vec goal, int seconds) {
    for (int i = 0; i < seconds * 240; ++i) {
        auto error = goal - w.pos;
        auto vx = ::std::clamp(error.x * 1.3, -190., 190.);
        auto vy = ::std::clamp(error.y * 1.4, -85., 90.);
        auto ax = ::std::clamp((vx - w.vel.x) * 2., -100., 100.);
        auto up = ::std::clamp(w.rules.gravity + (w.vel.y - vy) * 3., 25., 155.);
        double turn = ::std::atan2(ax, up) - w.angle;
        controls c;
        if (::std::abs(turn) > turn_rate * dt / 2)
            c.turn = turn > 0 ? 1 : -1;
        c.thrust = w.vel.y > vy;
        c.shield = ::std::any_of(w.shots.begin(), w.shots.end(), [&](auto s) {
            return s.hostile && (s.pos - w.pos).length() < 60;
        });
        w.step(c);
        check(w.status != phase::crashed);
    }
}

// Hover 100 units above touchdown. Allow time to react after leveling,
// then use a single quarter-second braking pulse and coast onto the pad.
void jail_approach() {
    world w;
    w.landed = false;
    w.pos = {prison.x, prison.y - radius - 100};
    for (auto &gun : w.guns)
        gun.alive = false;
    tick(w, 180, {.turn = 1});
    w.step({.fire = true});
    w.step({.upright = true});
    tick(w, 239);
    check(w.freed && w.angle == 0 && !w.landed);
    tick(w, 60, {.thrust = 1});
    tick(w, 480);
    check(w.status == phase::flying && w.landed);
}

void shields() {
    world w;
    w.pos = {prison.x, prison.y - radius};
    w.freed = true;
    tick(w, 240, {.shield = true});
    check(::std::abs(w.charge - 90) < 1e-8 && w.fuel == 100);
    tick(w, 240, {.recharge = true});
    check(w.charge == 100 && ::std::abs(w.fuel - 97.5) < 1e-8);
    w.fuel = 1;
    w.charge = 0;
    tick(w, 120, {.recharge = true});
    check(w.fuel == 0 && ::std::abs(w.charge - 4) < 1e-8);
    tick(w, 120, {.shield = true});
    check(w.charge == 0 && !w.shield);
    w.shots.push_back({w.pos, {}, 1, true});
    w.step({.shield = true});
    check(w.status == phase::crashed);
}

void early_return() {
    for (bool freed : {false, true}) {
        world w;
        w.freed = freed;
        w.waiting = freed ? 1 : 0;
        w.passengers = 7;
        w.pos = {home.x, 210};
        w.landed = false;
        tick(w, 240);
        check(!w.pickup_ready() && w.status == phase::flying && w.carrier_y < 0);
    }
    world w;
    w.freed = true;
    w.waiting = 2;
    w.passengers = 7;
    w.pos = {prison.x, prison.y - radius};
    tick(w, 650);
    check(w.passengers == 8 && w.waiting == 1 && w.pickup_ready() && !w.cleared());
}

void pickup() {
    for (double heading : {0., tau / 4, -tau / 4, tau / 2}) {
        world w;
        w.passengers = 8;
        w.pos = {home.x + 100, 340};
        w.vel = {0, -110};
        w.angle = heading;
        w.landed = false;
        w.fuel = 17;
        w.charge = 9;
        for (int i = 0; i < 480 && w.status == phase::flying; i++)
            w.step({});
        check(w.status == phase::collecting && !w.landed && w.carrier_x > home.x);
        check(w.angle == heading && w.vel.length() == 0);
        for (int i = 0; i < 1000 && w.status != phase::flying; i++)
            w.step({});
        check(w.status == phase::flying && w.angle == 0 && !w.pickup_ready() && w.passengers == 0);
        check(w.fuel == 100 && w.charge == 100);
        tick(w, 120);
        check(w.status == phase::flying);
    }
}

void mission() {
    world w = world::launch();
    check(w.status == phase::deploying);
    for (int i = 0; i < 480 && w.status == phase::deploying; ++i)
        w.step({});
    check(w.pos.y == 216 && !w.landed);
    fly(w, {home.x, 215}, 4);
    fly(w, {prison.x, 215}, 18);
    tick(w, 180, {.turn = 1});
    w.step({.fire = true});
    w.step({.upright = true});
    tick(w, 178);
    check(w.freed);
    fly(w, {prison.x, prison.y}, 6);
    check(w.landed && w.passengers == 1 && w.cleared() && w.pickup_ready());
    fly(w, {prison.x, 215}, 4);
    fly(w, {home.x, 215}, 18);
    // Return through the pickup zone without landing.
    check(w.status == phase::rescued || w.status == phase::collecting);
    tick(w, 1200);
    check(w.status == phase::rescued && w.pos.y < 0 && w.fuel == 100 && w.charge == 100);
}

} // namespace
int main() {
    world low = world::launch(), high = world::launch({40});
    tick(low, 600);
    tick(high, 600);
    check(low.rules.gravity == 30 && low.pos.y < high.pos.y);
    steering();
    combat();
    shields();
    early_return();
    pickup();
    check(landing(30, 55, .39) == phase::flying);
    check(landing(41, 20, 0) == phase::crashed);
    check(landing(0, 65, 0) == phase::crashed);
    check(landing(0, 20, .5) == phase::crashed);
    jail_approach();
    mission();
}
