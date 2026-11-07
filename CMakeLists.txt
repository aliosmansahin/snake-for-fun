cmake_minimum_required(VERSION 3.12)
project(SnakeGameConsole CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(SnakeGameConsole SnakeGameConsole.cpp)

# Directives for platforms
if(APPLE)
    # macOS (ncurses)
    find_package(Curses REQUIRED)
    include_directories(${CURSES_INCLUDE_DIR})
    target_link_libraries(SnakeGameConsole PRIVATE ${CURSES_LIBRARIES})
elseif(WIN32)
    # Windows
endif()