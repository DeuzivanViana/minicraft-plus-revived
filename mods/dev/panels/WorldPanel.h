#pragma once

#include "dev/editor/Panel.h"

namespace dev {

class WorldPanel : public Panel {
public:
	const char* getTitle() override { return "World"; }
	Place getPlace() override { return LEFT; }
	void draw(SDL_Renderer* renderer) override;
};

} // namespace dev
