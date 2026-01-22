cmake_minimum_required(VERSION 3.16)

project(InLinux VERSION 0.1 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

find_package(Qt6 REQUIRED COMPONENTS Core Gui Widgets Multimedia MultimediaWidgets)

set(PROJECT_SOURCES
    src/main.cpp
    src/ui/MainWindow.cpp
    src/ui/TimelineWidget.cpp
    src/ui/CropOverlay.cpp
    src/ui/VideoRenderWidget.cpp
    src/export/ExportManager.cpp
    src/export/FFmpegRenderEngine.cpp
)

set(PROJECT_HEADERS
    src/ui/MainWindow.h
    src/ui/TimelineWidget.h
    src/ui/CropOverlay.h
    src/ui/VideoRenderWidget.h
    src/export/ExportManager.h
    src/export/FFmpegRenderEngine.h
)

# Core logic (will move to library later, keeping simple for start)
# set(CORE_SOURCES src/core/Timecode.cpp)
# set(CORE_HEADERS src/core/Timecode.h)

add_executable(InLinux
    ${PROJECT_SOURCES}
    ${PROJECT_HEADERS}
)

target_link_libraries(InLinux PRIVATE
    Qt6::Core
    Qt6::Gui
    Qt6::Widgets
    Qt6::Multimedia
    Qt6::MultimediaWidgets
)

# Enable console output for debug
if(WIN32)
    set_target_properties(InLinux PROPERTIES LINK_FLAGS "/SUBSYSTEM:CONSOLE")
endif()

# Install rules (Critical for AppImage/Packaging)
install(TARGETS InLinux DESTINATION bin)
