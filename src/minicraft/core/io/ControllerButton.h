#pragma once

#include "runtime/Runtime.h"

namespace minicraft {

/**
 * The buttons of a game controller, listed in the same order as the SDL gamepad buttons.
 */
class ControllerButton : public Enum {
public:
	/** The ordinals of the constants, to be used in switch statements. */
	enum Ordinal {
		ORD_A,
		ORD_B,
		ORD_X,
		ORD_Y,
		ORD_BACK,
		ORD_GUIDE,
		ORD_START,
		ORD_LEFTSTICK,
		ORD_RIGHTSTICK,
		ORD_LEFTBUMPER,
		ORD_RIGHTBUMPER,
		ORD_DPAD_UP,
		ORD_DPAD_DOWN,
		ORD_DPAD_LEFT,
		ORD_DPAD_RIGHT,
		ORD_BUTTON_MISC1,
		ORD_BUTTON_PADDLE1,
		ORD_BUTTON_PADDLE2,
		ORD_BUTTON_PADDLE3,
		ORD_BUTTON_PADDLE4,
		ORD_BUTTON_TOUCHPAD,
	};

	static ControllerButton* A;
	static ControllerButton* B;
	static ControllerButton* X;
	static ControllerButton* Y;
	static ControllerButton* BACK;
	static ControllerButton* GUIDE;
	static ControllerButton* START;
	static ControllerButton* LEFTSTICK;
	static ControllerButton* RIGHTSTICK;
	static ControllerButton* LEFTBUMPER;
	static ControllerButton* RIGHTBUMPER;
	static ControllerButton* DPAD_UP;
	static ControllerButton* DPAD_DOWN;
	static ControllerButton* DPAD_LEFT;
	static ControllerButton* DPAD_RIGHT;
	static ControllerButton* BUTTON_MISC1;
	static ControllerButton* BUTTON_PADDLE1;
	static ControllerButton* BUTTON_PADDLE2;
	static ControllerButton* BUTTON_PADDLE3;
	static ControllerButton* BUTTON_PADDLE4;
	static ControllerButton* BUTTON_TOUCHPAD;

	static Array<ControllerButton*> values();
	static ControllerButton* valueOf(String name);

	ControllerButton(String enumName, int enumOrdinal);

	/** Runs the static initializers of this class once. */
	static void initClass();
};

} // namespace minicraft
