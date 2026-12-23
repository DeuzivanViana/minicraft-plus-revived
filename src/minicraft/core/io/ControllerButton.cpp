#include "minicraft/core/io/ControllerButton.h"

namespace minicraft {

ControllerButton* ControllerButton::A = nullptr;
ControllerButton* ControllerButton::B = nullptr;
ControllerButton* ControllerButton::X = nullptr;
ControllerButton* ControllerButton::Y = nullptr;
ControllerButton* ControllerButton::BACK = nullptr;
ControllerButton* ControllerButton::GUIDE = nullptr;
ControllerButton* ControllerButton::START = nullptr;
ControllerButton* ControllerButton::LEFTSTICK = nullptr;
ControllerButton* ControllerButton::RIGHTSTICK = nullptr;
ControllerButton* ControllerButton::LEFTBUMPER = nullptr;
ControllerButton* ControllerButton::RIGHTBUMPER = nullptr;
ControllerButton* ControllerButton::DPAD_UP = nullptr;
ControllerButton* ControllerButton::DPAD_DOWN = nullptr;
ControllerButton* ControllerButton::DPAD_LEFT = nullptr;
ControllerButton* ControllerButton::DPAD_RIGHT = nullptr;
ControllerButton* ControllerButton::BUTTON_MISC1 = nullptr;
ControllerButton* ControllerButton::BUTTON_PADDLE1 = nullptr;
ControllerButton* ControllerButton::BUTTON_PADDLE2 = nullptr;
ControllerButton* ControllerButton::BUTTON_PADDLE3 = nullptr;
ControllerButton* ControllerButton::BUTTON_PADDLE4 = nullptr;
ControllerButton* ControllerButton::BUTTON_TOUCHPAD = nullptr;

Array<ControllerButton*> ControllerButton::values() {
	return {A, B, X, Y, BACK, GUIDE, START, LEFTSTICK, RIGHTSTICK, LEFTBUMPER, RIGHTBUMPER, DPAD_UP, DPAD_DOWN, DPAD_LEFT, DPAD_RIGHT,
		BUTTON_MISC1, BUTTON_PADDLE1, BUTTON_PADDLE2, BUTTON_PADDLE3, BUTTON_PADDLE4, BUTTON_TOUCHPAD};
}

ControllerButton* ControllerButton::valueOf(String name) {
	return enumValueOf(values(), name);
}

void ControllerButton::initClass() {
	static bool initialized = false;
	if (initialized)
		return;
	initialized = true;

	A = new ControllerButton(u"A"_s, 0);
	B = new ControllerButton(u"B"_s, 1);
	X = new ControllerButton(u"X"_s, 2);
	Y = new ControllerButton(u"Y"_s, 3);
	BACK = new ControllerButton(u"BACK"_s, 4);
	GUIDE = new ControllerButton(u"GUIDE"_s, 5);
	START = new ControllerButton(u"START"_s, 6);
	LEFTSTICK = new ControllerButton(u"LEFTSTICK"_s, 7);
	RIGHTSTICK = new ControllerButton(u"RIGHTSTICK"_s, 8);
	LEFTBUMPER = new ControllerButton(u"LEFTBUMPER"_s, 9);
	RIGHTBUMPER = new ControllerButton(u"RIGHTBUMPER"_s, 10);
	DPAD_UP = new ControllerButton(u"DPAD_UP"_s, 11);
	DPAD_DOWN = new ControllerButton(u"DPAD_DOWN"_s, 12);
	DPAD_LEFT = new ControllerButton(u"DPAD_LEFT"_s, 13);
	DPAD_RIGHT = new ControllerButton(u"DPAD_RIGHT"_s, 14);
	BUTTON_MISC1 = new ControllerButton(u"BUTTON_MISC1"_s, 15);
	BUTTON_PADDLE1 = new ControllerButton(u"BUTTON_PADDLE1"_s, 16);
	BUTTON_PADDLE2 = new ControllerButton(u"BUTTON_PADDLE2"_s, 17);
	BUTTON_PADDLE3 = new ControllerButton(u"BUTTON_PADDLE3"_s, 18);
	BUTTON_PADDLE4 = new ControllerButton(u"BUTTON_PADDLE4"_s, 19);
	BUTTON_TOUCHPAD = new ControllerButton(u"BUTTON_TOUCHPAD"_s, 20);
}

ControllerButton::ControllerButton(String enumName, int enumOrdinal) : Enum(enumName, enumOrdinal) {}

} // namespace minicraft
