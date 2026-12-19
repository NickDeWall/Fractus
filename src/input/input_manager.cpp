#include "input/input_manager.h"
#include "core/camera.h"
#include "core/config.h"
#include "core/window.h"
#include "scene/ball.h"
#include "scene/screen.h"
#include "scene/screen_manager.h"
#include "ui/ui_manager.h"
#include <algorithm>
#include <cmath>

InputManager::InputManager(Window& window, ScreenManager& screenManager, UiManager& ui, std::vector<Ball>& balls, Camera& camera)
    : window(window), screens(screenManager), ui(ui), balls(balls), camera(camera),
      quit(false), stretching(false), rotateInput(0), heldBall(-1) {}

SDL_FPoint InputManager::worldMouse() const {
    int x = 0;
    int y = 0;
    SDL_GetMouseState(&x, &y);
    return camera.toWorld({ static_cast<float>(x), static_cast<float>(y) });
}

void InputManager::handleEvent(const SDL_Event& event) {
    switch (event.type) {
    case SDL_QUIT:
        quit = true;
        break;
    case SDL_MOUSEBUTTONDOWN:
        if (!stretching && !ui.wantsMouse()) {
            handleMouseDown(event.button);
        }
        break;
    case SDL_MOUSEBUTTONUP:
        if (event.button.button == SDL_BUTTON_LEFT) {
            if (heldBall >= 0) {
                balls[heldBall].release();
                heldBall = -1;
            }
            screens.endSelection(camera.toWorld({ static_cast<float>(event.button.x), static_cast<float>(event.button.y) }),
                (SDL_GetModState() & KMOD_CTRL) != 0);
        }
        break;
    case SDL_MOUSEWHEEL:
        if (stretching || ui.wantsMouse()) break;
        if (SDL_GetModState() & KMOD_CTRL) {
            int x = 0;
            int y = 0;
            SDL_GetMouseState(&x, &y);
            camera.zoomAt({ static_cast<float>(x), static_cast<float>(y) },
                std::pow(Config::CAMERA_ZOOM_STEP, static_cast<float>(event.wheel.y)), Config::CAMERA_MAX_ZOOM);
            camera.clamp(static_cast<float>(screens.getWidth()), static_cast<float>(screens.getHeight()), static_cast<float>(window.getWidth()), static_cast<float>(window.getHeight()));
        } else {
            screens.handleScaling(event.wheel.y);
        }
        break;
    case SDL_KEYDOWN:
        handleKeyDown(event.key);
        break;
    case SDL_KEYUP:
        if (event.key.keysym.sym == SDLK_SPACE && stretching) {
            stretching = false;
            screens.endStretch();
        }
        break;
    }
}

void InputManager::handleKeyDown(const SDL_KeyboardEvent& event) {
    if (event.repeat != 0 || ui.wantsKeyboard()) return;

    const SDL_Keycode sym = event.keysym.sym;
    if (sym == SDLK_ESCAPE) {
        if (!ui.isScreenMenuOpen()) {
            quit = true;
        } else {
            ui.closeScreenMenu();
        }
    }
    else if (sym == SDLK_SPACE && !screens.getSelectedScreens().empty()) {
        stretching = true;
        screens.beginStretch(worldMouse());
    }
    else if (sym == SDLK_e && !screens.getSelectedScreens().empty()) {
        ui.toggleScreenMenu();
    }
    else if (sym == SDLK_b) {
        const SDL_FPoint spawn = worldMouse();
        balls.emplace_back(spawn.x, spawn.y);
    }
    else if (sym == SDLK_RSHIFT || sym == SDLK_F11 ||
        (sym == SDLK_RETURN && (event.keysym.mod & KMOD_ALT))) {
        window.toggleFullscreen();
    }
}

void InputManager::handleMouseDown(const SDL_MouseButtonEvent& event) {
    const SDL_FPoint pos = camera.toWorld({ static_cast<float>(event.x), static_cast<float>(event.y) });
    const bool additive = (SDL_GetModState() & KMOD_CTRL) != 0;

    switch (event.button) {
    case SDL_BUTTON_LEFT:
        for (int i = static_cast<int>(balls.size()) - 1; i >= 0 && heldBall < 0; --i) {
            if (balls[i].contains(pos.x, pos.y)) {
                balls[i].grab(pos.x, pos.y);
                heldBall = i;
            }
        }
        if (heldBall < 0) {
            screens.handleSelection(pos, additive);
        }
        break;
    case SDL_BUTTON_MIDDLE:
        screens.createScreen(pos);
        screens.handleSelection(pos, false);
        break;
    case SDL_BUTTON_RIGHT:
        screens.handleDeleteClick(pos);
        break;
    }
}

void InputManager::update(float deltaTime) {
    camera.clamp(static_cast<float>(screens.getWidth()), static_cast<float>(screens.getHeight()), static_cast<float>(window.getWidth()), static_cast<float>(window.getHeight()));
    const SDL_FPoint mousePos = worldMouse();

    if (heldBall >= 0) {
        balls[heldBall].dragTo(mousePos.x, mousePos.y);
    }
    if (stretching) {
        screens.updateStretch(mousePos);
    }
    screens.updatePointer(mousePos, !stretching && !ui.wantsMouse());

    applyHeldKeys(deltaTime);
}

void InputManager::applyHeldKeys(float deltaTime) {
    rotateInput = 0;
    if (ui.wantsKeyboard()) return;

    const Uint8* keyState = SDL_GetKeyboardState(nullptr);
    if (keyState[SDL_SCANCODE_D]) {
        rotateInput = 1;
    }
    else if (keyState[SDL_SCANCODE_A]) {
        rotateInput = -1;
    }
    else if (keyState[SDL_SCANCODE_W]) {
        applyAlpha(1, deltaTime);
    }
    else if (keyState[SDL_SCANCODE_S]) {
        applyAlpha(-1, deltaTime);
    }
    else if (Config::DEV_TOOLS) {
        if (keyState[SDL_SCANCODE_UP]) {
            applySaturation(1, deltaTime);
        }
        else if (keyState[SDL_SCANCODE_DOWN]) {
            applySaturation(-1, deltaTime);
        }
        else if (keyState[SDL_SCANCODE_RIGHT]) {
            applyColorRotation(1, deltaTime);
        }
        else if (keyState[SDL_SCANCODE_LEFT]) {
            applyColorRotation(-1, deltaTime);
        }
    }
}

void InputManager::applyColorRotation(int dir, float deltaTime) {
    for (Screen* screen : screens.getSelectedScreens()) {
        screen->setHue(screen->getHue() + dir * Config::COLOR_ROTATION_SPEED * deltaTime);
    }
}

void InputManager::applySaturation(int dir, float deltaTime) {
    for (Screen* screen : screens.getSelectedScreens()) {
        screen->setSaturation(screen->getSaturation() + dir * Config::SATURATION_CYCLE_SPEED * deltaTime);
    }
}

void InputManager::applyAlpha(int dir, float deltaTime) {
    const float cap = Config::MAX_SCREEN_ALPHA / 255.0f;
    for (Screen* screen : screens.getSelectedScreens()) {
        const float current = screen->getAlpha();
        const float next = current + dir * (Config::ALPHA_CHANGE_SPEED / 255.0f) * deltaTime;
        screen->setAlpha(std::min(next, std::max(current, cap)));
    }
}