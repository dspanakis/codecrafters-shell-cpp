cmake_minimum_required(VERSION 3.13)

project(shell-starter-cpp)

file(GLOB SOURCE_FILES CONFIGURE_DEPENDS src/*.cpp)

set(CMAKE_CXX_STANDARD 23) # Enable the C++23 standard

add_executable(shell ${SOURCE_FILES})

target_link_libraries(shell PRIVATE readline)
