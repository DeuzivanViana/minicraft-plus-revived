#pragma once

#include "minicraft/screen/Display.h"
#include "runtime/Runtime.h"

namespace minicraft {

class InputHandler;

class PauseDisplay : public Display {
public:
	PauseDisplay();
	void init(Display* parent) override;
	void tick(InputHandler* input) override;
};

} // namespace minicraft
