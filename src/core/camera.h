#pragma once
#include <SDL2/SDL.h>
#include <algorithm>

struct Camera {
    float x = 0.0f;
    float y = 0.0f;
    float zoom = 1.0f;
    bool sharp = true;

    SDL_FPoint toWorld(SDL_FPoint point) const {
        return { x + point.x / zoom, y + point.y / zoom };
    }

    SDL_FPoint toWindow(SDL_FPoint point) const {
        return { (point.x - x) * zoom, (point.y - y) * zoom };
    }

    void zoomAt(SDL_FPoint point, float factor, float limit) {
        const SDL_FPoint anchor = toWorld(point);
        zoom = std::clamp(zoom * factor, 1.0f, limit);
        x = anchor.x - point.x / zoom;
        y = anchor.y - point.y / zoom;
    }

    void clamp(float width, float height) {
        x = std::clamp(x, 0.0f, width - width / zoom);
        y = std::clamp(y, 0.0f, height - height / zoom);
    }
};