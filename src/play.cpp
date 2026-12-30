// SPDX-License-Identifier: MPL-2.0
#include "sim.hpp"

namespace mf {
void Game::startMotion() { steering = {1, 0}; }
void Game::focusDraft() { choice = 0; }
void Game::menuTick() {
    // Timers animate cards and the closing iris. Only input changes pages.
    if ((page == Page::Choice || page == Page::Results) && timer > 0)
        --timer;
}
Vec Game::movement(Input in) {
    if (in.move.sq() == 0)
        return {};
    steering = in.move.unit();
    if (in.dash && !dashCD && !dash) {
        dash = 13;
        dashDir = steering;
    }
    return in.move.limit(1);
}
} // namespace mf
