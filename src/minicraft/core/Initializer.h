#pragma once

#include "minicraft/core/Game.h"
#include "platform/Platform.h"
#include "runtime/Runtime.h"

namespace minicraft {

class Initializer : public Game {
public:
	class WindowHandler;

private:
	Initializer();

public:
	static int fra; // These store the number of frames and ticks in the previous second; used for fps, at least.
	static int tik; // These store the number of frames and ticks in the previous second; used for fps, at least.
	static int getCurFps();
	static void parseArgs(Array<String> args);

	/**
	 * This is the main loop that runs the game. It:
	 * -keeps track of the amount of time that has passed
	 * -fires the ticks needed to run the game
	 * -fires the command to render out the screen.
	 */
	static void run();

	/**
	 * Receives the events of the game window.
	 */
	class WindowHandler : public Object, public platform::Window::Listener {
	public:
		void keyPressed(int keyCode) override;
		void keyReleased(int keyCode) override;
		void keyTyped(char16_t c) override;
		void touch(int64_t finger, platform::TouchPhase phase, float x, float y) override;
		void mouse(platform::TouchPhase phase, bool isSecondButton, float x, float y) override;
		void mouseWheel(int lines) override;
		void resized(int w, int h) override;
		void closing() override;
		void enteringBackground() override;
	};

	// Creates the window that the game appears in.
	static void createAndDisplayFrame();

	/**
	 * Launching the main window.
	 */
	static void launchWindow();
};

} // namespace minicraft
