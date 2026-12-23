#include "minicraft/screen/WorldSelectDisplay.h"

#include "minicraft/core/Action.h"
#include "minicraft/core/CrashHandler.h"
#include "minicraft/core/Game.h"
#include "minicraft/core/Renderer.h"
#include "minicraft/core/Updater.h"
#include "minicraft/core/World.h"
#include "minicraft/core/io/ControllerButton.h"
#include "minicraft/core/io/FileHandler.h"
#include "minicraft/core/io/InputHandler.h"
#include "minicraft/core/io/Localization.h"
#include "minicraft/core/io/Settings.h"
#include "minicraft/core/io/Sound.h"
#include "minicraft/entity/Direction.h"
#include "minicraft/entity/furniture/Bed.h"
#include "minicraft/entity/furniture/Crafter.h"
#include "minicraft/entity/furniture/DeathChest.h"
#include "minicraft/entity/furniture/DungeonChest.h"
#include "minicraft/entity/furniture/Lantern.h"
#include "minicraft/entity/mob/AirWizard.h"
#include "minicraft/entity/mob/Cow.h"
#include "minicraft/entity/mob/Creeper.h"
#include "minicraft/entity/mob/Knight.h"
#include "minicraft/entity/mob/ObsidianKnight.h"
#include "minicraft/entity/mob/Pig.h"
#include "minicraft/entity/mob/Skeleton.h"
#include "minicraft/entity/mob/Slime.h"
#include "minicraft/entity/mob/Snake.h"
#include "minicraft/entity/mob/Zombie.h"
#include "minicraft/gfx/Color.h"
#include "minicraft/gfx/Font.h"
#include "minicraft/gfx/Screen.h"
#include "minicraft/gfx/SpriteLinker.h"
#include "minicraft/item/DyeItem.h"
#include "minicraft/item/Items.h"
#include "minicraft/level/Level.h"
#include "minicraft/level/LevelGen.h"
#include "minicraft/level/Structure.h"
#include "minicraft/level/tile/Tiles.h"
#include "minicraft/level/tile/TreeTile.h"
#include "minicraft/network/Network.h"
#include "minicraft/saveload/LegacyLoad.h"
#include "minicraft/saveload/Load.h"
#include "minicraft/saveload/Save.h"
#include "minicraft/saveload/SaveWriter.h"
#include "minicraft/saveload/Version.h"
#include "minicraft/screen/AchievementsDisplay.h"
#include "minicraft/screen/Display.h"
#include "minicraft/screen/LoadingDisplay.h"
#include "minicraft/screen/Menu.h"
#include "minicraft/screen/OnScreenKeyboardMenu.h"
#include "minicraft/screen/PopupDisplay.h"
#include "minicraft/screen/QuestsDisplay.h"
#include "minicraft/screen/RelPos.h"
#include "minicraft/screen/ResourcePackDisplay.h"
#include "minicraft/screen/SignDisplay.h"
#include "minicraft/screen/SkinDisplay.h"
#include "minicraft/screen/TutorialDisplayHandler.h"
#include "minicraft/screen/WorldGenDisplay.h"
#include "minicraft/screen/entry/InputEntry.h"
#include "minicraft/screen/entry/ListEntry.h"
#include "minicraft/screen/entry/SelectEntry.h"
#include "minicraft/screen/entry/StringEntry.h"
#include "minicraft/util/AdvancementElement.h"
#include "minicraft/util/Logging.h"
#include "minicraft/touch/TouchControls.h"

namespace minicraft {

ArrayList<String>* WorldSelectDisplay::worldNames = nullptr;
ArrayList<Version*>* WorldSelectDisplay::worldVersions = nullptr;
String WorldSelectDisplay::worldsDir;
String WorldSelectDisplay::worldName = u""_s;
bool WorldSelectDisplay::loadedWorld = true;

void WorldSelectDisplay::initClass() {
	static bool initialized = false;
	if (initialized)
		return;
	initialized = true;
	Game::initClass();
	Logging::initClass();
	Load::initClass();
	StringEntry::initClass();
	Localization::initClass();
	Screen::initClass();
	Color::initClass();
	RelPos::initClass();
	Renderer::initClass();
	SpriteLinker::SpriteType::initClass();
	Menu::Builder::initClass();
	OnScreenKeyboardMenu::initClass();
	FileHandler::initClass();
	CrashHandler::ErrorInfo::ErrorType::initClass();
	LegacyLoad::initClass();
	World::initClass();
	Settings::initClass();
	Updater::Time::initClass();
	AirWizard::initClass();
	AchievementsDisplay::initClass();
	SkinDisplay::initClass();
	ResourcePackDisplay::initClass();
	Level::initClass();
	LevelGen::initClass();
	TreeTile::TreeType::initClass();
	Tiles::initClass();
	Structure::initClass();
	Direction::initClass();
	Skeleton::initClass();
	Slime::initClass();
	Zombie::initClass();
	Knight::initClass();
	Snake::initClass();
	DungeonChest::initClass();
	TutorialDisplayHandler::initClass();
	AdvancementElement::initClass();
	QuestsDisplay::initClass();
	SignDisplay::initClass();
	Network::initClass();
	Bed::initClass();
	DyeItem::DyeColor::initClass();
	Crafter::initClass();
	Cow::initClass();
	Pig::initClass();
	Creeper::initClass();
	Crafter::Type::initClass();
	DeathChest::initClass();
	Lantern::Type::initClass();
	Items::initClass();
	ObsidianKnight::initClass();
	ObsidianKnight::AttackPhase::initClass();

	worldNames = new ArrayList<String>();
	worldVersions = new ArrayList<Version*>();
	worldsDir = Game::gameDir + u"/saves/"_s;

	updateWorlds();
}

WorldSelectDisplay::WorldSelectDisplay() : Display(true) {}

void WorldSelectDisplay::init(Display* parent) {
	Display::init(parent);

	worldName = u""_s;
	loadedWorld = true;

	// Update world list
	SaveWriter::waitUntilIdle();
	updateWorlds();
	updateEntries();
}

void WorldSelectDisplay::updateEntries() {
	Array<SelectEntry*> entries = newArray<SelectEntry*>(worldNames->size());

	for (int i = 0; i < entries.length; i++) {
		String name = worldNames->get(i);
		Version* version = worldVersions->get(i);
		entries[i] = new SelectEntry(name, lambda<Action>([=, this]() {
			// Executed when we select a world.
			if (version->compareTo(Game::VERSION) > 0) {
				return;
			} // cannot load a game saved by a higher version!
			worldName = name;
			Game::setDisplay(new LoadingDisplay());
		}),
			false);
	}

	menus = Array<Menu*> {(new Menu::Builder(false, 0, RelPos::CENTER, arrayCast<ListEntry*>(entries)))
			->setDisplayLength(5)
			->setScrollPolicies(1, true)
			->createMenu()};
}

Array<TouchAction*> WorldSelectDisplay::getTouchActions() {
	return Array<TouchAction*> {new TouchAction(u"minicraft.touch.action.copy"_s, u"SHIFT-C"_s), new TouchAction(u"minicraft.touch.action.rename"_s, u"SHIFT-R"_s), new TouchAction(u"minicraft.touch.action.delete"_s, u"SHIFT-D"_s)};
}

void WorldSelectDisplay::tick(InputHandler* input) {
	Display::tick(input);

	if (input->getMappedKey(u"SHIFT-C"_s)->isClicked() || input->buttonPressed(ControllerButton::LEFTBUMPER)) {
		ArrayList<ListEntry*>* entries = new ArrayList<ListEntry*>();
		ArrayList<String>* names = WorldSelectDisplay::getWorldNames();
		entries->add(new StringEntry(u"minicraft.displays.world_select.popups.display.change"_s, Color::BLUE));
		entries->add(WorldGenDisplay::makeWorldNameInput(u""_s, names, worldName, false));
		entries->addAll(genericCast<Collection<ListEntry*>>(Arrays::asList<StringEntry*>(
			StringEntry::useLines(Color::WHITE, Array<String> {u""_s,
													Localization::getLocalized(u"minicraft.displays.world_select.popups.display.confirm"_s,
														Array<Object*> {box(Game::input->getMapping(u"select"_s))}),
													Localization::getLocalized(u"minicraft.displays.world_select.popups.display.cancel"_s,
														Array<Object*> {box(Game::input->getMapping(u"exit"_s))})}))));

		ArrayList<PopupDisplay::PopupActionCallback*>* callbacks = new ArrayList<PopupDisplay::PopupActionCallback*>();
		callbacks->add(new PopupDisplay::PopupActionCallback(
			u"select"_s, lambda<PopupDisplay::PopupActionCallback::ActionCallback>([=, this](Menu* popup) -> bool {
				InputEntry* entry = nullptr;

				// The location of the world folder on the disk.
				File* world = new File(worldsDir + worldNames->get(menus[0]->getSelection()));

				// Do the action.
				entry = cast<InputEntry>(popup->getCurEntry());
				if (!entry->isValid()) {
					return false;
				}
				//user hits enter with a valid new name; copy is created here.
				String newname = entry->getUserInput();
				File* newworld = new File(worldsDir + newname);
				newworld->mkdirs();
				Logging::GAMEHANDLER->debug(u"Copying world {} to world {}."_s, Array<Object*> {world, newworld});
				// walk file tree
				try {
					FileHandler::copyFolderContents(world->toPath(), newworld->toPath(), FileHandler::REPLACE_EXISTING, false);
				} catch (IOException* e) {
					(void)e;
					e->printStackTrace();
				}

				Sound::play(u"confirm"_s);
				updateWorlds();
				updateEntries();
				if (WorldSelectDisplay::getWorldNames()->size() > 0) {
					Game::exitDisplay();
				} else {
					Game::exitDisplay(3); // Exiting to title display.
					Game::setDisplay(new WorldGenDisplay());
				}

				return true;
			})));

		Game::setDisplay(new PopupDisplay(new PopupDisplay::PopupConfig(nullptr, callbacks, 0), entries->toArray(newArray<ListEntry*>(0))));
	} else if (input->getMappedKey(u"SHIFT-R"_s)->isClicked() || input->buttonPressed(ControllerButton::RIGHTBUMPER)) {
		ArrayList<ListEntry*>* entries = new ArrayList<ListEntry*>();
		ArrayList<String>* names = WorldSelectDisplay::getWorldNames();
		names->removeElement(worldName);
		entries->add(new StringEntry(u"minicraft.displays.world_select.popups.display.change"_s, Color::GREEN));
		entries->add(WorldGenDisplay::makeWorldNameInput(u""_s, names, worldName, false));
		entries->addAll(genericCast<Collection<ListEntry*>>(Arrays::asList<StringEntry*>(
			StringEntry::useLines(Color::WHITE, Array<String> {u""_s,
													Localization::getLocalized(u"minicraft.displays.world_select.popups.display.confirm"_s,
														Array<Object*> {box(Game::input->getMapping(u"select"_s))}),
													Localization::getLocalized(u"minicraft.displays.world_select.popups.display.cancel"_s,
														Array<Object*> {box(Game::input->getMapping(u"exit"_s))})}))));

		ArrayList<PopupDisplay::PopupActionCallback*>* callbacks = new ArrayList<PopupDisplay::PopupActionCallback*>();
		callbacks->add(new PopupDisplay::PopupActionCallback(
			u"select"_s, lambda<PopupDisplay::PopupActionCallback::ActionCallback>([=, this](Menu* popup) -> bool {
				// The location of the world folder on the disk.
				File* world = new File(worldsDir + worldNames->get(menus[0]->getSelection()));

				// Do the action.
				InputEntry* entry = cast<InputEntry>(popup->getCurEntry());
				if (!entry->isValid()) {
					return false;
				}

				// User hits enter with a vaild new name; name is set here:
				String name = entry->getUserInput();

				// Try to rename the file, if it works, return
				if (world->renameTo(new File(worldsDir + name))) {
					Logging::GAMEHANDLER->debug(u"Renaming world {} to new name: {}"_s, Array<Object*> {world, box(name)});
					WorldSelectDisplay::updateWorlds();
				} else {
					Logging::GAMEHANDLER->error(box(u"Rename failed in WorldEditDisplay."_s));
				}

				Sound::play(u"confirm"_s);
				updateWorlds();
				updateEntries();
				if (WorldSelectDisplay::getWorldNames()->size() > 0) {
					Game::exitDisplay();
				} else {
					Game::exitDisplay(3); // Exiting to title display.
					Game::setDisplay(new WorldGenDisplay());
				}

				return true;
			})));

		Game::setDisplay(new PopupDisplay(new PopupDisplay::PopupConfig(nullptr, callbacks, 0), entries->toArray(newArray<ListEntry*>(0))));
	} else if (input->getMappedKey(u"SHIFT-D"_s)->isClicked() || (input->leftTriggerPressed() && input->rightTriggerPressed())) {
		ArrayList<ListEntry*>* entries = new ArrayList<ListEntry*>();
		entries->addAll(genericCast<Collection<ListEntry*>>(Arrays::asList<StringEntry*>(StringEntry::useLines(
			Color::RED, Array<String> {Localization::getLocalized(u"minicraft.displays.world_select.popups.display.delete"_s,
							Array<Object*> {box(Color::toStringCode(Color::tint(Color::RED, 1, true))),
								box(worldNames->get(menus[0]->getSelection())), box(Color::RED_CODE)})}))));

		entries->addAll(genericCast<Collection<ListEntry*>>(Arrays::asList<StringEntry*>(
			StringEntry::useLines(Color::WHITE, Array<String> {u""_s,
													Localization::getLocalized(u"minicraft.displays.world_select.popups.display.confirm"_s,
														Array<Object*> {box(Game::input->getMapping(u"select"_s))}),
													Localization::getLocalized(u"minicraft.displays.world_select.popups.display.cancel"_s,
														Array<Object*> {box(Game::input->getMapping(u"exit"_s))})}))));

		ArrayList<PopupDisplay::PopupActionCallback*>* callbacks = new ArrayList<PopupDisplay::PopupActionCallback*>();
		callbacks->add(new PopupDisplay::PopupActionCallback(
			u"select"_s, lambda<PopupDisplay::PopupActionCallback::ActionCallback>([=, this](Menu* popup) -> bool {
				deleteWorld(worldNames->get(menus[0]->getSelection()));

				Sound::play(u"confirm"_s);
				updateWorlds();
				updateEntries();
				if (WorldSelectDisplay::getWorldNames()->size() > 0) {
					Game::exitDisplay();
					if (menus[0]->getSelection() >= worldNames->size()) {
						menus[0]->setSelection(worldNames->size() - 1);
					}
				} else {
					Game::exitDisplay(3); // Exiting to title display.
					Game::setDisplay(new WorldGenDisplay());
				}

				return true;
			})));

		Game::setDisplay(new PopupDisplay(new PopupDisplay::PopupConfig(nullptr, callbacks, 0), entries->toArray(newArray<ListEntry*>(0))));
	}
}

void WorldSelectDisplay::render(Screen* screen) {
	Display::render(screen);

	int sel = menus[0]->getSelection();
	if (sel >= 0 && sel < worldVersions->size()) {
		Version* version = worldVersions->get(sel);
		int col = Color::WHITE;
		if (version->compareTo(Game::VERSION) > 0) {
			col = Color::RED;
			Font::drawCentered(Localization::getLocalized(u"minicraft.displays.world_select.display.world_too_new"_s, Array<Object*>()),
				screen, Font::textHeight() * 5, col);
		}
		Font::drawCentered(Localization::getLocalized(u"minicraft.displays.world_select.display.world_version"_s,
							   Array<Object*> {box((version->compareTo(new Version(u"1.9.2"_s)) <= 0 ? u"~"_s : u""_s) + version)}),
			screen, Font::textHeight() * 7 / 2, col);
	}

	Font::drawCentered(Localization::getLocalized(
						   u"minicraft.displays.world_select.display.help.0"_s, Array<Object*> {box(Game::input->getMapping(u"select"_s))}),
		screen, Screen::h - 60, Color::GRAY);
	Font::drawCentered(Localization::getLocalized(
						   u"minicraft.displays.world_select.display.help.1"_s, Array<Object*> {box(Game::input->getMapping(u"exit"_s))}),
		screen, Screen::h - 40, Color::GRAY);

	if (!TouchControls::isInUse()) { // The buttons on the screen have a name.
		Font::drawCentered(Localization::getLocalized(u"minicraft.displays.world_select.display.help.2"_s,
							   Array<Object*> {box(Game::input->selectMapping(u"SHIFT-C"_s, u"LEFTBUMPER"_s))}),
			screen, Screen::h - 24, Color::BLUE);
		Font::drawCentered(Localization::getLocalized(u"minicraft.displays.world_select.display.help.3"_s,
							   Array<Object*> {box(Game::input->selectMapping(u"SHIFT-R"_s, u"RIGHTBUMPER"_s))}),
			screen, Screen::h - 16, Color::GREEN);
		Font::drawCentered(Localization::getLocalized(u"minicraft.displays.world_select.display.help.4"_s,
							   Array<Object*> {box(Game::input->selectMapping(u"SHIFT-D"_s, u"LEFTRIGHTTRIGGER"_s))}),
			screen, Screen::h - 8, Color::RED);
	}

	Font::drawCentered(
		Localization::getLocalized(u"minicraft.displays.world_select.select_world"_s, Array<Object*>()), screen, 0, Color::WHITE);
}

void WorldSelectDisplay::updateWorlds() {
	Logging::GAMEHANDLER->debug(box(u"Updating worlds list."_s));

	// Get folder containing the worlds and load them.
	File* worldSavesFolder = new File(worldsDir);

	// Try to create the saves folder if it doesn't exist.
	if (worldSavesFolder->mkdirs()) {
		Logging::GAMEHANDLER->trace(box(u"World save folder created."_s));
	}

	// Get all the files (worlds) in the folder.
	Array<File*> worlds = worldSavesFolder->listFiles();

	if (worlds == nullptr) {
		Logging::GAMEHANDLER->error(box(u"Game location file folder is null, somehow..."_s));
		return;
	}

	worldNames->clear();
	worldVersions->clear();

	// Check if there are no files in folder.
	if (worlds.length == 0) {
		Logging::GAMEHANDLER->debug(box(u"No worlds in folder. Won't bother loading."_s));
		return;
	}

	// Iterate between every file in worlds.
	for (File* file : worlds) {
		if (file->isDirectory()) {
			String path = worldsDir + file->getName() + u"/"_s;
			File* folder2 = new File(path);
			folder2->mkdirs();
			Array<String> files = folder2->list();
			if (files != nullptr && files.length > 0
				&& Arrays::stream<String>(files)->anyMatch(
					lambda<Predicate<String>>([=](String f) -> bool { return f.endsWith(Save::extension); }))) {
				String name = file->getName();
				worldNames->add(name);
				Version* version = Game::VERSION;
				try {
					version = (new Load(name, false))->getWorldVersion();
				} catch (RuntimeException* ex) { // The world stays in the list, where it can be deleted.
					Logging::GAMEHANDLER->warn(ex, u"The version of the world \"{}\" could not be read"_s, Array<Object*> {box(name)});
				}
				worldVersions->add(version);
			}
		}
	}
}

void WorldSelectDisplay::deleteWorld(String name) {
	File* world = new File(worldsDir + name);
	Logging::GAMEHANDLER->debug(box(u"Deleting world: "_s + world));
	SaveWriter::waitUntilIdle();
	FileHandler::deleteFolder(world);
}

String WorldSelectDisplay::getWorldName() {
	return worldName;
}

void WorldSelectDisplay::setWorldName(String world, bool loaded) {
	worldName = world;
	loadedWorld = loaded;
}

bool WorldSelectDisplay::hasLoadedWorld() {
	return loadedWorld;
}

ArrayList<String>* WorldSelectDisplay::getWorldNames() {
	return worldNames;
}

} // namespace minicraft
