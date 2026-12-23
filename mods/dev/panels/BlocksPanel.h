#pragma once

#include "dev/editor/MouseTool.h"
#include "dev/editor/Panel.h"

#include <imgui.h>

namespace dev {

class BlocksPanel : public Panel {
	MouseTool* tool; // Keeps what is chosen here
	ImGuiTextFilter filter;

public:
	explicit BlocksPanel(MouseTool* tool) : tool(tool) {}
	const char* getTitle() override { return "Blocks"; }
	Place getPlace() override { return RIGHT; }
	void draw(SDL_Renderer* renderer) override;
};

} // namespace dev
