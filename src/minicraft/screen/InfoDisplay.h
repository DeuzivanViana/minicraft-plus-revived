#pragma once

#include "minicraft/screen/Display.h"
#include "runtime/Runtime.h"

namespace minicraft {

class InputHandler;

class InfoDisplay : public Display {
public:
	InfoDisplay();
	void tick(InputHandler* input) override;
	static String getTimeString();
};

} // namespace minicraft
