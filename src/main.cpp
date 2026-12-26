#include "client.hpp"
#include <algorithm>
#include <cstdio>
namespace {
using namespace roids;
void run(SDL_Renderer *renderer) {
    keyboard keys;
    world game = world::launch();
    vec last = game.pos;
    double heading = game.angle, accumulator = 0, time = 0;
    auto before = SDL_GetTicksNS();
    const bool synced = SDL_SetRenderVSync(renderer, 1);
    // Apply each key transition at its event time, even across a slow frame.
    auto advance = [&](Uint64 now) {
        if (now <= before)
            return;
        accumulator += ::std::min(.1, (now - before) * 1e-9);
        before = now;
        while (accumulator >= dt) {
            last = game.pos;
            heading = game.angle;
            game.step(keys.sample());
            accumulator -= dt;
            time += dt;
        }
    };
    for (;;) {
        SDL_Event event;
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_EVENT_QUIT)
                return;
            if (event.type == SDL_EVENT_WINDOW_FOCUS_LOST) {
                advance(event.common.timestamp);
                keys = {};
            }
            if ((event.type == SDL_EVENT_KEY_DOWN || event.type == SDL_EVENT_KEY_UP) &&
                !event.key.repeat) {
                advance(event.key.timestamp);
                if (!event.key.down) {
                    keys.update(event.key.scancode, false);
                    continue;
                }
                auto key = event.key.scancode;
                if (key == SDL_SCANCODE_ESCAPE)
                    return;
                if (key == SDL_SCANCODE_F5 ||
                    (key == SDL_SCANCODE_R &&
                     (game.status == phase::rescued || game.status == phase::crashed))) {
                    game = world::launch(game.rules);
                    last = game.pos;
                    heading = game.angle;
                    keys = {};
                    accumulator = time = 0;
                }
                keys.update(key, true);
            }
        }
        advance(SDL_GetTicksNS());
        double t = accumulator / dt;
        draw(renderer, game, last + (game.pos - last) * t,
             heading + ::std::remainder(game.angle - heading, tau) * t, time + t * dt);
        SDL_RenderPresent(renderer);
        if (!synced)
            SDL_Delay(1);
    }
}

} // namespace
int main() {
    if (!SDL_Init(SDL_INIT_VIDEO)) {
        ::std::fprintf(stderr, "%s\n", SDL_GetError());
        return 1;
    }
    SDL_Window *window = nullptr;
    SDL_Renderer *renderer = nullptr;
    if (!SDL_CreateWindowAndRenderer("ROIDS", 1280, 720,
                                     SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY, &window,
                                     &renderer)) {
        ::std::fprintf(stderr, "%s\n", SDL_GetError());
        SDL_Quit();
        return 1;
    }
    run(renderer);
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
}
