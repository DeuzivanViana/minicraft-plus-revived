#include "minicraft/saveload/Load.h"

#include "minicraft/core/Game.h"
#include "minicraft/core/Updater.h"
#include "minicraft/core/World.h"
#include "minicraft/core/io/FileHandler.h"
#include "minicraft/core/io/InputHandler.h"
#include "minicraft/core/io/Localization.h"
#include "minicraft/core/io/Settings.h"
#include "minicraft/entity/Arrow.h"
#include "minicraft/entity/Direction.h"
#include "minicraft/entity/Entity.h"
#include "minicraft/entity/FireSpark.h"
#include "minicraft/entity/ItemEntity.h"
#include "minicraft/entity/Spark.h"
#include "minicraft/entity/furniture/Bed.h"
#include "minicraft/entity/furniture/Chest.h"
#include "minicraft/entity/furniture/Crafter.h"
#include "minicraft/entity/furniture/DeathChest.h"
#include "minicraft/entity/furniture/DungeonChest.h"
#include "minicraft/entity/furniture/KnightStatue.h"
#include "minicraft/entity/furniture/Lantern.h"
#include "minicraft/entity/furniture/Spawner.h"
#include "minicraft/entity/furniture/Tnt.h"
#include "minicraft/entity/mob/AirWizard.h"
#include "minicraft/entity/mob/Cow.h"
#include "minicraft/entity/mob/Creeper.h"
#include "minicraft/entity/mob/EnemyMob.h"
#include "minicraft/entity/mob/Knight.h"
#include "minicraft/entity/mob/Mob.h"
#include "minicraft/entity/mob/MobAi.h"
#include "minicraft/entity/mob/ObsidianKnight.h"
#include "minicraft/entity/mob/Pig.h"
#include "minicraft/entity/mob/Player.h"
#include "minicraft/entity/mob/Sheep.h"
#include "minicraft/entity/mob/Skeleton.h"
#include "minicraft/entity/mob/Slime.h"
#include "minicraft/entity/mob/Snake.h"
#include "minicraft/entity/mob/Zombie.h"
#include "minicraft/entity/particle/FireParticle.h"
#include "minicraft/entity/particle/SmashParticle.h"
#include "minicraft/entity/particle/TextParticle.h"
#include "minicraft/entity/vehicle/Boat.h"
#include "minicraft/gfx/Color.h"
#include "minicraft/gfx/Point.h"
#include "minicraft/item/ArmorItem.h"
#include "minicraft/item/DyeItem.h"
#include "minicraft/item/Inventory.h"
#include "minicraft/item/Item.h"
#include "minicraft/item/Items.h"
#include "minicraft/item/PotionItem.h"
#include "minicraft/item/PotionType.h"
#include "minicraft/item/Recipe.h"
#include "minicraft/item/StackableItem.h"
#include "minicraft/level/ChunkManager.h"
#include "minicraft/level/Level.h"
#include "minicraft/level/tile/Tile.h"
#include "minicraft/level/tile/Tiles.h"
#include "minicraft/network/Network.h"
#include "minicraft/saveload/LegacyLoad.h"
#include "minicraft/saveload/SaveWriter.h"
#include "minicraft/saveload/Save.h"
#include "minicraft/saveload/Version.h"
#include "minicraft/screen/AchievementsDisplay.h"
#include "minicraft/screen/CraftingDisplay.h"
#include "minicraft/screen/Display.h"
#include "minicraft/screen/LoadingDisplay.h"
#include "minicraft/screen/Menu.h"
#include "minicraft/screen/MultiplayerDisplay.h"
#include "minicraft/screen/PopupDisplay.h"
#include "minicraft/screen/QuestsDisplay.h"
#include "minicraft/screen/ResourcePackDisplay.h"
#include "minicraft/screen/SignDisplay.h"
#include "minicraft/screen/SkinDisplay.h"
#include "minicraft/screen/TutorialDisplayHandler.h"
#include "minicraft/screen/WorldSelectDisplay.h"
#include "minicraft/screen/entry/ArrayEntry.h"
#include "minicraft/screen/entry/ListEntry.h"
#include "minicraft/screen/entry/StringEntry.h"
#include "minicraft/util/AdvancementElement.h"
#include "minicraft/util/Logging.h"
#include "platform/Platform.h"

namespace minicraft {

String Load::extension;
Pattern* Load::OLD_TORCH_TILE_REGEX = nullptr;

void Load::initClass() {
	static bool initialized = false;
	if (initialized)
		return;
	initialized = true;

	extension = Save::extension;
	OLD_TORCH_TILE_REGEX = Pattern::compile(u"TORCH ([\\w ]+)"_s);
}

Load::Load(String worldname) : Load(worldname, true) {}

Load::Load(String worldname, bool loadGame) {
	if (loadGame) {
		SaveWriter::waitUntilIdle();
	}
	location = Game::gameDir;
	worldVer = nullptr;

	data = new ArrayList<String>();
	extradata = new ArrayList<String>();
	loadFromFile(location + u"/saves/"_s + worldname + u"/Game"_s + extension);
	if (data->get(0).contains(u"."_s)) {
		worldVer = new Version(data->get(0));
	}
	if (worldVer == nullptr) {
		worldVer = new Version(u"1.8"_s);
	}

	//if (!hasGlobalPrefs)
	//	hasGlobalPrefs = worldVer.compareTo(new Version("1.9.2")) >= 0;

	if (!loadGame) {
		return;
	}

	if (Game::VERSION->isSpecial() && !worldVer->isSpecial()) {
		Logging::SAVELOAD->info(box(u"Old finite world detected, backup prompting..."_s));
		ArrayList<ListEntry*>* entries = new ArrayList<ListEntry*>();
		entries->addAll(genericCast<Collection<ListEntry*>>(Arrays::asList<StringEntry*>(StringEntry::useLines(Color::WHITE, false,
			Array<String> {Localization::getLocalized(
				u"minicraft.displays.save.popup_display.finite_world_backup_prompt.msg"_s, Array<Object*> {worldVer, Game::VERSION})}))));
		entries->addAll(genericCast<Collection<ListEntry*>>(
			Arrays::asList<StringEntry*>(StringEntry::useLines(Array<String> {u"minicraft.display.popup.escape_cancel"_s}))));

		AtomicBoolean* acted = new AtomicBoolean(false);
		AtomicBoolean* continues = new AtomicBoolean(false);
		AtomicBoolean* doBackup = new AtomicBoolean(false);

		ArrayList<PopupDisplay::PopupActionCallback*>* callbacks = new ArrayList<PopupDisplay::PopupActionCallback*>();
		callbacks->add(new PopupDisplay::PopupActionCallback(
			u"EXIT"_s, lambda<PopupDisplay::PopupActionCallback::ActionCallback>([=, this](Menu* m) -> bool {
				Game::exitDisplay();
				acted->set(true);
				return true;
			})));

		callbacks->add(new PopupDisplay::PopupActionCallback(
			u"ENTER|Y"_s, lambda<PopupDisplay::PopupActionCallback::ActionCallback>([=, this](Menu* m) -> bool {
				Game::exitDisplay();
				continues->set(true);
				doBackup->set(true);
				acted->set(true);
				return true;
			})));

		callbacks->add(new PopupDisplay::PopupActionCallback(
			u"N"_s, lambda<PopupDisplay::PopupActionCallback::ActionCallback>([=, this](Menu* m) -> bool {
				Game::exitDisplay();
				continues->set(true);
				acted->set(true);
				return true;
			})));

		Game::setDisplay(
			new PopupDisplay(new PopupDisplay::PopupConfig(u"minicraft.displays.save.popup_display.world_backup_prompt"_s, callbacks, 2),
				entries->toArray(newArray<ListEntry*>(0))));

		while (true) {
			if (acted->get()) {
				if (continues->get()) {
					if (doBackup->get()) {
						Logging::SAVELOAD->info(box(u"Performing world backup..."_s));
						int i = 0;
						String filename = worldname;
						File* f = new File(location + u"/saves/"_s, filename);
						while (f->exists()) { // Increments world name if world exists
							i++;
							filename = worldname + u" ("_s + i + u")"_s;
							f = new File(location + u"/saves/"_s, filename);
						}
						f->mkdirs();
						try {
							FileHandler::copyFolderContents(
								Path::get(location, Array<String> {u"saves"_s, worldname}), f->toPath(), FileHandler::SKIP, false);
						} catch (IOException* e) {
							(void)e;
							Logging::SAVELOAD->error(e, u"Error occurs while performing world backup, loading aborted"_s);
							throw new RuntimeException(new InterruptedException(u"World loading interrupted."_s));
						}

						Logging::SAVELOAD->info(u"World backup \"{}\" is created."_s, Array<Object*> {box(filename)});
						WorldSelectDisplay::updateWorlds();
					} else {
						Logging::SAVELOAD->warn(box(u"World backup is skipped."_s));
					}
					Logging::SAVELOAD->debug(box(u"World loading continues..."_s));
				} else {
					Logging::SAVELOAD->info(box(u"User cancelled world loading, loading aborted."_s));
					throw new RuntimeException(new InterruptedException(u"World loading interrupted."_s));
				}

				break;
			}

			try {
				Thread::sleep((int64_t)10);
			} catch (InterruptedException* ignored) {
				(void)ignored;
			}
		}
	}

	// Is dev build and if both versions are special or not
	if (Game::VERSION->isDev() && worldVer->compareTo(Game::VERSION) < 0 && (Game::VERSION->isSpecial() == worldVer->isSpecial())) {
		Logging::SAVELOAD->info(box(u"Old world detected, backup prompting..."_s));
		ArrayList<ListEntry*>* entries = new ArrayList<ListEntry*>();
		entries->addAll(genericCast<Collection<ListEntry*>>(Arrays::asList<StringEntry*>(StringEntry::useLines(Color::WHITE, false,
			Array<String> {Localization::getLocalized(
				u"minicraft.displays.save.popup_display.world_backup_prompt.msg"_s, Array<Object*> {worldVer, Game::VERSION})}))));
		entries->addAll(genericCast<Collection<ListEntry*>>(
			Arrays::asList<StringEntry*>(StringEntry::useLines(Array<String> {u"minicraft.display.popup.escape_cancel"_s}))));

		AtomicBoolean* acted = new AtomicBoolean(false);
		AtomicBoolean* continues = new AtomicBoolean(false);
		AtomicBoolean* doBackup = new AtomicBoolean(false);

		ArrayList<PopupDisplay::PopupActionCallback*>* callbacks = new ArrayList<PopupDisplay::PopupActionCallback*>();
		callbacks->add(new PopupDisplay::PopupActionCallback(
			u"EXIT"_s, lambda<PopupDisplay::PopupActionCallback::ActionCallback>([=, this](Menu* m) -> bool {
				Game::exitDisplay();
				acted->set(true);
				return true;
			})));

		callbacks->add(new PopupDisplay::PopupActionCallback(
			u"ENTER|Y"_s, lambda<PopupDisplay::PopupActionCallback::ActionCallback>([=, this](Menu* m) -> bool {
				Game::exitDisplay();
				continues->set(true);
				doBackup->set(true);
				acted->set(true);
				return true;
			})));

		callbacks->add(new PopupDisplay::PopupActionCallback(
			u"N"_s, lambda<PopupDisplay::PopupActionCallback::ActionCallback>([=, this](Menu* m) -> bool {
				Game::exitDisplay();
				continues->set(true);
				acted->set(true);
				return true;
			})));

		Game::setDisplay(
			new PopupDisplay(new PopupDisplay::PopupConfig(u"minicraft.displays.save.popup_display.world_backup_prompt"_s, callbacks, 2),
				entries->toArray(newArray<ListEntry*>(0))));

		while (true) {
			if (acted->get()) {
				if (continues->get()) {
					if (doBackup->get()) {
						Logging::SAVELOAD->info(box(u"Performing world backup..."_s));
						int i = 0;
						String filename = worldname;
						File* f = new File(location + u"/saves/"_s, filename);
						while (f->exists()) { // Increments world name if world exists
							i++;
							filename = worldname + u" ("_s + i + u")"_s;
							f = new File(location + u"/saves/"_s, filename);
						}
						f->mkdirs();
						try {
							FileHandler::copyFolderContents(
								Path::get(location, Array<String> {u"saves"_s, worldname}), f->toPath(), FileHandler::SKIP, false);
						} catch (IOException* e) {
							(void)e;
							Logging::SAVELOAD->error(e, u"Error occurs while performing world backup, loading aborted"_s);
							throw new RuntimeException(new InterruptedException(u"World loading interrupted."_s));
						}

						Logging::SAVELOAD->info(u"World backup \"{}\" is created."_s, Array<Object*> {box(filename)});
						WorldSelectDisplay::updateWorlds();
					} else {
						Logging::SAVELOAD->warn(box(u"World backup is skipped."_s));
					}
					Logging::SAVELOAD->debug(box(u"World loading continues..."_s));
				} else {
					Logging::SAVELOAD->info(box(u"User cancelled world loading, loading aborted."_s));
					throw new RuntimeException(new InterruptedException(u"World loading interrupted."_s));
				}

				break;
			}

			try {
				Thread::sleep((int64_t)10);
			} catch (InterruptedException* ignored) {
				(void)ignored;
			}
		}
	}

	if (worldVer->compareTo(new Version(u"1.9.2"_s)) < 0) {
		new LegacyLoad(worldname);
	} else {
		location += u"/saves/"_s + worldname + u"/"_s;

		percentInc = 5 + Game::levels.length - 1; // For the methods below, and world.

		percentInc = 100.0f / percentInc;

		LoadingDisplay::setPercentage(0);
		this->loadGame(u"Game"_s); // More of the version will be determined here
		if (worldVer->compareTo(new Version(u"2.3.0-dev2"_s)) > 0) {
			loadWorldInf(u"Level"_s);
		} else {
			loadWorld(u"Level"_s);
		}
		loadEntities(u"Entities"_s);
		loadInventory(u"Inventory"_s, Game::player->getInventory());
		loadPlayer(u"Player"_s, Game::player);

		if (deathChest != nullptr && deathChest->getInventory()->invSize() > 0) {
			Game::player->getLevel()->add(deathChest, Game::player->x, Game::player->y);
			Logging::SAVELOAD->debug(box(u"Added DeathChest which contains exceed items."_s));
		}

		if (worldVer->compareTo(new Version(u"2.2.0-dev3"_s)) < 0) {
			Logging::SAVELOAD->trace(box(u"Old version dungeon detected."_s));
			ArrayList<ListEntry*>* entries = new ArrayList<ListEntry*>();
			entries->addAll(genericCast<Collection<ListEntry*>>(Arrays::asList<StringEntry*>(StringEntry::useLines(Color::RED,
				Array<String> {Localization::getLocalized(u"minicraft.displays.loading.regeneration_popup.display.0"_s, Array<Object*>()),
					Localization::getLocalized(u"minicraft.displays.loading.regeneration_popup.display.1"_s, Array<Object*>()),
					Localization::getLocalized(u"minicraft.displays.loading.regeneration_popup.display.2"_s, Array<Object*>())}))));

			entries->addAll(genericCast<Collection<ListEntry*>>(Arrays::asList<StringEntry*>(StringEntry::useLines(
				Color::WHITE, Array<String> {u""_s,
								  Localization::getLocalized(u"minicraft.displays.loading.regeneration_popup.display.3"_s,
									  Array<Object*> {box(Game::input->getMapping(u"select"_s))}),
								  Localization::getLocalized(u"minicraft.displays.loading.regeneration_popup.display.4"_s,
									  Array<Object*> {box(Game::input->getMapping(u"exit"_s))})}))));

			AtomicBoolean* acted = new AtomicBoolean(false);
			AtomicBoolean* continues = new AtomicBoolean(false);

			ArrayList<PopupDisplay::PopupActionCallback*>* callbacks = new ArrayList<PopupDisplay::PopupActionCallback*>();
			callbacks->add(new PopupDisplay::PopupActionCallback(
				u"select"_s, lambda<PopupDisplay::PopupActionCallback::ActionCallback>([=, this](Menu* popup) -> bool {
					Game::exitDisplay();
					acted->set(true);
					continues->set(true);
					return true;
				})));

			callbacks->add(new PopupDisplay::PopupActionCallback(
				u"exit"_s, lambda<PopupDisplay::PopupActionCallback::ActionCallback>([=, this](Menu* popup) -> bool {
					Game::exitDisplay();
					acted->set(true);
					return true;
				})));

			Game::setDisplay(
				new PopupDisplay(new PopupDisplay::PopupConfig(nullptr, callbacks, 0), entries->toArray(newArray<ListEntry*>(0))));

			while (true) {
				if (acted->get()) {
					if (continues->get()) {
						Logging::SAVELOAD->trace(box(u"Regenerating dungeon (B4)..."_s));
						LoadingDisplay::setMessage(u"minicraft.displays.loading.message.dungeon_regeneration"_s);
						int lvlidx = World::lvlIdx(-4);
						bool reAdd = Game::player->getLevel()->depth == -4;
						Level* oriLevel = Game::levels[lvlidx];
						Game::levels[lvlidx] =
							new Level(oriLevel->w, oriLevel->h, oriLevel->getSeed(), -4, Game::levels[World::lvlIdx(-3)], true);
						if (reAdd) {
							Game::levels[lvlidx]->add(Game::player);
						}
					} else {
						throw new RuntimeException(new InterruptedException(u"World loading interrupted."_s));
					}

					break;
				}

				try {
					Thread::sleep((int64_t)10);
				} catch (InterruptedException* ignored) {
					(void)ignored;
				}
			}
		}
	}
}

Load::Load() : Load(Game::VERSION) {}

Load::Load(Version* worldVersion) : Load(false, false) {
	worldVer = worldVersion;
}

Load::Load(bool loadConfig, bool partialLoad) {
	location = Game::gameDir;
	worldVer = nullptr;

	data = new ArrayList<String>();
	extradata = new ArrayList<String>();
	if (!loadConfig) {
		return;
	}
	bool resave = false;

	location += u"/"_s;

	// Check if Preferences.json exists. (new version)
	if ((new File(location + u"Preferences.json"_s))->exists()) {
		loadPrefs(u"Preferences"_s, partialLoad);

		// Check if Preferences.miniplussave exists. (old version)
	} else if ((new File(location + u"Preferences"_s + extension))->exists()) {
		loadPrefsOld(u"Preferences"_s, partialLoad);
		Logging::SAVELOAD->info(box(u"Upgrading preferences to JSON."_s));
		resave = true;

		// No preferences file found.
	} else {
		Logging::SAVELOAD->warn(box(u"No preferences found, creating new file."_s));
		resave = true;
	}

	if (partialLoad) {
		return;
	} // Partial loading only loads partial preferences

	// Load unlocks. (new version)
	File* testFileOld = new File(location + u"unlocks"_s + extension);
	File* testFile = new File(location + u"Unlocks"_s + extension);
	if ((new File(location + u"Unlocks.json"_s))->exists()) {
		loadUnlocks(u"Unlocks"_s);
	} else if (testFile->exists() || testFileOld->exists()) { // Load old version
		if (testFileOld->exists() && !testFile->exists()) {
			if (testFileOld->renameTo(testFile)) {
				new LegacyLoad(testFile);
			} else {
				Logging::SAVELOAD->info(box(u"Failed to rename unlocks to Unlocks; loading old version."_s));
				new LegacyLoad(testFileOld);
			}
		}

		loadUnlocksOld(u"Unlocks"_s);
		resave = true;
		Logging::SAVELOAD->info(box(u"Upgrading unlocks to JSON."_s));
	} else {
		Logging::SAVELOAD->warn(box(u"No unlocks found, creating new file."_s));
		resave = true;
	}

	// We need to load everything before we save, so it doesn't overwrite anything.
	if (resave) {
		new Save();
	}
}

Version* Load::getWorldVersion() {
	return worldVer;
}

ArrayList<String>* Load::loadFile(String filename) {
	ArrayList<String>* lines = new ArrayList<String>();

	for (String line : platform::Resources::open(filename)->readString().split(u"\n"_s)) {
		lines->add(line);
	}

	return lines;
}

void Load::loadFromFile(String filename) {
	data->clear();
	extradata->clear();

	String total;
	try {
		total = loadFromFile(filename, true);
		if (total.length() > 0) { // Safe splitting with JSON styled element.
			data->addAll(splitUnwrappedCommas(total));
		}
	} catch (IOException* ex) {
		(void)ex;
		ex->printStackTrace();
	}

	if (filename.contains(u"Level"_s)) {
		try {
			total = Load::loadFromFile(filename.substring(0, filename.lastIndexOf(u"/"_s) + 7) + u"data"_s + extension, true);
			extradata->addAll(Arrays::asList<String>(total.split(u","_s)));
		} catch (IOException* ex) {
			(void)ex;
			ex->printStackTrace();
		}
	}

	LoadingDisplay::progress(percentInc);
}

void Load::loadFromFile(String filename, List<String>* data) {
	data->clear();

	String total;
	try {
		total = loadFromFile(filename, true);
		if (total.length() > 0) { // Safe splitting with JSON styled element.
			data->addAll(splitUnwrappedCommas(total));
		}
	} catch (IOException* ex) {
		(void)ex;
		ex->printStackTrace();
	}

	LoadingDisplay::progress(percentInc);
}

ArrayList<String>* Load::splitUnwrappedCommas(String input) {
	ArrayList<String>* out = new ArrayList<String>();
	int lastIdx = 0;
	// 0 {}; 1 []; 2 ()
	Stack<Integer>* bracketCounter = new Stack<Integer>();
	char16_t openBracket0 = u'{';
	char16_t openBracket1 = u'[';
	char16_t openBracket2 = u'(';
	char16_t closeBracket0 = u'}';
	char16_t closeBracket1 = u']';
	char16_t closeBracket2 = u')';
	char16_t commaChar = u',';
	Predicate<Integer>* checkDiff = lambda<Predicate<Integer>>([=](Integer ch) -> bool {
		if (bracketCounter->isEmpty()) {
			return true;
		}
		return !bracketCounter->peek().equals(ch);
	});

	for (int i = 0; i < input.length(); i++) {
		char16_t ch = input.charAt(i);
		if (ch == commaChar && bracketCounter->isEmpty()) {
			String str = input.substring(lastIdx + (input.charAt(lastIdx) == commaChar ? 1 : 0), i).trim();
			lastIdx = i;
			out->add(str); // Empty strings are expected.
		} else if (ch == openBracket0) {
			bracketCounter->push(Integer(0));
		} else if (ch == closeBracket0) {
			if (checkDiff->test(Integer(0))) {
				throw new RuntimeException(
					String::format(u"Invalid closing char %s index %s. Input: \"%s\""_s, Array<Object*> {box(ch), box(i), box(input)}));
			}
			bracketCounter->pop();
		} else if (ch == openBracket1) {
			bracketCounter->push(Integer(1));
		} else if (ch == closeBracket1) {
			if (checkDiff->test(Integer(1))) {
				throw new RuntimeException(
					String::format(u"Invalid closing char %s index %s. Input: \"%s\""_s, Array<Object*> {box(ch), box(i), box(input)}));
			}
			bracketCounter->pop();
		} else if (ch == openBracket2) {
			bracketCounter->push(Integer(2));
		} else if (ch == closeBracket2) {
			if (checkDiff->test(Integer(2))) {
				throw new RuntimeException(
					String::format(u"Invalid closing char %s index %s. Input: \"%s\""_s, Array<Object*> {box(ch), box(i), box(input)}));
			}
			bracketCounter->pop();
		}
	}

	String str = input.substring(lastIdx).trim();
	if (!str.isEmpty() && !str.chars()->allMatch(lambda<IntPredicate>([=](int arg) -> bool { return Character::isWhitespace(arg); }))
		&& !(str.length() == 1 && str.charAt(0) == commaChar)) {
		out->add(str);
	}

	if (bracketCounter->size() > 0) {
		throw new RuntimeException(String::format(u"Bracket not closed. Input: \"%s\""_s, Array<Object*> {box(input)}));
	}

	return out;
}

String Load::loadFromFile(String filename, bool isWorldSave) {
	StringBuilder* total = new StringBuilder();

	{
		BufferedReader* br = new BufferedReader(new FileReader(filename));
		Finally closebr([&]() { br->close(); });
		String curLine;
		while ((curLine = br->readLine()) != nullptr) {
			total->append(curLine)->append(isWorldSave ? u""_s : u"\n"_s);
		}
	}

	return total->toString();
}

void Load::loadGame(String filename) {
	loadFromFile(location + filename + extension);

	worldVer = new Version(data->remove(0)); // Gets the world version

	if (worldVer->compareTo(new Version(u"2.2.0-dev1"_s)) >= 0) {
		World::setWorldSeed(Long::parseLong(data->remove(0)));
	} else {
		World::setWorldSeed(0);
	}

	if (worldVer->compareTo(new Version(u"2.0.4-dev8"_s)) >= 0) {
		loadMode(data->remove(0));
	}

	Updater::setTime(Integer::parseInt(data->remove(0)));

	Updater::gameTime = Integer::parseInt(data->remove(0));
	if (worldVer->compareTo(new Version(u"1.9.3-dev2"_s)) >= 0) {
		Updater::pastDay1 = Updater::gameTime > 65000;
	} else {
		Updater::gameTime = 65000; // Prevents time cheating.
	}

	int diffIdx = Integer::parseInt(data->remove(0));
	if (worldVer->compareTo(new Version(u"1.9.3-dev3"_s)) < 0) {
		diffIdx--;
	} // Account for change in difficulty

	Settings::setIdx(u"diff"_s, diffIdx);

	AirWizard::beaten = Boolean::parseBoolean(data->remove(0));

	// Check if the AirWizard was beaten in versions prior to 2.1.0
	if (worldVer->compareTo(new Version(u"2.1.0-dev2"_s)) < 0) {
		if (AirWizard::beaten) {
			Logging::SAVELOAD->debug(box(u"AirWizard was beaten in an old version, giving achievement..."_s));
			AchievementsDisplay::setAchievement(u"minicraft.achievement.airwizard"_s, true);
		}
	}

	if (worldVer->compareTo(new Version(u"2.2.0-dev1"_s)) >= 0) {
		Settings::set(u"quests"_s, box(Boolean::parseBoolean(data->remove(0))));
		Settings::set(u"tutorials"_s, box(Boolean::parseBoolean(data->remove(0))));
	}
}

void Load::loadMode(String modedata) {
	int mode = 0;
	if (modedata.contains(u";"_s)) {
		Array<String> modeinfo = modedata.split(u";"_s);
		mode = Integer::parseInt(modeinfo[0]);
		if (worldVer->compareTo(new Version(u"2.0.3"_s)) <= 0) {
			mode--;
		} // We changed the min mode idx from 1 to 0.
		if (mode == 3) {
			Updater::scoreTime = Integer::parseInt(modeinfo[1]);
			if (worldVer->compareTo(new Version(u"1.9.4"_s)) >= 0) {
				Settings::set(u"scoretime"_s, box(modeinfo[2]));
			}
		}
	} else {
		mode = Integer::parseInt(modedata);
		if (worldVer->compareTo(new Version(u"2.0.3"_s)) <= 0) {
			mode--;
		} // We changed the min mode idx from 1 to 0.

		if (mode == 3) {
			Updater::scoreTime = 300;
		}
	}

	Settings::setIdx(u"mode"_s, mode);
}

void Load::loadPrefsOld(String filename, bool partialLoad) {
	loadFromFile(location + filename + extension);
	Version* prefVer =
		new Version(u"2.0.2"_s); // the default, b/c this doesn't really matter much being specific past this if it's not set below.

	if (!data->get(2).contains(u";"_s)) {
		// signifies that this file was last written to by a version after 2.0.2.
		prefVer = new Version(data->remove(0));
	}

	Settings::set(u"sound"_s, box(Boolean::parseBoolean(data->remove(0))));
	Settings::set(u"autosave"_s, box(Boolean::parseBoolean(data->remove(0))));

	if (prefVer->compareTo(new Version(u"2.0.4-dev2"_s)) >= 0) {
		Settings::set(u"fps"_s, box(Integer::parseInt(data->remove(0))));
	}

	if (partialLoad) {
		return;
	} // Partial loading only loads basic settings.

	if (prefVer->compareTo(new Version(u"2.0.7-dev5"_s)) >= 0) {
		data->remove(0); // Numeral skin indices are replaced.
	}

	List<String>* subdata = nullptr;
	if (prefVer->compareTo(new Version(u"2.0.3-dev1"_s)) < 0) {
		subdata = data;
	} else {
		MultiplayerDisplay::savedIP = data->remove(0);
		if (prefVer->compareTo(new Version(u"2.0.3-dev3"_s)) > 0) {
			MultiplayerDisplay::savedUUID = data->remove(0);
			MultiplayerDisplay::savedUsername = data->remove(0);
		}

		// Get legacy language and convert it into the current format.
		if (prefVer->compareTo(new Version(u"2.0.4-dev3"_s)) >= 0) {
			// Get language and convert into locale.
			String lang;
			switch (indexOfString(data->remove(0), {u"english"_s, u"french"_s, u"hungarian"_s, u"indonesia"_s, u"italiano"_s,
													   u"norwegian"_s, u"portugues"_s, u"spanish"_s, u"turkish"_s})) {
				case 0: // "english"
					lang = u"en-us"_s;
					break;
				case 1: // "french"
					lang = u"fr-fr"_s;
					break;
				case 2: // "hungarian"
					lang = u"hu-hu"_s;
					break;
				case 3: // "indonesia"
					lang = u"id-id"_s;
					break;
				case 4: // "italiano"
					lang = u"it-it"_s;
					break;
				case 5: // "norwegian"
					lang = u"nb-no"_s;
					break;
				case 6: // "portugues"
					lang = u"pt-pt"_s;
					break;
				case 7: // "spanish"
					lang = u"es-es"_s;
					break;
				case 8: // "turkish"
					lang = u"tr-tr"_s;
					break;
				default:
					lang = nullptr;
					break;
			}

			if (lang != nullptr) {
				Localization::changeLanguage(lang);
			}
		}

		String keyData = data->get(0);
		subdata = Arrays::asList<String>(keyData.split(u":"_s));
	}

	for (String keymap : *subdata) {
		Array<String> map = keymap.split(u";"_s);
		Game::input->setKey(map[0], map[1]);
	}
}

void Load::loadPrefs(String filename, bool partialLoad) {
	JSONObject* json = nullptr;
	try {
		json = new JSONObject(loadFromFile(location + filename + u".json"_s, false));
	} catch (JSONException* ex) {
		(void)ex;
		ex->printStackTrace();
		return;
	} catch (IOException* ex) {
		(void)ex;
		ex->printStackTrace();
		return;
	}

	/* Start of the parsing */
	Version* prefVer = new Version(json->getString(u"version"_s));

	// Settings
	Settings::set(u"sound"_s, box(json->getBoolean(u"sound"_s)));
	Settings::set(u"autosave"_s, box(json->getBoolean(u"autosave"_s)));
	Settings::set(u"fps"_s, box(json->getInt(u"fps"_s)));
	Settings::set(u"showquests"_s, box(json->optBoolean(u"showquests"_s, true)));
	if (json->has(u"hwa"_s)) {
		Settings::set(u"hwa"_s, box(json->getBoolean(u"hwa"_s)));
	} // Default should have been configured
	Settings::setIdx(u"touchlayout"_s, json->has(u"touchlayout"_s) ? json->getInt(u"touchlayout"_s) : 0);
	Settings::set(u"touchmargin"_s, box(json->has(u"touchmargin"_s) ? json->getInt(u"touchmargin"_s) : 4));

	if (partialLoad) {
		return;
	} // Partial loading only loads basic settings.

	if (json->has(u"lang"_s)) {
		String lang = json->getString(u"lang"_s);
		Localization::changeLanguage(lang);
	}

	SkinDisplay::setSelectedSkin(json->optString(u"skin"_s, u"minicraft.skin.paul"_s));
	SkinDisplay::releaseSkins();

	// Load keymap
	JSONArray* keyData = json->getJSONArray(u"keymap"_s);
	List<Object*>* subdata = keyData->toList();

	for (Object* key : *subdata) {
		String str = key->toString();

		// Split key and value
		Array<String> map = str.split(u";"_s);
		Game::input->setKey(map[0], map[1]);
	}

	JSONArray* packsJSON = json->optJSONArray(u"resourcePacks"_s);
	if (packsJSON != nullptr) {
		Array<String> packs = newArray<String>(packsJSON->length());
		for (int i = 0; i < packs.length; i++) {
			packs[i] = packsJSON->getString(i);
		}

		ResourcePackDisplay::loadResourcePacks(packs);
		ResourcePackDisplay::reloadResources();
	}

	ResourcePackDisplay::releaseUnloadedPacks();
}

void Load::loadUnlocksOld(String filename) {
	loadFromFile(location + filename + extension);

	for (String unlock : *data) {
		unlock = unlock.replace(u"HOURMODE"_s, u"H_ScoreTime"_s)
					 .replace(u"MINUTEMODE"_s, u"M_ScoreTime"_s)
					 .replace(u"M_ScoreTime"_s, u"_ScoreTime"_s)
					 .replace(u"2H_ScoreTime"_s, u"120_ScoreTime"_s);

		if (unlock.contains(u"_ScoreTime"_s)) {
			Settings::getEntry(u"scoretime"_s)
				->setValueVisibility(box(Integer::parseInt(unlock.substring(0, unlock.indexOf(u"_"_s)))), true);
		}
	}
}

void Load::loadUnlocks(String filename) {
	JSONObject* json = nullptr;
	try {
		json = new JSONObject(loadFromFile(location + filename + u".json"_s, false));
	} catch (JSONException* ex) {
		(void)ex;
		ex->printStackTrace();
		return;
	} catch (IOException* ex) {
		(void)ex;
		ex->printStackTrace();
		return;
	}

	for (Object* i : *json->getJSONArray(u"visibleScoreTimes"_s)) {
		Settings::getEntry(u"scoretime"_s)->setValueVisibility(i, true); // Minutes
	}

	// Load unlocked achievements.
	if (json->has(u"unlockedAchievements"_s)) {
		AchievementsDisplay::unlockAchievements(json->getJSONArray(u"unlockedAchievements"_s));
	}
}

void Load::loadWorld(String filename) {
	for (int l = World::maxLevelDepth; l >= World::minLevelDepth; l--) {
		LoadingDisplay::setMessage(Level::getDepthString(l), false);
		int lvlidx = World::lvlIdx(l);
		loadFromFile(location + filename + lvlidx + extension);

		int lvlw = Integer::parseInt(data->get(0));
		int lvlh = Integer::parseInt(data->get(1));

		bool hasSeed = worldVer->compareTo(new Version(u"2.0.7-dev2"_s)) >= 0;
		int64_t seed = hasSeed ? Long::parseLong(data->get(2)) : 0;
		Settings::set(u"size"_s, box(lvlw));

		ChunkManager* map = new ChunkManager();

		for (int x = 0; x < lvlw; x++) {
			for (int y = 0; y < lvlh; y++) {
				int tileArrIdx = y + x * lvlw;
				int tileidx =
					y
					+ x * lvlh; // the tiles are saved with x outer loop, and y inner loop, meaning that the list reads down, then right one, rather than right, then down one.
				String tilename = data->get(tileidx + (hasSeed ? 4 : 3));
				if (worldVer->compareTo(new Version(u"1.9.4-dev6"_s)) < 0) {
					int tileID = Integer::parseInt(tilename); // they were id numbers, not names, at this point
					if (Tiles::oldids->get(tileID) != nullptr) {
						tilename = Tiles::oldids->get(tileID);
					} else {
						Logging::SAVELOAD->warn(box(u"Tile list doesn't contain tile "_s + tileID));
						tilename = u"grass"_s;
					}
				}

				if (tilename.equalsIgnoreCase(u"Wool"_s)) {
					if (worldVer->compareTo(new Version(u"2.0.6-dev4"_s)) < 0) {
						switch (Integer::parseInt(extradata->get(tileidx))) {
							case 1:
								tilename = u"Red Wool"_s;
								break;
							case 2:
								tilename = u"Yellow Wool"_s;
								break;
							case 3:
								tilename = u"Green Wool"_s;
								break;
							case 4:
								tilename = u"Blue Wool"_s;
								break;
							case 5:
								tilename = u"Black Wool"_s;
								break;
							default:
								tilename = u"White Wool"_s;
						}
					} else if (worldVer->compareTo(new Version(u"2.3.0-dev1"_s)) < 0) {
						tilename = u"White Wool"_s;
					}
				} else if (l == World::minLevelDepth + 1 && tilename.equalsIgnoreCase(u"Lapis"_s)
						   && worldVer->compareTo(new Version(u"2.0.3-dev6"_s)) < 0) {
					if (Math::random() < 0.8) {
						// don't replace *all* the lapis
						tilename = u"Gem Ore"_s;
					}
				} else if (tilename.equalsIgnoreCase(u"Cloud Cactus"_s)) {
					// Check the eight tiles around the cloud cactus to see if it is empty.
					for (int yy = y - 1; yy <= y + 1; yy++) {
						for (int xx = x - 1; xx <= x + 1; xx++) {
							if (data->get(xx + yy * lvlw + (hasSeed ? 4 : 3)).equalsIgnoreCase(u"Infinite Fall"_s)) {
								tilename = u"Infinite Fall"_s;
								break;
							}
						}
					}
				}

				// Tiles are read in an ord
				loadTile(worldVer, map, x, y, tilename, extradata->get(tileidx));
			}
		}

		Level* parent = Game::levels[World::lvlIdx(l + 1)];
		Game::levels[lvlidx] = new Level(lvlw, lvlh, seed, l, parent, false);

		Level* curLevel = Game::levels[lvlidx];
		curLevel->chunkManager = map;

		// Tile initialization
		for (int x = 0; x < curLevel->w; ++x) {
			for (int y = 0; y < curLevel->h; ++y) {
				curLevel->getTile(x, y)->onTileSet(curLevel, x, y);
			}
		}
		for (int x = 0; x < curLevel->w / ChunkManager::CHUNK_SIZE; x++) {
			for (int y = 0; y < curLevel->h / ChunkManager::CHUNK_SIZE; y++) {
				curLevel->chunkManager->setChunkStage(x, y, ChunkManager::CHUNK_STAGE_DONE);
			}
		}

		if (Logging::logLevel) {
			curLevel->printTileLocs(Tiles::get(u"Stairs Down"_s));
		}

		if (parent == nullptr) {
			continue;
		}
		/// confirm that there are stairs in all the places that should have stairs.
		for (Point* p : *parent->getMatchingTiles(Tiles::get(u"Stairs Down"_s))) {
			if (curLevel->getTile(p->x, p->y) != Tiles::get(u"Stairs Up"_s)) {
				curLevel->printLevelLoc(u"INCONSISTENT STAIRS detected; placing stairsUp"_s, p->x, p->y);
				curLevel->setTile(p->x, p->y, Tiles::get(u"Stairs Up"_s));
			}
		}
		for (Point* p : *curLevel->getMatchingTiles(Tiles::get(u"Stairs Up"_s))) {
			if (parent->getTile(p->x, p->y) != Tiles::get(u"Stairs Down"_s)) {
				parent->printLevelLoc(u"INCONSISTENT STAIRS detected; placing stairsDown"_s, p->x, p->y);
				parent->setTile(p->x, p->y, Tiles::get(u"Stairs Down"_s));
			}
		}
	}

	LoadingDisplay::setMessage(u"minicraft.displays.loading.message.quests"_s);

	if ((new File(location + u"Quests.json"_s))->exists()) {
		Logging::SAVELOAD->warn(box(u"Quest.json exists and it has been deprecated; renaming..."_s));
		try {
			Files::move(Path::get(location, Array<String> {u"Quests.json"_s}), Path::get(location, Array<String> {u"Quests.json_old"_s}));
		} catch (IOException* e) {
			(void)e;
			Logging::SAVELOAD->warn(box(u"Quest.json renamed failed."_s));
		}
	}

	bool advancementsLoadSucceeded = false;
	if ((new File(location + u"advancements.json"_s))->exists()) {
		try {
			JSONObject* questsObj = new JSONObject(loadFromFile(location + u"advancements.json"_s, true));
			Version* dataVersion = new Version(questsObj->getString(u"Version"_s));
			TutorialDisplayHandler::load(questsObj);
			AdvancementElement::loadRecipeUnlockingElements(questsObj);
			QuestsDisplay::load(questsObj);
			advancementsLoadSucceeded = true;
		} catch (IOException* e) {
			(void)e;
			Logging::SAVELOAD->error(e, u"Unable to load advancements.json, loading default quests instead."_s);
		}
	} else {
		Logging::SAVELOAD->debug(box(u"advancements.json not found, loading default quests instead."_s));
	}

	if (!advancementsLoadSucceeded) {
		TutorialDisplayHandler::reset(false);
		AdvancementElement::resetRecipeUnlockingElements();
		QuestsDisplay::resetGameQuests();
	}

	bool signsLoadSucceeded = false;
	if ((new File(location + u"signs.json"_s))->exists()) {
		try {
			JSONObject* fileObj = new JSONObject(loadFromFile(location + u"signs.json"_s, true));
			Version* dataVersion = new Version(fileObj->getString(u"Version"_s));
			JSONArray* dataObj = fileObj->getJSONArray(u"signs"_s);
			HashMap<MapEntry<Integer, Point*>*, List<String>*>* signTexts = new HashMap<MapEntry<Integer, Point*>*, List<String>*>();
			for (int i = 0; i < dataObj->length(); i++) {
				JSONObject* signObj = dataObj->getJSONObject(i);
				signTexts->put(new SimpleEntry<Integer, Point*>(
								   Integer(signObj->getInt(u"level"_s)), new Point(signObj->getInt(u"x"_s), signObj->getInt(u"y"_s))),
					signObj->getJSONArray(u"lines"_s)
						->toList()
						->stream()
						->map<String>(lambda<Function<Object*, String>>([=, this](Object* e) -> String { return unbox<String>(e); }))
						->collect(Collectors::toList()));
			}

			SignDisplay::loadSignTexts(signTexts);
			signsLoadSucceeded = true;
		} catch (IOException* e) {
			(void)e;
			Logging::SAVELOAD->error(e, u"Unable to load signs.json, reset sign data instead."_s);
		}
	} else {
		Logging::SAVELOAD->debug(box(u"signs.json not found, reset sign data instead."_s));
	}

	if (!signsLoadSucceeded) {
		SignDisplay::resetSignTexts();
	}
}

void Load::loadWorldInf(String filename) {
	loadFromFile(location + u"/Game"_s + extension, extradata);
	int64_t seed = Long::parseLong(extradata->get(1));
	Random* random = new Random(seed); // Gives each level the seed with which it was created, see `World::initWorld`.
	for (int l = World::maxLevelDepth; l >= World::minLevelDepth; l--) {
		LoadingDisplay::setMessage(Level::getDepthString(l), false);
		int lvlidx = World::lvlIdx(l);
		String index = location + filename + lvlidx + u"/index"_s + extension;
		loadFromFile(index, data);
		if (!data->isEmpty() && data->get(data->size() - 1).isEmpty()) { // `Save::join` ends the list of the last level with two commas.
			data->remove(data->size() - 1);
		}
		// Without this, new land would replace the land of the player. An empty file is valid, the level was not visited.
		if (!(new File(index))->exists() || data->size() % 2 != 0) {
			throw new RuntimeException(u"The list of the chunks of the level "_s + l + u" is damaged"_s);
		}

		Set<Point*>* chunks = new HashSet<Point*>();
		while (data->size() >= 2) {
			chunks->add(new Point(Integer::parseInt(data->remove(0)), Integer::parseInt(data->remove(0))));
		}

		ChunkManager* map = new ChunkManager();
		Level* parent = Game::levels[World::lvlIdx(l + 1)];
		Game::levels[lvlidx] =
			new Level(unbox<int>(Settings::get(u"size"_s)), unbox<int>(Settings::get(u"size"_s)), random->nextLong(), l, parent, false);

		Level* curLevel = Game::levels[lvlidx];
		curLevel->chunkManager = map;
		for (Point* c : *chunks) {
			loadFromFile(location + filename + lvlidx + u"/t."_s + c->x + u"."_s + c->y + extension, data);
			loadFromFile(location + filename + lvlidx + u"/d."_s + c->x + u"."_s + c->y + extension, extradata);
			if (Math::min(data->size(), extradata->size()) < ChunkManager::CHUNK_SIZE * ChunkManager::CHUNK_SIZE) {
				throw new RuntimeException(u"The files of the chunk "_s + c->x + u", "_s + c->y + u" of the level "_s + l + u" are damaged"_s);
			}
			for (int x = 0; x < ChunkManager::CHUNK_SIZE; x++) {
				for (int y = 0; y < ChunkManager::CHUNK_SIZE; y++) {
					int tileidx =
						y
						+ x
							  * ChunkManager::
								  CHUNK_SIZE; // the tiles are saved with x outer loop, and y inner loop, meaning that the list reads down, then right one, rather than right, then down one.
					int tX = x + c->x * ChunkManager::CHUNK_SIZE;
					int tY = y + c->y * ChunkManager::CHUNK_SIZE;
					loadTile(worldVer, map, tX, tY, data->get(tileidx), extradata->get(tileidx));
					map->getTile(tX, tY)->onTileSet(curLevel, tX, tY);
				}
			}
			map->setChunkStage(c->x, c->y, ChunkManager::CHUNK_STAGE_DONE);
			map->getChunk(c->x, c->y)->changed = worldVer->compareTo(Game::VERSION) != 0; // The names of the tiles can change between versions.
		}

		if (Logging::logLevel) {
			curLevel->printTileLocs(Tiles::get(u"Stairs Down"_s));
		}

		if (parent == nullptr) {
			continue;
		}
		/// confirm that there are stairs in all the places that should have stairs.
		// if there isn't, make them
		for (Point* p : *parent->getMatchingTiles(Tiles::get(u"Stairs Down"_s))) {
			if (curLevel->isGenerated(p->x, p->y) && curLevel->getTile(p->x, p->y) != Tiles::get(u"Stairs Up"_s)) {
				curLevel->repairStairs(p->x, p->y);
			}
		}
		for (Point* p : *curLevel->getMatchingTiles(Tiles::get(u"Stairs Up"_s))) {
			if (parent->isGenerated(p->x, p->y) && parent->getTile(p->x, p->y) != Tiles::get(u"Stairs Down"_s)) {
				curLevel->repairStairs(p->x, p->y);
			}
		}
	}

	LoadingDisplay::setMessage(u"minicraft.displays.loading.message.quests"_s);

	if ((new File(location + u"Quests.json"_s))->exists()) {
		Logging::SAVELOAD->warn(box(u"Quest.json exists and it has been deprecated; renaming..."_s));
		try {
			Files::move(Path::get(location, Array<String> {u"Quests.json"_s}), Path::get(location, Array<String> {u"Quests.json_old"_s}));
		} catch (IOException* e) {
			(void)e;
			Logging::SAVELOAD->warn(box(u"Quest.json renamed failed."_s));
		}
	}

	bool advancementsLoadSucceeded = false;
	if ((new File(location + u"advancements.json"_s))->exists()) {
		try {
			JSONObject* questsObj = new JSONObject(loadFromFile(location + u"advancements.json"_s, true));
			Version* dataVersion = new Version(questsObj->getString(u"Version"_s));
			TutorialDisplayHandler::load(questsObj);
			AdvancementElement::loadRecipeUnlockingElements(questsObj);
			QuestsDisplay::load(questsObj);
			advancementsLoadSucceeded = true;
		} catch (IOException* e) {
			(void)e;
			Logging::SAVELOAD->error(e, u"Unable to load advancements.json, loading default quests instead."_s);
		}
	} else {
		Logging::SAVELOAD->debug(box(u"advancements.json not found, loading default quests instead."_s));
	}

	if (!advancementsLoadSucceeded) {
		TutorialDisplayHandler::reset(false);
		AdvancementElement::resetRecipeUnlockingElements();
		QuestsDisplay::resetGameQuests();
	}

	bool signsLoadSucceeded = false;
	if ((new File(location + u"signs.json"_s))->exists()) {
		try {
			JSONObject* fileObj = new JSONObject(loadFromFile(location + u"signs.json"_s, true));
			Version* dataVersion = new Version(fileObj->getString(u"Version"_s));
			JSONArray* dataObj = fileObj->getJSONArray(u"signs"_s);
			HashMap<MapEntry<Integer, Point*>*, List<String>*>* signTexts = new HashMap<MapEntry<Integer, Point*>*, List<String>*>();
			for (int i = 0; i < dataObj->length(); i++) {
				JSONObject* signObj = dataObj->getJSONObject(i);
				signTexts->put(new SimpleEntry<Integer, Point*>(
								   Integer(signObj->getInt(u"level"_s)), new Point(signObj->getInt(u"x"_s), signObj->getInt(u"y"_s))),
					signObj->getJSONArray(u"lines"_s)
						->toList()
						->stream()
						->map<String>(lambda<Function<Object*, String>>([=, this](Object* e) -> String { return unbox<String>(e); }))
						->collect(Collectors::toList()));
			}

			SignDisplay::loadSignTexts(signTexts);
			signsLoadSucceeded = true;
		} catch (IOException* e) {
			(void)e;
			Logging::SAVELOAD->error(e, u"Unable to load signs.json, reset sign data instead."_s);
		}
	} else {
		Logging::SAVELOAD->debug(box(u"signs.json not found, reset sign data instead."_s));
	}

	if (!signsLoadSucceeded) {
		SignDisplay::resetSignTexts();
	}
}

void Load::loadTile(Version* worldVer, ChunkManager* map, int x, int y, String tileName, String tileData) {
	Matcher* matcher = nullptr;
	if ((matcher = OLD_TORCH_TILE_REGEX->matcher(tileName.toUpperCase()))->matches()) {
		map->setTile(x, y, Tiles::get(u"Torch"_s), Tiles::get(matcher->group(1))->id);
	} else {
		int16_t data = 0;
		if (worldVer->compareTo(new Version(u"2.3.0-dev1"_s)) > 0 || !tileName.equalsIgnoreCase(u"FLOWER"_s)) {
			data = Short::parseShort(tileData);
		}
		map->setTile(x, y, Tiles::get(tileName), data);
	}
}

void Load::loadPlayer(String filename, Player* player) {
	LoadingDisplay::setMessage(u"Player"_s);
	loadFromFile(location + filename + extension);
	loadPlayer(player, data);
}

void Load::loadPlayer(Player* player, List<String>* origData) {
	List<String>* data = new ArrayList<String>(origData);
	player->x = Integer::parseInt(data->remove(0));
	player->y = Integer::parseInt(data->remove(0));
	player->spawnx = Integer::parseInt(data->remove(0));
	player->spawny = Integer::parseInt(data->remove(0));
	player->health = Integer::parseInt(data->remove(0));
	if (worldVer->compareTo(new Version(u"2.2.0-dev3"_s)) >= 0) {
		Player::extraHealth = Integer::parseInt(data->remove(0));
	}
	if (worldVer->compareTo(new Version(u"2.0.4-dev7"_s)) >= 0) {
		player->hunger = Integer::parseInt(data->remove(0));
	}
	player->armor = Integer::parseInt(data->remove(0));

	if (worldVer->compareTo(new Version(u"2.0.5-dev5"_s)) >= 0 || player->armor > 0
		|| (worldVer->compareTo(new Version(u"2.0.5-dev4"_s)) == 0 && data->size() > 5)) {
		if (worldVer->compareTo(new Version(u"2.0.4-dev7"_s)) < 0) {
			// Reverse order b/c we are taking from the end
			player->curArmor = cast<ArmorItem>(Items::get(data->remove(data->size() - 1)));
			player->armorDamageBuffer = Integer::parseInt(data->remove(data->size() - 1));
		} else {
			player->armorDamageBuffer = Integer::parseInt(data->remove(0));
			player->curArmor = cast<ArmorItem>(Items::get(data->remove(0), true));
		}
	}
	player->setScore(Integer::parseInt(data->remove(0)));

	if (worldVer->compareTo(new Version(u"2.0.4-dev7"_s)) < 0) {
		int arrowCount = Integer::parseInt(data->remove(0));
		if (worldVer->compareTo(new Version(u"2.0.1-dev1"_s)) < 0) {
			player->getInventory()->add(Items::get(u"arrow"_s), arrowCount)->forEach(lambda<Consumer<Item*>>([=, this](Item* arg) {
				deathChest->getInventory()->add(arg);
			}));
		}
	}

	Game::currentLevel = Integer::parseInt(data->remove(0));
	Level* level = Game::levels[Game::currentLevel];
	if (!player->isRemoved()) {
		player->remove();
	} // Removes the user player from the level, in case they would be added twice.
	if (level != nullptr) {
		level->add(player);
	} else {
		Logging::SAVELOAD->trace(u"Game level to add player {} to is null."_s, Array<Object*> {player});
	}

	if (worldVer->compareTo(new Version(u"2.0.4-dev8"_s)) < 0) {
		String modedata = data->remove(0);
		if (player == Game::player) {
			loadMode(modedata);
		} // Only load if you're loading the main player
	}

	String potioneffects = data->remove(0);
	if (!potioneffects.equals(u"PotionEffects[]"_s)) {
		Array<String> effects = potioneffects.replace(u"PotionEffects["_s, u""_s).replace(u"]"_s, u""_s).split(u":"_s);

		for (String s : effects) {
			Array<String> effect = s.split(u";"_s);
			PotionType* pName = PotionType::valueOf(effect[0]);
			PotionItem::applyPotion(player, pName, Integer::parseInt(effect[1]));
		}
	}

	if (worldVer->compareTo(new Version(u"1.9.4-dev4"_s)) < 0) {
		String colors = data->remove(0).replace(u"["_s, u""_s).replace(u"]"_s, u""_s);
		Array<String> color = colors.split(u";"_s);
		Array<int> cols = newArray<int>(color.length);
		for (int i = 0; i < cols.length; i++) {
			cols[i] = Integer::parseInt(color[i]) / 50;
		}

		String col = u""_s + cols[0] + cols[1] + cols[2];
		Logging::SAVELOAD->debug(box(u"Getting color as "_s + col));
		player->shirtColor = Integer::parseInt(col);
	} else if (worldVer->compareTo(new Version(u"2.0.6-dev4"_s)) < 0) {
		String color = data->remove(0);
		Array<int> colors = newArray<int>(3);
		for (int i = 0; i < 3; i++) {
			colors[i] = Integer::parseInt(String::valueOf(color.charAt(i)));
		}
		player->shirtColor = Color::get(1, colors[0] * 51, colors[1] * 51, colors[2] * 51);
	} else {
		player->shirtColor = Integer::parseInt(data->remove(0));
	}

	// Just delete the slot reserved for loading legacy skins.
	if (worldVer->compareTo(new Version(u"2.1.0"_s)) < 0) {
		data->remove(0);
	}

	// Loading unlocked recipes.
	if (worldVer->compareTo(new Version(u"2.2.0-dev3"_s)) >= 0) {
		ArrayList<Recipe*>* recipes = new ArrayList<Recipe*>();
		JSONObject* unlockedRecipes = new JSONObject(data->remove(0));
		for (String key : *unlockedRecipes->keySet()) {
			JSONArray* costsJson = unlockedRecipes->getJSONArray(key);
			Array<String> costs = newArray<String>(costsJson->length());
			for (int j = 0; j < costsJson->length(); j++) {
				costs[j] = costsJson->getString(j);
			}

			// Skipping removed vanilla recipes
			if (worldVer->compareTo(new Version(u"2.2.0-dev6"_s)) <= 0) {
				// Iron Ore * 4 + Coal * 1 => Iron * 1
				if (key.equalsIgnoreCase(u"iron_1"_s) && costs.length == 2 && costs[0].equalsIgnoreCase(u"iron Ore_4"_s)
					&& costs[1].equalsIgnoreCase(u"coal_1"_s)) {
					continue;
				}
				// Gold Ore * 4 + Coal * 1 => Gold * 1
				if (key.equalsIgnoreCase(u"gold_1"_s) && costs.length == 2 && costs[0].equalsIgnoreCase(u"gold Ore_4"_s)
					&& costs[1].equalsIgnoreCase(u"coal_1"_s)) {
					continue;
				}
			}

			recipes->add(new Recipe(key, costs));
		}

		CraftingDisplay::loadUnlockedRecipes(recipes);
	} else {
		CraftingDisplay::resetRecipeUnlocks();
	}
}

String Load::subOldName(String name, Version* worldVer) {
	if (worldVer->compareTo(new Version(u"1.9.4-dev4"_s)) < 0) {
		name = name.replace(u"Hatchet"_s, u"Axe"_s)
				   .replace(u"Pick"_s, u"Pickaxe"_s)
				   .replace(u"Pickaxeaxe"_s, u"Pickaxe"_s)
				   .replace(u"Spade"_s, u"Shovel"_s)
				   .replace(u"Pow glove"_s, u"Power Glove"_s)
				   .replace(u"II"_s, u""_s)
				   .replace(u"W.Bucket"_s, u"Water Bucket"_s)
				   .replace(u"L.Bucket"_s, u"Lava Bucket"_s)
				   .replace(u"G.Apple"_s, u"Gold Apple"_s)
				   .replace(u"St."_s, u"Stone"_s)
				   .replace(u"Ob."_s, u"Obsidian"_s)
				   .replace(u"I.Lantern"_s, u"Iron Lantern"_s)
				   .replace(u"G.Lantern"_s, u"Gold Lantern"_s)
				   .replace(u"BrickWall"_s, u"Wall"_s)
				   .replace(u"Brick"_s, u" Brick"_s)
				   .replace(u"Wall"_s, u" Wall"_s)
				   .replace(u"  "_s, u" "_s);
		if (name.equals(u"Bucket"_s)) {
			name = u"Empty Bucket"_s;
		}
	}

	if (worldVer->compareTo(new Version(u"1.9.4"_s)) < 0) {
		name = name.replace(u"I.Armor"_s, u"Iron Armor"_s)
				   .replace(u"S.Armor"_s, u"Snake Armor"_s)
				   .replace(u"L.Armor"_s, u"Leather Armor"_s)
				   .replace(u"G.Armor"_s, u"Gold Armor"_s)
				   .replace(u"BrickWall"_s, u"Wall"_s);
	}

	if (worldVer->compareTo(new Version(u"2.0.6-dev3"_s)) < 0) {
		name = name.replace(u"Fishing Rod"_s, u"Wood Fishing Rod"_s);
	}

	if (worldVer->compareTo(new Version(u"2.0.6"_s)) < 0) {
		if (name.startsWith(u"Pork Chop"_s)) {
			name = name.replace(u"Pork Chop"_s, u"Cooked Pork"_s);
		}
	}

	if (worldVer->compareTo(new Version(u"2.0.7-dev1"_s)) < 0) {
		if (name.startsWith(u"Seeds"_s)) {
			name = name.replace(u"Seeds"_s, u"Wheat Seeds"_s);
		}
	}

	if (worldVer->compareTo(new Version(u"2.1.0-dev2"_s)) < 0) {
		if (name.startsWith(u"Shear"_s)) {
			name = name.replace(u"Shear"_s, u"Shears"_s);
		}
	}

	if (worldVer->compareTo(new Version(u"2.2.0-dev4"_s)) < 0) {
		if (name.startsWith(u"Potion"_s)) {
			name = name.replace(u"Potion"_s, u"Awkward Potion"_s);
		}
	}

	if (worldVer->compareTo(new Version(u"2.3.0-dev1"_s)) < 0) {
		if (name.startsWith(u"Wool"_s)) {
			name = name.replace(u"Wool"_s, u"White Wool"_s);
		}
		if (name.startsWith(u"Flower"_s)) {
			name = name.replace(u"Flower"_s, u"Oxeye Daisy"_s);
		}
	}

	return name;
}

void Load::loadInventory(String filename, Inventory* inventory) {
	deathChest = new DeathChest();
	loadFromFile(location + filename + extension);
	loadInventory(inventory, data);
}

void Load::loadInventory(Inventory* inventory, List<String>* data) {
	inventory->clearInv();

	for (String item : *data) {
		if (item.length() == 0) {
			Logging::SAVELOAD->error(box(u"loadInventory: Item in data list is \"\", skipping item"_s));
			continue;
		}

		// Apply name changes.
		item = subOldName(item, worldVer);

		if (item.contains(u"Power Glove"_s)) {
			continue;
		} // Ignore the power glove.
		if (item.contains(u"Totem of Wind"_s)) {
			continue;
		}

		if (worldVer->compareTo(new Version(u"2.0.4"_s)) <= 0 && item.contains(u";"_s)) {
			Array<String> curData = item.split(u";"_s);
			String itemName = curData[0];

			Item* newItem = Items::get(itemName);

			int count = Integer::parseInt(curData[1]);

			if (instanceOf<StackableItem>(newItem)) {
				cast<StackableItem>(newItem)->count = count;
				loadItem(inventory, newItem);
			} else {
				for (int i = 0; i < count; i++) {
					loadItem(inventory, newItem);
				}
			}
		} else {
			loadItem(inventory, Items::get(item));
		}
	}
}

void Load::loadItem(Inventory* inventory, Item* item) {
	if (inventory->add(item) != nullptr) {
		deathChest->getInventory()->add(item->copy());
	}
}

void Load::loadEntities(String filename) {
	LoadingDisplay::setMessage(u"minicraft.displays.loading.message.entities"_s);
	loadFromFile(location + filename + extension);

	for (int i = 0; i < Game::levels.length; i++) {
		Game::levels[i]->clearEntities();
	}
	for (String name : *data) {
		if (name.startsWith(u"Player"_s)) {
			continue;
		}
		loadEntity(name, worldVer, true);
	}

	for (int i = 0; i < Game::levels.length; i++) {
		Game::levels[i]->checkChestCount();
		Game::levels[i]->checkAirWizard();
	}
}

Entity* Load::loadEntity(String entityData, Version* worldVer, bool isLocalSave) {
	entityData = entityData.trim();
	if (entityData.length() == 0) {
		return nullptr;
	}

	Array<String> stuff = entityData.substring(entityData.indexOf(u"["_s) + 1, entityData.indexOf(u"]"_s))
							  .split(u":"_s); // This gets everything inside the "[...]" after the entity name.
	List<String>* info = new ArrayList<String>(Arrays::asList<String>(stuff));

	String entityName = entityData.substring(0, entityData.indexOf(u"["_s)); // This gets the text before "[", which is the entity name.

	int x = Integer::parseInt(info->get(0));
	int y = Integer::parseInt(info->get(1));

	int eid = -1;
	if (!isLocalSave) {
		eid = Integer::parseInt(info->remove(2));

		// If I find an entity that is loaded locally, but on another level in the entity data provided, then I ditch the current entity and make a new one from the info provided.
		Entity* existing = Network::getEntity(eid);

		if (existing != nullptr) {
			// Existing one is out of date; replace it.
			existing->remove();
			Game::levels[Game::currentLevel]->add(existing);
			return nullptr;
		}
	}

	Entity* newEntity = nullptr;

	if (entityName.equals(u"Spark"_s) && !isLocalSave) {
		int awID = Integer::parseInt(info->get(2));
		Entity* sparkOwner = Network::getEntity(awID);
		if (instanceOf<AirWizard>(sparkOwner)) {
			newEntity = new Spark(cast<AirWizard>(sparkOwner), x, y);
		} else {
			Logging::SAVELOAD->error(box(u"Failed to load Spark; owner id doesn't point to a correct entity"_s));
			return nullptr;
		}
	} else if (entityName.contains(u" Bed"_s)) { // with a space, meaning that the bed has a color name in the front
		String colorName = entityName.substring(0, entityName.length() - 4).toUpperCase().replace(u' ', u'_');
		try {
			newEntity = new Bed(DyeItem::DyeColor::valueOf(colorName));
		} catch (IllegalArgumentException* e) {
			(void)e;
			Logging::SAVELOAD->error(u"Invalid bed variant: `{}`, skipping."_s, Array<Object*> {box(entityName)});
			return nullptr;
		}
	} else {
		int mobLvl = 1;
		if (!Crafter::names->contains(entityName)) { // Entity missing debugging
			try {
				Class::forName(u"minicraft.entity.mob."_s + entityName);
			} catch (ClassNotFoundException* ignored) {
				(void)ignored;
			}
		}

		// Check for level of AirWizard
		if (entityName.equals(u"AirWizard"_s)) {
			mobLvl = Integer::parseInt(stuff[3]);
		}

		newEntity = getEntity(entityName.substring(entityName.lastIndexOf(u"."_s) + 1), mobLvl);
	}

	if (entityName.equals(u"FireSpark"_s) && !isLocalSave) {
		int obID = Integer::parseInt(info->get(2));
		Entity* sparkOwner = Network::getEntity(obID);
		if (instanceOf<ObsidianKnight>(sparkOwner)) {
			newEntity = new FireSpark(cast<ObsidianKnight>(sparkOwner), x, y);
		} else {
			Logging::SAVELOAD->error(box(u"Failed to load FireSpark; owner id doesn't point to a correct entity"_s));
			return nullptr;
		}
	}

	if (newEntity == nullptr) {
		return nullptr;
	}

	if (instanceOf<Mob>(newEntity)) { // This is structured the same way as in Save.java.
		Mob* mob = cast<Mob>(newEntity);
		mob->health = Integer::parseInt(info->get(2));

		Class* c = nullptr;
		try {
			c = Class::forName(u"minicraft.entity.mob."_s + entityName);
		} catch (ClassNotFoundException* e) {
			(void)e;
			e->printStackTrace();
		}

		if (Class::of<EnemyMob>()->isAssignableFrom(c)) {
			EnemyMob* enemyMob = (cast<EnemyMob>(mob));
			enemyMob->lvl = Integer::parseInt(info->get(info->size() - 2));

			if (enemyMob->lvl == 0) {
				Logging::SAVELOAD->debug(box(u"Level 0 mob: "_s + entityName));
				enemyMob->lvl = 1;
			} else if (enemyMob->lvl > enemyMob->getMaxLevel()) {
				enemyMob->lvl = enemyMob->getMaxLevel();
			}

			mob = enemyMob;
		} else if (worldVer->compareTo(new Version(u"2.0.7-dev1"_s)) >= 0) { // If the version is more or equal to 2.0.7-dev1
			if (instanceOf<Sheep>(newEntity)) {
				Sheep* sheep = (cast<Sheep>(mob));
				if (info->get(3).equalsIgnoreCase(u"true"_s)) {
					sheep->cut = true;
				}

				mob = sheep;
			}
		}

		newEntity = mob;
	} else if (instanceOf<Chest>(newEntity)) {
		Chest* chest = cast<Chest>(newEntity);
		bool isDeathChest = instanceOf<DeathChest>(chest);
		bool isDungeonChest = instanceOf<DungeonChest>(chest);
		List<String>* chestInfo = info->subList(2, info->size() - 1);

		int endIdx = chestInfo->size() - (isDeathChest || isDungeonChest ? 1 : 0);
		for (int idx = 0; idx < endIdx; idx++) {
			String itemData = subOldName(chestInfo->get(idx), worldVer);

			if (itemData.contains(u"Power Glove"_s)) {
				continue;
			}
			if (itemData.contains(u"Totem of Wind"_s)) {
				continue;
			}

			Item* item = Items::get(itemData);
			chest->getInventory()->add(item);
		}

		if (isDeathChest) {
			cast<DeathChest>(chest)->time = Integer::parseInt(chestInfo->get(chestInfo->size() - 1));
		} else if (isDungeonChest) {
			cast<DungeonChest>(chest)->setLocked(Boolean::parseBoolean(chestInfo->get(chestInfo->size() - 1)));
			if (cast<DungeonChest>(chest)->isLocked()) {
				Game::levels[Integer::parseInt(info->get(info->size() - 1))]->chestCount++;
			}
		}

		newEntity = chest;
	} else if (instanceOf<Spawner>(newEntity)) {
		MobAi* mob = cast<MobAi>(getEntity(info->get(2).substring(info->get(2).lastIndexOf(u"."_s) + 1), Integer::parseInt(info->get(3))));
		if (mob != nullptr) {
			newEntity = new Spawner(mob);
		}
	} else if (instanceOf<Lantern>(newEntity) && worldVer->compareTo(new Version(u"1.9.4"_s)) >= 0 && info->size() > 3) {
		newEntity = new Lantern(Lantern::Type::values()[Integer::parseInt(info->get(2))]);
	} else if (instanceOf<KnightStatue>(newEntity)) {
		int health = Integer::parseInt(info->get(2));
		newEntity = new KnightStatue(health);
	} else if (instanceOf<Boat>(newEntity)) {
		newEntity = new Boat(Direction::getDirection(Integer::parseInt(info->get(2))));
	}

	if (!isLocalSave) {
		if (instanceOf<Arrow>(newEntity)) {
			int ownerID = Integer::parseInt(info->get(2));
			Mob* m = cast<Mob>(Network::getEntity(ownerID));
			if (m != nullptr) {
				Direction* dir = Direction::values_[Integer::parseInt(info->get(3))];
				int dmg = Integer::parseInt(info->get(5));
				newEntity = new Arrow(m, x, y, dir, dmg);
			}
		}
		if (instanceOf<ItemEntity>(newEntity)) {
			Item* item = Items::get(info->get(2));
			double zz = Double::parseDouble(info->get(3));
			int lifetime = Integer::parseInt(info->get(4));
			int timeleft = Integer::parseInt(info->get(5));
			double xa = Double::parseDouble(info->get(6));
			double ya = Double::parseDouble(info->get(7));
			double za = Double::parseDouble(info->get(8));
			newEntity = new ItemEntity(item, x, y, zz, lifetime, timeleft, xa, ya, za);
		}
		if (instanceOf<TextParticle>(newEntity)) {
			int textcol = Integer::parseInt(info->get(3));
			newEntity = new TextParticle(info->get(2), x, y, textcol);
			//if (Game.debug) System.out.println("Loaded text particle; color: "+Color.toString(textcol)+", text: " + info.get(2));
		}
	}

	newEntity->eid = eid; // This will be -1 unless set earlier, so a new one will be generated when adding it to the level.
	if (instanceOf<ItemEntity>(newEntity) && eid == -1) {
		Logging::SAVELOAD->warn(box(u"Item entity was loaded with no eid"_s));
	}

	int curLevel = Integer::parseInt(info->get(info->size() - 1));
	if (Game::levels[curLevel] != nullptr) {
		Game::levels[curLevel]->add(newEntity, x, y);
	}

	return newEntity;
}

Entity* Load::getEntity(String string, int mobLevel) {
	switch (indexOfString(string,
		{u"Player"_s, u"RemotePlayer"_s, u"Cow"_s, u"Sheep"_s, u"Pig"_s, u"Zombie"_s, u"Slime"_s, u"Creeper"_s, u"Skeleton"_s, u"Knight"_s,
			u"Snake"_s, u"AirWizard"_s, u"Spawner"_s, u"Workbench"_s, u"Chest"_s, u"DeathChest"_s, u"DungeonChest"_s, u"Anvil"_s,
			u"Enchanter"_s, u"Loom"_s, u"Furnace"_s, u"Oven"_s, u"Bed"_s, u"Tnt"_s, u"Lantern"_s, u"Arrow"_s, u"ItemEntity"_s,
			u"FireParticle"_s, u"SmashParticle"_s, u"TextParticle"_s, u"KnightStatue"_s, u"ObsidianKnight"_s, u"DyeVat"_s, u"Boat"_s})) {
		case 0: // "Player"
		case 1: // "RemotePlayer"
			return nullptr;
		case 2: // "Cow"
			return new Cow();
		case 3: // "Sheep"
			return new Sheep();
		case 4: // "Pig"
			return new Pig();
		case 5: // "Zombie"
			return new Zombie(mobLevel);
		case 6: // "Slime"
			return new Slime(mobLevel);
		case 7: // "Creeper"
			return new Creeper(mobLevel);
		case 8: // "Skeleton"
			return new Skeleton(mobLevel);
		case 9: // "Knight"
			return new Knight(mobLevel);
		case 10: // "Snake"
			return new Snake(mobLevel);
		case 11: // "AirWizard"
			if (mobLevel > 1) {
				return nullptr;
			}
			return new AirWizard();
		case 12: // "Spawner"
			return new Spawner(new Zombie(1));
		case 13: // "Workbench"
			return new Crafter(Crafter::Type::Workbench);
		case 14: // "Chest"
			return new Chest();
		case 15: // "DeathChest"
			return new DeathChest();
		case 16: // "DungeonChest"
			return new DungeonChest((Random*)nullptr);
		case 17: // "Anvil"
			return new Crafter(Crafter::Type::Anvil);
		case 18: // "Enchanter"
			return new Crafter(Crafter::Type::Enchanter);
		case 19: // "Loom"
			return new Crafter(Crafter::Type::Loom);
		case 20: // "Furnace"
			return new Crafter(Crafter::Type::Furnace);
		case 21: // "Oven"
			return new Crafter(Crafter::Type::Oven);
		case 22: // "Bed"
			return new Bed();
		case 23: // "Tnt"
			return new Tnt();
		case 24: // "Lantern"
			return new Lantern(Lantern::Type::NORM);
		case 25: // "Arrow"
			return new Arrow(new Skeleton(0), 0, 0, Direction::NONE, 0);
		case 26: // "ItemEntity"
			return new ItemEntity(Items::get(u"unknown"_s), 0, 0);
		case 27: // "FireParticle"
			return new FireParticle(0, 0);
		case 28: // "SmashParticle"
			return new SmashParticle(0, 0);
		case 29: // "TextParticle"
			return new TextParticle(u""_s, 0, 0, 0);
		case 30: // "KnightStatue"
			return new KnightStatue(0);
		case 31: // "ObsidianKnight"
			return new ObsidianKnight(0);
		case 32: // "DyeVat"
			return new Crafter(Crafter::Type::DyeVat);
		case 33: // "Boat"
			return new Boat(Direction::NONE);
		default:
			Logging::SAVELOAD->error(box(u"LOAD ERROR: Unknown or outdated entity requested: "_s + string));
			return nullptr;
	}
}

} // namespace minicraft
