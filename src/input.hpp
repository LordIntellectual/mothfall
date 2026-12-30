// SPDX-License-Identifier: MPL-2.0
#pragma once
#include "audio.hpp"
#include "view.hpp"

namespace mf {
struct Controller {
    Game &g;
    Screen &screen;
    Audio &audio;
    Options ui;
    Gamepad gamepad{};
    bool unfocused = false;
    bool done = false, dash = false;
    int frames = 0;
    SDL_FingerID thumb = 0;
    void release() {
        ui.steering = false;
        ui.stick = {};
        dash = false;
    }
    void changePage(int i) {
        ui.index = i;
        if (i == 0)
            g.begin();
        else {
            g.page = i == 1 ? Page::Hangar : i == 2 ? Page::FieldGuide : Page::Assists;
        }
        audio.play(i == 0 ? Sound::Launch : Sound::Select, frames);
    }
    void back() {
        ui.index = 0;
        ui.paused = false;
        g.enterTitle();
        audio.play(Sound::Tap, frames);
    }
    void option(int dir) {
        switch (ui.setting) {
        case 0:
            ui.paused = false;
            break;
        case 1:
            if (dir == 0)
                ui.muted = !ui.muted;
            else {
                ui.muted = false;
                ui.volume = clamp(ui.volume + 5 * dir, 0, 100);
            }
            break;
        case 2:
            ui.muted = !ui.muted;
            break;
        case 3:
            ui.reduced = !ui.reduced;
            break;
        case 4:
            if (ui.touch)
                ui.swapped = !ui.swapped;
            else
                ui.focusPause = !ui.focusPause;
            break;
        case 5:
            if (ui.touch)
                ui.showStats = !ui.showStats;
            else
                screen.toggle();
            break;
        case 6:
            if (dir == 0) {
                if (ui.confirm > 0) {
                    if (ui.touch && g.page != Page::Title)
                        back();
                    else
                        done = true;
                } else
                    ui.confirm = 160;
            }
            break;
        }
    }
    void key(SDL_Keycode k) {
        const bool enter = k == SDLK_RETURN || k == SDLK_KP_ENTER;
        if (k == SDLK_F11 && !ui.touch) {
            screen.toggle();
            return;
        }
        if (k == SDLK_F3) {
            ui.showStats = !ui.showStats;
            return;
        }
        if (k == SDLK_m) {
            ui.muted = !ui.muted;
            ui.activity = 96;
            return;
        }
        if (k == SDLK_MINUS || k == SDLK_EQUALS || k == SDLK_PLUS) {
            ui.volume = clamp(ui.volume + (k == SDLK_MINUS ? -5 : 5), 0, 100);
            ui.muted = false;
            ui.activity = 96;
            return;
        }
        if (k == SDLK_ESCAPE || k == SDLK_p || k == SDLK_AC_BACK) {
            release();
            if ((g.page == Page::Hangar || g.page == Page::FieldGuide || g.page == Page::Assists) && !ui.paused) {
                back();
                return;
            }
            ui.paused = !ui.paused;
            ui.setting = 0;
            ui.confirm = 0;
            return;
        }
        int dx = (k == SDLK_RIGHT) - (k == SDLK_LEFT);
        int dy = (k == SDLK_DOWN) - (k == SDLK_UP);
        if (ui.paused) {
            if (dy) {
                ui.setting = (ui.setting + dy + 7) % 7;
                ui.confirm = 0;
            } else if (enter || dx)
                option(dx);
            audio.play(Sound::Tap, frames);
            return;
        }
        if (g.page == Page::Title) {
            if (dy) {
                ui.index = (ui.index + dy + 4) % 4;
                audio.play(Sound::Tap, frames);
            }
            if (enter || k == SDLK_SPACE)
                changePage(ui.index);
        } else if (g.page == Page::Assists) {
            ui.partner = (ui.partner + dx + dy + assistCount * 2) % assistCount;
            if (enter || k == SDLK_SPACE)
                g.rehearse(ui.partner);
        } else if (g.page == Page::Hangar || g.page == Page::FieldGuide) {
            if (enter) {
                back();
                return;
            }
            if (g.page == Page::Hangar)
                ui.hangar = (ui.hangar + dx + dy * 5 + 10) % 10;
            else
                ui.guide = (ui.guide + dx + dy * 6 + 18) % 18;
            if (dx || dy)
                audio.play(Sound::Tap, frames);
        } else if (g.page == Page::Choice) {
            if (k == SDLK_r && g.reroll())
                audio.play(Sound::Level, frames);
            if (dx) {
                g.choice = (g.choice + dx + 3) % 3;
                audio.play(Sound::Tap, frames);
            }
            if ((k >= SDLK_1 && k <= SDLK_3) || enter) {
                g.choose(enter ? g.choice : int(k - SDLK_1));
                audio.play(Sound::Select, frames);
            }
        } else if (g.page == Page::Results && g.timer <= resultsTime - finaleTicks) {
            if (enter)
                changePage(0);
            else if (k == SDLK_t)
                back();
        } else if (k == SDLK_SPACE)
            dash = true;
    }
    void mouse(Vec p, bool click) {
        ui.pad.active = false;
        ui.mouse = p;
        ui.mouseTtl = 140;
        if (!ui.touch)
            SDL_ShowCursor(SDL_ENABLE);
        if (ui.touch && click && !ui.paused &&
            ((g.page == Page::Title && optionsPad.has(p)) ||
             ((g.page == Page::Combat || g.page == Page::Choice) && pausePad.has(p)))) {
            key(SDLK_ESCAPE);
            return;
        }
        if (ui.paused) {
            for (int i = 0; i < 7; ++i)
                if (Box{400, 189.f + i * 54, 480, 53}.has(p)) {
                    if (i != ui.setting)
                        ui.confirm = 0;
                    ui.setting = i;
                    if (click)
                        option(i == 1 ? (p.x < 640 ? -1 : 1) : 0);
                }
        } else if (g.page == Page::Title) {
            for (int i = 0; i < int(titleButtons.size()); ++i)
                if (titleButtons[i].has(p)) {
                    if (ui.index != i)
                        audio.play(Sound::Tap, frames);
                    ui.index = i;
                    if (click)
                        changePage(i);
                }
        } else if (g.page == Page::Choice) {
            if (click && rerollPad.has(p) && g.reroll())
                audio.play(Sound::Level, frames);
            for (int i = 0; i < 3; ++i)
                if (cardBox(i).has(p)) {
                    g.choice = i;
                    if (click) {
                        g.choose(i);
                        audio.play(Sound::Select, frames);
                    }
                }
        } else if (g.page == Page::Results && click && g.timer <= resultsTime - finaleTicks) {
            if ((ui.touch ? replayPad : Box{70, 624, 165, 45}).has(p))
                changePage(0);
            else if ((ui.touch ? titlePad : Box{246, 624, 165, 45}).has(p))
                back();
        } else if (g.page == Page::Assists && click) {
            if (assistTry.has(p))
                g.rehearse(ui.partner);
            else if (assistBack.has(p))
                back();
            else if (assistNext.has(p) || assistPrev.has(p))
                ui.partner = (ui.partner + (assistNext.has(p) ? 1 : -1) + assistCount) % assistCount;
        } else if ((g.page == Page::Hangar || g.page == Page::FieldGuide) && click &&
                   (ui.touch ? backPad : Box{241, 642, 120, 45}).has(p)) {
            back();
        } else if (g.page == Page::Hangar) {
            for (int i = 0; i < weaponCount; ++i)
                if (armoryBox(i).has(p)) {
                    ui.hangar = i;
                }
        } else if (g.page == Page::FieldGuide) {
            for (int i = 0; i < enemyKinds; ++i)
                if (guideBox(i).has(p)) {
                    ui.guide = i;
                }
        }
    }
    void finger(Uint32 type, SDL_FingerID id, Vec p) {
        if (type == SDL_FINGERDOWN || (type == SDL_FINGERMOTION && ui.steering && thumb == id))
            ui.pad.active = false;
        // Only the finger that started steering can move or release the stick.
        if (type == SDL_FINGERUP) {
            if (ui.steering && thumb == id)
                release();
            return;
        }
        if (type == SDL_FINGERMOTION) {
            if (ui.steering && thumb == id) {
                ui.stick = (p - ui.anchor).limit(63.f);
                ui.anchor = p - ui.stick;
            }
            return;
        }
        if (ui.paused || g.page != Page::Combat || pausePad.has(p)) {
            // Guard against a dash or movement tap as the draft slides in.
            if (!ui.paused && g.page == Page::Choice && choiceTime - g.timer < 18)
                return;
            mouse(p, true);
        } else if ((p - ui.dashCenter()).sq() <= sqr(95.f)) {
            dash = true;
        } else if (!ui.steering && ((p.x < center.x) != ui.swapped)) {
            thumb = id;
            ui.steering = true;
            ui.anchor = p;
            ui.stick = {};
        }
    }
    void pump() {
        gamepad.start(ui.pad);
        SDL_Event e;
        while (SDL_PollEvent(&e)) {
            if (e.type == SDL_QUIT) {
                done = true;
                return;
            }
            if (e.type == SDL_WINDOWEVENT && e.window.event == SDL_WINDOWEVENT_SIZE_CHANGED) {
                release();
                screen.resize();
            }
            if (e.type == SDL_APP_WILLENTERBACKGROUND ||
                (e.type == SDL_WINDOWEVENT && e.window.event == SDL_WINDOWEVENT_FOCUS_LOST)) {
                unfocused = true;
                gamepad.reset();
                release();
                if (ui.focusPause && !ui.paused && (g.page == Page::Combat || g.page == Page::Choice))
                    key(SDLK_ESCAPE);
            }
            if (ui.touch && (e.type == SDL_FINGERDOWN || e.type == SDL_FINGERUP ||
                             e.type == SDL_FINGERMOTION)) {
                const auto& f = e.tfinger;
                finger(e.type, f.fingerId, screen.mouse(int(f.x * screen.winW), int(f.y * screen.winH)));
            }
            if (ui.touch && ((e.type == SDL_MOUSEMOTION && e.motion.which == SDL_TOUCH_MOUSEID) ||
                             (e.type == SDL_MOUSEBUTTONDOWN && e.button.which == SDL_TOUCH_MOUSEID)))
                continue;
            if (e.type == SDL_APP_DIDENTERFOREGROUND ||
                (e.type == SDL_WINDOWEVENT && e.window.event == SDL_WINDOWEVENT_FOCUS_GAINED))
                unfocused = false;
            if (e.type == SDL_CONTROLLERDEVICEADDED || e.type == SDL_CONTROLLERDEVICEREMOVED ||
                e.type == SDL_CONTROLLERDEVICEREMAPPED) {
                if (gamepad.device(e, ui.pad)) {
                    dash = false;
                    if (!ui.paused && (g.page == Page::Combat || g.page == Page::Choice))
                        key(SDLK_ESCAPE);
                }
                continue;
            }
            if (!unfocused && (e.type == SDL_CONTROLLERAXISMOTION || e.type == SDL_CONTROLLERBUTTONDOWN)) {
                SDL_Keycode action = gamepad.action(e, g.page, ui.paused, ui.pad);
                if (ui.pad.active) {
                    ui.mouseTtl = 0;
                    SDL_ShowCursor(SDL_DISABLE);
                }
                if (action)
                    key(action);
                continue;
            }
            if (e.type == SDL_KEYDOWN && !e.key.repeat) {
                ui.pad.active = false;
                key(e.key.keysym.sym);
            }
            if (e.type == SDL_MOUSEMOTION)
                mouse(screen.mouse(e.motion.x, e.motion.y), false);
            if (e.type == SDL_MOUSEBUTTONDOWN && e.button.button == SDL_BUTTON_LEFT)
                mouse(screen.mouse(e.button.x, e.button.y), true);
            if (e.type == SDL_MOUSEBUTTONDOWN && e.button.button == SDL_BUTTON_RIGHT)
                key(SDLK_ESCAPE);
        }
    }
    void tick() {
        ++frames;
        if (ui.pad.active && !unfocused) {
            if (SDL_Keycode k = gamepad.navigation(g.page, ui.paused))
                key(k);
        }
        if (ui.mouseTtl > 0 && --ui.mouseTtl == 0)
            SDL_ShowCursor(SDL_DISABLE);
        if (ui.activity > 0)
            --ui.activity;
        if (ui.confirm > 0)
            --ui.confirm;
        if (ui.paused) {
            dash = false;
            return;
        }
        Input input;
        if (g.page == Page::Combat) {
            const Uint8 *state = SDL_GetKeyboardState(nullptr);
            auto button = [&](SDL_Scancode a, SDL_Scancode b) { return float(state[a] || state[b]); };
            input.move = {
                button(SDL_SCANCODE_D, SDL_SCANCODE_RIGHT) - button(SDL_SCANCODE_A, SDL_SCANCODE_LEFT),
                button(SDL_SCANCODE_S, SDL_SCANCODE_DOWN) - button(SDL_SCANCODE_W, SDL_SCANCODE_UP)};
            if (ui.steering && ui.stick.sq() > sqr(10.f))
                input.move = ui.stick.unit();
            if (ui.pad.active && !unfocused)
                gamepad.read(input);
            input.dash = dash;
        }
        dash = false;
        g.stepFrame(input);
        if (g.page != Page::Combat)
            release();
        for (auto cue : g.cues)
            audio.play(cue, frames);
    }
};
} // namespace mf
