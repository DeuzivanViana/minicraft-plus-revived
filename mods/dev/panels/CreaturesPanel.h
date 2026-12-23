#pragma once

#include "dev/editor/MouseTool.h"
#include "dev/editor/Panel.h"

namespace dev {

class CreaturesPanel : public Panel {
	MouseTool* tool; // Keeps what is chosen here

public:
	explicit CreaturesPanel(MouseTool* tool) : tool(tool) {}
	const char* getTitle() override { return "Creatures"; }
	Place getPlace() override { return RIGHT; }
	void draw(SDL_Renderer* renderer) override;
};

} // namespace dev
