#include "platform/Window.h"

#include <SDL3/SDL.h>

namespace platform {

static SDL_Window* window = nullptr;
static SDL_Renderer* renderer = nullptr;

/** An image on the graphics card, which is created again when the size changes. */
struct Texture {
	SDL_Texture* texture = nullptr;
	int width = 0, height = 0;

	SDL_Texture* update(Image* image, SDL_PixelFormat format) {
		if (!texture || width != image->getWidth() || height != image->getHeight()) {
			if (texture) SDL_DestroyTexture(texture);
			width = image->getWidth();
			height = image->getHeight();
			texture = SDL_CreateTexture(renderer, format, SDL_TEXTUREACCESS_STREAMING, width, height);
			if (texture) SDL_SetTextureScaleMode(texture, SDL_SCALEMODE_NEAREST);
		}
		if (texture) SDL_UpdateTexture(texture, nullptr, image->getPixels().data(), width * 4);
		return texture;
	}
};

static Texture gameTexture, controlsTexture;
static bool typing = false;
static Window::Listener* listener = nullptr;
static WindowOverlay* overlay = nullptr;

[[noreturn]] static void fail(const String& message) { throw new RuntimeException(message + u": "_s + String::fromUtf8(std::string(SDL_GetError()))); }

/** The only way to act before the system stops the game, which would be too late when the event is polled. */
static bool SDLCALL watchEvents(void*, SDL_Event* event) {
	if (event->type == SDL_EVENT_WILL_ENTER_BACKGROUND) listener->enteringBackground();
	return true;
}

void Window::create(const String& title, int width, int height, Image* icon, Listener* newListener) {
	listener = newListener;
	SDL_SetHint(SDL_HINT_ORIENTATIONS, "LandscapeLeft LandscapeRight");
	SDL_SetHint(SDL_HINT_ANDROID_TRAP_BACK_BUTTON, "1"); // Is a key instead, which pauses the game
	if (!SDL_InitSubSystem(SDL_INIT_VIDEO)) fail(u"The video system could not be started"_s);
	const SDL_WindowFlags flags = SDL_WINDOW_RESIZABLE | (isTouchDevice() ? SDL_WINDOW_FULLSCREEN : SDL_WINDOW_HIDDEN);
	SDL_AddEventWatch(watchEvents, nullptr);
	if (!SDL_CreateWindowAndRenderer(title.toUtf8().c_str(), width, height, flags, &window, &renderer)) fail(u"The window could not be created"_s);
	SDL_SetWindowPosition(window, SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED);
	if (icon) {
		SDL_Surface* surface = SDL_CreateSurfaceFrom(icon->getWidth(), icon->getHeight(), SDL_PIXELFORMAT_ARGB8888, icon->getPixels().data(), icon->getWidth() * 4);
		SDL_SetWindowIcon(window, surface);
		SDL_DestroySurface(surface);
	}
}

void Window::show() {
	SDL_ShowWindow(window);
	SDL_RaiseWindow(window);
	if (!isTouchDevice()) SDL_StartTextInput(window); // Would open the keyboard of a phone
	listener->resized(getWidth(), getHeight());
}

static bool mouseIsFinger = false;

/** Returns the character that a key without text types, or zero. */
static char16_t controlCharacter(SDL_Keycode key) {
	switch (key) {
		case SDLK_RETURN: case SDLK_KP_ENTER: return u'\n';
		case SDLK_BACKSPACE: return u'\b';
		case SDLK_TAB: return u'\t';
		case SDLK_ESCAPE: return u'\x1B';
		case SDLK_DELETE: return u'\x7F';
		default: return 0;
	}
}

static void sendTouch(const SDL_TouchFingerEvent& event, TouchPhase phase) {
	if (SDL_GetTouchDeviceType(event.touchID) != SDL_TOUCH_DEVICE_DIRECT && event.touchID != SDL_MOUSE_TOUCHID) return; // A touchpad
	listener->touch(static_cast<int64_t>(event.fingerID), phase, event.x * Window::getWidth(), event.y * Window::getHeight());
}

static void sendMouse(TouchPhase phase, bool isSecondButton, float x, float y) {
	if (mouseIsFinger) return;
	const float density = SDL_GetWindowPixelDensity(window);
	listener->mouse(phase, isSecondButton, x * density, y * density);
}

void Window::pollEvents() {
	SDL_Event event;
	while (SDL_PollEvent(&event)) {
		if (overlay && overlay->handleEvent(event)) continue;
		switch (event.type) {
			case SDL_EVENT_QUIT: listener->closing(); break;
			case SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED: listener->resized(event.window.data1, event.window.data2); break;
			case SDL_EVENT_KEY_DOWN:
				listener->keyPressed(static_cast<int>(event.key.key));
				if (char16_t c = controlCharacter(event.key.key)) listener->keyTyped(c);
				break;
			case SDL_EVENT_KEY_UP: listener->keyReleased(static_cast<int>(event.key.key)); break;
			case SDL_EVENT_TEXT_INPUT:
				for (char16_t c : String::fromUtf8(std::string(event.text.text)).toCharArray()) listener->keyTyped(c);
				break;
			case SDL_EVENT_MOUSE_BUTTON_DOWN:
			case SDL_EVENT_MOUSE_BUTTON_UP:
				if (event.button.which != SDL_TOUCH_MOUSEID && (event.button.button == SDL_BUTTON_LEFT || event.button.button == SDL_BUTTON_RIGHT)) {
					sendMouse(event.button.down ? TouchPhase::Down : TouchPhase::Up, event.button.button == SDL_BUTTON_RIGHT, event.button.x, event.button.y);
				}
				break;
			case SDL_EVENT_MOUSE_MOTION:
				if (event.motion.which != SDL_TOUCH_MOUSEID) sendMouse(TouchPhase::Move, false, event.motion.x, event.motion.y);
				break;
			case SDL_EVENT_MOUSE_WHEEL:
				if (event.wheel.which != SDL_TOUCH_MOUSEID) {
					const float up = event.wheel.direction == SDL_MOUSEWHEEL_FLIPPED ? -event.wheel.y : event.wheel.y;
					if (up != 0) listener->mouseWheel(up > 0 ? -1 : 1);
				}
				break;
			case SDL_EVENT_FINGER_DOWN: sendTouch(event.tfinger, TouchPhase::Down); break;
			case SDL_EVENT_FINGER_MOTION: sendTouch(event.tfinger, TouchPhase::Move); break;
			case SDL_EVENT_FINGER_UP: sendTouch(event.tfinger, TouchPhase::Up); break;
			case SDL_EVENT_FINGER_CANCELED: sendTouch(event.tfinger, TouchPhase::Cancel); break;
			default: break;
		}
	}
}

int Window::getWidth() {
	int width = 0;
	SDL_GetWindowSizeInPixels(window, &width, nullptr);
	return width;
}
int Window::getHeight() {
	int height = 0;
	SDL_GetWindowSizeInPixels(window, nullptr, &height);
	return height;
}
bool Window::hasFocus() { return (SDL_GetWindowFlags(window) & SDL_WINDOW_INPUT_FOCUS) != 0; }
void Window::setFullscreen(bool fullscreen) { SDL_SetWindowFullscreen(window, fullscreen); }

bool Window::isTouchDevice() {
#ifdef SDL_PLATFORM_ANDROID
	return true;
#else
	return false;
#endif
}
void Window::useMouseAsFinger() {
	mouseIsFinger = true;
	SDL_SetHint(SDL_HINT_MOUSE_TOUCH_EVENTS, "1");
}

Window::Area Window::getSafeArea() {
	SDL_Rect safe {};
	int width = 0, height = 0;
	SDL_GetWindowSize(window, &width, &height);
	if (!SDL_GetWindowSafeArea(window, &safe) || width <= 0 || height <= 0) return {0, 0, getWidth(), getHeight()};
	return {safe.x * getWidth() / width, safe.y * getHeight() / height, safe.w * getWidth() / width, safe.h * getHeight() / height};
}

void Window::setTyping(bool newTyping, int bottom) {
	if (!isTouchDevice() || typing == newTyping) return;
	typing = newTyping;
	const SDL_Rect area {0, std::max(0, bottom - 1), getWidth(), 1};
	SDL_SetTextInputArea(window, &area, 0);
	if (typing) showKeyboard();
	else SDL_StopTextInput(window);
}

void Window::showKeyboard() {
	if (!isTouchDevice()) return;
	if (SDL_TextInputActive(window) && !SDL_ScreenKeyboardShown(window)) SDL_StopTextInput(window);
	SDL_StartTextInput(window);
}

int Window::getRefreshRate() {
	if (!SDL_InitSubSystem(SDL_INIT_VIDEO)) fail(u"The video system could not be started"_s);
	const SDL_DisplayMode* mode = SDL_GetDesktopDisplayMode(SDL_GetPrimaryDisplay());
	return mode ? static_cast<int>(mode->refresh_rate + 0.5f) : 0;
}

void Window::present(Image* image, Area place, Image* controls, int background) {
	SDL_Texture* game = gameTexture.update(image, SDL_PIXELFORMAT_XRGB8888);
	if (!game) fail(u"The screen could not be created"_s);
	SDL_SetRenderDrawColor(renderer, background >> 16 & 0xFF, background >> 8 & 0xFF, background & 0xFF, 255);
	SDL_RenderClear(renderer);
	SDL_FRect area {static_cast<float>(place.x), static_cast<float>(place.y), static_cast<float>(place.width), static_cast<float>(place.height)};
	if (overlay) overlay->placeGame(area);
	SDL_RenderTexture(renderer, game, nullptr, &area);
	if (controls) {
		SDL_Texture* buttons = controlsTexture.update(controls, SDL_PIXELFORMAT_ARGB8888);
		if (buttons) {
			SDL_SetTextureBlendMode(buttons, SDL_BLENDMODE_BLEND);
			SDL_RenderTexture(renderer, buttons, nullptr, nullptr);
		}
	}
	if (overlay) overlay->draw();
	SDL_RenderPresent(renderer);
}

void Window::setOverlay(WindowOverlay* newOverlay) {
	if (overlay) overlay->detached();
	overlay = newOverlay;
	if (overlay) overlay->attached(window, renderer);
}

String KeyNames::get(int keyCode) {
	auto key = static_cast<SDL_Keycode>(keyCode);
	if ((key >= SDLK_A && key <= SDLK_Z) || (key >= SDLK_0 && key <= SDLK_9)) return str(static_cast<char16_t>(key)).toUpperCase();
	if (key >= SDLK_F1 && key <= SDLK_F12) return u"F"_s + static_cast<int>(key - SDLK_F1 + 1);
	if (key >= SDLK_F13 && key <= SDLK_F24) return u"F"_s + static_cast<int>(key - SDLK_F13 + 13);
	if (key >= SDLK_KP_1 && key <= SDLK_KP_9) return u"NUMPAD"_s + static_cast<int>(key - SDLK_KP_1 + 1);
	switch (key) {
		case SDLK_KP_0: return u"NUMPAD0"_s;
		case SDLK_KP_PLUS: return u"ADD"_s;
		case SDLK_KP_MINUS: return u"SUBTRACT"_s;
		case SDLK_KP_MULTIPLY: return u"MULTIPLY"_s;
		case SDLK_KP_DIVIDE: return u"DIVIDE"_s;
		case SDLK_KP_PERIOD: return u"DECIMAL"_s;
		case SDLK_KP_COMMA: return u"SEPARATOR"_s;
		case SDLK_KP_EQUALS: return u"EQUALS"_s;
		case SDLK_RETURN: case SDLK_KP_ENTER: return u"ENTER"_s;
		case SDLK_ESCAPE: case SDLK_AC_BACK: return u"ESCAPE"_s;
		case SDLK_BACKSPACE: return u"BACKSPACE"_s;
		case SDLK_TAB: case SDLK_LEFT_TAB: return u"TAB"_s;
		case SDLK_SPACE: return u"SPACE"_s;
		case SDLK_LEFT: return u"LEFT"_s;
		case SDLK_RIGHT: return u"RIGHT"_s;
		case SDLK_UP: return u"UP"_s;
		case SDLK_DOWN: return u"DOWN"_s;
		case SDLK_PAGEUP: return u"PAGE_UP"_s;
		case SDLK_PAGEDOWN: return u"PAGE_DOWN"_s;
		case SDLK_HOME: return u"HOME"_s;
		case SDLK_END: return u"END"_s;
		case SDLK_INSERT: return u"INSERT"_s;
		case SDLK_DELETE: return u"DELETE"_s;
		case SDLK_LSHIFT: case SDLK_RSHIFT: return u"SHIFT"_s;
		case SDLK_LCTRL: case SDLK_RCTRL: return u"CTRL"_s;
		case SDLK_LALT: case SDLK_RALT: return u"ALT"_s;
		case SDLK_MODE: case SDLK_LEVEL5_SHIFT: return u"ALT_GRAPH"_s;
		case SDLK_LGUI: case SDLK_RGUI: return u"WINDOWS"_s;
		case SDLK_APPLICATION: case SDLK_MENU: return u"CONTEXT_MENU"_s;
		case SDLK_CAPSLOCK: return u"CAPS_LOCK"_s;
		case SDLK_NUMLOCKCLEAR: return u"NUM_LOCK"_s;
		case SDLK_SCROLLLOCK: return u"SCROLL_LOCK"_s;
		case SDLK_PRINTSCREEN: return u"PRINTSCREEN"_s;
		case SDLK_PAUSE: return u"PAUSE"_s;
		case SDLK_COMMA: return u"COMMA"_s;
		case SDLK_PERIOD: return u"PERIOD"_s;
		case SDLK_SLASH: return u"SLASH"_s;
		case SDLK_BACKSLASH: return u"BACK_SLASH"_s;
		case SDLK_SEMICOLON: return u"SEMICOLON"_s;
		case SDLK_COLON: return u"COLON"_s;
		case SDLK_APOSTROPHE: return u"QUOTE"_s;
		case SDLK_DBLAPOSTROPHE: return u"QUOTEDBL"_s;
		case SDLK_GRAVE: return u"BACK_QUOTE"_s;
		case SDLK_MINUS: return u"MINUS"_s;
		case SDLK_PLUS: return u"PLUS"_s;
		case SDLK_EQUALS: return u"EQUALS"_s;
		case SDLK_LEFTBRACKET: return u"OPEN_BRACKET"_s;
		case SDLK_RIGHTBRACKET: return u"CLOSE_BRACKET"_s;
		case SDLK_LEFTPAREN: return u"LEFT_PARENTHESIS"_s;
		case SDLK_RIGHTPAREN: return u"RIGHT_PARENTHESIS"_s;
		case SDLK_LEFTBRACE: return u"BRACELEFT"_s;
		case SDLK_RIGHTBRACE: return u"BRACERIGHT"_s;
		case SDLK_AMPERSAND: return u"AMPERSAND"_s;
		case SDLK_ASTERISK: return u"ASTERISK"_s;
		case SDLK_AT: return u"AT"_s;
		case SDLK_CARET: return u"CIRCUMFLEX"_s;
		case SDLK_DOLLAR: return u"DOLLAR"_s;
		case SDLK_EXCLAIM: return u"EXCLAMATION_MARK"_s;
		case SDLK_HASH: return u"NUMBER_SIGN"_s;
		case SDLK_UNDERSCORE: return u"UNDERSCORE"_s;
		case SDLK_LESS: return u"LESS"_s;
		case SDLK_GREATER: return u"GREATER"_s;
		default: return nullptr;
	}
}

} // namespace platform
