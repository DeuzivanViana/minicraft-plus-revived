#include "minicraft/core/ClassRegistry.h"
#include "minicraft/core/CrashHandler.h"
#include "minicraft/core/Game.h"

#include <SDL3/SDL.h>

#include <cstdlib>

static void run(int argc, char** argv) {
	using namespace minicraft;

#ifdef SDL_PLATFORM_ANDROID
	setenv("HOME", SDL_GetAndroidInternalStoragePath(), 1); // The worlds are in the folder of the app.
#endif
	initializeMemory();
	SDL_SetAppMetadata("Minicraft Plus", nullptr, nullptr);
	try {
		registerClasses();
		initializeCoreClasses();

		Array<String> args(argc > 0 ? argc - 1 : 0);
		for (int i = 0; i < args.length; i++) args[i] = String::fromUtf8(std::string(argv[i + 1]));
		Game::main(args);
	} catch (Throwable* error) {
		CrashHandler::crashHandle(error);
	}
}

#include <SDL3/SDL_main.h> // Is here because it renames everything called "main"

int main(int argc, char** argv) {
	run(argc, argv);
	return 0;
}
