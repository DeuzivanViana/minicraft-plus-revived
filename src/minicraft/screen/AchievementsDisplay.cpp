#include "minicraft/screen/AchievementsDisplay.h"

#include "minicraft/core/Action.h"
#include "minicraft/core/Game.h"
#include "minicraft/core/io/InputHandler.h"
#include "minicraft/core/io/Localization.h"
#include "minicraft/core/io/Sound.h"
#include "minicraft/gfx/Color.h"
#include "minicraft/gfx/Dimension.h"
#include "minicraft/gfx/Font.h"
#include "minicraft/gfx/Point.h"
#include "minicraft/gfx/Rectangle.h"
#include "minicraft/gfx/Screen.h"
#include "minicraft/multiplayer/Host.h"
#include "minicraft/saveload/Save.h"
#include "minicraft/screen/Display.h"
#include "minicraft/screen/Menu.h"
#include "minicraft/screen/RelPos.h"
#include "minicraft/screen/TitleDisplay.h"
#include "minicraft/screen/entry/ListEntry.h"
#include "minicraft/screen/entry/SelectEntry.h"
#include "minicraft/screen/entry/StringEntry.h"
#include "minicraft/util/Achievement.h"
#include "minicraft/util/Logging.h"
#include "platform/Platform.h"

namespace minicraft {

HashMap<String, Achievement*>* AchievementsDisplay::achievements = nullptr;
Achievement* AchievementsDisplay::selectedAchievement = nullptr;
int AchievementsDisplay::achievementScore = 0;

void AchievementsDisplay::initClass() {
	static bool initialized = false;
	if (initialized)
		return;
	initialized = true;
	Localization::initClass();
	Logging::initClass();

	achievements = new HashMap<String, Achievement*>();

	// Get achievements from a json file stored in resources. Relative to project root.
	try {
		platform::ByteStream* stream = platform::Resources::open(u"/resources/achievements.json"_s);
		if (stream != nullptr) {
			String achievementsJson = stream->readString();

			// Load json.
			JSONArray* json = new JSONArray(achievementsJson);
			for (int i = 0; i < json->length(); i++) {
				JSONObject* obj = json->getJSONObject(i);

				// Create an achievement with the data.
				Achievement* a = new Achievement(Localization::getLocalized(obj->getString(u"id"_s), Array<Object*>()),
					obj->getString(u"desc"_s), obj->getInt(u"score"_s));

				achievements->put(obj->getString(u"id"_s), a);
			}
		} else {
			Logging::ACHIEVEMENT->error(box(u"Could not find achievements json."_s));
		}
	} catch (JSONException* e) {
		(void)e;
		Logging::ACHIEVEMENT->error(box(u"Achievements json contains invalid json."_s));
	}
}

AchievementsDisplay::AchievementsDisplay()
	: Display(true, true,
		  Array<Menu*> {(new Menu::Builder(false, 2, RelPos::CENTER, getAchievemensAsEntries()))->setSize(48, 48)->createMenu(),
			  (new Menu::Builder(false, 2, RelPos::BOTTOM, Array<ListEntry*> {new StringEntry(u""_s)}))
				  ->setSize(200, 32)
				  ->setPositioning(new Point(Screen::w / 2, Screen::h / 2 + 32), RelPos::BOTTOM)
				  ->createMenu()}) {}

void AchievementsDisplay::init(Display* parent) {
	Display::init(parent);
	if (achievements->isEmpty()) {
		Game::setDisplay(new TitleDisplay());
		Logging::ACHIEVEMENT->error(box(u"Could not open achievements menu because no achievements could be found."_s));
		return;
	}

	ListEntry* curEntry = menus[0]->getCurEntry();
	if (instanceOf<SelectEntry>(curEntry)) {
		selectedAchievement = achievements->get(cast<SelectEntry>(curEntry)->getText());
	}
}

void AchievementsDisplay::onExit() {
	// Play confirm sound.
	Sound::play(u"confirm"_s);
	new Save();
}

void AchievementsDisplay::tick(InputHandler* input) {
	Display::tick(input);

	ListEntry* curEntry = menus[0]->getCurEntry();
	if (instanceOf<SelectEntry>(curEntry)) {
		selectedAchievement = achievements->get(cast<SelectEntry>(curEntry)->getText());
	}
}

void AchievementsDisplay::render(Screen* screen) {
	Display::render(screen);

	// Title.
	Font::drawCentered(Localization::getLocalized(u"minicraft.displays.achievements"_s, Array<Object*>()), screen, 8, Color::WHITE);

	// Achievement score.
	Font::drawCentered(
		Localization::getLocalized(u"minicraft.displays.achievements.display.score"_s, Array<Object*> {box(achievementScore)}), screen, 32,
		Color::GRAY);

	if (selectedAchievement != nullptr) {
		// Render Achievement Info.
		if (selectedAchievement->getUnlocked()) {
			Font::drawCentered(Localization::getLocalized(u"minicraft.displays.achievements.display.achieved"_s, Array<Object*>()), screen,
				48, Color::GREEN);
		} else {
			Font::drawCentered(Localization::getLocalized(u"minicraft.displays.achievements.display.not_achieved"_s, Array<Object*>()),
				screen, 48, Color::RED);
		}

		// Achievement description.
		menus[1]->setEntries(arrayCast<ListEntry*>(
			StringEntry::useLines(Font::getLines(Localization::getLocalized(selectedAchievement->description, Array<Object*>()),
				menus[1]->getBounds()->getSize()->width, menus[1]->getBounds()->getSize()->height, 2))));
	}

	// Help text.
	Font::drawCentered(Localization::getLocalized(u"minicraft.displays.achievements.display.help"_s,
						   Array<Object*> {box(Game::input->getMapping(u"cursor-down"_s)), box(Game::input->getMapping(u"cursor-up"_s))}),
		screen, Screen::h - 8, Color::DARK_GRAY);
}

bool AchievementsDisplay::setAchievement(String id, bool unlocked) {
	return setAchievement(id, unlocked, true, false);
}

bool AchievementsDisplay::setAchievement(bool allowCreative, String id, bool unlocked) {
	return setAchievement(id, unlocked, true, allowCreative);
}

bool AchievementsDisplay::setAchievement(String id, bool unlocked, bool save, bool allowCreative) {
	if (Host::getCurrent() != nullptr) {
		return false; // The achievements belong to the player of this device.
	}
	Achievement* a = achievements->get(id);

	// Return if it is in creative mode
	if (!allowCreative && Game::isMode(u"minicraft.settings.mode.creative"_s)) {
		return false;
	}
	// Return if we didn't find any achievements.
	if (a == nullptr) {
		return false;
	}

	if (a->getUnlocked() && unlocked) {
		return false;
	} // Return if it is already unlocked.
	if (!a->getUnlocked() && !unlocked) {
		return false;
	} // Return if it is already locked.

	// Make the achievement unlocked in memory.
	a->setUnlocked(unlocked);
	Logging::ACHIEVEMENT->debug(u"Updating data of achievement with id: {}."_s, Array<Object*> {box(id)});

	// Add or subtract from score
	if (unlocked) {
		achievementScore += a->score;

		// Tells the player that they got an achievement.
		Game::notifications->add(Localization::getLocalized(
			u"minicraft.notification.achievement_unlocked"_s, Array<Object*> {box(Localization::getLocalized(id, Array<Object*>()))}));
	} else {
		achievementScore -= a->score;
	}

	// Save the new list of achievements stored in memory.
	if (save) {
		new Save();
	}

	return true;
}

Array<String> AchievementsDisplay::getUnlockedAchievements() {
	ArrayList<String>* strings = new ArrayList<String>();

	for (String id : *achievements->keySet()) {
		if (achievements->get(id)->getUnlocked()) {
			strings->add(id);
		}
	}

	return strings->toArray(newArray<String>(0));
}

List<ListEntry*>* AchievementsDisplay::getAchievemensAsEntries() {
	List<ListEntry*>* l = new ArrayList<ListEntry*>();
	for (String id : *achievements->keySet()) {
		// Add entry to list.
		l->add(new CustomSelectEntry(id, id, nullptr, true));
		/**
		 * Change the color of the selection.
		 */
	}

	return l;
}

void AchievementsDisplay::unlockAchievements(JSONArray* unlockedAchievements) {
	for (Object* id : *unlockedAchievements->toList()) {
		if (!setAchievement(id->toString(), true, false, false)) {
			Logging::ACHIEVEMENT->warn(u"Could not load unlocked achievement with name {}."_s, Array<Object*> {box(id->toString())});
		}
	}
}

AchievementsDisplay::CustomSelectEntry::CustomSelectEntry(String id, String text, Action* onSelect, bool localize)
	: SelectEntry(text, onSelect, localize), id(id) {}

int AchievementsDisplay::CustomSelectEntry::getColor(bool isSelected) {
	if (AchievementsDisplay::achievements->get(id)->getUnlocked()) {
		return Color::GREEN;
	} else {
		return Color::WHITE;
	}
}

} // namespace minicraft
