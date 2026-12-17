cmake_minimum_required(VERSION 3.16)
project(MikasaLimitless LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Pull raylib automatically (needs internet on first configure)
include(FetchContent)
set(BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(BUILD_GAMES OFF CACHE BOOL "" FORCE)
FetchContent_Declare(raylib
  GIT_REPOSITORY https://github.com/raysan5/raylib.git
  GIT_TAG 5.5
  GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(raylib)

add_executable(MikasaLimitless src/main.cpp)
target_link_libraries(MikasaLimitless PRIVATE raylib)

# Ship the logo assets next to the executable
add_custom_command(TARGET MikasaLimitless POST_BUILD
  COMMAND ${CMAKE_COMMAND} -E copy_directory
          ${CMAKE_SOURCE_DIR}/assets $<TARGET_FILE_DIR:MikasaLimitless>/assets)

if(WIN32 AND NOT MSVC)
  target_link_options(MikasaLimitless PRIVATE -static -static-libgcc -static-libstdc++)
endif()
