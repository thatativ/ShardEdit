cmake_minimum_required(VERSION 3.16)
project(ShardEdit VERSION 0.2.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

find_package(Qt5 COMPONENTS Widgets REQUIRED)

add_executable(ShardEdit WIN32
    src/main.cpp
    src/code_editor.cpp
    src/highlighter.cpp
    include/code_editor.hpp
    include/highlighter.hpp
)

target_include_directories(ShardEdit PRIVATE include)
target_link_libraries(ShardEdit PRIVATE Qt5::Widgets)

if(MSVC)
    target_compile_options(ShardEdit PRIVATE /W4 /O2 /permissive-)
else()
    target_compile_options(ShardEdit PRIVATE -Wall -Wextra -O3)
endif()
