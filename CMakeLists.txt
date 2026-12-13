cmake_minimum_required(VERSION 3.23)

project(Procedural_App LANGUAGES C CXX)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

add_executable(Procedural_App)

target_compile_features(Procedural_App PRIVATE cxx_std_17)

target_compile_definitions(Procedural_App PRIVATE
    RESOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}/resources"
)

# ---------------------------------------------------------------------------
# Windows / MSVC
# ---------------------------------------------------------------------------
if (MSVC)
    # Los fuentes tienen comentarios en espanol (UTF-8).
    target_compile_options(Procedural_App PRIVATE /utf-8)

    target_compile_definitions(Procedural_App PRIVATE
        NOMINMAX
        WIN32_LEAN_AND_MEAN
        _USE_MATH_DEFINES
        _CRT_SECURE_NO_WARNINGS
    )

    # Visual Studio: proyecto de inicio y directorio de trabajo al correr con F5
    set_property(DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR} PROPERTY VS_STARTUP_PROJECT Procedural_App)
    set_target_properties(Procedural_App PROPERTIES
        VS_DEBUGGER_WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
    )
endif()

# ---------------------------------------------------------------------------
# Dependencias
# ---------------------------------------------------------------------------
add_library(ufbx STATIC dependencies/fbx/ufbx.c)

target_include_directories(ufbx PUBLIC dependencies/fbx/)

target_link_libraries(Procedural_App PRIVATE ufbx)

# GLFW: en macOS se usa la instalada (brew install glfw). Si no se encuentra
# (p. ej. en Windows) se descarga y compila desde el codigo fuente.
find_package(glfw3 3.4 QUIET)

if (NOT glfw3_FOUND)
    message(STATUS "GLFW 3.4 no encontrada en el sistema: descargando con FetchContent")

    include(FetchContent)

    set(GLFW_BUILD_DOCS     OFF CACHE BOOL "" FORCE)
    set(GLFW_BUILD_TESTS    OFF CACHE BOOL "" FORCE)
    set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
    set(GLFW_INSTALL        OFF CACHE BOOL "" FORCE)

    FetchContent_Declare(
        glfw
        GIT_REPOSITORY https://github.com/glfw/glfw.git
        GIT_TAG        3.4
        GIT_SHALLOW    TRUE
    )
    FetchContent_MakeAvailable(glfw)
endif()

target_link_libraries(Procedural_App PRIVATE glfw)

find_package(OpenGL REQUIRED)

target_link_libraries(Procedural_App PRIVATE OpenGL::GL)

add_subdirectory(dependencies/glad)

target_link_libraries(Procedural_App PRIVATE glad)

add_subdirectory(dependencies/glm)

target_link_libraries(Procedural_App PRIVATE glm)

add_library(imgui STATIC dependencies/imgui/imgui.cpp 
dependencies/imgui/imgui_draw.cpp 
dependencies/imgui/imgui_tables.cpp 
dependencies/imgui/imgui_widgets.cpp 
dependencies/imgui/imgui_demo.cpp
dependencies/imgui/backends/imgui_impl_glfw.cpp
dependencies/imgui/backends/imgui_impl_opengl3.cpp)

target_include_directories(imgui PUBLIC dependencies/imgui)
target_include_directories(imgui PUBLIC dependencies/imgui/backends)

target_link_libraries(imgui PUBLIC glfw)

target_link_libraries(Procedural_App PRIVATE imgui)

target_sources(Procedural_App
    PRIVATE
        src/shader.cpp
        src/mesh.cpp
        src/window.cpp
        src/renderer.cpp
        app/procedural_app.cpp
        src/camera.cpp
        src/material.cpp
        src/input.cpp
        src/objloader.cpp
        src/perlin.cpp
        src/debug_window.cpp

    PUBLIC
        FILE_SET HEADERS
        BASE_DIRS
            include
            dependencies
            resources
            app
        FILES
            include/shader.h
            include/mesh.h
            include/window.h
            include/renderer.h
            include/small_engine.h
            include/camera.h
            include/material.h
            include/input.h
            include/objloader.h
            include/perlin.h
            include/debug_window.h
)
