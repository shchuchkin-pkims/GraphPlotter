cmake_minimum_required(VERSION 3.14)
project(AshtpGraphPlot LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

# Try Qt6 first, fall back to Qt5
find_package(Qt6 COMPONENTS Widgets QUIET)
if(NOT Qt6_FOUND)
    find_package(Qt5 5.9 REQUIRED COMPONENTS Widgets)
endif()

set(SOURCES
    main.cpp
    mainwindow.cpp
    mainwindow.h
    graphwidget.cpp
    graphwidget.h
    cursorpanel.cpp
    cursorpanel.h
)

add_executable(graphplot WIN32 ${SOURCES})

if(Qt6_FOUND)
    target_link_libraries(graphplot PRIVATE Qt6::Widgets)
else()
    target_link_libraries(graphplot PRIVATE Qt5::Widgets)
endif()
