#pragma once

#include "dev/Runtime.h"

#include "platform/Window.h"

namespace dev {

class Editor;

/** Runs Dear ImGui on the window of the game. */
class ImGuiOverlay : public Object, public platform::WindowOverlay {
	Editor* editor;
	SDL_Window* window = nullptr;
	SDL_Renderer* renderer = nullptr;
	int oldWidth = 0, oldHeight = 0; // The size of the window before the editor made it larger
	bool open = false;

public:
	explicit ImGuiOverlay(Editor* editor) : editor(editor) {}
	void attached(SDL_Window* newWindow, SDL_Renderer* newRenderer) override;
	void detached() override;
	bool handleEvent(const SDL_Event& event) override;
	void placeGame(SDL_FRect& area) override;
	void draw() override;

private:
	void setOpen(bool newOpen);
};

} // namespace dev
