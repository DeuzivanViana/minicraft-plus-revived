#include "minicraft/core/ClassRegistry.h"
#include "minicraft/core/CrashHandler.h"
#include "minicraft/core/Game.h"

#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>

int main(int argc, char** argv) {
	using namespace minicraft;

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
	return 0;
}
