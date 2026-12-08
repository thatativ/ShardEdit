cmake_minimum_required(VERSION 3.16)
project(ShardEdit VERSION 0.5.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

find_package(Qt5 COMPONENTS Widgets REQUIRED)

set(APP_SOURCES
    src/main.cpp
    src/code_editor.cpp
    src/highlighter.cpp
    include/code_editor.hpp
    include/highlighter.hpp
)

if(WIN32)
    list(APPEND APP_SOURCES resources/app.rc)
endif()

add_executable(ShardEdit WIN32 ${APP_SOURCES})

target_include_directories(ShardEdit PRIVATE include)
target_link_libraries(ShardEdit PRIVATE Qt5::Widgets)
