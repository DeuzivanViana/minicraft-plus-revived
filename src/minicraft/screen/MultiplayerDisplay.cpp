#include "minicraft/screen/MultiplayerDisplay.h"

#include "minicraft/core/Action.h"
#include "minicraft/core/Game.h"
#include "minicraft/core/io/Localization.h"
#include "minicraft/gfx/Color.h"
#include "minicraft/gfx/Font.h"
#include "minicraft/gfx/FontStyle.h"
#include "minicraft/gfx/Point.h"
#include "minicraft/gfx/Screen.h"
#include "minicraft/multiplayer/Client.h"
#include "minicraft/saveload/Save.h"
#include "minicraft/screen/Menu.h"
#include "minicraft/screen/RelPos.h"
#include "minicraft/screen/entry/BlankEntry.h"
#include "minicraft/screen/entry/InputEntry.h"
#include "minicraft/screen/entry/SelectEntry.h"
#include "platform/SecureConnection.h"

namespace minicraft {

String MultiplayerDisplay::savedIP = u""_s;
String MultiplayerDisplay::savedUUID = u""_s;
String MultiplayerDisplay::savedUsername = u""_s;

std::vector<uint8_t> MultiplayerDisplay::getToken() {
	constexpr int DIGITS = static_cast<int>(protocol::TOKEN_SIZE) * 2;
	if (savedUUID == nullptr || savedUUID.length() != DIGITS || !savedUUID.matches(u"[0-9a-f]+"_s)) {
		savedUUID = String::fromUtf8(platform::SecureConnection::fingerprint(platform::SecureConnection::randomBytes(32)));
		new Save();
	}
	std::vector<uint8_t> token;
	for (int i = 0; i < DIGITS; i += 2) token.push_back(static_cast<uint8_t>(Integer::parseInt(savedUUID.substring(i, i + 2), 16)));
	return token;
}

MultiplayerDisplay::MultiplayerDisplay() : Display(true, true) {
	name = new InputEntry(u"minicraft.displays.multiplayer.name"_s, u"[a-zA-Z0-9 ]*"_s, protocol::MAX_NAME, savedUsername == nullptr ? u""_s : savedUsername);
	address = new InputEntry(u"minicraft.displays.multiplayer.address"_s, u"[0-9.:]*"_s, 21, savedIP == nullptr ? u""_s : savedIP);
	code = new InputEntry(u"minicraft.displays.multiplayer.code"_s, u"[a-zA-Z0-9]*"_s, 8);
	auto* connecting = new SelectEntry(u"minicraft.displays.multiplayer.connect"_s, lambda<Action>([this]() { connect(); }));
	menus = Array<Menu*> {(new Menu::Builder(false, 6, RelPos::CENTER, Array<ListEntry*> {name, address, code, new BlankEntry(), connecting}))
							  ->setTitle(u"minicraft.displays.multiplayer"_s)
							  ->setPositioning(new Point(Screen::w / 2, 12), RelPos::BOTTOM) // The keyboard of a phone covers the lower half.
							  ->createMenu()};
}

void MultiplayerDisplay::connect() {
	savedUsername = name->getUserInput().trim();
	savedIP = address->getUserInput().trim();
	new Save();
	Client::connect(savedIP, code->getUserInput(), savedUsername);
}

void MultiplayerDisplay::onExit() {
	if (Client::isConnecting()) Client::disconnect();
}

void MultiplayerDisplay::tick(InputHandler* input) { Display::tick(input); }

void MultiplayerDisplay::render(Screen* screen) {
	Display::render(screen);
	String message;
	int color = Color::RED;
	if (Client::isConnecting()) {
		message = Localization::getLocalized(u"minicraft.displays.multiplayer.connecting"_s, Array<Object*>());
		color = Color::YELLOW;
	} else if (Client::getError() != nullptr) {
		message = Client::getError();
	} else {
		message = Localization::getLocalized(u"minicraft.displays.multiplayer.help"_s, Array<Object*>());
		color = Color::GRAY;
	}
	constexpr int WIDTH = 200; // Fits between the buttons of a phone.
	Font::drawParagraph(message, screen, WIDTH, Screen::h, (new FontStyle(color))->setYPos(Screen::h / 2 + 12), 2);
}

} // namespace minicraft
