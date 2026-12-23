#pragma once

#include "dev/editor/Panel.h"

namespace dev {

class PerformancePanel : public Panel {
	static constexpr int HISTORY = 240;

	float frameTimes[HISTORY] = {}; // In milliseconds
	int nextFrame = 0;
	int frames = 0; // How many of the times were measured

public:
	const char* getTitle() override { return "Performance"; }
	Place getPlace() override { return BOTTOM; }
	bool needsWorld() override { return false; }
	void draw(SDL_Renderer* renderer) override;
};

} // namespace dev
