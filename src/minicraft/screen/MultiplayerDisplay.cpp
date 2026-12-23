#include "minicraft/screen/MultiplayerDisplay.h"

#include "minicraft/core/Action.h"
#include "minicraft/core/Game.h"
#include "minicraft/core/io/InputHandler.h"
#include "minicraft/gfx/Color.h"
#include "minicraft/gfx/Ellipsis.h"
#include "minicraft/gfx/Font.h"
#include "minicraft/gfx/FontStyle.h"
#include "minicraft/gfx/Screen.h"
#include "platform/Platform.h"

namespace minicraft {

String MultiplayerDisplay::savedIP = u""_s;
String MultiplayerDisplay::savedUUID = u""_s;
String MultiplayerDisplay::savedUsername = u""_s;

MultiplayerDisplay::MultiplayerDisplay() : MultiplayerDisplay(true) {}

MultiplayerDisplay::MultiplayerDisplay(bool pingSite) {
	typing = email;
	ellipsis = new Ellipsis::SequentialEllipsis();
	if (savedUUID == nullptr) {
		savedUUID = u""_s;
	}
	if (email == nullptr) {
		email = u""_s;
	}
	if (savedUsername == nullptr) {
		savedUsername = u""_s;
	}

	if (pingSite) {
		contactAccountServer(lambda<Action>([=, this]() {}));
	}
}

void MultiplayerDisplay::contactAccountServer(Action* sitePingCallback) {
	setWaitMessage(u"testing connection"_s);

	(new Thread(lambda<Runnable>([=, this]() {
		try {
			platform::Http::get(domain);
			online = true;
			onSiteResponded(sitePingCallback);
		} catch (IOException* e) {
			(void)e;
			System::err->println(u"Website ping failed: "_s + e->getMessage());
			onSiteUnreachable(sitePingCallback);
		}
	})))->start();
}

void MultiplayerDisplay::onSiteResponded(Action* sitePingCallback) {
	if (savedUUID.length() > 0) {
		// The account server no longer exists, so the username cannot be fetched.
		setError(u"Internal server error: Couldn't fetch username from uuid"_s);
		return;
	}

	curState = MultiplayerDisplay::State::LOGIN; // the player must log in manually.
	sitePingCallback->act();
}

void MultiplayerDisplay::onSiteUnreachable(Action* sitePingCallback) {
	if (savedUsername.length() == 0 || savedUUID.length() == 0) {
		// couldn't validate username, and can't enter offline mode b/c there is no username
		setError(u"could not connect to playminicraft account server, but no login data saved; cannot enter offline mode."_s, false);
		return;
	}

	// there is a saved copy of the uuid and username of the last player; use it for offline mode.
	curState = MultiplayerDisplay::State::ENTERIP;

	sitePingCallback->act();
}

void MultiplayerDisplay::tick(InputHandler* input) {}

void MultiplayerDisplay::setWaitMessage(String message) {
	waitingMessage = message;
	curState = MultiplayerDisplay::State::WAITING;
}

void MultiplayerDisplay::setLoadingMessage(String msg) {
	curState = MultiplayerDisplay::State::LOADING;
	loadingMessage = msg;
}

void MultiplayerDisplay::setError(String msg) {
	setError(msg, true);
}

void MultiplayerDisplay::setError(String msg, bool overrideMenu) {
	if (curState == MultiplayerDisplay::State::ERROR) {
		return;
	} // keep original message
	this->curState = MultiplayerDisplay::State::ERROR;
	errorMessage = msg;
}

void MultiplayerDisplay::render(Screen* screen) {
	screen->clear(0);

	switch (curState->ordinal()) {
		case MultiplayerDisplay::State::ORD_ENTERIP:
			Font::drawCentered(u"Logged in as: "_s + savedUsername, screen, 6, Color::get(1, 102, 255, 102));

			if (!online) {
				Font::drawCentered(
					u"Offline mode: local servers only"_s, screen, Screen::h / 2 - Font::textHeight() * 6, Color::get(1, 153, 153, 255));
			}

			Font::drawCentered(
				u"Enter ip address to connect to:"_s, screen, Screen::h / 2 - Font::textHeight() * 2 - 2, Color::get(1, 255));
			Font::drawCentered(typing, screen, Screen::h / 2 - Font::textHeight(), Color::get(1, 255, 255, 102));

			Font::drawCentered(u"Press Shift-Escape to logout"_s, screen, Screen::h - Font::textHeight() * 7, Color::get(1, 204));
			break;
		case MultiplayerDisplay::State::ORD_LOGIN: {
			String msg = u"Enter email:"_s;
			if (!typingEmail) {
				msg = u"Enter password:"_s;
			}
			Font::drawCentered(msg, screen, Screen::h / 2 - 6, Color::WHITE);

			msg = typing;
			if (!typingEmail) {
				msg = msg.replaceAll(u"."_s, u"."_s);
			}
			Font::drawCentered(msg, screen, Screen::h / 2 + 6, inputIsValid ? Color::get(1, 204) : Color::RED);
			if (!inputIsValid) {
				Font::drawCentered(u"field is blank"_s, screen, Screen::h / 2 + 20, Color::RED);
			}

			Font::drawCentered(u"get an account at:"_s, screen, Font::textHeight() / 2 - 1, Color::get(1, 153, 204, 255));
			Font::drawCentered(domain.substring(domain.indexOf(u"://"_s) + 3) + u"/register"_s, screen, Font::textHeight() * 3 / 2,
				Color::get(1, 153, 204, 255));

			break;
		}
		case MultiplayerDisplay::State::ORD_WAITING:
			Font::drawCentered(waitingMessage + ellipsis->updateAndGet(), screen, Screen::h / 2, Color::WHITE);
			break;
		case MultiplayerDisplay::State::ORD_LOADING:
			Font::drawCentered(
				u"Loading "_s + loadingMessage + u" from server"_s + ellipsis->updateAndGet(), screen, Screen::h / 2, Color::WHITE);
			//Font.drawCentered(transferPercent + "%", screen, Screen.h / 2 + 6, Color.WHITE);
			break;
		case MultiplayerDisplay::State::ORD_ERROR: {
			//if(Updater.tickCount % 10 == 0) System.out.println("error message: " + errorMessage);
			Font::drawCentered(u"Could not connect to server:"_s, screen, Screen::h / 2 - 6, Color::RED);
			FontStyle* style = (new FontStyle(Color::get(1, 255, 51, 51)))->setYPos(Screen::h / 2 + 6);
			Font::drawParagraph(errorMessage, screen, style, 1);
			//Font.drawCentered(errorMessage, screen, Screen.h/2+6, Color.get(1, 255, 51, 51));
			break;
		}
	}

	if (curState == MultiplayerDisplay::State::ENTERIP || curState == MultiplayerDisplay::State::ERROR) {
		Font::drawCentered(
			u"Press "_s + Game::input->getMapping(u"exit"_s) + u" to return"_s, screen, Screen::h - Font::textHeight() * 2, Color::GRAY);
	}
}

MultiplayerDisplay::State* MultiplayerDisplay::State::WAITING = nullptr;
MultiplayerDisplay::State* MultiplayerDisplay::State::LOGIN = nullptr;
MultiplayerDisplay::State* MultiplayerDisplay::State::ENTERIP = nullptr;
MultiplayerDisplay::State* MultiplayerDisplay::State::LOADING = nullptr;
MultiplayerDisplay::State* MultiplayerDisplay::State::ERROR = nullptr;

Array<MultiplayerDisplay::State*> MultiplayerDisplay::State::values() {
	return {WAITING, LOGIN, ENTERIP, LOADING, ERROR};
}

MultiplayerDisplay::State* MultiplayerDisplay::State::valueOf(String name) {
	return enumValueOf(values(), name);
}

void MultiplayerDisplay::State::initClass() {
	static bool initialized = false;
	if (initialized)
		return;
	initialized = true;

	WAITING = new MultiplayerDisplay::State(u"WAITING"_s, 0);
	LOGIN = new MultiplayerDisplay::State(u"LOGIN"_s, 1);
	ENTERIP = new MultiplayerDisplay::State(u"ENTERIP"_s, 2);
	LOADING = new MultiplayerDisplay::State(u"LOADING"_s, 3);
	ERROR = new MultiplayerDisplay::State(u"ERROR"_s, 4);
}

MultiplayerDisplay::State::State(String enumName, int enumOrdinal) : Enum(enumName, enumOrdinal) {}

} // namespace minicraft
