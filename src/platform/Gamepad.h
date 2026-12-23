#pragma once

#include "runtime/Runtime.h"

namespace platform {

using namespace runtime;

/** Reads the first game controller that is connected. */
class Gamepad {
public:
	static bool init();
	/** Refreshes the state of the buttons and the list of controllers. */
	static void update();
	static int getCount();
	static String getName();
	/** @param button The position of the button in the `ControllerButton` enumeration */
	static bool isButtonPressed(int button);
	/** Returns how much a trigger is pressed, from 0 to 1. */
	static float getTrigger(bool right);
	static bool rumble(float left, float right, int milliseconds);
};

} // namespace platform
