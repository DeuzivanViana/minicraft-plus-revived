# The developer mod. It adds its own sources to the game, which has no reference to them. The panels need the docking version of ImGui.

FetchContent_Declare(imgui
	URL https://github.com/ocornut/imgui/archive/refs/tags/v1.93.1-docking.tar.gz
	URL_HASH SHA256=055a0b9023905e7ad9c0852706a7b19ca4cc8a34e56f4b25732edb9d8efda961)
FetchContent_MakeAvailable(imgui)

add_library(imgui STATIC
	${imgui_SOURCE_DIR}/imgui.cpp
	${imgui_SOURCE_DIR}/imgui_draw.cpp
	${imgui_SOURCE_DIR}/imgui_tables.cpp
	${imgui_SOURCE_DIR}/imgui_widgets.cpp
	${imgui_SOURCE_DIR}/backends/imgui_impl_sdl3.cpp
	${imgui_SOURCE_DIR}/backends/imgui_impl_sdlrenderer3.cpp)
target_include_directories(imgui SYSTEM PUBLIC ${imgui_SOURCE_DIR} ${imgui_SOURCE_DIR}/backends)
target_link_libraries(imgui PUBLIC SDL3::SDL3-static)

file(GLOB_RECURSE DEV_MOD_SOURCES CONFIGURE_DEPENDS *.cpp *.h)
target_sources(minicraft-plus PRIVATE ${DEV_MOD_SOURCES})
target_include_directories(minicraft-plus PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/..)
target_link_libraries(minicraft-plus PRIVATE imgui)
