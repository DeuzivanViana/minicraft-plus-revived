#include "minicraft/screen/HostDisplay.h"

#include "minicraft/core/Action.h"
#include "minicraft/core/Game.h"
#include "minicraft/core/io/Localization.h"
#include "minicraft/gfx/Color.h"
#include "minicraft/multiplayer/Host.h"
#include "minicraft/multiplayer/Message.h"
#include "minicraft/screen/Menu.h"
#include "minicraft/screen/RelPos.h"
#include "minicraft/screen/entry/BlankEntry.h"
#include "minicraft/screen/entry/SelectEntry.h"
#include "minicraft/screen/entry/StringEntry.h"
#include "platform/SecureConnection.h"

namespace minicraft {

static String localize(String key) { return Localization::getLocalized(key, Array<Object*>()); }

HostDisplay::HostDisplay() : Display(false, true) {
	// The end of the score mode closes the world, which guests could not follow.
	if (!Host::isOpen() && !Game::isMode(u"minicraft.settings.mode.score"_s) && !Host::start(protocol::PORT)) Host::start(0);
	refresh();
}

void HostDisplay::refresh() {
	auto* entries = new ArrayList<ListEntry*>();
	auto addText = [&](String text, int color) {
		for (StringEntry* line : StringEntry::useLines(color, false, Array<String> {text})) entries->add(line);
	};
	ArrayList<String>* names = Host::getNames();
	shownGuests = names->size();
	if (!Host::isOpen()) {
		addText(localize(Game::isMode(u"minicraft.settings.mode.score"_s) ? u"minicraft.displays.host.score_mode"_s : u"minicraft.displays.host.failed"_s), Color::RED);
	} else {
		const auto addresses = platform::SecureConnection::getOwnAddresses();
		if (addresses.empty()) addText(localize(u"minicraft.displays.host.no_network"_s), Color::RED);
		String port = Host::getPort() == protocol::PORT ? u""_s : u":"_s + Host::getPort();
		for (size_t i = 0; i < addresses.size() && i < 3; i++) {
			addText(localize(u"minicraft.displays.multiplayer.address"_s) + u": "_s + String::fromUtf8(addresses[i]) + port, Color::WHITE);
		}
		addText(localize(u"minicraft.displays.multiplayer.code"_s) + u": "_s + Host::getCode(), Color::YELLOW);
		entries->add(new BlankEntry());
		addText(localize(names->isEmpty() ? u"minicraft.displays.host.waiting"_s : u"minicraft.displays.host.players"_s), Color::GRAY);
		for (String name : *names) addText(name, Color::GREEN);
		entries->add(new BlankEntry());
		entries->add(new SelectEntry(u"minicraft.displays.host.close"_s, lambda<Action>([]() {
			Host::stop();
			Game::exitDisplay();
		})));
	}
	entries->add(new SelectEntry(u"minicraft.displays.pause.return"_s, lambda<Action>([]() { Game::setDisplay(nullptr); })));
	menus = Array<Menu*> {(new Menu::Builder(true, 2, RelPos::CENTER, entries))->setTitle(u"minicraft.displays.host"_s, Color::YELLOW)->createMenu()};
}

void HostDisplay::tick(InputHandler* input) {
	if (Host::getNames()->size() != shownGuests) refresh();
	Display::tick(input);
}

} // namespace minicraft
