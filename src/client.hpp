#pragma once
#include "flight.hpp"
#include <SDL3/SDL.h>

namespace roids {
class keyboard {
    controls taps_{};
    ::std::array<bool, SDL_SCANCODE_COUNT> held_{};

  public:
    void update(SDL_Scancode key, bool down);
    controls sample();
};
void draw(SDL_Renderer *renderer, const world &state, vec position, double angle, double time);
} // namespace roids
