#pragma once
#include <SDL2/SDL.h>
#include <glm/gtc/matrix_transform.hpp>
#include <algorithm>

struct Camera {
    float x = 0.0f;
    float y = 0.0f;
    float zoom = 1.0f;
    float unit = 1.0f;
    bool sharp = true;

    float scale() const {
        return zoom * unit;
    }

    SDL_FPoint toWorld(SDL_FPoint point) const {
        return { x + point.x / scale(), y + point.y / scale() };
    }

    SDL_FPoint toWindow(SDL_FPoint point) const {
        return { (point.x - x) * scale(), (point.y - y) * scale() };
    }

    glm::mat4 view(float windowWidth, float windowHeight) const {
        return glm::ortho(x, x + windowWidth / scale(), y + windowHeight / scale(), y, -1.0f, 1.0f);
    }

    void zoomAt(SDL_FPoint point, float factor, float limit) {
        const SDL_FPoint anchor = toWorld(point);
        zoom = std::clamp(zoom * factor, 1.0f, limit);
        x = anchor.x - point.x / scale();
        y = anchor.y - point.y / scale();
    }

    void clamp(float worldWidth, float worldHeight, float windowWidth, float windowHeight) {
        x = clampAxis(x, worldWidth, windowWidth / scale());
        y = clampAxis(y, worldHeight, windowHeight / scale());
    }

    void fit(float worldWidth, float worldHeight, float windowWidth, float windowHeight) {
        unit = std::min(windowWidth / worldWidth, windowHeight / worldHeight);
        clamp(worldWidth, worldHeight, windowWidth, windowHeight);
    }

private:
    static float clampAxis(float position, float world, float visible) {
        return visible >= world ? (world - visible) * 0.5f : std::clamp(position, 0.0f, world - visible);
    }
};
