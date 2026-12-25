#pragma once

#include "platform/Image.h"

struct SDL_Renderer;
struct SDL_Window;
struct SDL_FRect;
union SDL_Event;

namespace platform {

/** Draws on top of the game, at the full resolution of the window. */
class WindowOverlay : public Interface {
public:
	/** Called once, when the overlay is attached to the window. */
	virtual void attached(SDL_Window* window, SDL_Renderer* renderer) = 0;
	/** Called once, when it is taken off again. */
	virtual void detached() = 0;
	/** Returns whether the overlay used the event, which then does not reach the game. */
	virtual bool handleEvent(const SDL_Event& event) = 0;
	/** Can change the area of the window in which the game is about to be drawn. */
	virtual void placeGame(SDL_FRect& area) = 0;
	virtual void draw() = 0;
};

enum class TouchPhase { Down, Move, Up, Cancel };

/** The main game window. */
class Window {
public:
	struct Area {
		int x, y, width, height;
	};

	/** Receives the events of the window. */
	class Listener : public Interface {
	public:
		virtual void keyPressed(int keyCode) = 0;
		virtual void keyReleased(int keyCode) = 0;
		virtual void keyTyped(char16_t c) = 0;
		/** A finger on the touch screen, in pixels of the window. */
		virtual void touch(int64_t finger, TouchPhase phase, float x, float y) = 0;
		/** A real mouse, in pixels of the window. It also moves while no button is down. Only the main and the second button are reported. */
		virtual void mouse(TouchPhase phase, bool isSecondButton, float x, float y) = 0;
		/** Lines that the wheel moved, down is positive. */
		virtual void mouseWheel(int lines) = 0;
		virtual void resized(int width, int height) = 0;
		virtual void closing() = 0;
		/** The game is about to be hidden and can be ended by the system from the return of this function. */
		virtual void enteringBackground() = 0;
	};

	/** Creates the window, which stays hidden until `show` is called. */
	static void create(const String& title, int width, int height, Image* icon, Listener* listener);
	static void show();
	/** Sends the pending events to the listener. */
	static void pollEvents();
	static int getWidth();
	static int getHeight();
	static bool hasFocus();
	static void setFullscreen(bool fullscreen);
	static int getRefreshRate();
	/** Whether the device has a touch screen and usually no keyboard. */
	static bool isTouchDevice();
	/** Treats the mouse as a finger, to try the touch controls on a PC. */
	static void useMouseAsFinger();
	/** The part of the window that no camera covers. */
	static Area getSafeArea();
	/** Opens or closes the keyboard of a touch device, which moves the game up so that it does not cover what is above `bottom`. */
	static void setTyping(bool typing, int bottom);
	/** Opens the keyboard again if the player closed it. */
	static void showKeyboard();
	/**
	 * Shows an image scaled to the given area.
	 * @param controls An image with transparency that covers the whole window, or null
	 * @param background The color of the rest of the window
	 */
	static void present(Image* image, Area area, Image* controls, int background);
	/** Attaches an overlay to the window, which must have been created, in the place of the one before. With null there is none. */
	static void setOverlay(WindowOverlay* overlay);
};

class KeyNames {
public:
	/** Returns the name of a key as it is stored in the settings, or null if the key is unknown. */
	static String get(int keyCode);
};

} // namespace platform
