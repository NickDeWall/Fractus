#pragma once
#include <SDL2/SDL.h>

namespace Config {
    constexpr int SCREEN_WIDTH = 1600;
    constexpr int SCREEN_HEIGHT = 950;
    constexpr int FPS = 600;

    constexpr SDL_Color DEFAULT_SCREEN_COLOR = { 66, 135, 245, 15 };
    constexpr float INITIAL_SCREEN_SIZE_RATIO = 0.25f;
    constexpr Uint8 OUTLINE_ALPHA = 30;
    constexpr int OUTLINE_THICKNESS = 3;
    constexpr Uint8 OUTLINE_SCALE_INCREASE = 40;
    constexpr float OUTLINE_MIN_VALUE = 0.6f;
    constexpr int OUTLINE_SAMPLES = 160;
    constexpr float BOX_SELECT_MIN_SIZE = 4.0f;
    constexpr float CLICK_SLOP = 3.0f;
    constexpr SDL_Color BOX_SELECT_COLOR = { 150, 195, 255, 0 };
    constexpr Uint8 BOX_SELECT_FILL_ALPHA = 12;
    constexpr Uint8 BOX_SELECT_EDGE_ALPHA = 80;

    constexpr float SCALE_FACTOR_UP = 1.08f;
    constexpr float SCALE_FACTOR_DOWN = 0.92f;
    constexpr float SCALE_DURATION = 0.12f;
    constexpr float SCALE_EASE_STRENGTH = 3.0f;
    constexpr float MOVE_SMOOTH_TIME = 0.025f;
    constexpr float DEFAULT_UPDATE_RATE = 140.0f;
    constexpr float MIN_UPDATE_RATE = 0.5f;
    constexpr float MAX_UPDATE_RATE = 500.0f;
    constexpr float MAX_DELAY = 1.0f;
    constexpr float CAPTURE_RATE_NO_DELAY = 140.0f;
    constexpr float CAPTURE_RATE_MAX_DELAY = 40.0f;
    constexpr int HISTORY_SIZE_STEPS = 16;
    constexpr float LOG_POLAR_MIN_RADIUS = 0.01f;
    constexpr float LOG_POLAR_MIN_RADIUS_LOW = 0.0001f;
    constexpr float LOG_POLAR_MIN_RADIUS_HIGH = 0.9f;
    constexpr float JULIA_VIEW_HEIGHT = 3.0f;
    constexpr float JULIA_DEFAULT_REAL = -0.8f;
    constexpr float JULIA_DEFAULT_IMAG = 0.156f;
    constexpr float JULIA_C_LIMIT = 2.0f;
    constexpr float DROSTE_DEFAULT_ZOOM = 3.0f;
    constexpr float DROSTE_MIN_ZOOM = 1.1f;
    constexpr float DROSTE_MAX_ZOOM = 100.0f;
    constexpr int DROSTE_DEFAULT_ARMS = 1;
    constexpr int DROSTE_ARM_LIMIT = 6;
    constexpr float POWER_DEFAULT = 3.0f;
    constexpr float POWER_LIMIT = 4.0f;
    constexpr int KALEIDOSCOPE_DEFAULT_SEGMENTS = 6;
    constexpr int KALEIDOSCOPE_MIN_SEGMENTS = 2;
    constexpr int KALEIDOSCOPE_MAX_SEGMENTS = 24;
    constexpr float INVERSION_DEFAULT_RADIUS = 0.5f;
    constexpr float INVERSION_MIN_RADIUS = 0.02f;
    constexpr float INVERSION_MAX_RADIUS = 2.0f;
    constexpr float SWIRL_DEFAULT_STRENGTH = 1.0f;
    constexpr float SWIRL_STRENGTH_LIMIT = 3.0f;
    constexpr float SWIRL_DEFAULT_RADIUS = 1.0f;
    constexpr float SWIRL_MIN_RADIUS = 0.05f;
    constexpr float SWIRL_MAX_RADIUS = 2.0f;
    constexpr int TILE_DEFAULT_COUNT = 2;
    constexpr int TILE_MIN_COUNT = 1;
    constexpr int TILE_MAX_COUNT = 12;
    constexpr float SHARPEN_DEFAULT_STRENGTH = 1.0f;
    constexpr float SHARPEN_STRENGTH_LIMIT = 3.0f;
    constexpr float HUE_SHIFT_DEFAULT = 0.02f;
    constexpr float HUE_SHIFT_LIMIT = 0.5f;
    constexpr float MOBIUS_DEFAULT_B_REAL = 0.1f;
    constexpr float MOBIUS_DEFAULT_B_IMAG = 0.0f;
    constexpr float MOBIUS_DEFAULT_C_REAL = 1.5f;
    constexpr float MOBIUS_DEFAULT_C_IMAG = 0.0f;
    constexpr float MOBIUS_B_LIMIT = 1.0f;
    constexpr float MOBIUS_C_LIMIT = 4.0f;
    constexpr bool BICUBIC_SAMPLING = true;
    constexpr int ANISO_SAMPLES = 4;
    constexpr float MAGNIFY_SMOOTH_STRENGTH = 0.5f;
    constexpr float MAGNIFY_SMOOTH_MAX = 1.5f;
    constexpr float AUTOMATION_MIN_DURATION = 0.05f;
    constexpr float AUTOMATION_MAX_DURATION = 360.0f;
    constexpr SDL_Color AUTOMATION_COLOR = { 40, 110, 80, 160 };
    constexpr float SOFT_LIMIT_MARGIN = 10.0f;
    constexpr const char* PRECISE_FORMAT = "%.6f";
    constexpr float SOURCE_MAX_AMOUNT = 2.0f;
    constexpr int COLLISION_DOWNSCALE = 4;
    constexpr float COLLISION_FLOOR = 0.621f;
    constexpr float COLLISION_PEAK_FRACTION = 0.951f;
    constexpr float COLLISION_PEAK_POWER = 8.0f;
    constexpr float COLLISION_NEIGHBORHOOD = 100.0f;
    constexpr float COLLISION_MAX_NEIGHBORHOOD = 1200.0f;
    constexpr int COLLISION_SURROUND_LOD = 2;
    constexpr float COLLISION_SMOOTHNESS = 0.0f;
    constexpr float COLLISION_MAX_SMOOTHNESS = 128.0f;
    constexpr float COLLISION_THRESHOLD = 0.37f;
    constexpr float COLLISION_TIME_SMOOTHING = 1.0f;
    constexpr float COLLISION_MAX_TIME_SMOOTHING = 300.0f;
    constexpr int COLLISION_READBACK_SLOTS = 3;
    constexpr int COLLISION_LOCAL_SIZE = 768;
    constexpr SDL_Color COLLISION_OVERLAY_COLOR = { 255, 70, 90, 0 };
    constexpr Uint8 COLLISION_OVERLAY_EDGE_ALPHA = 130;
    constexpr float SCREEN_MOTION_SMOOTHING = 0.015f;
    constexpr float CAMERA_MAX_ZOOM = 16.0f;
    constexpr float CAMERA_ZOOM_STEP = 1.25f;
    constexpr float BALL_RADIUS = 16.0f;
    constexpr int BALL_SAMPLES = 24;
    constexpr float BALL_GRAVITY = 1800.0f;
    constexpr float BALL_BOUNCE = 0.35f;
    constexpr float BALL_REST_SPEED = 80.0f;
    constexpr float BALL_FRICTION = 1.5f;
    constexpr float BALL_MAX_SPEED = 4000.0f;
    constexpr float BALL_THROW_SMOOTHING = 0.05f;
    constexpr float BALL_SKIN = 0.05f;
    constexpr float BALL_NORMAL_BAND = 0.25f;
    constexpr int BALL_MAX_SUBSTEPS = 16;
    constexpr int BALL_RESOLVE_PASSES = 8;
    constexpr float BALL_MAX_PUSH = 4.0f;
    constexpr float BALL_PUSH_STEPS = 256.0f;
    constexpr float BALL_MOTION_REACH = 4.0f;
    constexpr float BALL_FLING_SPEED = 50.0f;
    constexpr float BALL_PINCH_RATIO = 0.1f;
    constexpr int BALL_BURIAL_RINGS = 3;
    constexpr float BALL_WEDGE_GAIN = 0.98f;
    constexpr float BALL_SQUEEZE_LIMIT = 0.5f;
    constexpr float BALL_ESCAPE_RANGE = 600.0f;
    constexpr SDL_Color BALL_COLOR = { 255, 255, 255, 255 };
    constexpr float INVERT_DEFAULT_AMOUNT = 1.0f;
    constexpr float INVERT_DEFAULT_CONTRAST = 1.5f;
    constexpr float INVERT_MIN_CONTRAST = 0.5f;
    constexpr float INVERT_MAX_CONTRAST = 3.0f;
    constexpr float CHROMATIC_DEFAULT_SPLIT = 0.01f;
    constexpr float CHROMATIC_SPLIT_LIMIT = 0.1f;
    constexpr int NEWTON_DEFAULT_ORDER = 3;
    constexpr int NEWTON_MIN_ORDER = 2;
    constexpr int NEWTON_MAX_ORDER = 8;
    constexpr float NEWTON_DEFAULT_STEP = 1.0f;
    constexpr float NEWTON_MIN_STEP = 0.1f;
    constexpr float NEWTON_MAX_STEP = 2.0f;
    constexpr float NEWTON_VIEW_HEIGHT = 3.0f;
    constexpr float SHEAR_LIMIT = 1.0f;
    constexpr int MIN_SCREEN_SIZE = 0;
    constexpr float MAX_SCREEN_RATIO = 0.99f;
    constexpr float ROTATION_SPEED = 140.0f;
    constexpr float ROTATION_RAMP_TIME = 0.3f;
    constexpr float ROTATION_DECEL_TIME = 0.1f;
    constexpr float COLOR_ROTATION_SPEED = 0.2f;
    constexpr float SATURATION_CYCLE_SPEED = 1.4f;
    constexpr float ALPHA_CHANGE_SPEED = 20.0f;
    constexpr Uint8 MAX_SCREEN_ALPHA = 70;

    constexpr const char* FRAME_SAVE_DIR = "frames";
    constexpr bool DEV_TOOLS = true;

    constexpr double PI = 3.14159265358979323846;

    constexpr SDL_Color BACKGROUND_COLOR = { 0, 0, 0, 255 };

    constexpr bool START_FULLSCREEN = true;

    constexpr int FULLSCREEN_DELAY_FRAMES = 3;

    constexpr int FULLSCREEN_INSET = 0;

    constexpr bool VSYNC = false;

    constexpr bool WRITE_LOG_FILE = false;
    constexpr const char* LOG_FILE = "fractal_visualizer_log.txt";

    constexpr float RENDER_SCALE = 2.0f;
    constexpr float DETAIL_SLOT_RATIO = 1.5f;
    constexpr int DETAIL_MAX_SIZE = 4096;
    constexpr float DETAIL_MIN_GAIN = 1.1f;
    constexpr float DETAIL_PADDING = 4.0f;
    constexpr float DETAIL_MARGIN = 16.0f;

    constexpr int MAX_RENDER_WIDTH = 16384;
    constexpr int MAX_RENDER_HEIGHT = 16384;

    constexpr int MAX_CACHED_SURFACES = 20;
    constexpr bool USE_HARDWARE_ACCEL = true;

    constexpr bool SHOW_FPS = true;

    constexpr int FPS_UPDATE_INTERVAL_MS = 1000;
    constexpr float FPS_WIDTH_RATIO = 0.07f;
    constexpr float FPS_HEIGHT_RATIO = 0.07f;
    constexpr SDL_Color FPS_TEXT_COLOR = { 255, 255, 255, 60 };
}