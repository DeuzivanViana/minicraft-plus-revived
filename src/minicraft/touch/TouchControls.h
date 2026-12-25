#pragma once

#include "minicraft/touch/TouchLayout.h"
#include "platform/Platform.h"
#include "runtime/Runtime.h"

namespace minicraft {

class Display;
class ListEntry;

/** An action of a display that has no button of its own on a phone, like deleting a world. */
class TouchAction : public Object {
public:
	/** The localization key of the text of the button. */
	String label;
	/** The action or key of `InputHandler`. More than one are separated by a space and pressed together. */
	String action;
	/** What the button does instead when it is held, or null. */
	String heldAction;

	TouchAction(String label, String action, String heldAction = nullptr) : label(label), action(action), heldAction(heldAction) {}
};

/**
 * The buttons on the screen of a phone. They press the actions of `InputHandler`, so the game does not know about them,
 * and touches in a menu select and confirm its entries.
 */
class TouchControls {
	TouchControls();

public:
	/** Whether the device has a touch screen, which adds the buttons and their settings. */
	static bool isAvailable();
	static void setAvailable(bool available);
	/** Whether the buttons are shown. A controller hides them until the next touch. */
	static bool isVisible();
	static void controllerUsed();
	/** Whether the last input was a touch, so that the texts name the buttons on the screen. */
	static bool isInUse();
	/** The name of the button on the screen for an action, or null. */
	static String getMapping(String action);
	/** What a tap at this height does while no menu is open, or null. */
	static String getTapAction(int y);

	/** Places everything for the size of the window and the settings. */
	static void update(int windowWidth, int windowHeight, TouchLayout::Insets cutouts);
	static const TouchLayout& getLayout();
	/** The space that the buttons take from the status texts at the top right, in pixels of the game. */
	static int getTopRightInset();

	/** Receives a touch in pixels of the window. */
	static void touch(int64_t finger, platform::TouchPhase phase, float x, float y);
	/** Receives the mouse in pixels of the window. */
	static void mouse(platform::TouchPhase phase, bool isSecondButton, float x, float y);
	/** Presses and releases the actions, before the tick of the input. */
	static void tick();
	static void releaseAll();
	/** Whether the keyboard of the phone is needed. */
	static bool isTyping();

	/** Adds the settings of the buttons to a menu, if the device has a touch screen. */
	static void addSettings(List<ListEntry*>* entries);

	/** Draws the buttons on the grid of the layout. The rest of the image is transparent. */
	static platform::Image* render();
};

} // namespace minicraft
