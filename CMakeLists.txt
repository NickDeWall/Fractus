cmake_minimum_required(VERSION 3.21)

project(Fractus LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()

set(CMAKE_CXX_FLAGS_RELEASE "-O3")
set(CMAKE_CXX_FLAGS_DEBUG "-g -O3")

option(FRACTUS_BUILD_TOOL "Build the Fractus tool executable" ${PROJECT_IS_TOP_LEVEL})

set(FRACTUS_SRC ${CMAKE_CURRENT_SOURCE_DIR}/src)
set(FRACTUS_IMGUI ${CMAKE_CURRENT_SOURCE_DIR}/third_party/imgui)

set(FRACTUS_CORE_SOURCES
    ${FRACTUS_SRC}/core/window.cpp
    ${FRACTUS_SRC}/render/collision_field.cpp
    ${FRACTUS_SRC}/render/fractal_manager.cpp
    ${FRACTUS_SRC}/render/display_modes.cpp
    ${FRACTUS_SRC}/render/overlay_renderer.cpp
    ${FRACTUS_SRC}/render/shader_manager.cpp
    ${FRACTUS_SRC}/scene/screen.cpp
    ${FRACTUS_SRC}/scene/screen_manager.cpp
    ${FRACTUS_SRC}/util/math_utils.cpp
)

add_library(fractus_core STATIC ${FRACTUS_CORE_SOURCES})
target_include_directories(fractus_core PUBLIC ${FRACTUS_SRC})

if(WIN32)
    get_filename_component(FRACTUS_MINGW_BIN ${CMAKE_CXX_COMPILER} DIRECTORY)
    get_filename_component(FRACTUS_MINGW_PREFIX ${FRACTUS_MINGW_BIN} DIRECTORY)
    find_path(SDL2_INCLUDE_DIR SDL.h HINTS ${FRACTUS_MINGW_PREFIX}/include PATH_SUFFIXES SDL2 REQUIRED)
    target_include_directories(fractus_core PUBLIC ${SDL2_INCLUDE_DIR})
    target_link_options(fractus_core INTERFACE -mwindows)
    if(CMAKE_BUILD_TYPE STREQUAL "Release")
        target_compile_definitions(fractus_core PUBLIC GLEW_STATIC)
        target_link_options(fractus_core INTERFACE -s -static -static-libgcc -static-libstdc++)
        target_link_libraries(fractus_core PUBLIC
            SDL2main SDL2 SDL2_ttf freetype harfbuzz graphite2
            brotlidec brotlienc brotlicommon rpcrt4 dwrite png z bz2
            glew32 opengl32 winpthread gdi32 user32 kernel32 winmm
            version imm32 setupapi ole32 oleaut32
        )
    else()
        target_link_libraries(fractus_core PUBLIC mingw32 SDL2main SDL2 SDL2_ttf glew32 opengl32 imm32)
    endif()
else()
    find_package(OpenGL REQUIRED)
    find_package(PkgConfig REQUIRED)
    pkg_check_modules(FRACTUS_DEPS REQUIRED IMPORTED_TARGET sdl2 SDL2_ttf glew)
    target_link_libraries(fractus_core PUBLIC PkgConfig::FRACTUS_DEPS OpenGL::GL ${CMAKE_DL_LIBS})
endif()

add_library(fractus_imgui STATIC
    ${FRACTUS_IMGUI}/imgui.cpp
    ${FRACTUS_IMGUI}/imgui_draw.cpp
    ${FRACTUS_IMGUI}/imgui_tables.cpp
    ${FRACTUS_IMGUI}/imgui_widgets.cpp
    ${FRACTUS_IMGUI}/imgui_impl_sdl2.cpp
    ${FRACTUS_IMGUI}/imgui_impl_opengl3.cpp
)
target_include_directories(fractus_imgui PUBLIC ${FRACTUS_IMGUI})
target_link_libraries(fractus_imgui PUBLIC fractus_core)

if(FRACTUS_BUILD_TOOL)
    add_executable(fractus
        ${FRACTUS_SRC}/main.cpp
        ${FRACTUS_SRC}/core/app.cpp
        ${FRACTUS_SRC}/input/input_manager.cpp
        ${FRACTUS_SRC}/scene/ball.cpp
        ${FRACTUS_SRC}/ui/ui_manager.cpp
    )
    set_target_properties(fractus PROPERTIES OUTPUT_NAME Fractus)
    target_link_libraries(fractus PRIVATE fractus_imgui fractus_core)
endif()
