#pragma once

#include "dev/editor/Panel.h"

namespace dev {

class PlayerPanel : public Panel {
	int targetX = 0, targetY = 0; // The block to teleport to
	int potionSeconds = 120;

public:
	const char* getTitle() override { return "Player"; }
	Place getPlace() override { return LEFT; }
	void draw(SDL_Renderer* renderer) override;
};

} // namespace dev
