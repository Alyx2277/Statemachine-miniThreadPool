cmake_minimum_required(VERSION 3.10)

project(miniThreadPool VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -pthread")
endif()

add_executable(miniThreadPool main.cpp miniThreadPool.cpp)

if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_link_libraries(miniThreadPool pthread)
elseif(MSVC)
    target_compile_options(miniThreadPool PRIVATE /W4)
else()
    target_compile_options(miniThreadPool PRIVATE -Wall -Wextra -Wpedantic)
endif()
