cmake_minimum_required(VERSION 3.24)
project(PathForge VERSION 0.1.0 LANGUAGES C CXX)

include(FetchContent)
set(BUILD_EXAMPLES OFF CACHE BOOL "Build raylib examples")
FetchContent_Declare(raylib
    GIT_REPOSITORY https://github.com/raysan5/raylib.git
    GIT_TAG 5.5
    GIT_SHALLOW TRUE
    UPDATE_DISCONNECTED TRUE
)
FetchContent_MakeAvailable(raylib)

add_executable(PathForge src/main.cpp)
set_target_properties(PathForge PROPERTIES
    CXX_STANDARD 17
    CXX_STANDARD_REQUIRED YES
    CXX_EXTENSIONS NO
)
target_link_libraries(PathForge PRIVATE raylib)

if(MSVC)
    target_compile_options(PathForge PRIVATE /W4 /permissive-)
elseif(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(PathForge PRIVATE -Wall -Wextra -Wpedantic)
endif()
