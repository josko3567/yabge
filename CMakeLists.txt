cmake_minimum_required(VERSION 4.4.4)

# Starting on version 0.0.1, date 19.12.2026.
project(yabge
  VERSION 0.0.1
  LANGUAGES C CXX
)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()

set(CMAKE_C_STANDARD 23)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS ON)

set(BASE_CFLAGS -Wall)

if(CMAKE_BUILD_TYPE STREQUAL "Debug")
    set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} ${BASE_CFLAGS} -g")
    add_definitions(-DYA_DEBUG=1)
else()
    set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} ${BASE_CFLAGS} -O2")
    add_definitions(-DYA_DEBUG=0)
endif()

add_subdirectory(lib/sds)
include(FetchContent)

set(BUILD_SHARED_LIBS ON  CACHE BOOL "" FORCE)
set(SDL_SHARED        ON  CACHE BOOL "" FORCE)
set(SDL_STATIC        OFF CACHE BOOL "" FORCE)
set(SDLTTF_VENDORED   ON  CACHE BOOL "" FORCE)

# Copy over SDL3 and related libraries.
FetchContent_Declare(
  SDL3
  GIT_REPOSITORY https://github.com/libsdl-org/SDL.git
  GIT_TAG release-3.4.22
  GIT_SHALLOW TRUE
)

FetchContent_MakeAvailable(SDL3)

FetchContent_Declare(
  SDL3_image
  GIT_REPOSITORY https://github.com/libsdl-org/SDL_image.git
  GIT_TAG release-3.4.10
  GIT_SHALLOW TRUE
)

FetchContent_MakeAvailable(SDL3_image)

FetchContent_Declare(
  SDL3_ttf
  GIT_REPOSITORY https://github.com/libsdl-org/SDL_ttf.git
  GIT_TAG release-3.2.2
  GIT_SHALLOW TRUE
)

FetchContent_MakeAvailable(SDL3_ttf)

file(GLOB_RECURSE YABGE_SOURCES CONFIGURE_DEPENDS
  "${CMAKE_CURRENT_SOURCE_DIR}/src/*.c"
)

add_library(${CMAKE_PROJECT_NAME} STATIC)

target_sources(${CMAKE_PROJECT_NAME}
  PRIVATE
    ${YABGE_SOURCES}
)

target_include_directories(${CMAKE_PROJECT_NAME}
  PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/module
)

target_compile_definitions(${CMAKE_PROJECT_NAME}
  PUBLIC
    SDL_MAIN_HANDLED
)

target_link_libraries(${CMAKE_PROJECT_NAME}
  PUBLIC
    sds
  PRIVATE
    SDL3::SDL3-shared
    SDL3_image::SDL3_image
    SDL3_ttf::SDL3_ttf
)

add_executable(main_test test/main_test.c)

if(WIN32)
  add_custom_command(TARGET main_test POST_BUILD
      COMMAND ${CMAKE_COMMAND} -E copy_if_different
          $<TARGET_FILE:SDL3_image::SDL3_image>
          $<TARGET_FILE_DIR:main_test>
      COMMAND ${CMAKE_COMMAND} -E copy_if_different
          $<TARGET_FILE:SDL3_ttf::SDL3_ttf>
          $<TARGET_FILE_DIR:main_test>
      COMMAND ${CMAKE_COMMAND} -E copy_if_different
          $<TARGET_FILE:SDL3::SDL3>
          $<TARGET_FILE_DIR:main_test>
      VERBATIM
  )
endif()

target_link_libraries(main_test
  PRIVATE
    ${CMAKE_PROJECT_NAME}
    SDL3::SDL3
    SDL3_image::SDL3_image
    SDL3_ttf::SDL3_ttf
)
