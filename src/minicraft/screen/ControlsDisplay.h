#pragma once

#include "minicraft/screen/Display.h"
#include "runtime/Runtime.h"

namespace minicraft {

class InputHandler;
class ListEntry;
class Screen;

class ControlsDisplay : public Display {
	Array<ListEntry*> keyControls;
	Array<ListEntry*> controllerControls;
	Array<ListEntry*> touchControls;
	int displaying = 0; // 0 for keyboard; 1 for controller.

public:
	ControlsDisplay();

private:
	void initKeyControls();
	void initControllerControls();
	void initTouchControls();
	void switchingControls();

public:
	void render(Screen* screen) override;
	void tick(InputHandler* input) override;
};

} // namespace minicraft
