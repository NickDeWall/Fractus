#pragma once
#include <GL/glew.h>
#include <glm/glm.hpp>
#include <vector>
#include <unordered_map>
#include <map>
#include <deque>
#include "scene/screen.h"
#include "core/config.h"
#include "core/camera.h"

class FractalManager {
public:
    FractalManager(int width, int height, float renderScale = Config::RENDER_SCALE);
    ~FractalManager();

    GLuint processFrame(const std::vector<Screen>& screens, int frameCounter, double time);
    void renderCurrentFrame(const std::vector<Screen>& screens, const Camera& camera, int windowWidth, int windowHeight);
    int getRenderWidth() const { return renderWidth; }
    int getRenderHeight() const { return renderHeight; }
    void renderOutline(const Screen& screen, bool scaling, const glm::mat4& windowProjection);
    GLuint loadPreviousFrame(int frameNum);
    void saveFrame(GLuint texture, int frameNum);
    void resize(int newWidth, int newHeight);
    

private:
    GLuint createTexture(int w, int h);

    struct Snapshot {
        GLuint texture;
        long long tick;
        bool used;
    };

    struct Frame {
        GLuint texture = 0;
        int width = 0;
        int height = 0;
        double time = 0.0;
    };

    struct DelayState {
        std::deque<Frame> history;
        Frame held;
        long long captureTick = -1;
        long long refreshTick = -1;
        bool used = false;
    };

    void updateSnapshots(const std::vector<Screen>& screens, double time);
    void updateDelayed(const Screen& screen, double time);
    void historySize(const Screen& screen, int& outW, int& outH) const;
    void storeFrame(Frame& destination, GLuint source, int sourceW, int sourceH, int w, int h);
    struct OutlineCache {
        std::vector<float> radii;
        std::vector<float> vertices;
        std::vector<int> strips;
        int shape = -2;
        float params[DisplayModes::MAX_PARAMS] = {};
        float width = 0.0f;
        float height = 0.0f;
    };

    void uploadStack(const Screen& screen);
    struct Detail {
        GLuint texture = 0;
        int size = 0;
        glm::vec4 rect{ 0.0f };
        glm::vec2 extent{ 0.0f };
        float density = 0.0f;
        bool fresh = false;
    };

    void drawScreens(const std::vector<Screen>& screens, const glm::mat4& sceneProjection, float magnify = 1.0f, const std::vector<int>* detailOf = nullptr);
    glm::mat4 screenModel(const Screen& screen) const;
    bool detailable(const Screen& screen) const;
    std::vector<int> renderDetails(const std::vector<Screen>& screens, const Camera& camera, int windowWidth, int windowHeight);
    const OutlineCache& outlineGeometry(const Screen& screen);
    void copyFrame(GLuint source, int sourceW, int sourceH, GLuint destination, int destinationW, int destinationH);
    void deleteDelayState(DelayState& state);
    void clearSnapshots();
    GLuint screenTexture(const Screen& screen) const;

    int width, height;
    int renderWidth, renderHeight;
    float renderScale;
    void computeRenderSize(int w, int h, int& outW, int& outH) const;
    GLuint compositeShaderProgram;
    GLuint screenShaderProgram;

    // Simplified texture management - ping-pong between two textures
    GLuint currentTexture;
    GLuint previousTexture;
    GLuint viewTexture;
    int viewWidth, viewHeight;
    
    // OpenGL objects
    GLuint fbo;
    GLuint snapshotFbo;
    std::map<float, Snapshot> snapshots;
    std::vector<GLuint> spareTextures;
    std::unordered_map<int, DelayState> delayed;
    GLuint vao, vbo;
    GLuint outlineVao, outlineVbo;
    std::unordered_map<int, OutlineCache> outlines;
    std::vector<Detail> details;
};