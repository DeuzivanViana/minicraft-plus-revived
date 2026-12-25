#include "minicraft/screen/RemoteGameDisplay.h"

#include "minicraft/core/Action.h"
#include "minicraft/core/Game.h"
#include "minicraft/core/io/InputHandler.h"
#include "minicraft/gfx/Color.h"
#include "minicraft/gfx/Screen.h"
#include "minicraft/multiplayer/Client.h"
#include "minicraft/screen/Menu.h"
#include "minicraft/screen/RelPos.h"
#include "minicraft/screen/TitleDisplay.h"
#include "minicraft/screen/entry/BlankEntry.h"
#include "minicraft/screen/entry/SelectEntry.h"
#include "minicraft/screen/entry/StringEntry.h"
#include "minicraft/touch/TouchControls.h"

namespace minicraft {

/** The menu of the guest itself. The game goes on behind it. */
static Display* createPauseMenu() {
	auto* entries = new ArrayList<ListEntry*>();
	entries->add(new BlankEntry());
	entries->add(new SelectEntry(u"minicraft.displays.pause.return"_s, lambda<Action>([]() { Game::exitDisplay(); })));
	entries->add(new SelectEntry(u"minicraft.displays.multiplayer.leave"_s, lambda<Action>([]() {
		Client::disconnect();
		Game::setDisplay(new TitleDisplay());
	})));
	entries->add(new BlankEntry());
	for (StringEntry* line : StringEntry::useLines(Color::GRAY, Array<String> {u"minicraft.displays.multiplayer.goes_on"_s})) entries->add(line);
	return new Display(false, true, Array<Menu*> {(new Menu::Builder(true, 4, RelPos::CENTER, entries))->setTitle(u"minicraft.displays.pause"_s, Color::YELLOW)->createMenu()});
}

RemoteGameDisplay::RemoteGameDisplay() : Display(true, false) {}

void RemoteGameDisplay::init(Display* parent) { Display::init(nullptr); }

void RemoteGameDisplay::tick(InputHandler* input) {
	if (!Client::getView().inMenu && input->inputPressed(u"pause"_s)) {
		Game::setDisplay(createPauseMenu());
		return;
	}
	Client::sendInput(input);
}

void RemoteGameDisplay::render(Screen* screen) {
	const Client::View& view = Client::getView();
	screen->clear(0);
	if (view.width > 0) screen->drawPicture(view.pixels, view.width);
}

Array<TouchAction*> RemoteGameDisplay::getTouchActions() { return Client::getView().inMenu ? Client::getView().buttons : newArray<TouchAction*>(0); }

String RemoteGameDisplay::tap(int x, int y) {
	Client::sendTap(x, y);
	return nullptr;
}

void RemoteGameDisplay::scroll(int rows) { Client::sendScroll(rows); }
bool RemoteGameDisplay::usesPointer() { return Client::getView().usesPointer; }
void RemoteGameDisplay::pointer(const Pointer& pointer) { Client::sendPointer(pointer); }
int RemoteGameDisplay::getTouchRowHeight() { return Client::getView().rowHeight; }
bool RemoteGameDisplay::isTyping() { return Client::getView().isTyping; }
int RemoteGameDisplay::getTypingBottom() { return Client::getView().typingBottom; }
Object* RemoteGameDisplay::getTouchTarget() { return Client::getView().touchTarget; }

} // namespace minicraft
