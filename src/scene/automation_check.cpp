#include "scene/screen_manager.h"
#include <cassert>
#include <cmath>
#include <cstdio>

namespace {
    const float STEP = 1.0f / 64.0f;

    float after(AutomationMode mode, float seconds, ScreenParam param, float start, float end) {
        ScreenManager screens(1000, 500);
        Screen& screen = screens.createScreen({ 500.0f, 250.0f });
        Automation& automation = screen.automation(-1, static_cast<int>(param));
        automation.mode = mode;
        automation.start = start;
        automation.end = end;
        automation.play();
        for (float time = 0.0f; time < seconds; time += STEP) screens.update(STEP, 0);
        return screens.getParam(screen, -1, static_cast<int>(param));
    }

    bool near(float a, float b) {
        return std::fabs(a - b) < 0.01f;
    }
}

int main() {
    assert(near(after(AutomationMode::Bounce, 1.0f, ScreenParam::X, 20.0f, 60.0f), 40.0f));
    assert(near(after(AutomationMode::Bounce, 3.0f, ScreenParam::X, 20.0f, 60.0f), 40.0f));
    assert(near(after(AutomationMode::Bounce, 3.5f, ScreenParam::X, 20.0f, 60.0f), 30.0f));
    assert(near(after(AutomationMode::Loop, 2.5f, ScreenParam::X, 20.0f, 60.0f), 30.0f));
    assert(near(after(AutomationMode::Once, 5.0f, ScreenParam::X, 20.0f, 60.0f), 60.0f));
    assert(near(after(AutomationMode::Continue, 5.0f, ScreenParam::X, 20.0f, 60.0f), 120.0f));
    assert(near(after(AutomationMode::Continue, 5.0f, ScreenParam::Rotation, 0.0f, 90.0f), 225.0f));
    assert(near(after(AutomationMode::Once, 5.0f, ScreenParam::Size, 25.0f, 50.0f), 50.0f));

    ScreenManager screens(1000, 500);
    Screen& screen = screens.createScreen({ 500.0f, 250.0f });
    Automation& size = screen.automation(-1, static_cast<int>(ScreenParam::Size));
    size.start = 10.0f;
    size.end = 90.0f;
    size.play();
    for (int i = 0; i < 100000; ++i) screens.update(STEP, 0);
    assert(std::fabs(screen.getWidth() / screen.getHeight() - 2.0f) < 0.01f);
    size.playing = false;

    Automation& across = screen.automation(-1, static_cast<int>(ScreenParam::X));
    across.mode = AutomationMode::Loop;
    across.start = 20.0f;
    across.end = 60.0f;
    across.play();
    for (int i = 0; i < 100; ++i) screens.update(STEP, 0);
    for (int i = 0; i < 100; ++i) {
        screens.update(STEP, 0);
        assert(near(screen.velocityAt(screen.getX(), screen.getY()).x, 200.0f));
    }

    const int mode = DisplayModes::sourceMode();
    screen.automation(0, 0).playing = true;
    screen.addMode(mode);
    screen.moveMode(0, 1);
    assert(screen.automation(1, 0).playing && !screen.automation(0, 0).playing);

    std::puts("automation_check passed");
    return 0;
}
