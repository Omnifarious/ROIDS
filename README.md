# ROIDS

A C++23 vector flight and rescue prototype for Linux. The first mission is a
test range for tuning the controls. Flight constants and landing tolerances
are provisional. No reference executable or external game assets are required.

## Build and run

Install CMake 3.20+, a C++23 compiler and SDL 3.2+ development files.

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
ctest --test-dir build --output-on-failure
./build/roids
```

For simulation tests alone, configure with `-DROIDS_CLIENT=OFF` to omit SDL.

## Flight

| Key | Action |
| --- | --- |
| Left / Right | Rotate |
| Up | Thrust |
| Down | Turn upright at normal speed. Manual rotation cancels it. |
| Space | Fire along the nose |
| S | Hold shield against incoming shots. Drains shield charge and prevents firing. |
| R | Hold to convert fuel to shield charge with shields down. Retry after a crash or rescue. |
| F5 | Restart at any time |
| Esc | Quit |

The saucer lowers your ship above the teal refueling pad. Fly right after release. Shoot the gold jail, then land on
its pad and wait for boarding. Fly back through the air above the teal pad, near launch height.
The saucer tracks you partway across the sky. Any orientation works.
The saucer only returns when the hold is full (eight passengers) or no
jails or waiting people remain. Docking restores fuel and shield charge.
If people or jails remain, the saucer unloads the hold and redeploys you.
This test range has one jail with one passenger.
The teal pad still supplies fuel on the ground.

A full shield lasts 10 seconds. Holding R transfers 25 shield units per
second at a cost of one fuel unit per four shield units. These values
and the pickup range are provisional.

The strip at the
bottom tracks the ship, both pads and surviving turrets.

The provisional Novoids preset uses 30 units/s² of gravity. Pass a different
`flight_rules` value to `world::launch` to tune another level.

The red ceiling and side boundaries are lethal. Land within 25.7 degrees of
upright with horizontal speed at most 38 and descent speed at most 64.
Positive VY means descent. Leveling leaves horizontal velocity intact.

## Code

- `flight` has no SDL dependencies. Each `world::step` consumes one
  `controls` value at 240 Hz. The test pilot flies a complete mission through
  that same interface.
- `keyboard.cpp` maps keys to actions. A controller adapter can supply the
  same signed turn and unsigned thrust axes. Steam Input is not integrated yet.
- `main.cpp` advances the simulation to each keyboard event timestamp and
  interpolates the ship pose between ticks for display.
- `view.cpp` renders vector geometry from a read-only world. The camera and
  decorative scenery have no effect on physics.
- Store a turret's `target_id` for tracking and resolve it with `world::find`
  each tick. A destroyed target resolves to null. No homing weapons yet.

See LICENSE for GPLv3 terms.
