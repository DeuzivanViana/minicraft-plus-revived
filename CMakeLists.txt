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

if(ANDROID) # The editor needs a mouse and a keyboard.
	set(HAS_KEYBOARD OFF)
else()
	set(HAS_KEYBOARD ON)
endif()
option(MINICRAFT_DEV_MOD "Adds the developer mode (mods/dev), which the player turns on in the screen of the mods" ${HAS_KEYBOARD})
option(MINICRAFT_TESTS "Builds the automated tests (tests)" OFF)

include(FetchContent)

# SDL: window, graphics, sound, keyboard and controllers
set(SDL_SHARED OFF)
set(SDL_STATIC ON)
set(SDL_TEST_LIBRARY OFF)
FetchContent_Declare(SDL3 URL https://github.com/libsdl-org/SDL/releases/download/release-3.4.2/SDL3-3.4.2.tar.gz
	URL_HASH SHA256=ef39a2e3f9a8a78296c40da701967dd1b0d0d6e267e483863ce70f8a03b4050c)

# Boehm GC: memory management
set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)
set(build_cord OFF CACHE BOOL "" FORCE)
set(enable_docs OFF CACHE BOOL "" FORCE)
set(enable_threads ON CACHE BOOL "" FORCE)
set(CMAKE_POLICY_VERSION_MINIMUM 3.5)
FetchContent_Declare(bdwgc URL https://github.com/ivmai/bdwgc/archive/refs/tags/v8.2.8.tar.gz
	URL_HASH SHA256=f8f85e2ad675375df37916826c70f80630b7cc4d3ae33c4447a72640641d224f)

# Mbed TLS: the encryption of the multiplayer
set(ENABLE_PROGRAMS OFF CACHE BOOL "" FORCE)
set(ENABLE_TESTING OFF CACHE BOOL "" FORCE)
set(MBEDTLS_FATAL_WARNINGS OFF CACHE BOOL "" FORCE)
FetchContent_Declare(mbedtls URL https://github.com/Mbed-TLS/mbedtls/releases/download/mbedtls-3.6.8/mbedtls-3.6.8.tar.bz2
	URL_HASH SHA256=bc54b818e87f49c0b3281dd85d24adaede0e63b4e822e3fbd49c005a38b9595b)

# zstd: the compression of the pictures of the multiplayer
set(ZSTD_BUILD_PROGRAMS OFF CACHE BOOL "" FORCE)
set(ZSTD_BUILD_SHARED OFF CACHE BOOL "" FORCE)
set(ZSTD_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(ZSTD_LEGACY_SUPPORT OFF CACHE BOOL "" FORCE)
set(ZSTD_MULTITHREAD_SUPPORT OFF CACHE BOOL "" FORCE)
FetchContent_Declare(zstd URL https://github.com/facebook/zstd/releases/download/v1.5.7/zstd-1.5.7.tar.gz
	URL_HASH SHA256=eb33e51f49a15e023950cd7825ca74a4a2b43db8354825ac24fc1b7ee09e6fa3 SOURCE_SUBDIR build/cmake)

# Luau: the scripts of mods. Only the compiler and the virtual machine are built.
set(LUAU_BUILD_CLI OFF CACHE BOOL "" FORCE)
set(LUAU_BUILD_TESTS OFF CACHE BOOL "" FORCE)
FetchContent_Declare(luau URL https://github.com/luau-lang/luau/archive/refs/tags/0.751.tar.gz
	URL_HASH SHA256=d3646b335c301c2a178ebf4569d4e850941a98ae0a48c53e23d60ce002302112)

FetchContent_MakeAvailable(SDL3 bdwgc mbedtls zstd luau)
set_property(DIRECTORY ${luau_SOURCE_DIR} PROPERTY EXCLUDE_FROM_ALL ON) # Its analysis and generator of machine code are not used.
if(ANDROID)
	# Mbed TLS reads /dev/random there, which stops the game for minutes on the older kernels of many phones. Android fills the pool of urandom
	# before it starts apps.
	target_compile_definitions(mbedcrypto PRIVATE MBEDTLS_PLATFORM_DEV_RANDOM="/dev/urandom")
endif()

file(GLOB_RECURSE SOURCES CONFIGURE_DEPENDS src/*.cpp src/*.h)
list(REMOVE_ITEM SOURCES ${CMAKE_SOURCE_DIR}/src/main.cpp)

# The game without its entry point, so that the tests can use it too.
add_library(minicraft-core OBJECT ${SOURCES})
target_include_directories(minicraft-core PUBLIC src)
target_include_directories(minicraft-core SYSTEM PUBLIC third_party/stb ${bdwgc_SOURCE_DIR}/include ${zstd_SOURCE_DIR}/lib)
# The last two options make ARM calculate like x86, so that the same seed creates the same world.
target_compile_options(minicraft-core PUBLIC -fwrapv -fno-strict-aliasing -fsigned-char -ffp-contract=off -Wall -Wextra -Wno-unused-parameter)
target_precompile_headers(minicraft-core PRIVATE src/runtime/Runtime.h)
target_link_libraries(minicraft-core PUBLIC SDL3::SDL3-static gc mbedtls mbedcrypto libzstd_static Luau.Compiler Luau.VM)

if(ANDROID)
	add_library(minicraft-plus SHARED src/main.cpp) # Loaded by platforms/android
else()
	add_executable(minicraft-plus src/main.cpp)
endif()
target_link_libraries(minicraft-plus PRIVATE minicraft-core)

if(MINICRAFT_TESTS)
	enable_testing()
	add_subdirectory(tests)
endif()

if(MINICRAFT_DEV_MOD)
	add_subdirectory(mods/dev)
endif()

# The game looks for its files next to the executable.
if(NOT ANDROID)
	add_custom_command(TARGET minicraft-plus POST_BUILD
		COMMAND ${CMAKE_COMMAND} -E copy_directory ${CMAKE_SOURCE_DIR}/data $<TARGET_FILE_DIR:minicraft-plus>/data)
endif()
