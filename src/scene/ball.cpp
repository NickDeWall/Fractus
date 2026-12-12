#include "scene/ball.h"
#include "core/config.h"
#include <algorithm>
#include <cmath>
#include <vector>

namespace {
    std::vector<SDL_FPoint> makeRim() {
        std::vector<SDL_FPoint> rim(Config::BALL_SAMPLES);
        for (int i = 0; i < Config::BALL_SAMPLES; ++i) {
            const float angle = i * 6.28318530718f / Config::BALL_SAMPLES;
            rim[i] = { std::cos(angle), std::sin(angle) };
        }
        return rim;
    }

    const std::vector<SDL_FPoint> RIM = makeRim();
}

Ball::Ball(float x, float y)
    : x(x), y(y), velocityX(0.0f), velocityY(0.0f), targetX(x), targetY(y),
      grabOffsetX(0.0f), grabOffsetY(0.0f), clock(0.0f), held(false) {}

bool Ball::contains(float pointX, float pointY) const {
    return std::hypot(pointX - x, pointY - y) <= Config::BALL_RADIUS;
}

void Ball::grab(float pointX, float pointY) {
    held = true;
    grabOffsetX = x - pointX;
    grabOffsetY = y - pointY;
    targetX = x;
    targetY = y;
    velocityX = 0.0f;
    velocityY = 0.0f;
}

void Ball::dragTo(float pointX, float pointY) {
    targetX = pointX + grabOffsetX;
    targetY = pointY + grabOffsetY;
}

void Ball::release() {
    held = false;
}

void Ball::update(float deltaTime, const Field& field, const Motion& motion, SDL_FPoint sweep, float width, float height) {
    if (deltaTime <= 0.0f) return;

    if (held) {
        const float blend = std::min(1.0f, deltaTime / Config::BALL_THROW_SMOOTHING);
        velocityX += ((targetX - x) / deltaTime - velocityX) * blend;
        velocityY += ((targetY - y) / deltaTime - velocityY) * blend;
        x = targetX;
        y = targetY;
        return;
    }

    const float travel = std::hypot(velocityX - sweep.x, velocityY - sweep.y) * deltaTime;
    const int steps = std::clamp(static_cast<int>(std::ceil(travel / (Config::BALL_RADIUS * 0.5f))), 1, Config::BALL_MAX_SUBSTEPS);
    for (int i = 0; i < steps; ++i) {
        clock = deltaTime * (i + 1) / steps;
        step(deltaTime / steps, field, motion, width, height);
    }
}

void Ball::step(float duration, const Field& field, const Motion& motion, float width, float height) {
    velocityY += Config::BALL_GRAVITY * duration;

    const float speed = std::hypot(velocityX, velocityY);
    if (speed > Config::BALL_MAX_SPEED) {
        velocityX *= Config::BALL_MAX_SPEED / speed;
        velocityY *= Config::BALL_MAX_SPEED / speed;
    }

    const float previousX = x;
    const float previousY = y;
    x += velocityX * duration;
    y += velocityY * duration;

    const bool freed = settle(field, motion, duration);

    if (x < Config::BALL_RADIUS) {
        x = Config::BALL_RADIUS;
        bounce(1.0f, 0.0f, 0.0f);
    } else if (x > width - Config::BALL_RADIUS) {
        x = width - Config::BALL_RADIUS;
        bounce(-1.0f, 0.0f, 0.0f);
    }

    const float rest = height - Config::BALL_RADIUS;
    if (y > rest) {
        y = rest;
        bounce(0.0f, -1.0f, 0.0f);
    }

    if (!freed) {
        SDL_FPoint drift = motion(x, y, clock);
        if (std::hypot(drift.x, drift.y) <= Config::BALL_FLING_SPEED) drift = { 0.0f, 0.0f };

        velocityX = drift.x * (1.0f + Config::BALL_BOUNCE);
        velocityY = drift.y * (1.0f + Config::BALL_BOUNCE);
        wedge(field, previousX, previousY);
        if (probe(field, x, y).coverage > Config::BALL_SQUEEZE_LIMIT) {
            escape(field, width, height, drift);
        }
        return;
    }

    const Contact touch = probe(field, x, y);
    if (touch.touching && touch.directed) {
        slide(touch.normalX, touch.normalY, duration);
    } else if (y >= rest - 0.5f) {
        slide(0.0f, -1.0f, duration);
    }
}

Ball::Contact Ball::probe(const Field& field, float centerX, float centerY) const {
    Contact contact = { 0.0f, 0.0f, 0.0f, -1.0f, false, false, 0, {} };
    float sumX = 0.0f;
    float sumY = 0.0f;
    float weights = 0.0f;
    float deepest = 0.0f;
    int buried = 0;

    for (int i = 0; i < Config::BALL_SAMPLES; ++i) {
        const SDL_FPoint& direction = RIM[i];
        const float depth = field(centerX + direction.x * Config::BALL_RADIUS, centerY + direction.y * Config::BALL_RADIUS, clock);
        if (depth > 0.0f) {
            ++buried;
            contact.overlap += depth;
        }
        if (depth > deepest) {
            deepest = depth;
            contact.deepest = i;
        }
        if (depth > -Config::BALL_SKIN) contact.touching = true;

        const float weight = std::max(depth + Config::BALL_NORMAL_BAND, 0.0f);
        contact.weights[i] = weight;
        if (weight <= 0.0f) continue;
        weights += weight;
        sumX -= direction.x * weight;
        sumY -= direction.y * weight;
    }

    contact.coverage = static_cast<float>(buried) / Config::BALL_SAMPLES;

    const float length = std::hypot(sumX, sumY);
    if (length > weights * Config::BALL_PINCH_RATIO && length > 0.0f) {
        contact.normalX = sumX / length;
        contact.normalY = sumY / length;
        contact.directed = true;
    }
    return contact;
}

bool Ball::isClear(const Field& field, float centerX, float centerY) const {
    for (const SDL_FPoint& direction : RIM) {
        if (field(centerX + direction.x * Config::BALL_RADIUS, centerY + direction.y * Config::BALL_RADIUS, clock) > 0.0f) return false;
    }
    return true;
}

float Ball::burial(const Field& field, float centerX, float centerY) const {
    float total = std::max(field(centerX, centerY, clock), 0.0f);
    for (int ring = 1; ring <= Config::BALL_BURIAL_RINGS; ++ring) {
        const float reach = Config::BALL_RADIUS * ring / Config::BALL_BURIAL_RINGS;
        for (const SDL_FPoint& direction : RIM) {
            total += std::max(field(centerX + direction.x * reach, centerY + direction.y * reach, clock), 0.0f) * ring;
        }
    }
    return total;
}

void Ball::wedge(const Field& field, float previousX, float previousY) {
    float bestX = previousX;
    float bestY = previousY;
    float least = burial(field, previousX, previousY);

    const auto consider = [&](float centerX, float centerY) {
        const float amount = burial(field, centerX, centerY);
        if (amount < least * Config::BALL_WEDGE_GAIN) {
            least = amount;
            bestX = centerX;
            bestY = centerY;
        }
    };

    consider(x, y);
    for (int i = 0; i < Config::BALL_SAMPLES; i += Config::BALL_SAMPLES / 8) {
        consider(previousX + RIM[i].x * Config::BALL_MAX_PUSH, previousY + RIM[i].y * Config::BALL_MAX_PUSH);
    }

    x = bestX;
    y = bestY;
}

bool Ball::settle(const Field& field, const Motion& motion, float duration) {
    for (int pass = 0; pass < Config::BALL_RESOLVE_PASSES; ++pass) {
        const Contact contact = probe(field, x, y);
        if (contact.overlap <= 0.0f) return true;
        if (!contact.directed) return false;

        const int count = Config::BALL_SAMPLES;
        const SDL_FPoint& spoke = RIM[contact.deepest];
        SDL_FPoint away = { -spoke.x * contact.weights[contact.deepest], -spoke.y * contact.weights[contact.deepest] };
        for (int side = -1; side <= 1; side += 2) {
            for (int reach = 1; reach < count / 2; ++reach) {
                const int index = (contact.deepest + side * reach + count) % count;
                if (contact.weights[index] <= 0.0f) break;
                away.x -= RIM[index].x * contact.weights[index];
                away.y -= RIM[index].y * contact.weights[index];
            }
        }
        const float span = std::hypot(away.x, away.y);
        away = span > 1e-4f ? SDL_FPoint{ away.x / span, away.y / span } : SDL_FPoint{ -spoke.x, -spoke.y };

        const float anchorX = x + spoke.x * Config::BALL_RADIUS;
        const float anchorY = y + spoke.y * Config::BALL_RADIUS;
        const SDL_FPoint drift = motion(anchorX - away.x * Config::BALL_MOTION_REACH, anchorY - away.y * Config::BALL_MOTION_REACH, clock);
        const float pace = std::hypot(drift.x, drift.y);
        float surfaceSpeed = drift.x * away.x + drift.y * away.y;
        float limit = Config::BALL_MAX_PUSH + std::max(0.0f, surfaceSpeed) * duration;

        if (pace > Config::BALL_FLING_SPEED && surfaceSpeed < 0.0f) {
            const SDL_FPoint heading = { drift.x / pace, drift.y / pace };
            if (velocityX * heading.x + velocityY * heading.y < pace) {
                away = heading;
                surfaceSpeed = pace;
                limit = Config::BALL_MAX_PUSH + pace * duration * 2.0f;
            }
        }

        float blocked = 0.0f;
        float clear = limit;
        for (float reach = limit / Config::BALL_PUSH_STEPS; reach <= limit; reach *= 2.0f) {
            if (field(anchorX + away.x * reach, anchorY + away.y * reach, clock) <= 0.0f) {
                clear = reach;
                for (int i = 0; i < 8; ++i) {
                    const float middle = (blocked + clear) * 0.5f;
                    if (field(anchorX + away.x * middle, anchorY + away.y * middle, clock) <= 0.0f) {
                        clear = middle;
                    } else {
                        blocked = middle;
                    }
                }
                break;
            }
            blocked = reach;
        }

        x += away.x * clear;
        y += away.y * clear;
        bounce(away.x, away.y, surfaceSpeed);
    }

    return isClear(field, x, y);
}

void Ball::escape(const Field& field, float width, float height, SDL_FPoint heading) {
    const int count = Config::BALL_SAMPLES;
    const bool moving = heading.x != 0.0f || heading.y != 0.0f;
    const float stride = Config::BALL_RADIUS * 0.5f;

    int first = count * 3 / 4;
    if (moving) {
        for (int i = 0; i < count; ++i) {
            if (RIM[i].x * heading.x + RIM[i].y * heading.y > RIM[first].x * heading.x + RIM[first].y * heading.y) first = i;
        }
    }

    for (float distance = stride; distance <= Config::BALL_ESCAPE_RANGE; distance += stride) {
        for (int i = 0; i < count; ++i) {
            const int offset = (i + 1) / 2 * (i % 2 == 0 ? -1 : 1);
            const SDL_FPoint& direction = RIM[(first + offset + count) % count];
            if (moving && direction.x * heading.x + direction.y * heading.y < 0.0f) continue;

            const float centerX = x + direction.x * distance;
            const float centerY = y + direction.y * distance;

            if (centerX < Config::BALL_RADIUS || centerX > width - Config::BALL_RADIUS) continue;
            if (centerY < Config::BALL_RADIUS || centerY > height - Config::BALL_RADIUS) continue;
            if (!isClear(field, centerX, centerY)) continue;

            x = centerX;
            y = centerY;
            return;
        }
    }
}

void Ball::bounce(float normalX, float normalY, float surfaceSpeed) {
    const float inward = velocityX * normalX + velocityY * normalY - surfaceSpeed;
    if (inward >= 0.0f) return;

    const float restitution = -inward > Config::BALL_REST_SPEED ? Config::BALL_BOUNCE : 0.0f;
    velocityX -= (1.0f + restitution) * inward * normalX;
    velocityY -= (1.0f + restitution) * inward * normalY;
}

void Ball::slide(float normalX, float normalY, float duration) {
    const float along = velocityX * normalX + velocityY * normalY;
    const float keep = std::max(0.0f, 1.0f - Config::BALL_FRICTION * duration);
    velocityX = (velocityX - along * normalX) * keep + along * normalX;
    velocityY = (velocityY - along * normalY) * keep + along * normalY;
}