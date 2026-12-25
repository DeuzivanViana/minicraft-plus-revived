#include "minicraft/screen/PauseDisplay.h"

#include "minicraft/core/Action.h"
#include "minicraft/core/Game.h"
#include "minicraft/core/Updater.h"
#include "minicraft/core/World.h"
#include "minicraft/core/io/InputHandler.h"
#include "minicraft/core/io/Localization.h"
#include "minicraft/gfx/Color.h"
#include "minicraft/mod/ui/MenuLayout.h"
#include "minicraft/saveload/Save.h"
#include "minicraft/saveload/SaveWriter.h"
#include "minicraft/screen/AchievementsDisplay.h"
#include "minicraft/screen/Display.h"
#include "minicraft/screen/HostDisplay.h"
#include "minicraft/screen/Menu.h"
#include "minicraft/screen/OptionsWorldDisplay.h"
#include "minicraft/screen/PopupDisplay.h"
#include "minicraft/screen/QuestsDisplay.h"
#include "minicraft/screen/RelPos.h"
#include "minicraft/screen/TitleDisplay.h"
#include "minicraft/screen/TutorialDisplayHandler.h"
#include "minicraft/screen/WorldSelectDisplay.h"
#include "minicraft/screen/entry/BlankEntry.h"
#include "minicraft/screen/entry/ListEntry.h"
#include "minicraft/screen/entry/SelectEntry.h"
#include "minicraft/screen/entry/StringEntry.h"

namespace minicraft {

/** For so many ticks after a save, the player is not warned: 10 seconds. */
static constexpr int RECENT_SAVE = 10 * Updater::normSpeed;

static void leaveWorld() {
	Game::setDisplay(new TitleDisplay());
	World::onWorldExits();
}

PauseDisplay::PauseDisplay() {
	String upString = Localization::getLocalized(u"minicraft.displays.pause.display.help.scroll"_s,
		Array<Object*> {box(Game::input->getMapping(u"cursor-up"_s)), box(Game::input->getMapping(u"cursor-down"_s))});
	String selectString = Localization::getLocalized(
		u"minicraft.displays.pause.display.help.choose"_s, Array<Object*> {box(Game::input->getMapping(u"select"_s))});

	List<ListEntry*>* entries = new ArrayList<ListEntry*>(Arrays::asList<ListEntry*>(Array<ListEntry*> {new BlankEntry(),
		new SelectEntry(u"minicraft.displays.pause.return"_s, lambda<Action>([=, this]() { Game::setDisplay(nullptr); })),
		new SelectEntry(
			u"minicraft.display.options_display"_s, lambda<Action>([=, this]() { Game::setDisplay(new OptionsWorldDisplay()); })),
		new SelectEntry(
			u"minicraft.displays.achievements"_s, lambda<Action>([=, this]() { Game::setDisplay(new AchievementsDisplay()); }))}));

	if (TutorialDisplayHandler::inQuests()) {
		entries->add(
			new SelectEntry(u"minicraft.displays.quests"_s, lambda<Action>([=, this]() { Game::setDisplay(new QuestsDisplay()); })));
	}

	entries->add(new SelectEntry(u"minicraft.displays.host"_s, lambda<Action>([=, this]() { Game::setDisplay(new HostDisplay()); })));

	entries->add(new SelectEntry(u"minicraft.displays.pause.save"_s, lambda<Action>([=, this]() {
		Game::setDisplay(nullptr);
		new Save(WorldSelectDisplay::getWorldName());
	})));

	entries->addAll(Arrays::asList<ListEntry*>(Array<ListEntry*> {
		new SelectEntry(u"minicraft.displays.pause.menu"_s, lambda<Action>([=, this]() {
			const bool isSaved = Updater::unsavedTicks <= RECENT_SAVE;
			auto* items = new ArrayList<ListEntry*>();
			auto addText = [&](int color, String key) {
				for (StringEntry* line : StringEntry::useLines(color, Array<String> {key})) items->add(line);
			};
			addText(Color::WHITE, u"minicraft.displays.pause.display.exit_popup.0"_s);
			if (isSaved) addText(Color::GREEN, u"minicraft.displays.pause.display.exit_popup.saved"_s);
			else addText(Color::RED, u"minicraft.displays.pause.display.exit_popup.1"_s);
			items->add(new BlankEntry());
			items->add(new SelectEntry(
				u"minicraft.displays.pause.display.exit_popup.cancel"_s, lambda<Action>([=, this]() { Game::exitDisplay(); })));
			// The seconds since a recent save are saved too, so that leaving never loses something that the player was not told about.
			items->add(new SelectEntry(isSaved ? u"minicraft.displays.pause.menu"_s : u"minicraft.displays.pause.display.exit_popup.save"_s,
				lambda<Action>([]() {
					new Save(WorldSelectDisplay::getWorldName(), false);
					if (!SaveWriter::waitUntilSaved()) {
						Game::setDisplay(nullptr); // `SaveWriter::poll` tells the player.
						return;
					}
					leaveWorld();
				})));
			if (!isSaved) items->add(new SelectEntry(u"minicraft.displays.pause.display.exit_popup.quit"_s, lambda<Action>([]() { leaveWorld(); })));

			Game::setDisplay(new PopupDisplay(new PopupDisplay::PopupConfig(nullptr, nullptr, 8), items->toArray(newArray<ListEntry*>(0))));
		})),
		new BlankEntry(), new StringEntry(upString, Color::GRAY, false), new StringEntry(selectString, Color::GRAY, false)}));

	entries = MenuLayout::arrange(u"pause"_s, entries);
	menus = Array<Menu*> {
		(new Menu::Builder(true, 4, RelPos::CENTER, entries))->setTitle(u"minicraft.displays.pause"_s, Color::YELLOW)->createMenu()};
}

void PauseDisplay::init(Display* parent) {
	Display::init(nullptr); // ignore; pause menus always lead back to the game
}

void PauseDisplay::tick(InputHandler* input) {
	Display::tick(input);
	if (input->inputPressed(u"pause"_s)) {
		Game::exitDisplay();
	}
}

} // namespace minicraft
