#include "minicraft/screen/PlayerDeathDisplay.h"

#include "minicraft/core/Action.h"
#include "minicraft/core/Game.h"
#include "minicraft/core/World.h"
#include "minicraft/core/io/Localization.h"
#include "minicraft/entity/mob/Player.h"
#include "minicraft/gfx/MinicraftImage.h"
#include "minicraft/gfx/Point.h"
#include "minicraft/multiplayer/Host.h"
#include "minicraft/saveload/Save.h"
#include "minicraft/screen/Display.h"
#include "minicraft/screen/InfoDisplay.h"
#include "minicraft/screen/Menu.h"
#include "minicraft/screen/RelPos.h"
#include "minicraft/screen/TitleDisplay.h"
#include "minicraft/screen/WorldSelectDisplay.h"
#include "minicraft/screen/entry/BlankEntry.h"
#include "minicraft/screen/entry/ListEntry.h"
#include "minicraft/screen/entry/SelectEntry.h"
#include "minicraft/screen/entry/StringEntry.h"

namespace minicraft {

bool PlayerDeathDisplay::shouldRespawn = true;

PlayerDeathDisplay::PlayerDeathDisplay() : Display(false, false) {
	ArrayList<ListEntry*>* entries = new ArrayList<ListEntry*>(Arrays::asList<ListEntry*>(
		Array<ListEntry*> {new StringEntry(Localization::getLocalized(
							   u"minicraft.displays.player_death.display.time"_s, Array<Object*> {box(InfoDisplay::getTimeString())})),
			new StringEntry(Localization::getLocalized(
				u"minicraft.displays.player_death.display.score"_s, Array<Object*> {box(Game::player->getScore())})),
			new BlankEntry()}));

	if (!Game::isMode(u"minicraft.settings.mode.hardcore"_s)) {
		entries->add(new SelectEntry(u"minicraft.displays.player_death.respawn"_s, lambda<Action>([=, this]() {
			World::resetGame();
			Game::setDisplay(nullptr);
		})));
	}

	const bool isGuest = Host::getCurrent() != nullptr; // Guests cannot close the world.
	if (!isGuest) entries->add(new SelectEntry(u"minicraft.displays.player_death.save_quit"_s, lambda<Action>([=, this]() {
		new Save(WorldSelectDisplay::getWorldName());
		Game::setDisplay(new TitleDisplay());
	})));

	if (!isGuest && !Game::isMode(u"minicraft.settings.mode.hardcore"_s)) {
		entries->add(new SelectEntry(
			u"minicraft.displays.player_death.quit"_s, lambda<Action>([=, this]() { Game::setDisplay(new TitleDisplay()); })));
	}

	menus = Array<Menu*> {(new Menu::Builder(true, 0, RelPos::LEFT, entries))
			->setPositioning(new Point(MinicraftImage::boxWidth, MinicraftImage::boxWidth * 3), RelPos::BOTTOM_RIGHT)
			->setTitle(u"minicraft.displays.player_death.title"_s)
			->setTitlePos(RelPos::TOP_LEFT)
			->createMenu()};
}

} // namespace minicraft
