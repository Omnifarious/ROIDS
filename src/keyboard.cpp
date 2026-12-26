#include "client.hpp"
#include <utility>

namespace roids {
void keyboard::update(SDL_Scancode key, bool down) {
    held_[key] = down;
    if (!down)
        return;
    if (key == SDL_SCANCODE_SPACE)
        taps_.fire = true;
    if (key == SDL_SCANCODE_DOWN)
        taps_.upright = true;
}

controls keyboard::sample() {
    const auto &keys = held_;
    auto input = ::std::exchange(taps_, {});
    input.turn = keys[SDL_SCANCODE_RIGHT] - keys[SDL_SCANCODE_LEFT];
    input.thrust = keys[SDL_SCANCODE_UP];
    input.fire |= keys[SDL_SCANCODE_SPACE];
    input.shield = keys[SDL_SCANCODE_S];
    input.recharge = keys[SDL_SCANCODE_R];
    return input;
}

} // namespace roids
