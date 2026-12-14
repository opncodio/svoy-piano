cmake_minimum_required(VERSION 3.16)
project(SimpleSynth CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(glfw3 REQUIRED)

add_executable(synth main.cpp)
target_link_libraries(synth PRIVATE glfw)

if(WIN32)
    target_link_libraries(synth PRIVATE winmm ole32)
endif()