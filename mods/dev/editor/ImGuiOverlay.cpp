#include "dev/editor/ImGuiOverlay.h"

#include "dev/editor/Editor.h"

#include "dev/editor/Panel.h"

#include "dev/game/Simulation.h"

#include "minicraft/core/Game.h"

#include <SDL3/SDL.h>
#include <imgui.h>
#include <imgui_impl_sdl3.h>
#include <imgui_impl_sdlrenderer3.h>

namespace dev {

void ImGuiOverlay::attached(SDL_Window* newWindow, SDL_Renderer* newRenderer) {
	window = newWindow;
	renderer = newRenderer;
	IMGUI_CHECKVERSION();
	ImGui::CreateContext();
	static const std::string layoutFile = (minicraft::Game::gameDir + u"/dev-mod.ini"_s).toUtf8();
	ImGui::GetIO().IniFilename = layoutFile.c_str();
	ImGui::GetIO().ConfigFlags |= ImGuiConfigFlags_DockingEnable;
	ImGui::StyleColorsDark();
	// The default fields can hardly be told from the background.
	ImGui::GetStyle().Colors[ImGuiCol_FrameBg] = ImVec4(.24f, .27f, .32f, 1);
	ImGui::GetStyle().Colors[ImGuiCol_FrameBgHovered] = ImVec4(.3f, .36f, .45f, 1);
	float scale = SDL_GetWindowDisplayScale(window);
	if (scale > 1) {
		ImGui::GetStyle().ScaleAllSizes(scale);
		ImGui::GetStyle().FontScaleDpi = scale;
	}
	ImGui_ImplSDL3_InitForSDLRenderer(window, renderer);
	ImGui_ImplSDLRenderer3_Init(renderer);
	// The game keeps the text input of SDL on all the time, so ImGui must not turn it off.
	ImGui::GetPlatformIO().Platform_SetImeDataFn = nullptr;
}

void ImGuiOverlay::detached() {
	if (open)
		setOpen(false);
	ImGui_ImplSDLRenderer3_Shutdown();
	ImGui_ImplSDL3_Shutdown();
	ImGui::DestroyContext(); // Also writes the layout of the panels.
}

bool ImGuiOverlay::handleEvent(const SDL_Event& event) {
	if (event.type == SDL_EVENT_KEY_DOWN && event.key.key == SDLK_F10) {
		if (!event.key.repeat)
			setOpen(!open);
		return true;
	}
	if (!open)
		return false;
	if (event.type == SDL_EVENT_KEY_DOWN && event.key.key == SDLK_F5) {
		if (!event.key.repeat)
			Simulation::setPaused(!Simulation::isPaused());
		return true;
	}
	if (event.type == SDL_EVENT_KEY_DOWN && event.key.key == SDLK_F6) {
		Simulation::step();
		return true;
	}

	ImGui_ImplSDL3_ProcessEvent(&event);
	// The game still receives the keys that are released, or they would stay pressed for it.
	return ImGui::GetIO().WantTextInput && (event.type == SDL_EVENT_KEY_DOWN || event.type == SDL_EVENT_TEXT_INPUT);
}

void ImGuiOverlay::setOpen(bool newOpen) {
	open = newOpen;
	if (SDL_GetWindowFlags(window) & (SDL_WINDOW_MAXIMIZED | SDL_WINDOW_FULLSCREEN))
		return;
	if (!open) {
		if (oldWidth)
			SDL_SetWindowSize(window, oldWidth, oldHeight);
		oldWidth = 0;
		return;
	}

	// The panels need more room than the window has at first.
	int width = 0, height = 0;
	SDL_GetWindowSize(window, &width, &height);
	SDL_Rect screen;
	if (!SDL_GetDisplayUsableBounds(SDL_GetDisplayForWindow(window), &screen))
		return;
	int newWidth = SDL_max(width, SDL_min(1440, screen.w * 9 / 10)), newHeight = SDL_max(height, SDL_min(860, screen.h * 9 / 10));
	if (newWidth == width && newHeight == height)
		return;
	oldWidth = width;
	oldHeight = height;
	SDL_SetWindowSize(window, newWidth, newHeight);
	SDL_SetWindowPosition(window, screen.x + (screen.w - newWidth) / 2, screen.y + (screen.h - newHeight) / 2);
}

void ImGuiOverlay::placeGame(SDL_FRect& area) {
	if (open)
		editor->placeGame(area);
}

void ImGuiOverlay::draw() {
	if (!open)
		return;
	ImGui_ImplSDLRenderer3_NewFrame();
	ImGui_ImplSDL3_NewFrame();
	ImGui::NewFrame();
	bool keepOpen = true;
	editor->draw(renderer, keepOpen);
	ImGui::Render();
	ImGui_ImplSDLRenderer3_RenderDrawData(ImGui::GetDrawData(), renderer);
	if (!keepOpen)
		setOpen(false);
}

} // namespace dev
