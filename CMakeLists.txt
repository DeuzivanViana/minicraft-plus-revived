cmake_minimum_required(VERSION 3.24)
project(MinicraftPlus VERSION 2.3.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
if(NOT CMAKE_BUILD_TYPE)
	set(CMAKE_BUILD_TYPE Release)
endif()

# The order in which clang evaluates arguments is part of the world generation.
if(NOT CMAKE_CXX_COMPILER_ID MATCHES "Clang")
	message(FATAL_ERROR "Please use clang: the same seed creates a different world with other compilers.")
endif()

option(MINICRAFT_DEV_MOD "Adds the developer editor (mods/dev) to the game" OFF)

include(FetchContent)

# SDL: window, graphics, sound, keyboard and controllers
set(SDL_SHARED OFF)
set(SDL_STATIC ON)
set(SDL_TEST_LIBRARY OFF)
FetchContent_Declare(SDL3 URL https://github.com/libsdl-org/SDL/releases/download/release-3.4.2/SDL3-3.4.2.tar.gz)

# Boehm GC: memory management
set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)
set(build_cord OFF CACHE BOOL "" FORCE)
set(enable_docs OFF CACHE BOOL "" FORCE)
set(enable_threads ON CACHE BOOL "" FORCE)
set(CMAKE_POLICY_VERSION_MINIMUM 3.5)
FetchContent_Declare(bdwgc URL https://github.com/ivmai/bdwgc/archive/refs/tags/v8.2.8.tar.gz)

FetchContent_MakeAvailable(SDL3 bdwgc)

file(GLOB_RECURSE SOURCES CONFIGURE_DEPENDS src/*.cpp src/*.h)
add_executable(minicraft-plus ${SOURCES})
target_include_directories(minicraft-plus PRIVATE src)
target_include_directories(minicraft-plus SYSTEM PRIVATE third_party/stb ${bdwgc_SOURCE_DIR}/include)
target_compile_options(minicraft-plus PRIVATE -fwrapv -fno-strict-aliasing -Wall -Wextra -Wno-unused-parameter)
target_precompile_headers(minicraft-plus PRIVATE src/runtime/Runtime.h)
target_link_libraries(minicraft-plus PRIVATE SDL3::SDL3-static gc)

if(MINICRAFT_DEV_MOD)
	add_subdirectory(mods/dev)
endif()

# The game looks for its files next to the executable.
add_custom_command(TARGET minicraft-plus POST_BUILD
	COMMAND ${CMAKE_COMMAND} -E copy_directory ${CMAKE_SOURCE_DIR}/data $<TARGET_FILE_DIR:minicraft-plus>/data)
