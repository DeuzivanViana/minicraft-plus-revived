#pragma once

#include "dev/editor/Panel.h"

namespace dev {

class ModsPanel : public Panel {
public:
	const char* getTitle() override { return "Mods"; }
	Place getPlace() override { return BOTTOM; }
	bool needsWorld() override { return false; }
	void draw(SDL_Renderer* renderer) override;
};

} // namespace dev
