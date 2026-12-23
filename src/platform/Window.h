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
	/** Returns whether the overlay used the event, which then does not reach the game. */
	virtual bool handleEvent(const SDL_Event& event) = 0;
	/** Can change the area of the window in which the game is about to be drawn. */
	virtual void placeGame(SDL_FRect& area) = 0;
	virtual void draw() = 0;
};

/** The main game window. */
class Window {
public:
	/** Receives the events of the window. */
	class Listener : public Interface {
	public:
		virtual void keyPressed(int keyCode) = 0;
		virtual void keyReleased(int keyCode) = 0;
		virtual void keyTyped(char16_t c) = 0;
		virtual void resized(int width, int height) = 0;
		virtual void closing() = 0;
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
	/** Shows an image scaled to the given area. The rest of the window is black. */
	static void present(Image* image, int x, int y, int width, int height);
	/** Attaches an overlay to the window, which must have been created. */
	static void setOverlay(WindowOverlay* overlay);
};

class KeyNames {
public:
	/** Returns the name of a key as it is stored in the settings, or null if the key is unknown. */
	static String get(int keyCode);
};

} // namespace platform
