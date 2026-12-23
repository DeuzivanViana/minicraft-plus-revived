#include "minicraft/screen/EndGameDisplay.h"

#include "minicraft/core/Action.h"
#include "minicraft/core/Game.h"
#include "minicraft/core/Updater.h"
#include "minicraft/core/io/InputHandler.h"
#include "minicraft/core/io/Localization.h"
#include "minicraft/core/io/Settings.h"
#include "minicraft/entity/mob/Player.h"
#include "minicraft/gfx/Color.h"
#include "minicraft/gfx/Screen.h"
#include "minicraft/item/Inventory.h"
#include "minicraft/item/Items.h"
#include "minicraft/saveload/Save.h"
#include "minicraft/screen/Display.h"
#include "minicraft/screen/Menu.h"
#include "minicraft/screen/RelPos.h"
#include "minicraft/screen/TitleDisplay.h"
#include "minicraft/screen/entry/ArrayEntry.h"
#include "minicraft/screen/entry/ListEntry.h"
#include "minicraft/screen/entry/SelectEntry.h"
#include "minicraft/screen/entry/StringEntry.h"

namespace minicraft {

Random* EndGameDisplay::random = nullptr;
Array<String> EndGameDisplay::scoredItems;

void EndGameDisplay::initClass() {
	static bool initialized = false;
	if (initialized)
		return;
	initialized = true;

	random = new Random();
	scoredItems = Array<String> {u"Cloth"_s, u"Slime"_s, u"Bone"_s, u"Arrow"_s, u"Gunpowder"_s, u"Antidious"_s};

	{
		int maxLength = 0;
		for (String s : scoredItems) {
			maxLength = Math::max(maxLength, s.length());
		}
	}
}

EndGameDisplay::EndGameDisplay() : Display(false, false) {
	displayTimer = Updater::normSpeed;   // wait 3 seconds before rendering the menu.
	inputDelay = Updater::normSpeed / 2; // wait a half-second after rendering before allowing user input.

	ArrayList<ListEntry*>* entries = new ArrayList<ListEntry*>();

	// calculate the score
	entries->add(new StringEntry(
		Localization::getLocalized(u"minicraft.displays.end_game.display.player_score"_s, Array<Object*> {box(Game::player->getScore())}),
		Color::WHITE));
	entries->add(new StringEntry(u"minicraft.displays.end_game.display.bonuses"_s, Color::YELLOW));

	finalScore = Game::player->getScore();
	for (String item : scoredItems) {
		addBonus(item);
	}

	entries->add(new StringEntry(
		Localization::getLocalized(u"minicraft.displays.end_game.display.final_score"_s, Array<Object*> {box(finalScore)})));

	// add any unlocks
	entries->addAll(genericCast<Collection<ListEntry*>>(Arrays::asList<StringEntry*>(getAndWriteUnlocks())));

	entries->add(
		new SelectEntry(u"minicraft.displays.end_game.exit"_s, lambda<Action>([=, this]() { Game::setDisplay(new TitleDisplay()); })));

	menus = Array<Menu*> {(new Menu::Builder(true, 0, RelPos::LEFT, entries))->createMenu()};
}

void EndGameDisplay::addBonus(String item) {
	int count = Game::player->getInventory()->count(Items::get(item));
	int score = count * (random->nextInt(2) + 1) * 10;
	finalScore += score;
}

void EndGameDisplay::tick(InputHandler* input) {
	Display::tick(input);
	if (displayTimer > 0) {
		displayTimer--;
	} else if (inputDelay > 0) {
		inputDelay--;
	}
}

void EndGameDisplay::render(Screen* screen) {
	if (displayTimer <= 0) {
		Display::render(screen);
	}
}

Array<StringEntry*> EndGameDisplay::getAndWriteUnlocks() {
	int scoreTime = unbox<int>(Settings::get(u"scoretime"_s));
	ArrayList<Integer>* unlocks = new ArrayList<Integer>();

	if (scoreTime == 20 && !Settings::getEntry(u"scoretime"_s)->valueIs(box(10)) && finalScore > 1000) {
		unlocks->add(Integer(10));
		Settings::getEntry(u"scoretime"_s)->setValueVisibility(box(10), true);
	}

	if (scoreTime == 60 && !Settings::getEntry(u"scoretime"_s)->valueIs(box(120)) && finalScore > 100000) {
		unlocks->add(Integer(120));
		Settings::getEntry(u"scoretime"_s)->setValueVisibility(box(120), true);
	}

	Array<StringEntry*> entries = newArray<StringEntry*>(unlocks->size());
	for (int i = 0; i < entries.length; i++) {
		entries[i] = new StringEntry(
			Localization::getLocalized(u"minicraft.displays.end_game.display.unlocked"_s, Array<Object*> {box(unlocks->get(i))}));
	}

	new Save(); // Write preferences and unlocks.

	return entries;
}

} // namespace minicraft
