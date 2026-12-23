#pragma once

#include "dev/editor/Panel.h"
#include "dev/editor/ItemIcons.h"

#include <imgui.h>

namespace dev {

class ItemsPanel : public Panel {
	ItemIcons* icons = new ItemIcons();
	ImGuiTextFilter filter;
	int amount = 1;
	int selected = -1;
	bool loaded = false;

public:
	const char* getTitle() override { return "Items"; }
	Place getPlace() override { return RIGHT; }
	void draw(SDL_Renderer* renderer) override;

private:
	/** Returns a new copy of the selected item. */
	static minicraft::Item* createItem(int index, int amount);
};

} // namespace dev
