#include "flight.hpp"
#include <algorithm>

namespace roids {
double floor_at(double x) {
    for (unsigned i = 1; i < terrain.size(); ++i) {
        auto a = terrain[i - 1], b = terrain[i];
        if (x <= b.x)
            return ::std::lerp(a.y, b.y, (x - a.x) / (b.x - a.x));
    }
    return terrain.back().y;
}

const turret *world::find(target_id id) const {
    for (auto &gun : guns)
        if (gun.id == id && gun.alive)
            return &gun;
    return nullptr;
}

void world::weapons(bool fire) {
    cooldown -= dt;
    if (fire && !shield && cooldown <= 0) {
        auto dir = forward(angle);
        shots.push_back({pos + dir * 18, vel + dir * 540, 1.35, false});
        cooldown = .15;
    }
    for (auto &gun : guns) {
        auto d = pos - gun.pos;
        if (gun.alive && (gun.cooldown -= dt) <= 0 && d.length() < 460 && d.length() > 1) {
            shots.push_back({gun.pos, d * (148 / d.length()), 3.4, true});
            gun.cooldown = 2.2;
        }
    }
    auto expired = [this](projectile &s) {
        s.pos = s.pos + s.vel * dt;
        if ((s.ttl -= dt) <= 0 || s.pos.x < 0 || s.pos.x > width || s.pos.y < 0 ||
            s.pos.y >= floor_at(s.pos.x))
            return true;
        if (s.hostile) {
            if ((s.pos - pos).length() < (shield ? 24 : radius)) {
                if (!shield)
                    status = phase::crashed;
                return true;
            }
        } else {
            for (auto &gun : guns)
                if (gun.alive && (gun.pos - s.pos).length() < 17) {
                    gun.alive = false;
                    return true;
                }
            if (!freed && (s.pos - vec{prison.x, prison.y - 18}).length() < 20) {
                freed = true;
                return true;
            }
        }
        return false;
    };
    for (auto &shot : shots)
        if (expired(shot))
            shot.ttl = 0;
    ::std::erase_if(shots, [](const projectile &s) { return s.ttl <= 0; });
}

void world::contact() {
    if (pos.x < radius || pos.x > width - radius || pos.y < 48 + radius) {
        status = phase::crashed;
        return;
    }
    for (auto &gun : guns)
        if (gun.alive && (gun.pos - pos).length() < radius + 15) {
            status = phase::crashed;
            return;
        }
    if (!freed && (pos - vec{prison.x, prison.y - 18}).length() < radius + 18) {
        status = phase::crashed;
        return;
    }
    if (pos.y + radius < floor_at(pos.x)) {
        landed = false;
        return;
    }
    for (auto p : {home, prison}) {
        if (::std::abs(pos.x - p.x) <= half_pad - radius && ::std::abs(vel.x) <= 38 &&
            vel.y <= 64 && ::std::abs(angle) <= tau / 14) {
            landed = true;
            angle = 0;
            vel = {};
            pos.y = p.y - radius;
            if (p.x == home.x && aboard)
                status = phase::rescued;
            return;
        }
    }
    status = phase::crashed;
}

void world::step(controls input) {
    if (status != phase::flying)
        return;
    shield = input.shield && fuel > 0;
    throttle = fuel > 0 ? ::std::clamp(input.thrust, 0., 1.) : 0;
    if (input.upright)
        leveling = true;
    if (input.turn != 0)
        leveling = false;
    if (leveling) {
        angle -= ::std::clamp(angle, -turn_rate * dt, turn_rate * dt);
        if (angle == 0)
            leveling = false;
    } else
        angle = ::std::remainder(angle + ::std::clamp(input.turn, -1., 1.) * turn_rate * dt, tau);
    fuel = ::std::max(0., fuel - dt * (2 * throttle + (shield ? 4 : 0)));
    if (landed && ::std::abs(pos.x - home.x) <= half_pad)
        fuel = ::std::min(100., fuel + dt * 24);
    if (!landed || throttle * 205 * ::std::cos(angle) > gravity) {
        vel = vel + (forward(angle) * (205 * throttle) + vec{0, gravity}) * dt;
        pos = pos + vel * dt;
        contact();
    }
    if (status != phase::flying)
        return;
    weapons(input.fire);
    if (landed && freed && ::std::abs(pos.x - prison.x) <= half_pad && !aboard) {
        loading = ::std::min(1., loading + dt / 1.25);
        aboard = loading >= 1;
    } else if (!aboard)
        loading = 0;
}

} // namespace roids
