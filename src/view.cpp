#include "client.hpp"
#include <algorithm>
#include <cstdio>
#include <initializer_list>

namespace roids {
namespace {
using color = unsigned;
constexpr color ice = 0xb8fafa, teal = 0x33e7c4, red = 0xff536c, amber = 0xffbe51, ink = 0x090e22;
constexpr double span = 1152;
struct canvas {
    ::std::vector<SDL_Vertex> vertices;
    double offset = 0;
    void vertex(vec p, color c, float alpha = 1) {
        vertices.push_back({{float(p.x - offset), float(p.y)},
                            {(c >> 16) / 255.f, ((c >> 8) & 255) / 255.f, (c & 255) / 255.f, alpha},
                            {}});
    }
    void tri(vec a, vec b, vec d, color c) {
        vertex(a, c);
        vertex(b, c);
        vertex(d, c);
    }
    void quad(vec a, vec b, vec d, vec e, color c) {
        tri(a, b, d, c);
        tri(a, d, e, c);
    }
    void box(double x, double y, double w, double h, color c) {
        quad({x, y}, {x + w, y}, {x + w, y + h}, {x, y + h}, c);
    }
    void line(vec a, vec b, color c, double weight = 1.6) {
        auto d = b - a;
        if (d.length() < .001)
            return;
        vec n = vec{-d.y, d.x} * (1 / d.length());
        vec r = n * (weight * .5);
        quad(a + r, b + r, b - r, a - r, c);
        // Feather the long edges by one design unit.
        for (double side : {-1., 1.}) {
            vec i = r * side, o = (r + n) * side;
            vertex(a + i, c);
            vertex(b + i, c);
            vertex(b + o, c, 0);
            vertex(b + o, c, 0);
            vertex(a + o, c, 0);
            vertex(a + i, c);
        }
    }
    void path(::std::initializer_list<vec> points, color c, double w = 1.6) {
        auto a = *points.begin();
        for (auto b : points) {
            line(a, b, c, w);
            a = b;
        }
    }
    void circle(vec p, double r, color c, bool fill = true) {
        auto a = p + vec{r, 0};
        for (int i = 1; i <= 48; ++i) {
            auto b = p + forward(i * tau / 48 + tau / 4) * r;
            if (fill)
                tri(p, a, b, c);
            else
                line(a, b, c, 1);
            a = b;
        }
    }
};
void open_sky(canvas &v, double camera) {
    for (int i = 0; i < 215; ++i) {
        double x = ::std::fmod(i * 773.31 + 1600 - camera * .065, 1400.);
        double y = ::std::fmod(i * i * 17.21 + 53., 595.);
        v.box(x, y, i % 5 ? 1 : 2, i % 5 ? 1 : 2, i % 5 ? 0x485b85 : 0xb9d5ee);
    }
    vec moon{946 - camera * .10, 157};
    v.circle(moon, 65, 0x233666);
    v.circle(moon + vec{-14, -7}, 59, 0x151e40);
    v.line(moon + vec{-105, 26}, moon + vec{105, -26}, 0x455589, 3);
    for (int j = 0; j < 2; ++j) {
        v.offset = camera * (.17 + .25 * j);
        auto ridge = [j](int i) {
            return vec{i * 56.,
                       413. + j * 89 + 51 * ::std::sin(i * 1.31 + j) + 32 * ::std::cos(i * 2.43)};
        };
        for (int i = 0; i < 32; ++i) {
            auto a = ridge(i), b = ridge(i + 1);
            v.quad(a, b, {b.x, 648}, {a.x, 648}, j ? 0x1b3151 : 0x111c37);
            v.tri(a, b, {b.x - 32, 600}, j ? 0x172943 : 0x152441);
        }
    }
}

// Draw opaque, world-fixed rock after the sky. Enclosed rooms can omit
// open_sky entirely or cover it here with a stationary back wall.
void landscape(canvas &v, double camera) {
    v.offset = camera;
    for (unsigned i = 1; i < terrain.size(); ++i) {
        auto a = terrain[i - 1], b = terrain[i];
        v.quad(a, b, {b.x, 648}, {a.x, 648}, 0x0a1629);
        v.tri(a, b, {a.x + 29, 635}, 0x10283b);
        v.line(a + vec{0, 7}, b + vec{0, 7}, 0x246578, 2);
        v.line(a, b, 0x61b4bc, 2);
    }
    v.line({0, 49}, {width, 49}, red, 1);
    for (double x : {1., width - 1})
        v.line({x, 0}, {x, 550}, red);
    for (auto p : {home, prison}) {
        auto [x, y] = p;
        color c = x == home.x ? teal : amber;
        v.box(x - half_pad, y, 2 * half_pad, 20, 0x19243b);
        for (int k = -9; k < 10; ++k)
            v.line({x + k * 10 - 3, y + 13}, {x + k * 10 + 3, y + 6}, c, 2);
        v.line({x - half_pad, y}, {x + half_pad, y}, c, 3);
        for (double dx : {-half_pad, half_pad}) {
            v.box(x + dx - 3, y - 12, 6, 13, 0x5686a1);
            v.circle({x + dx, y - 13}, 3, c);
        }
    }
}

void saucer(canvas &v, double x, double y, double arm, double time) {
    if (y + arm < 38)
        return;
    v.box(x - 3, y, 6, arm, 0x467a9c);
    v.line({x, y}, {x, y + arm}, ice, 1);
    for (double s : {-1., 1.}) {
        v.path({{x, y + arm - 7}, {x + s * 8, y + arm}, {x + s * 6, y + arm + 7}}, amber, 2);
    }
    v.circle({x, y - 15}, 18, 0x337ca6);
    v.circle({x - 4, y - 18}, 11, 0x66dbe8);
    v.quad({x - 50, y - 11}, {x + 50, y - 11}, {x + 25, y}, {x - 25, y}, 0x244767);
    v.quad({x - 50, y - 11}, {x - 24, y - 21}, {x + 24, y - 21}, {x + 50, y - 11}, 0x6ba3c3);
    v.path(
        {{x - 50, y - 11}, {x - 24, y - 21}, {x + 24, y - 21}, {x + 50, y - 11}, {x - 50, y - 11}},
        ice);
    for (int i = -3; i <= 3; ++i)
        v.circle({x + i * 9, y - 6}, 2, (int(time * 9) + i) % 4 == 0 ? amber : teal);
}

void ship(canvas &v, vec p, double a, const world &g, double t) {
    if (g.status == phase::crashed) {
        for (int i = 0; i < 16; ++i) {
            auto d = forward(i * tau / 16);
            v.line(p + d * 6, p + d * (18 + i % 3 * 8), i % 2 ? red : amber, 2);
        }
        return;
    }
    auto f = forward(a), r = vec{-f.y, f.x};
    auto at = [&](double x, double y) { return p + r * x + f * y; };
    if (g.throttle > 0) {
        v.tri(at(-4, -8), at(4, -8), at(0, -13 - g.throttle * (12 + 4 * ::std::sin(t * 63))),
              amber);
        v.tri(at(-2, -8), at(2, -8), at(0, -17), 0xfffce0);
    }
    for (double s : {-1., 1.}) {
        v.tri(at(0, 16), at(14 * s, -10), at(0, -6), 0x3978ab);
        v.path({at(0, 16), at(14 * s, -10), at(4 * s, -7)}, ice);
        v.line(at(8 * s, -4), at(9 * s, -12), ice);
        v.line(at(6 * s, -12), at(12 * s, -12), amber);
    }
    v.tri(at(0, 15), at(-5, -7), at(5, -7), ice);
    v.tri(at(0, 9), at(-3, -1), at(3, -1), ink);
    if (g.shield)
        v.circle(p, 24, teal, false);
}

} // namespace
void draw(SDL_Renderer *renderer, const world &g, vec pos, double angle, double time) {
    SDL_SetRenderLogicalPresentation(renderer, int(span), 648, SDL_LOGICAL_PRESENTATION_LETTERBOX);
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(renderer, 6, 10, 24, 255);
    SDL_RenderClear(renderer);
    canvas v;
    v.vertices.reserve(16000);
    double camera = ::std::clamp(pos.x - span / 2, 0., width - span);
    open_sky(v, camera);
    landscape(v, camera);
    for (auto gun : g.guns) {
        auto p = gun.pos;
        v.box(p.x - 18, p.y + 9, 36, 6, 0x744057);
        if (!gun.alive)
            continue;
        auto d = pos - p;
        v.line(p, p + d * (21 / ::std::max(1., d.length())), red, 5);
        v.circle(p, 13, 0x631937);
        v.circle(p, 13, red, false);
        v.circle(p, 5, gun.cooldown < .4 ? ice : red);
    }
    double x = prison.x, y = prison.y;
    if (!g.freed) {
        v.box(x - 18, y - 36, 36, 36, 0x42243e);
        for (int i = -2; i <= 2; ++i)
            v.line({x + i * 8, y - 34}, {x + i * 8, y}, amber, 2);
        v.box(x - 20, y - 37, 40, 4, amber);
    } else if (g.waiting) {
        x = ::std::lerp(x, pos.x, g.loading);
        v.circle({x, y - 17}, 4, ice);
        v.line({x, y - 12}, {x, y - 6}, teal, 4);
        for (double s : {-1., 1.}) {
            v.line({x, y - 12}, {x + 6 * s, y - 16}, teal);
            v.line({x, y - 6}, {x + 4 * s, y}, ice);
        }
    }
    for (auto s : g.shots) {
        v.line(s.pos - s.vel * .024, s.pos, s.hostile ? red : amber, 3);
        v.circle(s.pos, s.hostile ? 4 : 2, s.hostile ? red : ice);
    }
    saucer(v, g.carrier_x, g.carrier_y, g.arm, time);
    ship(v, pos, angle, g, time);
    v.offset = 0;
    v.box(0, 0, span, 48, 0x0e1931);
    v.box(0, 47, span, 1, 0x315772);
    v.box(138, 10, 146, 7, 0x314163);
    v.box(138, 10, 1.46 * g.fuel, 7, g.fuel < 20 ? red : teal);
    v.box(138, 30, 146, 7, 0x314163);
    v.box(138, 30, 1.46 * g.charge, 7, g.charge < 20 ? red : 0x6fbaff);
    v.box(0, 610, span, 38, ink);
    v.line({419, 628}, {733, 628}, 0x315772);
    auto mark = [&](double at, color c) { v.box(416 + 314 * at / width, 624, 7, 9, c); };
    mark(home.x, teal);
    mark(prison.x, amber);
    for (auto gun : g.guns)
        if (gun.alive)
            mark(gun.pos.x, red);
    v.circle({419 + 314 * pos.x / width, 619}, 4, ice);
    if (g.status == phase::rescued || g.status == phase::crashed) {
        v.box(342, 262, 468, 90, ink);
        v.box(342, 262, 468, 3, g.status == phase::crashed ? red : teal);
    }
    SDL_RenderGeometry(renderer, nullptr, v.vertices.data(), int(v.vertices.size()), nullptr, 0);
    auto text = [&](float x, float y, const char *str, color c = ice) {
        SDL_SetRenderDrawColor(renderer, c >> 16, (c >> 8) & 255, c & 255, 255);
        SDL_RenderDebugText(renderer, x / 2, y / 2, str);
    };
    SDL_SetRenderScale(renderer, 2, 2);
    text(20, 6, "FUEL");
    text(20, 26, "SHIELD");
    text(308, 17,
         g.status == phase::deploying    ? "DEPLOYING"
         : g.status == phase::collecting ? "DOCKED / REFILLING"
         : g.status == phase::rescued    ? "MISSION COMPLETE"
         : g.pickup_ready()              ? "FLY ABOVE TEAL PAD"
         : g.loading > 0                 ? "BOARDING..."
         : g.freed                       ? "LAND ON GOLD PAD"
                                         : "SHOOT THE GOLD JAIL",
         amber);
    char hold[16];
    ::std::snprintf(hold, sizeof hold, "HOLD %u/%u", g.passengers, world::capacity);
    text(658, 17, hold, teal);
    char speed[64];
    ::std::snprintf(speed, sizeof speed, "VX %+4.0f  VY %+4.0f", g.vel.x, g.vel.y);
    text(849, 17, speed);
    text(22, 622, "S SHIELD   R RECHARGE", teal);
    text(846, 622, "DOWN AUTO-UPRIGHT");
    if (g.status == phase::crashed)
        text(392, 300, "SHIP LOST   R TO RETRY", red);
    if (g.status == phase::rescued)
        text(386, 300, "RESCUED   R TO RELAUNCH", teal);
    SDL_SetRenderScale(renderer, 1, 1);
}

} // namespace roids
