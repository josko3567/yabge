cmake_minimum_required(VERSION 3.12)
project(yabge C)

set(CMAKE_C_COMPILER clang)

# Set C standard
set(CMAKE_C_STANDARD 23)
set(CMAKE_C_STANDARD_REQUIRED ON)

# Default build type (Release if not specified)
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()

# Compiler flags
set(BASE_CFLAGS)

if(CMAKE_BUILD_TYPE STREQUAL "Debug")
    set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} ${BASE_CFLAGS} -g")
    add_definitions(-DYA_DEBUG=1)
else()
    set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} ${BASE_CFLAGS} -O3")
    add_definitions(-DYA_DEBUG=0)
endif()

# Find SDL3 packages
find_package(PkgConfig REQUIRED)
pkg_check_modules(SDL3 REQUIRED sdl3)
pkg_check_modules(SDL3_IMAGE REQUIRED sdl3-image)
pkg_check_modules(SDL3_TTF REQUIRED sdl3-ttf)

# Combine SDL flags
set(SDL_CFLAGS ${SDL3_CFLAGS} ${SDL3_IMAGE_CFLAGS} ${SDL3_TTF_CFLAGS})
set(SDL_LIBS ${SDL3_LIBRARIES} ${SDL3_IMAGE_LIBRARIES} ${SDL3_TTF_LIBRARIES})

# Include directories
include_directories(lib/sds)

# SDS library (single source file)
add_library(sds STATIC lib/sds/sds.c)

# Main library sources
file(GLOB SRCS src/*.c)

# Main library
add_library(yabge STATIC ${SRCS})
target_include_directories(yabge PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/lib/sds)
target_compile_options(yabge PRIVATE ${SDL_CFLAGS})
target_link_libraries(yabge PRIVATE sds ${SDL_LIBS})

# Tests
file(GLOB TEST_SRCS test/*.c)

foreach(test_src ${TEST_SRCS})
    get_filename_component(test_name ${test_src} NAME_WE)

    add_executable(${test_name} ${test_src})
    target_include_directories(${test_name} PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/lib/sds)
    target_compile_options(${test_name} PRIVATE ${SDL_CFLAGS})
    target_link_libraries(${test_name} yabge sds ${SDL_LIBS})

    # Install tests to bin directory
    set_target_properties(${test_name} PROPERTIES RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)
endforeach()

# Create bin directory if it doesn't exist
file(MAKE_DIRECTORY ${CMAKE_BINARY_DIR}/bin)

# Installation (optional)
install(TARGETS yabge sds DESTINATION lib)
install(DIRECTORY src/ DESTINATION include FILES_MATCHING PATTERN "*.h")
