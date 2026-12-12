#pragma once
#include <SDL2/SDL.h>
#include <functional>
#include "core/config.h"

class Ball {
public:
    using Field = std::function<float(float, float, float)>;
    using Motion = std::function<SDL_FPoint(float, float, float)>;

    Ball(float x, float y);

    void update(float deltaTime, const Field& field, const Motion& motion, SDL_FPoint sweep, float width, float height);

    bool contains(float pointX, float pointY) const;
    void grab(float pointX, float pointY);
    void dragTo(float pointX, float pointY);
    void release();

    bool isHeld() const { return held; }
    float getX() const { return x; }
    float getY() const { return y; }

private:
    struct Contact {
        float overlap;
        float coverage;
        float normalX;
        float normalY;
        bool directed;
        bool touching;
        int deepest;
        float weights[Config::BALL_SAMPLES];
    };

    Contact probe(const Field& field, float centerX, float centerY) const;
    bool isClear(const Field& field, float centerX, float centerY) const;
    float burial(const Field& field, float centerX, float centerY) const;
    void wedge(const Field& field, float previousX, float previousY);
    void step(float duration, const Field& field, const Motion& motion, float width, float height);
    bool settle(const Field& field, const Motion& motion, float duration);
    void escape(const Field& field, float width, float height, SDL_FPoint heading);
    void bounce(float normalX, float normalY, float surfaceSpeed);
    void slide(float normalX, float normalY, float duration);

    float x;
    float y;
    float velocityX;
    float velocityY;
    float targetX;
    float targetY;
    float grabOffsetX;
    float grabOffsetY;
    float clock;
    bool held;
};