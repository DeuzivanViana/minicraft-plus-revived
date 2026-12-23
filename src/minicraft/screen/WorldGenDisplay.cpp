#include "minicraft/screen/WorldGenDisplay.h"

#include "minicraft/core/Action.h"
#include "minicraft/core/Game.h"
#include "minicraft/core/io/ControllerButton.h"
#include "minicraft/core/io/FileHandler.h"
#include "minicraft/core/io/InputHandler.h"
#include "minicraft/core/io/Localization.h"
#include "minicraft/core/io/Settings.h"
#include "minicraft/gfx/Color.h"
#include "minicraft/gfx/Font.h"
#include "minicraft/gfx/Screen.h"
#include "minicraft/screen/Display.h"
#include "minicraft/screen/LoadingDisplay.h"
#include "minicraft/screen/Menu.h"
#include "minicraft/screen/OnScreenKeyboardMenu.h"
#include "minicraft/screen/PopupDisplay.h"
#include "minicraft/screen/RelPos.h"
#include "minicraft/screen/WorldSelectDisplay.h"
#include "minicraft/screen/entry/ArrayEntry.h"
#include "minicraft/screen/entry/InputEntry.h"
#include "minicraft/screen/entry/ListEntry.h"
#include "minicraft/screen/entry/SelectEntry.h"
#include "minicraft/util/Logging.h"

namespace minicraft {

Pattern* WorldGenDisplay::detailedFilenamePattern = nullptr;
String WorldGenDisplay::worldNameRegex;
InputEntry* WorldGenDisplay::worldSeed = nullptr;

void WorldGenDisplay::initClass() {
	static bool initialized = false;
	if (initialized)
		return;
	initialized = true;
	FileHandler::initClass();

	if (FileHandler::OS.contains(u"windows"_s)) {
		// Reference: https://stackoverflow.com/a/6804755
		worldNameRegex = u"[^<>:\"/\\\\|?*\\x00-\\x1F]+"_s;
		detailedFilenamePattern = Pattern::compile(
			u"# Match a valid Windows filename (unspecified file system).          \n^                                # Anchor to start of string.        \n(?!                              # Assert filename is not: CON, PRN, \n  (?:                            # AUX, NUL, COM1, COM2, COM3, COM4, \n    CON|PRN|AUX|NUL|             # COM5, COM6, COM7, COM8, COM9,     \n    COM[1-9]|LPT[1-9]            # LPT1, LPT2, LPT3, LPT4, LPT5,     \n  )                              # LPT6, LPT7, LPT8, and LPT9...     \n  (?:\\.[^.]*)?                  # followed by optional extension    \n  $                              # and end of string                 \n)                                # End negative lookahead assertion. \n[^<>:\"/\\\\|?*\\x00-\\x1F]*     # Zero or more valid filename chars.\n[^<>:\"/\\\\|?*\\x00-\\x1F\\ .]  # Last char is not a space or dot.  \n$                                # Anchor to end of string.            "_s,
			Pattern::CASE_INSENSITIVE | Pattern::UNICODE_CASE | Pattern::COMMENTS);
	} else if (FileHandler::OS.contains(u"mac"_s)) {
		worldNameRegex = u"[^/\\\\:]+"_s;
		detailedFilenamePattern = nullptr;
	} else { // Reference: https://en.wikipedia.org/wiki/Filename#Length_restrictions
		worldNameRegex = u"[^/\\\\\0]+"_s;
		detailedFilenamePattern = nullptr;
	}
	worldSeed = new InputEntry(u"minicraft.displays.world_gen.world_seed"_s, u"[-!\"#%/()=+,a-zA-Z0-9]+"_s, 20);
}

OptionalLong* WorldGenDisplay::getSeed() {
	String seedStr = worldSeed->getUserInput();

	// If there is no input seed, generate random number
	if (seedStr.length() == 0) {
		return OptionalLong::empty();
	}

	// If the seed is only numbers, just use numbers
	if (Pattern::matches(u"-?[0-9]*"_s, seedStr) && seedStr.length() < 20) {
		return OptionalLong::of(Long::parseLong(seedStr));
	}

	// If the seed is some combination of numbers/letters, hash them into a floating point number
	int64_t seed = 1125899906842597LL; // rather large prime number
	int len = seedStr.length();

	for (int i = 0; i < len; i++) {
		seed = 31 * seed + seedStr.charAt(i);
	}

	return OptionalLong::of(seed);
}

InputEntry* WorldGenDisplay::makeWorldNameInput(String prompt, List<String>* takenNames, String initValue, bool isGen) {
	return new CustomInputEntry(takenNames, isGen, prompt, worldNameRegex, 36, initValue);
	// Checking if the folder name is valid;

	// If it is lower than the general valid folder name length.
}

WorldGenDisplay::WorldGenDisplay() : Display(true) {
	InputEntry* nameField =
		makeWorldNameInput(u"minicraft.displays.world_gen.enter_world"_s, WorldSelectDisplay::getWorldNames(), u""_s, true);

	SelectEntry* nameHelp = new CustomSelectEntry(this, u"minicraft.displays.world_gen.troublesome_input"_s, lambda<Action>([=, this]() {
		Game::setDisplay(
			new PopupDisplay((PopupDisplay::PopupConfig*)nullptr, Array<String> {u"minicraft.displays.world_gen.troublesome_input.msg"_s}));
	}));

	nameHelp->setVisible(false);

	HashSet<String>* controls = new HashSet<String>();
	controls->addAll(Arrays::asList<String>(Game::input->getMapping(u"cursor-up"_s).split(u"/"_s)));
	controls->addAll(Arrays::asList<String>(Game::input->getMapping(u"cursor-down"_s).split(u"/"_s)));
	for (String key : *controls) {
		if (key.matches(u"^\\w$"_s)) {
			nameHelp->setVisible(true);
			break;
		}
	}

	worldSeed = new CustomInputEntry2(this, u"minicraft.displays.world_gen.world_seed"_s, u"[-!\"#%/()=+,a-zA-Z0-9]+"_s, 20);

	Menu* mainMenu = (new Menu::Builder(false, 10, RelPos::LEFT,
						  Array<ListEntry*> {nameField, nameHelp, Settings::getEntry(u"mode"_s), Settings::getEntry(u"scoretime"_s),
							  new CustomSelectEntry2(this, u"minicraft.displays.world_gen.create_world"_s, lambda<Action>([=, this]() {
								  if (!nameField->isValid()) {
									  return;
								  }
								  WorldSelectDisplay::setWorldName(nameField->getUserInput(), false);
								  Game::setDisplay(new LoadingDisplay());
							  })),
							  Settings::getEntry(u"size"_s), Settings::getEntry(u"theme"_s), Settings::getEntry(u"type"_s),
							  Settings::getEntry(u"quests"_s), Settings::getEntry(u"tutorials"_s), worldSeed}))
						 ->setDisplayLength(5)
						 ->setScrollPolicies(0.8f, false)
						 ->setTitle(u"minicraft.displays.world_gen.title"_s)
						 ->createMenu();

	onScreenKeyboardMenu = OnScreenKeyboardMenu::checkAndCreateMenu();
	if (onScreenKeyboardMenu == nullptr) {
		menus = Array<Menu*> {mainMenu};
	} else {
		menus = Array<Menu*> {onScreenKeyboardMenu, mainMenu};
	}
}

void WorldGenDisplay::render(Screen* screen) {
	Display::render(screen);
	if (onScreenKeyboardMenu != nullptr) {
		onScreenKeyboardMenu->render(screen);
	}
}

void WorldGenDisplay::tick(InputHandler* input) {
	bool acted = false; // Checks if typing action is needed to be handled.
	bool takeExitHandle = true;
	if (onScreenKeyboardMenu == nullptr) {
		Display::tick(input);
	} else { // Handling the on-screen keyboard.
		try {
			onScreenKeyboardMenu->tick(input);
		} catch (OnScreenKeyboardMenu::OnScreenKeyboardMenuTickActionCompleted* e) {
			(void)e;
			acted = true;
		} catch (OnScreenKeyboardMenu::OnScreenKeyboardMenuBackspaceButtonActed* e) {
			(void)e;
			takeExitHandle = false;
			acted = true;
		}

		if (takeExitHandle && input->inputPressed(u"exit"_s)) {
			Game::exitDisplay();
			return;
		}

		if (menus[1]->getSelection() == 0) {
			if (input->buttonPressed(ControllerButton::X)) { // Hide the keyboard.
				onScreenKeyboardMenu->setVisible(!onScreenKeyboardMenu->isVisible());
				if (!onScreenKeyboardMenu->isVisible()) {
					selection = 1;
				} else {
					selection = 0;
				}
			}

			if (!acted) {
				menus[1]->tick(input);
			} // Process the tick of the main menu.
		} else if (selection == 0) {
			onScreenKeyboardMenu->setVisible(false);
			selection = 1;
			menus[1]->tick(input);
		} else {
			menus[1]->tick(input);
		}
	}
}

WorldGenDisplay::CustomInputEntry::CustomInputEntry(
	List<String>* takenNames, bool isGen, String prompt, String regex, int maxLen, String initValue)
	: InputEntry(prompt, regex, maxLen, initValue), takenNames(takenNames), isGen(isGen) {}

bool WorldGenDisplay::CustomInputEntry::isValid() {
	if (!InputEntry::isValid()) {
		return false;
	}
	String name = getUserInput();
	if (name.equals(u"."_s) || name.equals(u".."_s)) { // These are other folders.
		return false;
	}
	for (String other : *takenNames) {
		if (other.equalsIgnoreCase(name)) {
			if (!name.equals(lastName)) {
				Logging::WORLD->debug(u"Duplicated or existed world name \"{}\"."_s, Array<Object*> {box(name)});
				lastName = name;
			}

			return false;
		}
	}

	try { // Checking if the folder name is valid;
		Path::get(Game::gameDir + u"/saves/"_s + name + u"/"_s, Array<String>());
	} catch (InvalidPathException* e) {
		(void)e;
		if (!name.equals(lastName)) {
			Logging::WORLD->debug(
				u"Invalid world name (InvalidPathException) \"{}\": {}"_s, Array<Object*> {box(name), box(e->getMessage())});
			lastName = name;
		}

		return false;
	}

	if (WorldGenDisplay::detailedFilenamePattern != nullptr) {
		if (!WorldGenDisplay::detailedFilenamePattern->matcher(name)->matches()) {
			if (!name.equals(lastName)) {
				Logging::WORLD->debug(u"Invalid file name (Not matches to the valid pattern with the corresponding system) \"{}\"."_s,
					Array<Object*> {box(name)});
				lastName = name;
			}

			return false;
		}
	}

	lastName = name;
	return name.length() <= 255; // If it is lower than the general valid folder name length.
}

String WorldGenDisplay::CustomInputEntry::getUserInput() {
	return InputEntry::getUserInput().toLowerCase(Localization::getSelectedLocale());
}

void WorldGenDisplay::CustomInputEntry::render(Screen* screen, int x, int y, bool isSelected) {
	InputEntry::render(screen, isGen ? (getUserInput().length() > 11 ? x - (getUserInput().length() - 11) * 8 : x) : x, y, isSelected);
}

WorldGenDisplay::CustomSelectEntry::CustomSelectEntry(WorldGenDisplay* outer, String text, Action* onSelect)
	: SelectEntry(text, onSelect), outer(outer) {}

int WorldGenDisplay::CustomSelectEntry::getColor(bool isSelected) {
	return Color::get(1, 204);
}

WorldGenDisplay::CustomInputEntry2::CustomInputEntry2(WorldGenDisplay* outer, String prompt, String regex, int maxLen)
	: InputEntry(prompt, regex, maxLen), outer(outer) {}

bool WorldGenDisplay::CustomInputEntry2::isValid() {
	return true;
}

WorldGenDisplay::CustomSelectEntry2::CustomSelectEntry2(WorldGenDisplay* outer, String text, Action* onSelect)
	: SelectEntry(text, onSelect), outer(outer) {}

void WorldGenDisplay::CustomSelectEntry2::render(Screen* screen, int x, int y, bool isSelected) {
	Font::draw(toString(), screen, x, y, Color::CYAN);
}

} // namespace minicraft
