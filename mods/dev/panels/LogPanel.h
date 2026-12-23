#pragma once

#include "dev/editor/Panel.h"

#include <imgui.h>

namespace dev {

class LogPanel : public Panel {
	ImGuiTextFilter filter;
	int minimumLevel = 1; // Hides less important messages

public:
	const char* getTitle() override { return "Log"; }
	Place getPlace() override { return BOTTOM; }
	bool needsWorld() override { return false; }
	void draw(SDL_Renderer* renderer) override;
};

} // namespace dev
