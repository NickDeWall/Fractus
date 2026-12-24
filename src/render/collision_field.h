#pragma once
#include <GL/glew.h>
#include <algorithm>
#include <cmath>
#include <vector>
#include "core/config.h"

class CollisionField {
public:
    explicit CollisionField(bool wrap = false);
    ~CollisionField();

    CollisionField(const CollisionField&) = delete;
    CollisionField& operator=(const CollisionField&) = delete;

    void focus(float x, float y);
    void update(GLuint canvas, int newWindowWidth, int newWindowHeight, float deltaTime);
    void renderOutline(float originU, float originV, float spanU, float spanV);

    float sample(float x, float y) const;
    float depth(float x, float y) const;
    bool solid(float x, float y) const;
    GLuint texture() const { return field.textures[0]; }

    static float sampleGrid(const unsigned char* data, int width, int height, float u, float v, bool wrap = false);

    float floorLevel = Config::COLLISION_FLOOR;
    float fraction = Config::COLLISION_PEAK_FRACTION;
    float neighborhood = Config::COLLISION_NEIGHBORHOOD;
    float smoothness = Config::COLLISION_SMOOTHNESS;
    float threshold = Config::COLLISION_THRESHOLD;
    float timeSmoothing = Config::COLLISION_TIME_SMOOTHING;
    bool visible = false;

private:
    const bool wrap;

    struct Readback {
        GLuint buffer = 0;
        GLsync sync = nullptr;
        int width = 0;
        int height = 0;
        float left = 0.0f;
        float top = 0.0f;
        unsigned long long order = 0;
    };

    struct Layer {
        GLuint textures[2] = { 0, 0 };
        int width = 0;
        int height = 0;
        float left = 0.0f;
        float top = 0.0f;
        Readback readbacks[Config::COLLISION_READBACK_SLOTS];
        unsigned long long issued = 0;
        unsigned long long received = 0;
        std::vector<unsigned char> data;
        int dataWidth = 0;
        int dataHeight = 0;
        float dataLeft = 0.0f;
        float dataTop = 0.0f;
    };

    void resize(int width, int height);
    void blur(GLuint* pair, int width, int height, float radius, int lod);
    void solidify(const Layer& layer, GLuint canvas, float left, float top, float spanX, float spanY);
    void steady(float rate);
    void collect(Layer& layer);
    void request(Layer& layer);
    bool sampleLocal(float x, float y, float& value) const;

    GLuint solidityProgram;
    GLuint blurProgram;
    GLuint blendProgram;
    GLuint outlineProgram;
    GLint floorLocation;
    GLint fractionLocation;
    GLint measureLocation;
    GLint regionLocation;
    GLint axisLocation;
    GLint radiusLocation;
    GLint lodLocation;
    GLint rateLocation;
    GLint thresholdLocation;
    GLint viewLocation;
    GLint tiledLocation;
    GLint localRectLocation;

    GLuint fbo;
    GLuint vao;
    Layer field;
    Layer local;
    bool focused;
    float focusX;
    float focusY;
    GLuint levels[2];
    GLuint history[2];
    bool historyValid;
    int windowWidth;
    int windowHeight;
};

inline float CollisionField::sampleGrid(const unsigned char* data, int width, int height, float u, float v, bool wrap) {
    if (!data || width <= 0 || height <= 0) return 0.0f;
    if (wrap) {
        u -= std::floor(u);
        v -= std::floor(v);
    } else if (u < 0.0f || u > 1.0f || v < 0.0f || v > 1.0f) {
        return 0.0f;
    }

    const float x = wrap ? u * width - 0.5f : std::clamp(u * width - 0.5f, 0.0f, static_cast<float>(width - 1));
    const float y = wrap ? v * height - 0.5f : std::clamp(v * height - 0.5f, 0.0f, static_cast<float>(height - 1));
    int left = static_cast<int>(std::floor(x));
    int top = static_cast<int>(std::floor(y));
    const float blendX = x - left;
    const float blendY = y - top;
    const int right = wrap ? (left + 1) % width : std::min(left + 1, width - 1);
    const int bottom = wrap ? (top + 1) % height : std::min(top + 1, height - 1);
    if (left < 0) left = width - 1;
    if (top < 0) top = height - 1;

    const float upper = data[top * width + left] * (1.0f - blendX) + data[top * width + right] * blendX;
    const float lower = data[bottom * width + left] * (1.0f - blendX) + data[bottom * width + right] * blendX;
    return (upper * (1.0f - blendY) + lower * blendY) / 255.0f;
}