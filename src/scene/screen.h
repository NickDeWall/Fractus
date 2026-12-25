#pragma once
#include <SDL2/SDL.h>
#include "core/config.h"
#include "render/display_modes.h"
#include <vector>

enum class ScreenParam {
    X,
    Y,
    Size,
    Width,
    Height,
    Rotation,
    Hue,
    Saturation,
    Value,
    Alpha,
    Count
};

class Screen {
public:
    Screen(int id, float x, float y, int width, int height, float rotation, SDL_Color color);

    // Setters
    void setX(float x);
    void setY(float y);
    void setWidth(float width);
    void setHeight(float height);
    void setRotation(float rotation);
    void setHue(float h);
    void setSaturation(float s);
    void setValue(float v);
    void setAlpha(float a);
    void setUpdateRate(float rate);
    void setDelay(float seconds);
    void setStack(const std::vector<ModeEntry>& stack);
    void addMode(int mode);
    void removeMode(int index);
    void setMuted(int index, bool muted);
    void moveMode(int from, int to);
    void setEntryParam(int index, int param, float value);

    // Getters
    int getId() const;
    float getX() const;
    float getY() const;
    float getWidth() const;
    float getHeight() const;
    float getRotation() const;
    float getAngularVelocity() const;
    SDL_FPoint velocityAt(float pointX, float pointY) const;
    void getColorF(float& r, float& g, float& b, float& a) const;
    float getHue() const;
    float getSaturation() const;
    float getValue() const;
    float getAlpha() const;
    float getUpdateRate() const;
    float getDelay() const;
    const std::vector<ModeEntry>& getStack() const;
    SDL_Color getOutlineColor() const;
    SDL_Color getScaleOutlineColor() const;
    float getTargetWidth() const;
    float getTargetX() const;
    float getTargetY() const;
    float getTargetHeight() const;

    // Actions
    void rotate(float degrees);
    SDL_FPoint getRotatedSize() const;
    void startScale(float width, float height);
    void moveTo(float x, float y);
    void orbit(float centerX, float centerY, float degrees);
    void scaleAbout(float centerX, float centerY, float factor);
    void update(float dt, float targetVelocity);
    void trackMotion(float dt, bool jumped);
    Automation& automation(int entry, int param);

private:
    int id;
    float xCoord;
    float yCoord;
    float origWidth;
    float origHeight;
    float rotation;

    float hue;
    float saturation;
    float value;
    float alpha;

    float fromWidth;
    float fromHeight;
    float targetWidth;
    float targetHeight;
    float scaleProgress;
    float angularVelocity;
    float targetX;
    float targetY;
    float updateRate;
    float delay;
    std::vector<ModeEntry> stack;
    Automation automations[static_cast<int>(ScreenParam::Count)];

    float lastX;
    float lastY;
    float lastWidth;
    float lastHeight;
    float lastRotation;
    float rateX;
    float rateY;
    float rateWidth;
    float rateHeight;
    float rateSpin;
};