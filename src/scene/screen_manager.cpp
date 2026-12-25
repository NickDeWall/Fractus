#include "scene/screen_manager.h"
#include <cmath>
#include <algorithm>
 
#define _USE_MATH_DEFINES
#include <cmath>
#include <math.h>
#include "core/config.h"
 
ScreenManager::ScreenManager(int width, int height)
    : primaryId(-1), nextId(0), boxActive(false), draggingScreens(false), dragMoved(false),
      pressedId(-1), groupPivot(false), width(width), height(height) {
    pressPos = { 0, 0 };
    boxStart = { 0, 0 };
    boxEnd = { 0, 0 };
    lastMousePos = { 0, 0 };
}
 
Screen& ScreenManager::createScreen(SDL_FPoint pos) {
    int initialWidth = static_cast<int>(width * Config::INITIAL_SCREEN_SIZE_RATIO);
    int initialHeight = static_cast<int>(height * Config::INITIAL_SCREEN_SIZE_RATIO);
 
    return screens.emplace_back(nextId++, pos.x, pos.y, initialWidth, initialHeight, 0,
        Config::DEFAULT_SCREEN_COLOR);
}
 
void ScreenManager::selectOnly(int id) {
    selectedIds.clear();
    selectedIds.insert(id);
    primaryId = id;
}
 
void ScreenManager::refreshPrimary() {
    if (selectedIds.count(primaryId) > 0) return;
    primaryId = selectedIds.empty() ? -1 : *selectedIds.begin();
}
 
SDL_FPoint ScreenManager::selectionCenter() const {
    float sumX = 0.0f;
    float sumY = 0.0f;
    int count = 0;
 
    for (const auto& screen : screens) {
        if (!isSelected(screen)) continue;
        sumX += screen.getX();
        sumY += screen.getY();
        ++count;
    }
 
    if (count == 0) return { 0.0f, 0.0f };
    return { sumX / count, sumY / count };
}
 
bool ScreenManager::screenOverlapsBox(const Screen& screen, SDL_FPoint corner, SDL_FPoint opposite) {
    const float boxHalfWidth = (opposite.x - corner.x) * 0.5f;
    const float boxHalfHeight = (opposite.y - corner.y) * 0.5f;
    const float deltaX = screen.getX() - (corner.x + boxHalfWidth);
    const float deltaY = screen.getY() - (corner.y + boxHalfHeight);
 
    const float halfWidth = screen.getWidth() * 0.5f;
    const float halfHeight = screen.getHeight() * 0.5f;
    const float radians = screen.getRotation() * static_cast<float>(Config::PI) / 180.0f;
    const float cosine = std::cos(radians);
    const float sine = std::sin(radians);
 
    const SDL_FPoint axes[4] = {
        { 1.0f, 0.0f },
        { 0.0f, 1.0f },
        { cosine, sine },
        { -sine, cosine }
    };
 
    for (const SDL_FPoint& axis : axes) {
        const float boxReach = boxHalfWidth * std::abs(axis.x) + boxHalfHeight * std::abs(axis.y);
        const float screenReach = halfWidth * std::abs(axis.x * cosine + axis.y * sine) +
            halfHeight * std::abs(axis.x * -sine + axis.y * cosine);
        if (std::abs(deltaX * axis.x + deltaY * axis.y) > boxReach + screenReach) return false;
    }
 
    return true;
}
 
void ScreenManager::applyBox() {
    selectedIds = boxBase;
 
    const SDL_FPoint corner = { std::min(boxStart.x, boxEnd.x), std::min(boxStart.y, boxEnd.y) };
    const SDL_FPoint opposite = { std::max(boxStart.x, boxEnd.x), std::max(boxStart.y, boxEnd.y) };
 
    if (opposite.x - corner.x >= Config::BOX_SELECT_MIN_SIZE ||
        opposite.y - corner.y >= Config::BOX_SELECT_MIN_SIZE) {
        for (const auto& screen : screens) {
            if (!screenOverlapsBox(screen, corner, opposite)) continue;
            selectedIds.insert(screen.getId());
            if (selectedIds.count(primaryId) == 0) primaryId = screen.getId();
        }
    }
 
    refreshPrimary();
}
 
void ScreenManager::handleSelection(SDL_FPoint mousePos, bool additive) {
    lastMousePos = mousePos;
    pressPos = mousePos;
    boxActive = false;
    draggingScreens = false;
    dragMoved = false;
    pressedId = -1;
 
    Screen* hit = findScreenAtPosition(mousePos.x, mousePos.y);
    if (hit == nullptr) {
        if (!additive) {
            clearSelection();
            return;
        }
        boxActive = true;
        boxBase = selectedIds;
        boxStart = mousePos;
        boxEnd = mousePos;
        return;
    }
 
    const int id = hit->getId();
    pressedId = id;
 
    if (additive) {
        if (selectedIds.count(id) > 0) {
            selectedIds.erase(id);
            refreshPrimary();
            return;
        }
        selectedIds.insert(id);
        primaryId = id;
    } else if (selectedIds.count(id) == 0) {
        selectOnly(id);
    } else {
        primaryId = id;
    }
 
    draggingScreens = true;
}
 
void ScreenManager::handleDeleteClick(SDL_FPoint mousePos) {
    Screen* hit = findScreenAtPosition(mousePos.x, mousePos.y);
    if (hit == nullptr) {
        clearSelection();
        return;
    }
 
    if (selectedIds.count(hit->getId()) == 0) selectOnly(hit->getId());
    deleteSelected();
}
 
void ScreenManager::updatePointer(SDL_FPoint mousePos, bool enabled) {
    const float dx = mousePos.x - lastMousePos.x;
    const float dy = mousePos.y - lastMousePos.y;
    lastMousePos = mousePos;
 
    if (std::abs(mousePos.x - pressPos.x) > Config::CLICK_SLOP ||
        std::abs(mousePos.y - pressPos.y) > Config::CLICK_SLOP) {
        dragMoved = true;
    }
 
    if (boxActive) {
        boxEnd = mousePos;
        applyBox();
        return;
    }
 
    if (!enabled || !draggingScreens) return;
    if (!(SDL_GetMouseState(nullptr, nullptr) & SDL_BUTTON_LMASK)) return;
 
    for (Screen* screen : getSelectedScreens()) {
        screen->moveTo(screen->getTargetX() + dx, screen->getTargetY() + dy);
    }
}
 
void ScreenManager::endSelection(SDL_FPoint mousePos, bool additive) {
    const bool collapse = draggingScreens && !additive && !dragMoved &&
        pressedId >= 0 && selectedIds.size() > 1;
 
    draggingScreens = false;
 
    if (boxActive) {
        boxActive = false;
        boxEnd = mousePos;
        applyBox();
        boxBase.clear();
        return;
    }
 
    if (collapse) selectOnly(pressedId);
}
 
void ScreenManager::clearSelection() {
    selectedIds.clear();
    primaryId = -1;
}
 
void ScreenManager::deleteSelected() {
    screens.erase(std::remove_if(screens.begin(), screens.end(),
        [this](const Screen& s) { return isSelected(s); }), screens.end());
    clearSelection();
}
 
bool ScreenManager::isSelected(const Screen& screen) const {
    return selectedIds.count(screen.getId()) > 0;
}
 
std::vector<Screen*> ScreenManager::getSelectedScreens() {
    std::vector<Screen*> selected;
    Screen* primary = nullptr;
 
    for (auto& screen : screens) {
        if (!isSelected(screen)) continue;
        if (screen.getId() == primaryId) primary = &screen;
        else selected.push_back(&screen);
    }
 
    if (primary != nullptr) selected.insert(selected.begin(), primary);
    return selected;
}
 
Screen* ScreenManager::findScreenAtPosition(float x, float y) const {
    std::vector<Screen*> candidates;
 
    for (auto it = screens.rbegin(); it != screens.rend(); ++it) {
        const Screen& screen = *it;
 
        if (pointInScreen(x, y, screen)) {
            candidates.push_back(const_cast<Screen*>(&screen));
        }
    }
 
    return selectSmallestFromCandidates(candidates);
}
 
Screen* ScreenManager::selectSmallestFromCandidates(const std::vector<Screen*>& candidates) const {
    if (candidates.empty()) {
        return nullptr;
    }
 
    return *std::min_element(candidates.begin(), candidates.end(),
        [this](Screen* a, Screen* b) {
            float areaA = a->getWidth() * a->getHeight();
            float areaB = b->getWidth() * b->getHeight();
 
            if (areaA != areaB) {
                return areaA < areaB;
            }
 
            auto distA = std::distance(screens.begin(),
                std::find_if(screens.begin(), screens.end(),
                    [a](const Screen& s) { return &s == a; }));
            auto distB = std::distance(screens.begin(),
                std::find_if(screens.begin(), screens.end(),
                    [b](const Screen& s) { return &s == b; }));
            return distB < distA;
        });
}
 
void ScreenManager::handleScaling(int scrollY) {
    if (!scrollY) return;
 
    const float scaleFactor = (scrollY > 0) ? Config::SCALE_FACTOR_UP : Config::SCALE_FACTOR_DOWN;
    const bool pivot = usesGroupPivot();
    const SDL_FPoint center = pivot ? selectionCenter() : SDL_FPoint{ 0.0f, 0.0f };
 
    for (Screen* screen : getSelectedScreens()) {
        const SDL_FPoint size = clampSize(screen->getTargetWidth() * scaleFactor,
            screen->getTargetHeight() * scaleFactor);
        screen->startScale(size.x, size.y);
        if (pivot) screen->scaleAbout(center.x, center.y, scaleFactor);
    }
}
 
SDL_FPoint ScreenManager::clampSizeFree(float screenWidth, float screenHeight) const {
    const float minSize = 10.0f;
    return {
        std::clamp(screenWidth, minSize, width * Config::MAX_SCREEN_RATIO),
        std::clamp(screenHeight, minSize, height * Config::MAX_SCREEN_RATIO)
    };
}
 
void ScreenManager::beginStretch(SDL_FPoint mousePos) {
    stretchStart = mousePos;
    stretchBaseline.clear();
    for (Screen* screen : getSelectedScreens()) {
        stretchBaseline[screen->getId()] = { screen->getTargetWidth(), screen->getTargetHeight() };
    }
}
 
void ScreenManager::updateStretch(SDL_FPoint mousePos) {
    const std::vector<Screen*> selected = getSelectedScreens();
    if (selected.empty()) return;
 
    const auto primary = stretchBaseline.find(selected.front()->getId());
    if (primary == stretchBaseline.end()) return;
 
    const float minSize = 10.0f;
    const float widthRatio = std::max(minSize, primary->second.x + mousePos.x - stretchStart.x) / primary->second.x;
    const float heightRatio = std::max(minSize, primary->second.y + stretchStart.y - mousePos.y) / primary->second.y;
 
    for (Screen* screen : selected) {
        const auto base = stretchBaseline.find(screen->getId());
        if (base == stretchBaseline.end()) continue;
 
        const SDL_FPoint size = clampSizeFree(base->second.x * widthRatio, base->second.y * heightRatio);
        screen->setWidth(size.x);
        screen->setHeight(size.y);
    }
}
 
void ScreenManager::endStretch() {
    stretchBaseline.clear();
}
 
SDL_FPoint ScreenManager::clampSize(float screenWidth, float screenHeight) const {
    const float minSize = 10.0f;
    const float maxWidth = width * Config::MAX_SCREEN_RATIO;
    const float maxHeight = height * Config::MAX_SCREEN_RATIO;
 
    float scale = std::min({ 1.0f, maxWidth / screenWidth, maxHeight / screenHeight });
    scale = std::max({ scale, minSize / screenWidth, minSize / screenHeight });
 
    return { screenWidth * scale, screenHeight * scale };
}
 
float ScreenManager::getParam(const Screen& screen, int entry, int param) const {
    if (entry >= 0) return screen.getStack()[entry].params[param];
 
    switch (static_cast<ScreenParam>(param)) {
    case ScreenParam::X: return screen.getTargetX() * 100.0f / width;
    case ScreenParam::Y: return screen.getTargetY() * 100.0f / height;
    case ScreenParam::Size:
    case ScreenParam::Width: return screen.getTargetWidth() * 100.0f / width;
    case ScreenParam::Height: return screen.getTargetHeight() * 100.0f / height;
    case ScreenParam::Rotation: return screen.getRotation();
    case ScreenParam::Hue: return screen.getHue();
    case ScreenParam::Saturation: return screen.getSaturation();
    case ScreenParam::Value: return screen.getValue();
    case ScreenParam::Alpha: return screen.getAlpha();
    default: return 0.0f;
    }
}
 
void ScreenManager::setParam(Screen& screen, int entry, int param, double value) const {
    const float amount = static_cast<float>(value);
    if (entry >= 0) {
        screen.setEntryParam(entry, param, amount);
        return;
    }
 
    switch (static_cast<ScreenParam>(param)) {
    case ScreenParam::X: screen.setX(amount * width / 100.0f); break;
    case ScreenParam::Y: screen.setY(amount * height / 100.0f); break;
    case ScreenParam::Size: {
        const float wanted = amount * width / 100.0f;
        const SDL_FPoint size = clampSize(wanted, screen.getTargetHeight() * wanted / screen.getTargetWidth());
        screen.setWidth(size.x);
        screen.setHeight(size.y);
        break;
    }
    case ScreenParam::Width: screen.setWidth(clampSizeFree(amount * width / 100.0f, 0.0f).x); break;
    case ScreenParam::Height: screen.setHeight(clampSizeFree(0.0f, amount * height / 100.0f).y); break;
    case ScreenParam::Rotation: screen.setRotation(static_cast<float>(std::fmod(value, 360.0))); break;
    case ScreenParam::Hue: screen.setHue(amount); break;
    case ScreenParam::Saturation: screen.setSaturation(amount); break;
    case ScreenParam::Value: screen.setValue(amount); break;
    case ScreenParam::Alpha: screen.setAlpha(amount); break;
    default: break;
    }
}
 
bool ScreenManager::advanceAutomations(Screen& screen, float dt) const {
    bool jumped = false;
    for (int entry = -1; entry < static_cast<int>(screen.getStack().size()); ++entry) {
        const int count = entry < 0 ? static_cast<int>(ScreenParam::Count) : DisplayModes::MAX_PARAMS;
        for (int param = 0; param < count; ++param) {
            Automation& automation = screen.automation(entry, param);
            if (!automation.playing) continue;
            jumped |= automation.advance(dt);
            setParam(screen, entry, param, automation.value());
        }
    }
    return jumped;
}
 
void ScreenManager::update(float dt, int rotateInput) {
    const bool pivot = usesGroupPivot();
    const SDL_FPoint center = pivot ? selectionCenter() : SDL_FPoint{ 0.0f, 0.0f };
 
    for (auto& screen : screens) {
        const bool selected = isSelected(screen);
        const float target = selected ? rotateInput * Config::ROTATION_SPEED : 0.0f;
        screen.update(dt, target);
 
        if (pivot && selected) {
            const float degrees = screen.getAngularVelocity() * dt;
            if (degrees != 0.0f) screen.orbit(center.x, center.y, degrees);
        }
        const bool jumped = advanceAutomations(screen, dt);
        screen.trackMotion(dt, jumped);
    }
}
 
SDL_FPoint ScreenManager::surfaceVelocity(float x, float y) const {
    SDL_FPoint fastest = { 0.0f, 0.0f };
 
    for (const Screen& screen : screens) {
        if (!pointInScreen(x, y, screen)) continue;
 
        const SDL_FPoint velocity = screen.velocityAt(x, y);
        if (std::hypot(velocity.x, velocity.y) > std::hypot(fastest.x, fastest.y)) fastest = velocity;
    }
    return fastest;
}
 
ScreenManager::Sweep ScreenManager::findSweep(float x, float y, float dt) const {
    Sweep sweep = { { 0.0f, 0.0f }, -1 };
    float fastest = Config::BALL_FLING_SPEED;
 
    for (size_t i = 0; i < screens.size(); ++i) {
        const SDL_FPoint velocity = screens[i].velocityAt(x, y);
        const float speed = std::hypot(velocity.x, velocity.y);
        if (speed <= fastest) continue;
 
        const float reach = Config::BALL_RADIUS * 2.0f + speed * dt * 2.0f;
        bool near = false;
        for (float back = 0.0f; back <= reach && !near; back += Config::BALL_RADIUS) {
            near = pointInScreen(x - velocity.x / speed * back, y - velocity.y / speed * back, screens[i]);
        }
        if (!near) continue;
 
        fastest = speed;
        sweep = { velocity, static_cast<int>(i) };
    }
    return sweep;
}
 
bool ScreenManager::covers(int screen, float x, float y) const {
    return pointInScreen(x, y, screens[screen]);
}
 
void ScreenManager::resize(int newWidth, int newHeight) {
    if (newWidth <= 0 || newHeight <= 0) return;
    if (width <= 0 || height <= 0) {
        width = newWidth;
        height = newHeight;
        return;
    }
    if (newWidth == width && newHeight == height) return;
 
    const float scaleX = static_cast<float>(newWidth) / static_cast<float>(width);
    const float scaleY = static_cast<float>(newHeight) / static_cast<float>(height);
 
    for (auto& screen : screens) {
        screen.setX(screen.getTargetX() * scaleX);
        screen.setY(screen.getTargetY() * scaleY);
        screen.setWidth(std::max(1.0f, screen.getTargetWidth() * scaleX));
        screen.setHeight(std::max(1.0f, screen.getTargetHeight() * scaleY));
    }
 
    width = newWidth;
    height = newHeight;
}
 
SDL_FPoint ScreenManager::rotatePoint(float cx, float cy, float x, float y, float angle) {
    float angleRad = angle * Config::PI / 180.0f;
    float dx = x - cx;
    float dy = y - cy;
    float cosTheta = std::cos(angleRad);
    float sinTheta = std::sin(angleRad);
 
    float xNew = dx * cosTheta - dy * sinTheta;
    float yNew = dx * sinTheta + dy * cosTheta;
 
    return { cx + xNew, cy + yNew };
}
 
bool ScreenManager::pointInScreen(float px, float py, const Screen& screen) {
    const float angleRad = -screen.getRotation() * Config::PI / 180.0f;
    const float dx = px - screen.getX();
    const float dy = py - screen.getY();
    const float cosTheta = std::cos(angleRad);
    const float sinTheta = std::sin(angleRad);
 
    const float localX = dx * cosTheta - dy * sinTheta;
    const float localY = dx * sinTheta + dy * cosTheta;
    const float halfWidth = std::max(screen.getWidth() * 0.5f, 0.5f);
    const float halfHeight = std::max(screen.getHeight() * 0.5f, 0.5f);
 
    return DisplayModes::contains(screen.getStack(), localX / halfWidth, localY / halfHeight);
}
 
bool ScreenManager::pointInRotatedRect(float px, float py, SDL_FPoint rectCenter, float width, float height, float angle) {
    float angleRad = -angle * Config::PI / 180.0f;
    float dx = px - rectCenter.x;
    float dy = py - rectCenter.y;
    
    float cosTheta = std::cos(angleRad);
    float sinTheta = std::sin(angleRad);
    
    float localX = dx * cosTheta - dy * sinTheta;
    float localY = dx * sinTheta + dy * cosTheta;
    
    return (localX >= -width/2 && localX <= width/2 && 
            localY >= -height/2 && localY <= height/2);
}
 
float ScreenManager::isLeft(SDL_FPoint p0, SDL_FPoint p1, SDL_FPoint point) {
    return (p1.x - p0.x) * (point.y - p0.y) - (point.x - p0.x) * (p1.y - p0.y);
}