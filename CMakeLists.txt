cmake_minimum_required(VERSION 3.21)
project(ClassicVideoPlayer VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

find_package(Qt6 6.5 REQUIRED COMPONENTS Widgets Multimedia OpenGL OpenGLWidgets)

qt_add_executable(ClassicVideoPlayer WIN32
    src/main.cpp
    src/MainWindow.h
    src/MainWindow.cpp
    src/VideoView.h
    src/VideoView.cpp
)

target_link_libraries(ClassicVideoPlayer PRIVATE
    Qt6::Widgets
    Qt6::Multimedia
    Qt6::OpenGL
    Qt6::OpenGLWidgets
)
