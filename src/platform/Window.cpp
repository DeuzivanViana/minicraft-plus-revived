#include "platform/Window.h"

#include <SDL3/SDL.h>

namespace platform {

static SDL_Window* window = nullptr;
static SDL_Renderer* renderer = nullptr;
static SDL_Texture* texture = nullptr;
static Window::Listener* listener = nullptr;
static WindowOverlay* overlay = nullptr;

[[noreturn]] static void fail(const String& message) { throw new RuntimeException(message + u": "_s + String::fromUtf8(std::string(SDL_GetError()))); }

void Window::create(const String& title, int width, int height, Image* icon, Listener* newListener) {
	listener = newListener;
	if (!SDL_InitSubSystem(SDL_INIT_VIDEO)) fail(u"The video system could not be started"_s);
	if (!SDL_CreateWindowAndRenderer(title.toUtf8().c_str(), width, height, SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIDDEN, &window, &renderer)) fail(u"The window could not be created"_s);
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
	SDL_StartTextInput(window);
	listener->resized(getWidth(), getHeight());
}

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

int Window::getRefreshRate() {
	if (!SDL_InitSubSystem(SDL_INIT_VIDEO)) fail(u"The video system could not be started"_s);
	const SDL_DisplayMode* mode = SDL_GetDesktopDisplayMode(SDL_GetPrimaryDisplay());
	return mode ? static_cast<int>(mode->refresh_rate + 0.5f) : 0;
}

void Window::present(Image* image, int x, int y, int width, int height) {
	if (!texture) {
		texture = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_XRGB8888, SDL_TEXTUREACCESS_STREAMING, image->getWidth(), image->getHeight());
		if (!texture) fail(u"The screen could not be created"_s);
		SDL_SetTextureScaleMode(texture, SDL_SCALEMODE_NEAREST);
	}
	SDL_UpdateTexture(texture, nullptr, image->getPixels().data(), image->getWidth() * 4);
	SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
	SDL_RenderClear(renderer);
	SDL_FRect area { static_cast<float>(x), static_cast<float>(y), static_cast<float>(width), static_cast<float>(height) };
	if (overlay) overlay->placeGame(area);
	SDL_RenderTexture(renderer, texture, nullptr, &area);
	if (overlay) overlay->draw();
	SDL_RenderPresent(renderer);
}

void Window::setOverlay(WindowOverlay* newOverlay) {
	overlay = newOverlay;
	overlay->attached(window, renderer);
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
