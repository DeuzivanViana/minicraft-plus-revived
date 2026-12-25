#include "minicraft/core/Initializer.h"

#include "minicraft/core/CrashHandler.h"
#include "minicraft/core/Renderer.h"
#include "minicraft/core/Updater.h"
#include "minicraft/core/io/FileHandler.h"
#include "minicraft/core/io/InputHandler.h"
#include "minicraft/core/io/Localization.h"
#include "minicraft/entity/furniture/Bed.h"
#include "minicraft/entity/mob/Player.h"
#include "minicraft/mod/Mod.h"
#include "minicraft/multiplayer/Client.h"
#include "minicraft/multiplayer/Host.h"
#include "minicraft/saveload/Save.h"
#include "minicraft/saveload/SaveWriter.h"
#include "minicraft/screen/LoadingDisplay.h"
#include "minicraft/screen/PauseDisplay.h"
#include "minicraft/screen/WorldSelectDisplay.h"
#include "minicraft/touch/TouchControls.h"
#include "minicraft/util/Logging.h"
#include "platform/Platform.h"

namespace minicraft {

int Initializer::fra = 0;
int Initializer::tik = 0;

Initializer::Initializer() {}

int Initializer::getCurFps() {
	return fra;
}

void Initializer::parseArgs(Array<String> args) {
	// Parses command line arguments
	String saveDir = nullptr;
	for (int i = 0; i < args.length; i++) {
		if (args[i].equalsIgnoreCase(u"--savedir"_s) && i + 1 < args.length) {
			i++;
			saveDir = args[i];
		} else if (args[i].equalsIgnoreCase(u"--fullscreen"_s)) {
			Updater::FULLSCREEN = true;
		} else if (args[i].equalsIgnoreCase(u"--debug-log-time"_s)) {
			Logging::logTime = true;
		} else if (args[i].equalsIgnoreCase(u"--debug-log-thread"_s)) {
			Logging::logThread = true;
		} else if (args[i].equalsIgnoreCase(u"--debug-log-trace"_s)) {
			Logging::logTrace = true;
		} else if (args[i].equalsIgnoreCase(u"--debug-level"_s)) {
			Logging::logLevel = true;
		} else if (args[i].equalsIgnoreCase(u"--debug-filelog-full"_s)) {
			Logging::fileLogFull = true;
		} else if (args[i].equalsIgnoreCase(u"--touch"_s)) {
			platform::Window::useMouseAsFinger();
			TouchControls::setAvailable(true);
		} else if (args[i].equalsIgnoreCase(u"--debug-locale"_s)) {
			Localization::isDebugLocaleEnabled = true;
		} else if (args[i].equalsIgnoreCase(u"--debug-unloc-tracing"_s)) {
			Localization::unlocalizedStringTracing = true;
		}
	}
	FileHandler::determineGameDir(saveDir);
	LogSettings::apply({Logging::logTime, Logging::logThread, Logging::logTrace, Logging::fileLogFull}, gameDir);
}

void Initializer::run() {
	int64_t lastTick = System::nanoTime();
	int64_t lastRender = System::nanoTime();
	double unprocessed = 0;
	int frames = 0;
	int ticks = 0;
	int64_t lastTimer1 = System::currentTimeMillis();

	constexpr double MAX_DELAY = 0.5; // In seconds

	while (running) {
		platform::Window::pollEvents();
		platform::Timer::pollAll();

		int64_t now = System::nanoTime();
		double nsPerTick = 1E9 / Updater::normSpeed; // Nanosecs per sec divided by ticks per sec = nanosecs per tick
		if (currentDisplay == nullptr || Host::hasGuests()) {
			nsPerTick /= Updater::gamespeed;
		}
		unprocessed += (now - lastTick) / nsPerTick; // Figures out the unprocessed time between now and lastTick.
		lastTick = now;
		unprocessed = Math::min(unprocessed, MAX_DELAY * 1E9 / nsPerTick); // The game does not run fast to catch up after a long stop.
		while (unprocessed >= 1) { // If there is unprocessed time, then tick.
			unprocessed--;
			if (!ModLoader::beforeTick())
				continue;
			ticks++;
			Updater::tick(); // Calls the tick method (in which it calls the other tick methods throughout the code.
			ModLoader::afterTick();
		}

		now = System::nanoTime();
		if (now >= lastRender + 1E9 / MAX_FPS / 1.01) {
			frames++;
			lastRender = now;
			Renderer::render();
			Host::render();
		}

		try {
			int64_t curNano = System::nanoTime();
			int64_t untilNextTick = toLong(lastTick + nsPerTick - curNano);
			int64_t untilNextFrame = toLong(lastRender + 1E9 / MAX_FPS - curNano);
			if (untilNextTick > 1E3 && untilNextFrame > 1E3) {
				double timeToWait = Math::min(untilNextTick, untilNextFrame) / 1.2; // in nanosecond

				Thread::sleep(toLong(Math::floor(timeToWait / 1E6)), toInt(std::fmod(timeToWait - Math::floor(timeToWait), 1E6)));
			}
		} catch (InterruptedException* ignored) {
			(void)ignored;
		}

		if (System::currentTimeMillis() - lastTimer1 > 1000) { //updates every 1 second
			int64_t interval = System::currentTimeMillis() - lastTimer1;
			lastTimer1 = System::currentTimeMillis(); // Adds a second to the timer

			fra = (int)Math::round(frames * 1000.0 / interval); // Saves total frames in last second
			tik = (int)Math::round(ticks * 1000.0 / interval);  // Saves total ticks in last second
			frames = 0;                                         // Resets frames
			ticks = 0;                                          // Resets ticks; ie, frames and ticks only are per second
		}
	}
	Host::stop();
	Client::disconnect();
}

void Initializer::createAndDisplayFrame() {
	platform::Image* logo = nullptr;
	try {
		logo = platform::ImageFile::read(platform::Resources::open(u"/resources/logo.png"_s)); // Load the window logo
	} catch (IOException* e) {
		(void)e;
		CrashHandler::errorHandle(e);
	}

	platform::Window::create(
		NAME, toInt(Renderer::WIDTH * Renderer::SCALE), toInt(Renderer::HEIGHT * Renderer::SCALE), logo, new Initializer::WindowHandler());
}

void Initializer::launchWindow() {
	if (platform::Window::isTouchDevice()) {
		TouchControls::setAvailable(true);
	}
	platform::Window::show();
}

void Initializer::WindowHandler::keyPressed(int keyCode) {
	input->keyPressed(keyCode);
}

void Initializer::WindowHandler::keyReleased(int keyCode) {
	input->keyReleased(keyCode);
}

void Initializer::WindowHandler::keyTyped(char16_t c) {
	input->keyTyped(c);
}

void Initializer::WindowHandler::touch(int64_t finger, platform::TouchPhase phase, float x, float y) {
	TouchControls::touch(finger, phase, x, y);
}

void Initializer::WindowHandler::mouse(platform::TouchPhase phase, bool isSecondButton, float x, float y) {
	TouchControls::mouse(phase, isSecondButton, x, y);
}

void Initializer::WindowHandler::mouseWheel(int lines) {
	Display* display = getDisplay();
	if (display != nullptr && display->usesPointer()) {
		display->scroll(lines);
	}
}

void Initializer::WindowHandler::resized(int w, int h) {
	Renderer::resize();
}

void Initializer::WindowHandler::closing() {
	Logging::GAMEHANDLER->info(box(u"Window closing"_s));
	quit();
}

void Initializer::WindowHandler::enteringBackground() {
	input->releaseAll();
	bool isWorldComplete = Renderer::readyToRenderGameplay && !instanceOf<LoadingDisplay>(currentDisplay);
	if (isWorldComplete && !gameOver && (!player->isRemoved() || Bed::inBed(player)) && player->health > 0) {
		new Save(WorldSelectDisplay::getWorldName(), false);
		if (currentDisplay == nullptr) {
			setDisplay(new PauseDisplay());
		}
	}
	SaveWriter::waitUntilIdle();
}

} // namespace minicraft
