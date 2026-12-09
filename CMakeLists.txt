cmake_minimum_required(VERSION 3.23)

project(Procedural_App)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

add_executable(Procedural_App)

target_compile_definitions(Procedural_App PRIVATE
    RESOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}/resources"
)

add_library(ufbx STATIC dependencies/fbx/ufbx.c)

target_include_directories(ufbx PUBLIC dependencies/fbx/)

target_link_libraries(Procedural_App ufbx)

find_package(glfw3 3.4 REQUIRED)

target_link_libraries(Procedural_App glfw)

find_package(OpenGL REQUIRED)

target_link_libraries(Procedural_App OpenGL::GL)

add_subdirectory(dependencies/glad)

target_link_libraries(Procedural_App glad)

add_subdirectory(dependencies/glm)

target_link_libraries(Procedural_App glm)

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

        )