#include "platform/Gamepad.h"

#include "platform/Resources.h"

#include <SDL3/SDL.h>

namespace platform {

static SDL_Gamepad* gamepad = nullptr;

/** Opens the first controller if the current one is missing. */
static void connect() {
	if (gamepad && !SDL_GamepadConnected(gamepad)) {
		SDL_CloseGamepad(gamepad);
		gamepad = nullptr;
	}
	if (gamepad) return;
	int count = 0;
	SDL_JoystickID* ids = SDL_GetGamepads(&count);
	if (ids && count > 0) gamepad = SDL_OpenGamepad(ids[0]);
	SDL_free(ids);
}

bool Gamepad::init() {
	if (!SDL_InitSubSystem(SDL_INIT_GAMEPAD)) return false;
	if (ByteStream* mappings = Resources::open(u"/gamecontrollerdb.txt"_s))
		SDL_AddGamepadMappingsFromIO(SDL_IOFromConstMem(mappings->bytes.data(), static_cast<std::size_t>(mappings->bytes.length)), true);
	connect();
	return true;
}
void Gamepad::update() { connect(); }
int Gamepad::getCount() { return gamepad ? 1 : 0; }
String Gamepad::getName() {
	const char* name = gamepad ? SDL_GetGamepadName(gamepad) : nullptr;
	return name ? String::fromUtf8(std::string(name)) : String();
}
bool Gamepad::isButtonPressed(int button) { return gamepad && SDL_GetGamepadButton(gamepad, static_cast<SDL_GamepadButton>(button)); }
float Gamepad::getTrigger(bool right) {
	if (!gamepad) return 0;
	return static_cast<float>(SDL_GetGamepadAxis(gamepad, right ? SDL_GAMEPAD_AXIS_RIGHT_TRIGGER : SDL_GAMEPAD_AXIS_LEFT_TRIGGER)) / 32767.f;
}
bool Gamepad::rumble(float left, float right, int milliseconds) {
#ifdef SDL_PLATFORM_ANDROID
	return false; // Needs a permission
#endif
	return gamepad && SDL_RumbleGamepad(gamepad, static_cast<Uint16>(left * 0xFFFF), static_cast<Uint16>(right * 0xFFFF), static_cast<Uint32>(milliseconds));
}

} // namespace platform
