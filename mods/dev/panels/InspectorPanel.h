#pragma once

#include "dev/editor/Selection.h"
#include "dev/editor/Panel.h"

namespace dev {

class InspectorPanel : public Panel {
	Selection* selection;

public:
	explicit InspectorPanel(Selection* selection) : selection(selection) {}
	const char* getTitle() override { return "Inspector"; }
	Place getPlace() override { return RIGHT_BOTTOM; }
	void draw(SDL_Renderer* renderer) override;

private:
	void drawEntity(minicraft::Entity* entity);
	void drawTile();
};

} // namespace dev
