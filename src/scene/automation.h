#pragma once
#include <algorithm>
#include <cmath>

enum class AutomationMode {
    Bounce,
    Loop,
    Once,
    Continue
};

struct Automation {
    bool edited = false;
    bool playing = false;
    AutomationMode mode = AutomationMode::Bounce;
    float start = 0.0f;
    float end = 0.0f;
    float duration = 2.0f;
    double progress = 0.0;

    void play() {
        if (mode == AutomationMode::Once && progress >= 1.0) progress = 0.0;
        playing = true;
    }

    bool advance(float dt) {
        const bool starting = progress == 0.0;
        progress += dt / duration;

        if (mode == AutomationMode::Bounce) {
            progress = std::fmod(progress, 2.0);
        } else if (mode == AutomationMode::Loop && progress >= 1.0) {
            progress = std::fmod(progress, 1.0);
            return true;
        } else if (mode == AutomationMode::Once && progress >= 1.0) {
            progress = 1.0;
            playing = false;
        }
        return starting;
    }

    double value() const {
        const double blend = mode == AutomationMode::Bounce ? 1.0 - std::fabs(1.0 - progress) : progress;
        return start + (static_cast<double>(end) - start) * blend;
    }
};
