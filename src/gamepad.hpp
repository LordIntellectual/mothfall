// SPDX-License-Identifier: MPL-2.0
#pragma once
#include "types.hpp"
#include <SDL.h>
#include <memory>

namespace mf {
// Button names are SDL positions. Use the matching legends on the current pad.
struct PadHints {
    bool active = false;
    const char* accept = "A";
    const char* cancel = "B";
    const char* reroll = "X";
    const char* pause = "START";
};

class Gamepad {
    using Handle = std::unique_ptr<SDL_GameController, decltype(&SDL_GameControllerClose)>;
    vector<Handle> devices;
    SDL_GameController* current = nullptr;
    bool started = false, ready = false, neutral = false;
    bool triggers[2]{};
    int context = -1, repeat = 0;
    SDL_Keycode held = 0;

    static SDL_JoystickID id(SDL_GameController* pad) {
        return SDL_JoystickInstanceID(SDL_GameControllerGetJoystick(pad));
    }
    SDL_GameController* find(SDL_JoystickID instance) const {
        for (auto& pad : devices)
            if (id(pad.get()) == instance)
                return pad.get();
        return nullptr;
    }
    void select(SDL_GameController* pad, PadHints& hints) {
        current = pad;
        reset();
        hints = {};
        hints.active = pad != nullptr;
        if (!pad)
            return;
        switch (SDL_GameControllerGetType(pad)) {
            case SDL_CONTROLLER_TYPE_PS3:
            case SDL_CONTROLLER_TYPE_PS4:
            case SDL_CONTROLLER_TYPE_PS5:
                hints = {true, "CROSS", "CIRCLE", "SQUARE", "OPTIONS"};
                break;
            case SDL_CONTROLLER_TYPE_NINTENDO_SWITCH_PRO:
                hints = {true, "B", "A", "Y", "+"};
                break;
            default:
                break;
        }
    }
    void open(int index, PadHints& hints) {
        if (!SDL_IsGameController(index) || find(SDL_JoystickGetDeviceInstanceID(index)))
            return;
        Handle next(SDL_GameControllerOpen(index), SDL_GameControllerClose);
        if (!next)
            return;
        devices.push_back(std::move(next));
        if (!current)
            select(devices.back().get(), hints);
    }
    float axis(SDL_GameControllerAxis a) const {
        return SDL_GameControllerGetAxis(current, a) / 32768.f;
    }
    int button(SDL_GameControllerButton b) const {
        return SDL_GameControllerGetButton(current, b) != 0;
    }
    Vec stick(bool right) const {
        Vec v{axis(right ? SDL_CONTROLLER_AXIS_RIGHTX : SDL_CONTROLLER_AXIS_LEFTX),
              axis(right ? SDL_CONTROLLER_AXIS_RIGHTY : SDL_CONTROLLER_AXIS_LEFTY)};
        // Radial dead zone and outer saturation keep diagonals at the same speed.
        constexpr float inner = .20f, outer = .95f;
        return v.unit() * sat((v.len() - inner) / (outer - inner));
    }

  public:
    void reset() {
        context = -1;
        held = 0;
        repeat = 0;
        neutral = false;
        triggers[0] = triggers[1] = false;
    }
    void start(PadHints& hints) {
        if (started)
            return;
        started = true;
        SDL_SetHint("SDL_GAMECONTROLLER_USE_BUTTON_LABELS", "0");
        // Controller support is optional. Failure must leave other inputs usable.
        if (SDL_InitSubSystem(SDL_INIT_GAMECONTROLLER) != 0)
            return;
        ready = true;
        for (int i = 0; i < SDL_NumJoysticks(); ++i)
            open(i, hints);
    }
    ~Gamepad() {
        devices.clear();
        if (ready)
            SDL_QuitSubSystem(SDL_INIT_GAMECONTROLLER);
    }
    // Added events contain a device index. Motion, buttons and removal use instance IDs.
    bool device(const SDL_Event& event, PadHints& hints) {
        const auto key = event.cdevice.which;
        if (event.type == SDL_CONTROLLERDEVICEADDED) {
            open(key, hints);
        } else if (event.type == SDL_CONTROLLERDEVICEREMOVED) {
            auto* removed = find(key);
            if (!removed)
                return false;
            const bool lost = current == removed;
            const bool playing = hints.active;
            std::erase_if(devices, [removed](auto& pad) { return pad.get() == removed; });
            if (lost) {
                // Another paired device may be idle. Let its next input take over.
                select(nullptr, hints);
            }
            return lost && playing;
        } else if (event.type == SDL_CONTROLLERDEVICEREMAPPED && current && id(current) == key) {
            select(current, hints);
        }
        return false;
    }
    SDL_Keycode action(const SDL_Event& event, Page page, bool paused, PadHints& hints) {
        bool press = event.type == SDL_CONTROLLERBUTTONDOWN;
        if (!press && event.type != SDL_CONTROLLERAXISMOTION)
            return 0;
        auto* source = find(press ? event.cbutton.which : event.caxis.which);
        if (!source)
            return 0;
        bool combat = !paused && page == Page::Combat;
        if (!press) {
            // The right stick is menu-only. Ignore it before switching input devices.
            if (combat && (event.caxis.axis == SDL_CONTROLLER_AXIS_RIGHTX ||
                           event.caxis.axis == SDL_CONTROLLER_AXIS_RIGHTY))
                return 0;
            int trigger = int(event.caxis.axis) - SDL_CONTROLLER_AXIS_TRIGGERLEFT;
            if (trigger >= 0 && trigger < 2) {
                if (event.caxis.value < 10000) {
                    if (source == current)
                        triggers[trigger] = false;
                    return 0;
                }
                if (event.caxis.value < 19000 || (source == current && triggers[trigger]))
                    return 0;
                if (source != current)
                    select(source, hints);
                hints.active = true;
                triggers[trigger] = true;
                return combat ? SDLK_SPACE : 0;
            }
            if (std::abs(int(event.caxis.value)) < 6800)
                return 0;
        }
        if (source != current)
            select(source, hints);
        hints.active = true;
        if (!press)
            return 0;
        switch (event.cbutton.button) {
            case SDL_CONTROLLER_BUTTON_A:
                return combat ? SDLK_SPACE : SDLK_RETURN;
            case SDL_CONTROLLER_BUTTON_B:
            case SDL_CONTROLLER_BUTTON_BACK:
                return !paused && page == Page::Results ? SDLK_t : SDLK_ESCAPE;
            case SDL_CONTROLLER_BUTTON_START:
                return SDLK_ESCAPE;
            case SDL_CONTROLLER_BUTTON_X:
                return !paused && page == Page::Choice ? SDLK_r : 0;
            case SDL_CONTROLLER_BUTTON_LEFTSHOULDER:
            case SDL_CONTROLLER_BUTTON_RIGHTSHOULDER:
                return combat ? SDLK_SPACE : 0;
            case SDL_CONTROLLER_BUTTON_DPAD_UP:
                return combat ? 0 : SDLK_UP;
            case SDL_CONTROLLER_BUTTON_DPAD_DOWN:
                return combat ? 0 : SDLK_DOWN;
            case SDL_CONTROLLER_BUTTON_DPAD_LEFT:
                return combat ? 0 : SDLK_LEFT;
            case SDL_CONTROLLER_BUTTON_DPAD_RIGHT:
                return combat ? 0 : SDLK_RIGHT;
            default:
                return 0;
        }
    }
    SDL_Keycode navigation(Page page, bool paused) {
        if (!current)
            return 0;
        int next = paused ? -2 : int(page);
        if (next != context) {
            neutral = context == -1;
            context = next;
            held = 0;
        }
        if (page == Page::Combat && !paused)
            return 0;
        Vec v = stick(false);
        if (v.sq() < .04f)
            v = stick(true);
        if (v.sq() < .04f) {
            held = 0;
            neutral = true;
        }
        // A stick held across a transition must not scroll a fresh draft or pause menu.
        if (!neutral || v.sq() < .25f)
            return 0;
        SDL_Keycode k = std::abs(v.x) > std::abs(v.y) ? (v.x > 0 ? SDLK_RIGHT : SDLK_LEFT)
                                                     : (v.y > 0 ? SDLK_DOWN : SDLK_UP);
        if (k == held && --repeat > 0)
            return 0;
        repeat = k == held ? 10 : 22;
        held = k;
        return k;
    }
    void read(Input& in) const {
        if (!current)
            return;
        Vec dpad{float(button(SDL_CONTROLLER_BUTTON_DPAD_RIGHT) - button(SDL_CONTROLLER_BUTTON_DPAD_LEFT)),
                 float(button(SDL_CONTROLLER_BUTTON_DPAD_DOWN) - button(SDL_CONTROLLER_BUTTON_DPAD_UP))};
        Vec move = dpad.sq() ? dpad.limit(1) : stick(false);
        if (move.sq() > 0)
            in.move = move;
    }
};
} // namespace mf
