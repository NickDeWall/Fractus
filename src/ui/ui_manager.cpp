#include "ui/ui_manager.h"
#include "scene/screen.h"
#include "scene/screen_manager.h"
#include "core/config.h"
#include "render/display_modes.h"
#include "core/camera.h"
#include "render/collision_field.h"
#include "scene/ball.h"
#include <cmath>
#include <string>

#include "imgui.h"
#include "imgui_internal.h"
#include "imgui_impl_sdl2.h"
#include "imgui_impl_opengl3.h"

namespace {
    float wrapDegrees(float degrees) {
        return degrees - 360.0f * std::floor(degrees / 360.0f);
    }

    bool rotationDial(const char* id, float& degrees, float radius) {
        const ImVec2 origin = ImGui::GetCursorScreenPos();
        ImGui::InvisibleButton(id, ImVec2(radius * 2.0f, radius * 2.0f));
        const bool active = ImGui::IsItemActive();
        const bool hovered = ImGui::IsItemHovered();
        const ImVec2 center(origin.x + radius, origin.y + radius);

        bool changed = false;
        if (active) {
            const ImVec2 mouse = ImGui::GetIO().MousePos;
            const float dx = mouse.x - center.x;
            const float dy = mouse.y - center.y;
            if (dx * dx + dy * dy > 4.0f) {
                const float angle = wrapDegrees(std::atan2(dx, -dy) * 180.0f / static_cast<float>(Config::PI));
                if (angle != degrees) {
                    degrees = angle;
                    changed = true;
                }
            }
        }

        ImDrawList* draw = ImGui::GetWindowDrawList();
        const ImU32 background = ImGui::GetColorU32(active ? ImGuiCol_FrameBgActive : hovered ? ImGuiCol_FrameBgHovered : ImGuiCol_FrameBg);
        const ImU32 handle = ImGui::GetColorU32(active ? ImGuiCol_SliderGrabActive : ImGuiCol_SliderGrab);
        const float radians = degrees * static_cast<float>(Config::PI) / 180.0f;
        const ImVec2 tip(center.x + std::sin(radians) * (radius - 5.0f), center.y - std::cos(radians) * (radius - 5.0f));

        draw->AddCircleFilled(center, radius, background);
        draw->AddLine(center, tip, handle, 2.0f);
        draw->AddCircleFilled(tip, 4.0f, handle);
        return changed;
    }

    const ModeParam SCREEN_PARAMS[] = {
        { "X %.1f%%", ParamKind::Float, 0.0f, 100.0f, 0.0f, false },
        { "Y %.1f%%", ParamKind::Float, 0.0f, 100.0f, 0.0f, false },
        { "Size %.1f%%", ParamKind::Float, 1.0f, Config::MAX_SCREEN_RATIO * 100.0f, 0.0f, false },
        { "Width %.1f%%", ParamKind::Float, 1.0f, Config::MAX_SCREEN_RATIO * 100.0f, 0.0f, false },
        { "Height %.1f%%", ParamKind::Float, 1.0f, Config::MAX_SCREEN_RATIO * 100.0f, 0.0f, false },
        { "%.3f\xC2\xB0", ParamKind::Float, 0.0f, 0.0f, 0.0f, false },
        { "Hue %.3f", ParamKind::Float, 0.0f, 1.0f, 0.0f, false },
        { "Saturation %.3f", ParamKind::Float, 0.0f, 1.0f, 0.0f, false },
        { "Value %.3f", ParamKind::Float, 0.0f, 1.0f, 0.0f, false },
        { "Alpha %.3f", ParamKind::Float, 0.0f, 1.0f, 0.0f, false }
    };

    bool paramSlider(const char* id, const ModeParam& slot, bool clamped, float& value) {
        if (slot.kind == ParamKind::Integer) {
            int whole = static_cast<int>(value);
            const bool changed = ImGui::SliderInt(id, &whole, static_cast<int>(slot.minimum), static_cast<int>(slot.maximum),
                slot.label, ImGuiSliderFlags_AlwaysClamp);
            value = static_cast<float>(whole);
            return changed;
        }

        const bool editing = ImGui::GetIO().KeyCtrl || ImGui::TempInputIsActive(ImGui::GetID(id));
        const char* format = editing ? Config::PRECISE_FORMAT : slot.label;
        const ImGuiSliderFlags flags = ImGuiSliderFlags_NoRoundToFormat |
            (slot.logarithmic ? ImGuiSliderFlags_Logarithmic : 0) |
            (clamped ? ImGuiSliderFlags_AlwaysClamp : 0);

        float next = value;
        const bool changed = slot.minimum == slot.maximum
            ? ImGui::DragFloat(id, &next, 0.25f, 0.0f, 0.0f, format, ImGuiSliderFlags_NoRoundToFormat)
            : ImGui::SliderFloat(id, &next, slot.minimum, slot.maximum, format, flags);
        if (!changed || !std::isfinite(next)) return false;
        value = next;
        return true;
    }
}

UiManager::UiManager(SDL_Window* window, SDL_GLContext context) {
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGui::GetIO().IniFilename = nullptr;
    ImGui::StyleColorsDark();
    ImGui_ImplSDL2_InitForOpenGL(window, context);
    ImGui_ImplOpenGL3_Init("#version 330");
}

UiManager::~UiManager() {
    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplSDL2_Shutdown();
    ImGui::DestroyContext();
}

void UiManager::processEvent(const SDL_Event& event) {
    ImGui_ImplSDL2_ProcessEvent(&event);
}

bool UiManager::wantsMouse() const {
    return ImGui::GetIO().WantCaptureMouse;
}

bool UiManager::wantsKeyboard() const {
    return ImGui::GetIO().WantCaptureKeyboard;
}

void UiManager::toggleScreenMenu() {
    screenMenuOpen = !screenMenuOpen;
}

void UiManager::closeScreenMenu() {
    screenMenuOpen = false;
}

bool UiManager::isScreenMenuOpen() const {
    return screenMenuOpen;
}

void UiManager::render(ScreenManager& screenManager, CollisionField& collision, const std::vector<Ball>& balls, Camera& camera, SDL_Point canvasSize) {
    const std::vector<Screen*> selected = screenManager.getSelectedScreens();
    if (selected.empty()) {
        screenMenuOpen = false;
    }

    ImGui_ImplOpenGL3_NewFrame();
    ImGui_ImplSDL2_NewFrame();
    ImGui::NewFrame();

    // ponytail: test balls are drawn through ImGui's background list; give them their own renderer once they become real game objects
    const SDL_Color ballColor = Config::BALL_COLOR;
    for (const Ball& ball : balls) {
        const SDL_FPoint center = camera.toWindow({ ball.getX(), ball.getY() });
        ImGui::GetBackgroundDrawList()->AddCircleFilled(ImVec2(center.x, center.y), Config::BALL_RADIUS * camera.scale(),
            IM_COL32(ballColor.r, ballColor.g, ballColor.b, ballColor.a));
    }

    if (!screenMenuOpen) ImGui::ClosePopupsOverWindow(nullptr, false);

    if (screenMenuOpen) {
        drawScreenMenu(screenManager, selected, collision, camera, canvasSize);
    }

    if (screenManager.isBoxSelecting()) {
        const SDL_FPoint start = camera.toWindow(screenManager.getBoxStart());
        const SDL_FPoint end = camera.toWindow(screenManager.getBoxEnd());
        const ImVec2 corner(std::min(start.x, end.x), std::min(start.y, end.y));
        const ImVec2 opposite(std::max(start.x, end.x), std::max(start.y, end.y));

        const SDL_Color tint = Config::BOX_SELECT_COLOR;
        ImDrawList* draw = ImGui::GetBackgroundDrawList();
        draw->AddRectFilled(corner, opposite, IM_COL32(tint.r, tint.g, tint.b, Config::BOX_SELECT_FILL_ALPHA));
        draw->AddRect(corner, opposite, IM_COL32(tint.r, tint.g, tint.b, Config::BOX_SELECT_EDGE_ALPHA));
    }

    ImGui::Render();
    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
}

void UiManager::drawScreenMenu(ScreenManager& screenManager, const std::vector<Screen*>& selected, CollisionField& collision, Camera& camera, SDL_Point canvasSize) {
    const ImGuiViewport* viewport = ImGui::GetMainViewport();
    const float padding = 10.0f;

    ImGui::SetNextWindowPos(ImVec2(viewport->WorkPos.x + viewport->WorkSize.x - padding, viewport->WorkPos.y + viewport->WorkSize.y - padding),
        ImGuiCond_Always, ImVec2(1.0f, 1.0f));
    ImGui::SetNextWindowSize(ImVec2(300.0f, 0.0f));
    ImGui::SetNextWindowSizeConstraints(ImVec2(300.0f, 0.0f), ImVec2(300.0f, viewport->WorkSize.y * 0.8f));

    const ImGuiWindowFlags flags = ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoResize |
        ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoSavedSettings;

    if (ImGui::Begin("Screen", &screenMenuOpen, flags)) {
        Screen* primary = selected.front();
        automateClick = ImGui::GetIO().KeyAlt && ImGui::IsMouseClicked(ImGuiMouseButton_Left);
        ImGui::PushItemFlag(ImGuiItemFlags_Disabled, automateClick);

        if (selected.size() == 1) {
            ImGui::Text("Screen #%d", primary->getId());
        } else {
            ImGui::Text("%d screens selected", static_cast<int>(selected.size()));
        }
        ImGui::Separator();

        drawModeBrowser(selected);
        drawModeStack(screenManager, selected);

        ImGui::Spacing();
        ImGui::SeparatorText("Screen");

        drawPositionSliders(screenManager, selected);
        drawSizeSlider(screenManager, selected);
        ImGui::Spacing();
        drawRotationControl(screenManager, selected);
        ImGui::Spacing();
        drawRateSlider(selected);
        drawDelaySlider(selected);
        ImGui::Spacing();

        drawColorPicker(screenManager, selected);

        ImGui::Spacing();
        ImGui::SeparatorText("Global");
        ImGui::Text("Canvas %d x %d, zoom %.2fx", canvasSize.x, canvasSize.y, camera.zoom);
        ImGui::Checkbox("Sharp zoom", &camera.sharp);
        ImGui::Checkbox("Show hitboxes", &collision.visible);

        const ImGuiSliderFlags hitboxFlags = ImGuiSliderFlags_AlwaysClamp | ImGuiSliderFlags_NoRoundToFormat;
        ImGui::SetNextItemWidth(-FLT_MIN);
        ImGui::SliderFloat("##hitboxFloor", &collision.floorLevel, 0.0f, 1.0f, "Floor %.3f", hitboxFlags);
        ImGui::SetNextItemWidth(-FLT_MIN);
        ImGui::SliderFloat("##hitboxFraction", &collision.fraction, 0.0f, 1.0f, "Peak fraction %.3f", hitboxFlags);
        ImGui::SetNextItemWidth(-FLT_MIN);
        ImGui::SliderFloat("##hitboxNeighborhood", &collision.neighborhood, 0.0f, Config::COLLISION_MAX_NEIGHBORHOOD,
            "Neighborhood %.0f px", hitboxFlags);
        ImGui::SetNextItemWidth(-FLT_MIN);
        ImGui::SliderFloat("##hitboxSmoothness", &collision.smoothness, 0.0f, Config::COLLISION_MAX_SMOOTHNESS,
            "Smoothness %.1f px", hitboxFlags);
        ImGui::SetNextItemWidth(-FLT_MIN);
        ImGui::SliderFloat("##hitboxThreshold", &collision.threshold, 0.05f, 0.95f, "Threshold %.2f", hitboxFlags);
        ImGui::SetNextItemWidth(-FLT_MIN);
        ImGui::SliderFloat("##hitboxTime", &collision.timeSmoothing, 0.0f, Config::COLLISION_MAX_TIME_SMOOTHING,
            "Time smoothing %.0f ms", hitboxFlags);
        ImGui::PopItemFlag();
    }
    ImGui::End();
}

bool UiManager::beginAutomatable(const std::vector<Screen*>& selected, int entry, int param) {
    const bool playing = selected.front()->automation(entry, param).playing;
    ImGui::PushID(entry);
    ImGui::PushID(param);
    if (playing) {
        const SDL_Color tint = Config::AUTOMATION_COLOR;
        ImGui::PushItemFlag(ImGuiItemFlags_Disabled, true);
        ImGui::PushStyleColor(ImGuiCol_FrameBg, IM_COL32(tint.r, tint.g, tint.b, tint.a));
    }
    return playing;
}

void UiManager::endAutomatable(ScreenManager& screenManager, const std::vector<Screen*>& selected, int entry, int param, bool playing) {
    if (playing) {
        ImGui::PopStyleColor();
        ImGui::PopItemFlag();
    }

    if (openAutomation()) {
        resetAutomation(screenManager, *selected.front(), entry, param);
        ImGui::OpenPopup("##automation");
    }
    if (ImGui::BeginPopup("##automation")) {
        drawAutomation(screenManager, selected, entry, param);
        ImGui::EndPopup();
    }
    ImGui::PopID();
    ImGui::PopID();
}

bool UiManager::openAutomation() const {
    return automateClick && ImGui::IsWindowHovered() &&
        ImGui::IsMouseHoveringRect(ImGui::GetItemRectMin(), ImGui::GetItemRectMax());
}

void UiManager::resetAutomation(ScreenManager& screenManager, Screen& screen, int entry, int param) {
    Automation& automation = screen.automation(entry, param);
    if (automation.edited) return;

    const bool rotation = entry < 0 && param == static_cast<int>(ScreenParam::Rotation);
    automation.start = screenManager.getParam(screen, entry, param);
    automation.end = automation.start + (rotation ? 360.0f : 0.0f);
}

void UiManager::drawAutomation(ScreenManager& screenManager, const std::vector<Screen*>& selected, int entry, int param) {
    Screen* primary = selected.front();
    Automation& automation = primary->automation(entry, param);
    const ScreenParam kind = entry < 0 ? static_cast<ScreenParam>(param) : ScreenParam::Count;
    const ModeParam& slot = entry < 0 ? SCREEN_PARAMS[param] : DisplayModes::get(primary->getStack()[entry].mode).params[param];
    const bool position = kind == ScreenParam::X || kind == ScreenParam::Y;
    const bool clamped = !position && (entry < 0 || !DisplayModes::softLimits(primary->getStack()[entry].mode));
    const ModeParam duration = { "%.2f s", ParamKind::Float, Config::AUTOMATION_MIN_DURATION, Config::AUTOMATION_MAX_DURATION, 0.0f, true };
    const float labelWidth = 70.0f;
    const float fieldWidth = 190.0f;

    const auto label = [&](const char* text) {
        ImGui::AlignTextToFramePadding();
        ImGui::TextUnformatted(text);
        ImGui::SameLine(labelWidth);
        ImGui::SetNextItemWidth(fieldWidth);
    };

    label("Start");
    bool changed = paramSlider("##start", slot, clamped, automation.start);
    label("End");
    changed |= paramSlider("##end", slot, clamped, automation.end);
    label("Duration");
    if (paramSlider("##duration", duration, false, automation.duration)) {
        automation.duration = std::max(automation.duration, Config::AUTOMATION_MIN_DURATION);
        changed = true;
    }

    int mode = static_cast<int>(automation.mode);
    label("Mode");
    if (ImGui::Combo("##mode", &mode, "Back and forth\0Loop\0Once\0Keep going\0")) {
        automation.mode = static_cast<AutomationMode>(mode);
        automation.progress = 0.0;
        changed = true;
    }

    if (ImGui::Button(automation.playing ? "Pause" : "Play", ImVec2(labelWidth + fieldWidth - ImGui::GetStyle().WindowPadding.x, 0.0f))) {
        if (automation.playing) automation.playing = false;
        else automation.play();
        changed = true;
    }

    if (!changed) return;
    automation.edited = true;

    const float primaryValue = screenManager.getParam(*primary, entry, param);
    for (Screen* screen : selected) {
        Automation& own = screen->automation(entry, param);
        const float value = screenManager.getParam(*screen, entry, param);
        own = automation;
        if (position || kind == ScreenParam::Rotation) {
            own.start += value - primaryValue;
            own.end += value - primaryValue;
        } else if (kind == ScreenParam::Size) {
            own.start *= value / primaryValue;
            own.end *= value / primaryValue;
        }

        if (!own.playing) continue;
        if (kind == ScreenParam::Size) {
            screen->automation(-1, static_cast<int>(ScreenParam::Width)).playing = false;
            screen->automation(-1, static_cast<int>(ScreenParam::Height)).playing = false;
        } else if (kind == ScreenParam::Width || kind == ScreenParam::Height) {
            screen->automation(-1, static_cast<int>(ScreenParam::Size)).playing = false;
        }
    }
}

void UiManager::drawPositionSliders(ScreenManager& screenManager, const std::vector<Screen*>& selected) {
    for (ScreenParam axis : { ScreenParam::X, ScreenParam::Y }) {
        const int param = static_cast<int>(axis);
        const float before = screenManager.getParam(*selected.front(), -1, param);
        float value = before;

        const bool playing = beginAutomatable(selected, -1, param);
        ImGui::SetNextItemWidth(-FLT_MIN);
        const bool changed = paramSlider("##position", SCREEN_PARAMS[param], false, value);
        endAutomatable(screenManager, selected, -1, param, playing);

        if (!changed) continue;
        for (Screen* screen : selected) {
            screenManager.setParam(*screen, -1, param, screenManager.getParam(*screen, -1, param) + value - before);
        }
    }
}

void UiManager::drawColorPicker(ScreenManager& screenManager, const std::vector<Screen*>& selected) {
    Screen* primary = selected.front();
    float hsva[4] = { primary->getHue(), primary->getSaturation(), primary->getValue(), primary->getAlpha() };
    const ImGuiColorEditFlags colorFlags = ImGuiColorEditFlags_InputHSV | ImGuiColorEditFlags_AlphaBar |
        ImGuiColorEditFlags_AlphaPreviewHalf | ImGuiColorEditFlags_Float;

    const ImGuiStyle& style = ImGui::GetStyle();
    ImGui::SetNextItemWidth(ImGui::GetWindowWidth() - style.WindowPadding.x * 2.0f - style.ScrollbarSize);
    if (ImGui::ColorPicker4("##color", hsva, colorFlags)) {
        for (Screen* screen : selected) {
            screen->setHue(hsva[0]);
            screen->setSaturation(hsva[1]);
            screen->setValue(hsva[2]);
            screen->setAlpha(hsva[3]);
        }
    }

    const int first = static_cast<int>(ScreenParam::Hue);
    const char* names[] = { "Hue", "Saturation", "Value", "Alpha" };
    if (openAutomation()) {
        for (int channel = 0; channel < 4; ++channel) resetAutomation(screenManager, *primary, -1, first + channel);
        ImGui::OpenPopup("##colorAutomation");
    }
    if (!ImGui::BeginPopup("##colorAutomation")) return;
    if (ImGui::BeginTabBar("##channels")) {
        for (int channel = 0; channel < 4; ++channel) {
            if (!ImGui::BeginTabItem(names[channel])) continue;
            drawAutomation(screenManager, selected, -1, first + channel);
            ImGui::EndTabItem();
        }
        ImGui::EndTabBar();
    }
    ImGui::EndPopup();
}

void UiManager::drawSizeSlider(ScreenManager& screenManager, const std::vector<Screen*>& selected) {
    float percent = selected.front()->getTargetWidth() * 100.0f / screenManager.getWidth();

    if (!sizeEditing) {
        sizeBasePercent = percent;
        sizeBaseline.clear();
        for (Screen* screen : selected) {
            sizeBaseline[screen->getId()] = { screen->getTargetWidth(), screen->getTargetHeight() };
        }
    }

    const int param = static_cast<int>(ScreenParam::Size);
    const bool playing = beginAutomatable(selected, -1, param);
    ImGui::SetNextItemWidth(-FLT_MIN);
    const bool changed = ImGui::SliderFloat("##size", &percent, 1.0f, Config::MAX_SCREEN_RATIO * 100.0f,
        "Size %.1f%%", ImGuiSliderFlags_AlwaysClamp);
    sizeEditing = ImGui::IsItemActive();
    endAutomatable(screenManager, selected, -1, param, playing);

    if (changed && sizeBasePercent > 0.0f) {

        const float ratio = percent / sizeBasePercent;
        for (Screen* screen : selected) {
            const auto base = sizeBaseline.find(screen->getId());
            if (base == sizeBaseline.end()) continue;

            const SDL_FPoint size = screenManager.clampSize(base->second.x * ratio, base->second.y * ratio);
            screen->setWidth(size.x);
            screen->setHeight(size.y);
        }
    }

    drawProportions(screenManager, selected);
}

void UiManager::drawProportions(ScreenManager& screenManager, const std::vector<Screen*>& selected) {
    if (!ImGui::TreeNodeEx("Proportions", ImGuiTreeNodeFlags_SpanAvailWidth)) return;

    Screen* primary = selected.front();
    float widthPercent = primary->getTargetWidth() * 100.0f / screenManager.getWidth();
    float heightPercent = primary->getTargetHeight() * 100.0f / screenManager.getHeight();
    const float maximum = Config::MAX_SCREEN_RATIO * 100.0f;
    const ImGuiSliderFlags flags = ImGuiSliderFlags_AlwaysClamp;

    const int widthParam = static_cast<int>(ScreenParam::Width);
    const bool widthPlaying = beginAutomatable(selected, -1, widthParam);
    ImGui::SetNextItemWidth(-FLT_MIN);
    const bool widthChanged = ImGui::SliderFloat("##screenWidth", &widthPercent, 1.0f, maximum, "Width %.1f%%", flags);
    endAutomatable(screenManager, selected, -1, widthParam, widthPlaying);
    if (widthChanged) {
        for (Screen* screen : selected) {
            const SDL_FPoint size = screenManager.clampSizeFree(widthPercent * screenManager.getWidth() / 100.0f,
                screen->getTargetHeight());
            screen->setWidth(size.x);
        }
    }

    const int heightParam = static_cast<int>(ScreenParam::Height);
    const bool heightPlaying = beginAutomatable(selected, -1, heightParam);
    ImGui::SetNextItemWidth(-FLT_MIN);
    const bool heightChanged = ImGui::SliderFloat("##screenHeight", &heightPercent, 1.0f, maximum, "Height %.1f%%", flags);
    endAutomatable(screenManager, selected, -1, heightParam, heightPlaying);
    if (heightChanged) {
        for (Screen* screen : selected) {
            const SDL_FPoint size = screenManager.clampSizeFree(screen->getTargetWidth(),
                heightPercent * screenManager.getHeight() / 100.0f);
            screen->setHeight(size.y);
        }
    }

    if (ImGui::Button("Match display shape", ImVec2(-FLT_MIN, 0.0f))) {
        const float displayRatio = static_cast<float>(screenManager.getHeight()) / screenManager.getWidth();
        for (Screen* screen : selected) {
            const SDL_FPoint size = screenManager.clampSizeFree(screen->getTargetWidth(),
                screen->getTargetWidth() * displayRatio);
            screen->setWidth(size.x);
            screen->setHeight(size.y);
        }
    }

    ImGui::TreePop();
}

void UiManager::drawRotationControl(ScreenManager& screenManager, const std::vector<Screen*>& selected) {
    float angle = wrapDegrees(selected.front()->getRotation());

    if (!rotationEditing) {
        rotationBaseAngle = angle;
        rotationBaseline.clear();
        rotationOrigins.clear();
        for (Screen* screen : selected) {
            rotationBaseline[screen->getId()] = screen->getRotation();
            rotationOrigins[screen->getId()] = { screen->getTargetX(), screen->getTargetY() };
        }
        rotationCenter = screenManager.selectionCenter();
    }

    const int param = static_cast<int>(ScreenParam::Rotation);
    const bool playing = beginAutomatable(selected, -1, param);
    ImGui::BeginGroup();
    bool changed = rotationDial("##rotationDial", angle, 28.0f);
    bool active = ImGui::IsItemActive();

    ImGui::SameLine();
    ImGui::BeginGroup();
    ImGui::TextUnformatted("Rotation");
    ImGui::SetNextItemWidth(-FLT_MIN);
    const bool editingAngle = ImGui::GetIO().KeyCtrl || ImGui::TempInputIsActive(ImGui::GetID("##rotation"));
    changed |= ImGui::DragFloat("##rotation", &angle, 0.25f, 0.0f, 0.0f,
        editingAngle ? Config::PRECISE_FORMAT : "%.3f\xC2\xB0", ImGuiSliderFlags_NoRoundToFormat);
    active |= ImGui::IsItemActive();
    ImGui::EndGroup();
    ImGui::EndGroup();
    endAutomatable(screenManager, selected, -1, param, playing);

    if (selected.size() > 1) {
        bool pivot = screenManager.getGroupPivot();
        if (ImGui::Checkbox("Rotate and scale as a group", &pivot)) {
            screenManager.setGroupPivot(pivot);
        }
    }

    rotationEditing = active;
    if (!changed) return;

    const float delta = angle - rotationBaseAngle;
    const bool pivot = screenManager.usesGroupPivot();
    const float radians = delta * static_cast<float>(Config::PI) / 180.0f;
    const float cosine = std::cos(radians);
    const float sine = std::sin(radians);

    for (Screen* screen : selected) {
        const auto base = rotationBaseline.find(screen->getId());
        if (base == rotationBaseline.end()) continue;
        screen->setRotation(wrapDegrees(base->second + delta));

        if (!pivot) continue;
        const auto origin = rotationOrigins.find(screen->getId());
        if (origin == rotationOrigins.end()) continue;

        const float offsetX = origin->second.x - rotationCenter.x;
        const float offsetY = origin->second.y - rotationCenter.y;
        const float placedX = rotationCenter.x + offsetX * cosine - offsetY * sine;
        const float placedY = rotationCenter.y + offsetX * sine + offsetY * cosine;
        screen->setX(placedX);
        screen->setY(placedY);
    }
}

void UiManager::drawRateSlider(const std::vector<Screen*>& selected) {
    float rate = selected.front()->getUpdateRate();

    ImGui::SetNextItemWidth(-FLT_MIN);
    if (!ImGui::SliderFloat("##rate", &rate, Config::MIN_UPDATE_RATE, Config::MAX_UPDATE_RATE, "Refresh %.1f Hz",
            ImGuiSliderFlags_Logarithmic | ImGuiSliderFlags_AlwaysClamp)) {
        return;
    }

    for (Screen* screen : selected) {
        screen->setUpdateRate(rate);
    }
}

void UiManager::drawDelaySlider(const std::vector<Screen*>& selected) {
    float delayMs = selected.front()->getDelay() * 1000.0f;

    ImGui::SetNextItemWidth(-FLT_MIN);
    if (!ImGui::SliderFloat("##delay", &delayMs, 0.0f, Config::MAX_DELAY * 1000.0f, "Delay %.0f ms",
            ImGuiSliderFlags_Logarithmic | ImGuiSliderFlags_AlwaysClamp)) {
        return;
    }

    for (Screen* screen : selected) {
        screen->setDelay(delayMs / 1000.0f);
    }
}

void UiManager::drawModeBrowser(const std::vector<Screen*>& selected) {
    Screen* primary = selected.front();
    const bool full = static_cast<int>(primary->getStack().size()) >= DisplayModes::MAX_STACK;
    const std::vector<BrowserGroup>& groups = DisplayModes::browserGroups();
    const float spacing = ImGui::GetStyle().ItemSpacing.x;
    const float width = (ImGui::GetContentRegionAvail().x - spacing * (groups.size() - 1)) / groups.size();

    ImGui::BeginDisabled(full);
    for (int group = 0; group < static_cast<int>(groups.size()); ++group) {
        ImGui::PushID(group);
        ImGui::SetNextItemWidth(width);
        ImGui::SetNextWindowSizeConstraints(ImVec2(220.0f, 0.0f), ImVec2(FLT_MAX, FLT_MAX));

        int chosen = -1;
        if (groups[group].modes.size() == 1) {
            if (ImGui::Button(groups[group].label, ImVec2(width, 0.0f))) chosen = groups[group].modes.front();
        } else if (ImGui::BeginCombo("##group", groups[group].label, ImGuiComboFlags_NoArrowButton)) {
            for (int mode : groups[group].modes) {
                if (ImGui::Selectable(DisplayModes::get(mode).name)) chosen = mode;
            }
            ImGui::EndCombo();
        }

        if (chosen >= 0) {
            primary->addMode(chosen);
            for (Screen* screen : selected) {
                screen->setStack(primary->getStack());
            }
        }

        ImGui::PopID();
        if (group + 1 < static_cast<int>(groups.size())) ImGui::SameLine();
    }
    ImGui::EndDisabled();

    if (full) ImGui::TextDisabled("Stack is full.");
}

void UiManager::drawModeStack(ScreenManager& screenManager, const std::vector<Screen*>& selected) {
    Screen* primary = selected.front();
    const std::vector<ModeEntry>& stack = primary->getStack();

    if (stack.empty()) {
        ImGui::TextDisabled("Empty stack: this screen draws nothing.");
        return;
    }

    bool hasSource = false;
    for (const ModeEntry& entry : stack) {
        hasSource = hasSource || (!entry.muted && DisplayModes::reads(entry.mode));
    }
    if (!hasSource) {
        ImGui::TextDisabled("No Source: nothing is read from the canvas.");
    }

    int removeAt = -1;
    int muteAt = -1;
    int moveFrom = -1;
    int moveTo = -1;

    const int size = static_cast<int>(stack.size());
    std::vector<bool> sourceBefore(size, false);
    std::vector<bool> sourceAfter(size, false);
    for (int index = 1; index < size; ++index) {
        sourceBefore[index] = sourceBefore[index - 1] ||
            (!stack[index - 1].muted && DisplayModes::reads(stack[index - 1].mode));
    }
    for (int index = size - 2; index >= 0; --index) {
        sourceAfter[index] = sourceAfter[index + 1] ||
            (!stack[index + 1].muted && DisplayModes::reads(stack[index + 1].mode));
    }

    bool shapeSeen = false;
    for (int index = 0; index < size; ++index) {
        const ModeEntry& entry = stack[index];
        const ModeInfo& info = DisplayModes::get(entry.mode);
        ImGui::PushID(index);

        const bool duplicateShape = info.kind == ModeKind::Shape && shapeSeen;
        if (info.kind == ModeKind::Shape && !entry.muted) shapeSeen = true;

        const bool unused = duplicateShape ||
            (info.kind == ModeKind::Geometry && !sourceAfter[index]) ||
            (info.kind == ModeKind::Color && !sourceBefore[index]);
        const bool inactive = unused || entry.muted;
        const std::string label = std::to_string(index + 1) + ". " + info.name +
            (entry.muted ? " (muted)" : unused ? " (no effect)" : "");
        const float rowWidth = ImGui::GetContentRegionAvail().x;
        const float buttonWidth = ImGui::GetFrameHeight();

        ImGui::SetNextItemAllowOverlap();
        if (inactive) ImGui::PushStyleColor(ImGuiCol_Text, ImGui::GetStyle().Colors[ImGuiCol_TextDisabled]);
        const bool open = ImGui::TreeNodeEx("##entry",
            (info.params.empty() ? ImGuiTreeNodeFlags_Leaf | ImGuiTreeNodeFlags_NoTreePushOnOpen : 0), "%s", label.c_str());
        if (inactive) ImGui::PopStyleColor();

        if (ImGui::BeginDragDropSource(ImGuiDragDropFlags_SourceNoDisableHover)) {
            ImGui::SetDragDropPayload("MODE_ENTRY", &index, sizeof(int));
            ImGui::TextUnformatted(label.c_str());
            ImGui::EndDragDropSource();
        }
        if (ImGui::BeginDragDropTarget()) {
            if (const ImGuiPayload* payload = ImGui::AcceptDragDropPayload("MODE_ENTRY")) {
                moveFrom = *static_cast<const int*>(payload->Data);
                moveTo = index;
            }
            ImGui::EndDragDropTarget();
        }

        ImGui::SameLine(rowWidth - buttonWidth * 2.0f - ImGui::GetStyle().ItemSpacing.x);
        if (entry.muted) ImGui::PushStyleColor(ImGuiCol_Button, ImGui::GetStyle().Colors[ImGuiCol_ButtonActive]);
        if (ImGui::SmallButton("m")) muteAt = index;
        if (entry.muted) ImGui::PopStyleColor();
        if (ImGui::IsItemHovered()) ImGui::SetTooltip(entry.muted ? "Unmute" : "Mute");

        ImGui::SameLine(rowWidth - buttonWidth);
        if (ImGui::SmallButton("x")) removeAt = index;

        if (open && !info.params.empty()) {
            drawEntryParams(screenManager, selected, index, entry);
            ImGui::TreePop();
        }
        ImGui::PopID();
    }

    if (removeAt >= 0) {
        primary->removeMode(removeAt);
    } else if (muteAt >= 0) {
        primary->setMuted(muteAt, !stack[muteAt].muted);
    } else if (moveFrom >= 0) {
        primary->moveMode(moveFrom, moveTo);
    } else {
        return;
    }

    for (Screen* screen : selected) {
        screen->setStack(primary->getStack());
    }
}

void UiManager::drawEntryParams(ScreenManager& screenManager, const std::vector<Screen*>& selected, int index, const ModeEntry& entry) {
    const ModeInfo& info = DisplayModes::get(entry.mode);

    for (int param = 0; param < static_cast<int>(info.params.size()); ++param) {
        const ModeParam& slot = info.params[param];
        const std::string id = "##param" + std::to_string(param);
        float value = entry.params[param];
        bool changed = false;

        if (slot.kind == ParamKind::Boolean) {
            bool ticked = value > 0.5f;
            changed = ImGui::Checkbox((slot.label + id).c_str(), &ticked);
            value = ticked ? 1.0f : 0.0f;
        } else {
            const bool playing = beginAutomatable(selected, index, param);
            ImGui::SetNextItemWidth(-FLT_MIN);
            changed = paramSlider(id.c_str(), slot, !DisplayModes::softLimits(entry.mode), value);
            endAutomatable(screenManager, selected, index, param, playing);
        }

        if (!changed) continue;
        for (Screen* screen : selected) {
            screen->setEntryParam(index, param, value);
        }
    }
}