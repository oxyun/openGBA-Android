cmake_minimum_required(VERSION 3.20)

project(GBAemu VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

include(FetchContent)
FetchContent_Declare(
    SDL3
    GIT_REPOSITORY https://github.com/libsdl-org/SDL.git
    GIT_TAG release-3.2.26
)
FetchContent_MakeAvailable(SDL3)

add_executable(gbaemu
    src/main.cpp
    src/gba/Gba.cpp
    src/gba/Bus.cpp
    src/gba/Arm7tdmi.cpp
    src/gba/Ppu.cpp
)

target_include_directories(gbaemu PRIVATE src)
target_compile_features(gbaemu PRIVATE cxx_std_20)
target_link_libraries(gbaemu PRIVATE SDL3::SDL3)

if(MSVC)
    target_compile_options(gbaemu PRIVATE /W4)
else()
    target_compile_options(gbaemu PRIVATE -Wall -Wextra -Wpedantic)
endif()
