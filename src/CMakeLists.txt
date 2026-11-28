find_package(OpenGL REQUIRED)

add_library(PixelWindow
    "${PROJECT_SOURCE_DIR}/include/PixelWindow/Window.h"
    "${PROJECT_SOURCE_DIR}/include/PixelWindow/PixelWindow.h"
    Window.cpp
    PixelWindow.cpp
)

add_library(PixelWindow::PixelWindow ALIAS PixelWindow)

target_compile_features(PixelWindow PUBLIC cxx_std_17)

target_compile_definitions(PixelWindow PRIVATE GLFW_INCLUDE_NONE)

target_include_directories(PixelWindow
    PUBLIC
        $<BUILD_INTERFACE:${PROJECT_SOURCE_DIR}/include>
)

target_link_libraries(PixelWindow
    PUBLIC
        glfw
        OpenGL::GL
    PRIVATE
        glad
)