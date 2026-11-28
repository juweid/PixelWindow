cmake_minimum_required(VERSION 3.21)

project(PixelWindow
    VERSION 0.1.0
    LANGUAGES C CXX
)

option(PIXELWINDOW_BUILD_EXAMPLES "Build PixelWindow example executables" ${PROJECT_IS_TOP_LEVEL})

include(cmake/Dependencies.cmake)

add_subdirectory(src)

if(PIXELWINDOW_BUILD_EXAMPLES)
    add_subdirectory(examples)
endif()
