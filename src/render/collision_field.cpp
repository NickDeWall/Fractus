#include "render/collision_field.h"
#include "render/shader_manager.h"
#include <cmath>

namespace {
    const char* VERTEX_SHADER = R"(
        #version 330 core
        uniform float flip;
        out vec2 uv;
        void main() {
            uv = vec2((gl_VertexID << 1) & 2, gl_VertexID & 2);
            gl_Position = vec4(uv.x * 2.0 - 1.0, (uv.y * 2.0 - 1.0) * flip, 0.0, 1.0);
        }
    )";

    const char* SOLIDITY_FRAGMENT_SHADER = R"(
        #version 330 core
        in vec2 uv;
        uniform sampler2D canvas;
        uniform sampler2D surround;
        uniform float floorLevel;
        uniform float fraction;
        uniform float surroundLod;
        uniform float peakPower;
        uniform bool measure;
        uniform vec4 region;
        out float solidity;
        float cover(vec2 at) {
            float level = texture(canvas, fract(at)).a;
            if (measure) return pow(level, peakPower);
            float peak = pow(textureLod(surround, at, surroundLod).r, 1.0 / peakPower);
            return step(max(floorLevel, fraction * peak), level);
        }
        void main() {
            vec2 center = region.xy + uv * region.zw;
            vec2 reach = fwidth(center) * 0.25;
            float total = cover(center + vec2(-reach.x, -reach.y));
            total += cover(center + vec2(reach.x, -reach.y));
            total += cover(center + vec2(-reach.x, reach.y));
            total += cover(center + vec2(reach.x, reach.y));
            solidity = total * 0.25;
        }
    )";

    const char* BLUR_FRAGMENT_SHADER = R"(
        #version 330 core
        in vec2 uv;
        uniform sampler2D field;
        uniform vec2 axis;
        uniform float radius;
        uniform float lod;
        out float blurred;
        void main() {
            float sigma = radius * 0.5;
            float falloff = -0.5 / (sigma * sigma);
            float total = textureLod(field, uv, lod).r;
            float weights = 1.0;
            for (int tap = 1; float(tap) <= radius; tap += 2) {
                float inner = exp(falloff * float(tap * tap));
                float outer = exp(falloff * float((tap + 1) * (tap + 1)));
                float weight = inner + outer;
                vec2 reach = axis * ((float(tap) * inner + float(tap + 1) * outer) / weight);
                total += weight * (textureLod(field, uv + reach, lod).r + textureLod(field, uv - reach, lod).r);
                weights += 2.0 * weight;
            }
            blurred = total / weights;
        }
    )";

    const char* BLEND_FRAGMENT_SHADER = R"(
        #version 330 core
        in vec2 uv;
        uniform sampler2D previous;
        uniform sampler2D current;
        uniform float rate;
        out float blended;
        void main() {
            blended = mix(texture(previous, uv).r, texture(current, uv).r, rate);
        }
    )";

    const char* OUTLINE_FRAGMENT_SHADER = R"(
        #version 330 core
        in vec2 uv;
        uniform sampler2D field;
        uniform sampler2D local;
        uniform vec4 localRect;
        uniform vec3 tint;
        uniform float edgeAlpha;
        uniform float threshold;
        uniform vec4 view;
        uniform bool tiled;
        out vec4 fragColor;
        void main() {
            vec2 at = view.xy + uv * view.zw;
            bool inside = tiled || all(greaterThanEqual(at, vec2(0.0))) && all(lessThanEqual(at, vec2(1.0)));
            float value = inside ? texture(field, at).r : 0.0;
            vec2 near = fract(at - localRect.xy) / max(localRect.zw, vec2(1e-6));
            if (inside && localRect.z > 0.0 && all(lessThan(near, vec2(1.0)))) value = texture(local, near).r;
            float pixels = (value - threshold) / max(fwidth(value), 1e-5);
            fragColor = vec4(tint, clamp(1.5 - abs(pixels), 0.0, 1.0) * edgeAlpha);
        }
    )";

    GLuint createFieldTexture(int width, int height, GLint format, bool mipmapped, GLint edge) {
        GLuint texture;
        glGenTextures(1, &texture);
        glBindTexture(GL_TEXTURE_2D, texture);
        glTexImage2D(GL_TEXTURE_2D, 0, format, width, height, 0, GL_RED, GL_FLOAT, nullptr);
        if (mipmapped) glGenerateMipmap(GL_TEXTURE_2D);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, mipmapped ? GL_LINEAR_MIPMAP_NEAREST : GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, edge);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, edge);
        glBindTexture(GL_TEXTURE_2D, 0);
        return texture;
    }
}

CollisionField::CollisionField(bool wrap)
    : wrap(wrap), focused(false), focusX(0.0f), focusY(0.0f), levels{ 0, 0 }, history{ 0, 0 }, historyValid(false), windowWidth(0), windowHeight(0) {
    solidityProgram = ShaderManager::createShaderProgram(VERTEX_SHADER, SOLIDITY_FRAGMENT_SHADER);
    blurProgram = ShaderManager::createShaderProgram(VERTEX_SHADER, BLUR_FRAGMENT_SHADER);
    blendProgram = ShaderManager::createShaderProgram(VERTEX_SHADER, BLEND_FRAGMENT_SHADER);
    outlineProgram = ShaderManager::createShaderProgram(VERTEX_SHADER, OUTLINE_FRAGMENT_SHADER);

    glUseProgram(solidityProgram);
    glUniform1f(glGetUniformLocation(solidityProgram, "flip"), 1.0f);
    glUniform1i(glGetUniformLocation(solidityProgram, "canvas"), 0);
    glUniform1i(glGetUniformLocation(solidityProgram, "surround"), 1);
    glUniform1f(glGetUniformLocation(solidityProgram, "surroundLod"), static_cast<float>(Config::COLLISION_SURROUND_LOD));
    glUniform1f(glGetUniformLocation(solidityProgram, "peakPower"), Config::COLLISION_PEAK_POWER);
    floorLocation = glGetUniformLocation(solidityProgram, "floorLevel");
    fractionLocation = glGetUniformLocation(solidityProgram, "fraction");
    measureLocation = glGetUniformLocation(solidityProgram, "measure");
    regionLocation = glGetUniformLocation(solidityProgram, "region");

    glUseProgram(blurProgram);
    glUniform1f(glGetUniformLocation(blurProgram, "flip"), 1.0f);
    glUniform1i(glGetUniformLocation(blurProgram, "field"), 0);
    axisLocation = glGetUniformLocation(blurProgram, "axis");
    radiusLocation = glGetUniformLocation(blurProgram, "radius");
    lodLocation = glGetUniformLocation(blurProgram, "lod");

    glUseProgram(blendProgram);
    glUniform1f(glGetUniformLocation(blendProgram, "flip"), 1.0f);
    glUniform1i(glGetUniformLocation(blendProgram, "previous"), 0);
    glUniform1i(glGetUniformLocation(blendProgram, "current"), 1);
    rateLocation = glGetUniformLocation(blendProgram, "rate");

    const SDL_Color tint = Config::COLLISION_OVERLAY_COLOR;
    glUseProgram(outlineProgram);
    glUniform1f(glGetUniformLocation(outlineProgram, "flip"), -1.0f);
    glUniform1i(glGetUniformLocation(outlineProgram, "field"), 0);
    glUniform1i(glGetUniformLocation(outlineProgram, "local"), 1);
    glUniform3f(glGetUniformLocation(outlineProgram, "tint"), tint.r / 255.0f, tint.g / 255.0f, tint.b / 255.0f);
    glUniform1f(glGetUniformLocation(outlineProgram, "edgeAlpha"), Config::COLLISION_OVERLAY_EDGE_ALPHA / 255.0f);
    thresholdLocation = glGetUniformLocation(outlineProgram, "threshold");
    viewLocation = glGetUniformLocation(outlineProgram, "view");
    tiledLocation = glGetUniformLocation(outlineProgram, "tiled");
    localRectLocation = glGetUniformLocation(outlineProgram, "localRect");
    glUseProgram(0);

    glGenFramebuffers(1, &fbo);
    glGenVertexArrays(1, &vao);
    for (Layer* layer : { &field, &local }) {
        for (Readback& slot : layer->readbacks) glGenBuffers(1, &slot.buffer);
    }
}

CollisionField::~CollisionField() {
    for (Layer* layer : { &field, &local }) {
        for (Readback& slot : layer->readbacks) {
            if (slot.sync) glDeleteSync(slot.sync);
            glDeleteBuffers(1, &slot.buffer);
        }
        glDeleteTextures(2, layer->textures);
    }
    glDeleteTextures(2, levels);
    glDeleteTextures(2, history);
    glDeleteVertexArrays(1, &vao);
    glDeleteFramebuffers(1, &fbo);
    glDeleteProgram(outlineProgram);
    glDeleteProgram(blendProgram);
    glDeleteProgram(blurProgram);
    glDeleteProgram(solidityProgram);
}

void CollisionField::resize(int width, int height) {
    if (width == field.width && height == field.height) return;

    glDeleteTextures(2, field.textures);
    glDeleteTextures(2, levels);
    glDeleteTextures(2, history);
    const GLint edge = wrap ? GL_REPEAT : GL_CLAMP_TO_EDGE;
    field.textures[0] = createFieldTexture(width, height, GL_R8, false, edge);
    field.textures[1] = createFieldTexture(width, height, GL_R8, false, edge);
    levels[0] = createFieldTexture(width, height, GL_R32F, true, edge);
    levels[1] = createFieldTexture(width, height, GL_R32F, true, edge);
    history[0] = createFieldTexture(width, height, GL_R16, false, edge);
    history[1] = createFieldTexture(width, height, GL_R16, false, edge);
    historyValid = false;
    field.width = width;
    field.height = height;
}

void CollisionField::steady(float rate) {
    glUseProgram(blendProgram);

    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, history[1], 0);
    glUniform1f(rateLocation, rate);
    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D, field.textures[0]);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, history[0]);
    glDrawArrays(GL_TRIANGLES, 0, 3);

    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, field.textures[0], 0);
    glUniform1f(rateLocation, 1.0f);
    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D, history[1]);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, history[1]);
    glDrawArrays(GL_TRIANGLES, 0, 3);

    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D, 0);
    glActiveTexture(GL_TEXTURE0);

    std::swap(history[0], history[1]);
}

void CollisionField::blur(GLuint* pair, int fullWidth, int fullHeight, float radius, int lod) {
    if (radius < 1.0f) return;

    const int width = std::max(1, fullWidth >> lod);
    const int height = std::max(1, fullHeight >> lod);

    glViewport(0, 0, width, height);
    glUseProgram(blurProgram);
    glUniform1f(radiusLocation, radius);
    glUniform1f(lodLocation, static_cast<float>(lod));

    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, pair[1], lod);
    glUniform2f(axisLocation, 1.0f / width, 0.0f);
    glBindTexture(GL_TEXTURE_2D, pair[0]);
    glDrawArrays(GL_TRIANGLES, 0, 3);

    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, pair[0], lod);
    glUniform2f(axisLocation, 0.0f, 1.0f / height);
    glBindTexture(GL_TEXTURE_2D, pair[1]);
    glDrawArrays(GL_TRIANGLES, 0, 3);

    glViewport(0, 0, fullWidth, fullHeight);
}

void CollisionField::collect(Layer& layer) {
    Readback* newest = nullptr;
    for (Readback& slot : layer.readbacks) {
        if (!slot.sync) continue;

        const GLenum state = glClientWaitSync(slot.sync, 0, 0);
        if (state == GL_TIMEOUT_EXPIRED) continue;

        glDeleteSync(slot.sync);
        slot.sync = nullptr;
        if (state == GL_WAIT_FAILED) continue;
        if (!newest || slot.order > newest->order) newest = &slot;
    }
    if (!newest || newest->order < layer.received) return;

    const size_t size = static_cast<size_t>(newest->width) * newest->height;
    glBindBuffer(GL_PIXEL_PACK_BUFFER, newest->buffer);
    if (const void* mapped = glMapBufferRange(GL_PIXEL_PACK_BUFFER, 0, size, GL_MAP_READ_BIT)) {
        const unsigned char* bytes = static_cast<const unsigned char*>(mapped);
        layer.data.assign(bytes, bytes + size);
        layer.dataWidth = newest->width;
        layer.dataHeight = newest->height;
        layer.dataLeft = newest->left;
        layer.dataTop = newest->top;
        layer.received = newest->order;
        glUnmapBuffer(GL_PIXEL_PACK_BUFFER);
    }
    glBindBuffer(GL_PIXEL_PACK_BUFFER, 0);
}

void CollisionField::request(Layer& layer) {
    for (Readback& slot : layer.readbacks) {
        if (slot.sync) continue;

        glBindBuffer(GL_PIXEL_PACK_BUFFER, slot.buffer);
        if (slot.width != layer.width || slot.height != layer.height) {
            glBufferData(GL_PIXEL_PACK_BUFFER, static_cast<GLsizeiptr>(layer.width) * layer.height, nullptr, GL_STREAM_READ);
            slot.width = layer.width;
            slot.height = layer.height;
        }
        glPixelStorei(GL_PACK_ALIGNMENT, 1);
        glReadPixels(0, 0, layer.width, layer.height, GL_RED, GL_UNSIGNED_BYTE, nullptr);
        glPixelStorei(GL_PACK_ALIGNMENT, 4);
        glBindBuffer(GL_PIXEL_PACK_BUFFER, 0);

        slot.sync = glFenceSync(GL_SYNC_GPU_COMMANDS_COMPLETE, 0);
        slot.left = layer.left;
        slot.top = layer.top;
        slot.order = ++layer.issued;
        return;
    }
}

void CollisionField::focus(float x, float y) {
    focused = true;
    focusX = x;
    focusY = y;
}

void CollisionField::solidify(const Layer& layer, GLuint canvas, float left, float top, float spanX, float spanY) {
    glViewport(0, 0, layer.width, layer.height);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, layer.textures[0], 0);
    glUseProgram(solidityProgram);
    glUniform1i(measureLocation, 0);
    glUniform1f(floorLocation, floorLevel);
    glUniform1f(fractionLocation, fraction);
    glUniform4f(regionLocation, left / windowWidth, top / windowHeight, spanX / windowWidth, spanY / windowHeight);
    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D, levels[0]);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, canvas);
    glDrawArrays(GL_TRIANGLES, 0, 3);

    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D, 0);
    glActiveTexture(GL_TEXTURE0);
}

void CollisionField::update(GLuint canvas, int newWindowWidth, int newWindowHeight, float deltaTime) {
    windowWidth = newWindowWidth;
    windowHeight = newWindowHeight;
    resize(std::max(1, windowWidth / Config::COLLISION_DOWNSCALE), std::max(1, windowHeight / Config::COLLISION_DOWNSCALE));
    collect(field);
    if (focused) collect(local);

    glDisable(GL_BLEND);
    glBindFramebuffer(GL_FRAMEBUFFER, fbo);
    glViewport(0, 0, field.width, field.height);
    glBindVertexArray(vao);
    glActiveTexture(GL_TEXTURE0);

    const float scale = static_cast<float>(field.width) / std::max(windowWidth, 1);
    const int lod = Config::COLLISION_SURROUND_LOD;

    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, levels[0], 0);
    glUseProgram(solidityProgram);
    glUniform1i(measureLocation, 1);
    glUniform4f(regionLocation, 0.0f, 0.0f, 1.0f, 1.0f);
    glBindTexture(GL_TEXTURE_2D, canvas);
    glDrawArrays(GL_TRIANGLES, 0, 3);

    glBindTexture(GL_TEXTURE_2D, levels[0]);
    glGenerateMipmap(GL_TEXTURE_2D);
    blur(levels, field.width, field.height, neighborhood * scale / (1 << lod), lod);

    if (focused) {
        const float size = static_cast<float>(Config::COLLISION_LOCAL_SIZE);
        if (local.width == 0) {
            local.width = Config::COLLISION_LOCAL_SIZE;
            local.height = local.width;
            for (GLuint& texture : local.textures) texture = createFieldTexture(local.width, local.height, GL_R8, false, GL_CLAMP_TO_EDGE);
        }
        local.left = std::floor(focusX - size * 0.5f);
        local.top = std::floor(focusY - size * 0.5f);
        solidify(local, canvas, local.left, local.top, size, size);
        blur(local.textures, local.width, local.height, smoothness, 0);
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, local.textures[0], 0);
        request(local);
    }

    solidify(field, canvas, 0.0f, 0.0f, static_cast<float>(windowWidth), static_cast<float>(windowHeight));

    blur(field.textures, field.width, field.height, smoothness * scale, 0);

    if (timeSmoothing > 0.0f) {
        steady(historyValid ? 1.0f - std::exp(-deltaTime * 1000.0f / timeSmoothing) : 1.0f);
        historyValid = true;
    } else {
        historyValid = false;
    }

    request(field);

    glBindTexture(GL_TEXTURE_2D, 0);
    glBindVertexArray(0);
    glUseProgram(0);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glEnable(GL_BLEND);
}

void CollisionField::renderOutline(float originU, float originV, float spanU, float spanV) {
    if (!visible || field.width == 0) return;

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glUseProgram(outlineProgram);
    glUniform1f(thresholdLocation, threshold);
    glUniform4f(viewLocation, originU, originV, spanU, spanV);
    glUniform1i(tiledLocation, wrap && spanU < 1.0f && spanV < 1.0f);
    glUniform4f(localRectLocation, local.left / windowWidth, local.top / windowHeight, static_cast<float>(Config::COLLISION_LOCAL_SIZE) / windowWidth, static_cast<float>(Config::COLLISION_LOCAL_SIZE) / windowHeight);
    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D, local.textures[0]);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, field.textures[0]);
    glBindVertexArray(vao);
    glDrawArrays(GL_TRIANGLES, 0, 3);
    glBindVertexArray(0);
    glBindTexture(GL_TEXTURE_2D, 0);
    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D, 0);
    glActiveTexture(GL_TEXTURE0);
    glUseProgram(0);
}

bool CollisionField::sampleLocal(float x, float y, float& value) const {
    if (local.data.empty()) return false;
    if (!wrap && (x < 0.0f || y < 0.0f || x > windowWidth || y > windowHeight)) return false;
    const float size = static_cast<float>(Config::COLLISION_LOCAL_SIZE);
    float u = x - local.dataLeft;
    float v = y - local.dataTop;
    if (wrap) {
        u -= std::floor(u / windowWidth) * windowWidth;
        v -= std::floor(v / windowHeight) * windowHeight;
    }
    if (u < 0.5f || v < 0.5f || u > size - 0.5f || v > size - 0.5f) return false;
    value = sampleGrid(local.data.data(), local.dataWidth, local.dataHeight, u / size, v / size);
    return true;
}

float CollisionField::sample(float x, float y) const {
    if (windowWidth <= 0 || windowHeight <= 0) return 0.0f;
    float value = 0.0f;
    if (sampleLocal(x, y, value)) return value;
    return sampleGrid(field.data.data(), field.dataWidth, field.dataHeight, x / windowWidth, y / windowHeight, wrap);
}

float CollisionField::depth(float x, float y) const {
    return sample(x, y) - threshold;
}

bool CollisionField::solid(float x, float y) const {
    return depth(x, y) > 0.0f;
}