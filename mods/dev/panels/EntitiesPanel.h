#pragma once

#include "dev/editor/Selection.h"
#include "dev/editor/Panel.h"

#include <imgui.h>

namespace dev {

class EntitiesPanel : public Panel {
	Selection* selection;
	ImGuiTextFilter filter;
	bool particles = false;

public:
	explicit EntitiesPanel(Selection* selection) : selection(selection) {}
	const char* getTitle() override { return "Entities"; }
	Place getPlace() override { return LEFT; }
	void draw(SDL_Renderer* renderer) override;
};

} // namespace dev
