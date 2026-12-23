#include "minicraft/saveload/LegacyLoad.h"

#include "minicraft/core/Game.h"
#include "minicraft/core/Updater.h"
#include "minicraft/core/io/Settings.h"
#include "minicraft/entity/Entity.h"
#include "minicraft/entity/furniture/Bed.h"
#include "minicraft/entity/furniture/Chest.h"
#include "minicraft/entity/furniture/Crafter.h"
#include "minicraft/entity/furniture/DeathChest.h"
#include "minicraft/entity/furniture/DungeonChest.h"
#include "minicraft/entity/furniture/Lantern.h"
#include "minicraft/entity/furniture/Spawner.h"
#include "minicraft/entity/furniture/Tnt.h"
#include "minicraft/entity/mob/AirWizard.h"
#include "minicraft/entity/mob/Cow.h"
#include "minicraft/entity/mob/Creeper.h"
#include "minicraft/entity/mob/Knight.h"
#include "minicraft/entity/mob/Mob.h"
#include "minicraft/entity/mob/MobAi.h"
#include "minicraft/entity/mob/Pig.h"
#include "minicraft/entity/mob/Player.h"
#include "minicraft/entity/mob/Sheep.h"
#include "minicraft/entity/mob/Skeleton.h"
#include "minicraft/entity/mob/Slime.h"
#include "minicraft/entity/mob/Snake.h"
#include "minicraft/entity/mob/Zombie.h"
#include "minicraft/item/ArmorItem.h"
#include "minicraft/item/Inventory.h"
#include "minicraft/item/Item.h"
#include "minicraft/item/Items.h"
#include "minicraft/item/PotionItem.h"
#include "minicraft/item/PotionType.h"
#include "minicraft/level/ChunkManager.h"
#include "minicraft/level/Level.h"
#include "minicraft/level/tile/Tiles.h"
#include "minicraft/saveload/Load.h"
#include "minicraft/saveload/Save.h"
#include "minicraft/saveload/Version.h"
#include "minicraft/screen/LoadingDisplay.h"
#include "minicraft/util/Logging.h"

namespace minicraft {

String LegacyLoad::extension;

void LegacyLoad::initClass() {
	static bool initialized = false;
	if (initialized)
		return;
	initialized = true;

	extension = Save::extension;
}

LegacyLoad::LegacyLoad(String worldname) {
	location = Game::gameDir;
	currentVer = Game::VERSION;
	worldVer = nullptr;

	data = new ArrayList<String>();
	extradata = new ArrayList<String>();
	hasloadedbigworldalready = false;
	location += u"/saves/"_s + worldname + u"/"_s;

	File* testFile = new File(location + u"KeyPrefs"_s + extension);
	if (!testFile->exists()) {
		worldVer = new Version(u"1.8"_s);
		oldSave = true;
	} else {
		testFile->remove();
	} // We don't care about it anymore anyway.

	// This is used in loadInventory().

	loadGame(u"Game"_s); // More of the version will be determined here
	loadWorld(u"Level"_s);
	loadPlayer(u"Player"_s, Game::player);
	loadInventory(u"Inventory"_s, Game::player->getInventory());
	loadEntities(u"Entities"_s, Game::player);
	LoadingDisplay::setPercentage(0); // reset

	if (deathChest != nullptr && deathChest->getInventory()->invSize() > 0) {
		Game::player->getLevel()->add(deathChest, Game::player->x, Game::player->y);
		Logging::SAVELOAD->debug(box(u"Added DeathChest which contains exceed items."_s));
	}
}

LegacyLoad::LegacyLoad(File* unlocksFile) {
	location = Game::gameDir;
	currentVer = Game::VERSION;
	worldVer = nullptr;

	data = new ArrayList<String>();
	extradata = new ArrayList<String>();
	hasloadedbigworldalready = false;
	updateUnlocks(unlocksFile);
}

void LegacyLoad::loadFromFile(String filename) {
	data->clear();
	extradata->clear();
	BufferedReader* br = nullptr;
	BufferedReader* br2 = nullptr;

	{
		Finally finally([&]() {
			try {
				LoadingDisplay::progress(13);
				if (LoadingDisplay::getPercentage() > 100) {
					LoadingDisplay::setPercentage(100);
				}

				if (br != nullptr) {
					br->close();
				}

				if (br2 != nullptr) {
					br2->close();
				}
			} catch (IOException* ex) {
				(void)ex;
				ex->printStackTrace();
			}
		});
		try {
			br = new BufferedReader(new FileReader(filename));

			String curLine;
			StringBuilder* total = new StringBuilder();
			ArrayList<String>* curData = nullptr;
			while ((curLine = br->readLine()) != nullptr) {
				total->append(curLine);
			}
			data->addAll(Arrays::asList<String>(total->toString().split(u","_s)));

			if (filename.contains(u"Level"_s)) {
				total = new StringBuilder();
				br2 = new BufferedReader(new FileReader(filename.substring(0, filename.lastIndexOf(u"/"_s) + 7) + u"data"_s + extension));

				while ((curLine = br2->readLine()) != nullptr) {
					total->append(curLine);
				}
				extradata->addAll(Arrays::asList<String>(total->toString().split(u","_s)));
			}
		} catch (IOException* ex) {
			(void)ex;
			ex->printStackTrace();
		}
	}
}

void LegacyLoad::updateUnlocks(File* file) {
	String path = file->getPath();
	loadFromFile(path);

	for (int i = 0; i < data->size(); i++) {
		if (data->get(i).length() == 0) {
			data->remove(i);
			i--;
			continue;
		}
		data->set(i, data->get(i).replace(u"HOURMODE"_s, u"H_ScoreTime"_s).replace(u"MINUTEMODE"_s, u"M_ScoreTime"_s));
	}

	file->remove();

	try {
		BufferedWriter* writer = new BufferedWriter(new FileWriter(path));
		for (String unlock : *data) {
			writer->write(u","_s + unlock);
		}
		writer->flush();
		writer->close();
	} catch (IOException* ex) {
		(void)ex;
		ex->printStackTrace();
	}
}

void LegacyLoad::loadGame(String filename) {
	loadFromFile(location + filename + extension);
	bool hasVersion = data->get(0).contains(u"."_s);
	if (hasVersion) {
		worldVer = new Version(data->get(0)); // Gets the world version
		Updater::setTime(Integer::parseInt(data->get(1)));
		Updater::gameTime = 65000; // Prevents time cheating.

		if (worldVer->compareTo(new Version(u"1.9.2"_s)) < 0) {
			Settings::set(u"autosave"_s, box(Boolean::parseBoolean(data->get(3))));
			Settings::set(u"sound"_s, box(Boolean::parseBoolean(data->get(4))));
			if (worldVer->compareTo(new Version(u"1.9.2-dev2"_s)) >= 0) {
				AirWizard::beaten = Boolean::parseBoolean(data->get(5));
			}
		} else { // This is 1.9.2 official or after
			Settings::setIdx(u"diff"_s, Integer::parseInt(data->get(3)));
			AirWizard::beaten = Boolean::parseBoolean(data->get(4));
		}
	} else {
		if (data->size() == 5) {
			worldVer = new Version(u"1.9"_s);
			Updater::setTime(Integer::parseInt(data->get(0)));
			Settings::set(u"autosave"_s, box(Boolean::parseBoolean(data->get(3))));
			Settings::set(u"sound"_s, box(Boolean::parseBoolean(data->get(4))));
		} else { // version == 1.8?
			if (!oldSave) {
				Logging::SAVELOAD->warn(box(u"UNEXPECTED WORLD VERSION"_s));
				worldVer = new Version(u"1.8.1"_s);
			}
			// For backwards compatibility
			Updater::tickCount = Integer::parseInt(data->get(0));
			playerac = Integer::parseInt(data->get(3));
			Settings::set(u"autosave"_s, box(false));
		}
	}
}

void LegacyLoad::loadWorld(String filename) {
	for (int l = 0; l < Game::levels.length; l++) {
		loadFromFile(location + filename + l + extension);

		int lvlw = Integer::parseInt(data->get(0));
		int lvlh = Integer::parseInt(data->get(1));
		int lvldepth = Integer::parseInt(data->get(2));
		Settings::set(u"size"_s, box(lvlw));

		ChunkManager* map = new ChunkManager();

		for (int x = 0; x < lvlw - 1; x++) {
			for (int y = 0; y < lvlh - 1; y++) {
				int tileArrIdx = y + x * lvlw;
				int tileidx =
					y
					+ x * lvlh; // The tiles are saved with x outer loop, and y inner loop, meaning that the list reads down, then right one, rather than right, then down one.
				Load::loadTile(worldVer, map, x, y, Tiles::oldids->get(Integer::parseInt(data->get(tileidx + 3))), extradata->get(tileidx));
			}
		}

		for (int x = 0; x < lvlw / ChunkManager::CHUNK_SIZE; x++) {
			for (int y = 0; y < lvlh / ChunkManager::CHUNK_SIZE; y++) {
				map->setChunkStage(x, y, ChunkManager::CHUNK_STAGE_DONE);
			}
		}

		Game::levels[l] = new Level(lvlw, lvlh, lvldepth, (Level*)nullptr, false);
		Game::levels[l]->chunkManager = map;
	}
}

void LegacyLoad::loadPlayer(String filename, Player* player) {
	loadFromFile(location + filename + extension);
	player->x = Integer::parseInt(data->get(0));
	player->y = Integer::parseInt(data->get(1));
	player->spawnx = Integer::parseInt(data->get(2));
	player->spawny = Integer::parseInt(data->get(3));
	player->health = Integer::parseInt(data->get(4));
	player->armor = Integer::parseInt(data->get(5));

	String modedata;
	if (!oldSave) {
		if (data->size() >= 14) {
			if (worldVer == nullptr) {
				worldVer = new Version(u"1.9.1-pre1"_s);
			}
			player->armorDamageBuffer = Integer::parseInt(data->get(13));
			player->curArmor = cast<ArmorItem>(Items::get(data->get(14)));
		} else {
			player->armor = 0;
		}

		Game::currentLevel = Integer::parseInt(data->get(8));
		modedata = data->get(9);
	} else {
		// Old, 1.8 save.
		Game::currentLevel = Integer::parseInt(data->get(7));
		modedata = data->get(8);
	}

	player->setScore(Integer::parseInt(data->get(6)));
	Game::levels[Game::currentLevel]->add(player);

	int mode = 0;
	if (modedata.contains(u";"_s)) {
		mode = Integer::parseInt(modedata.substring(0, modedata.indexOf(u";"_s)));
		if (mode == 4) {
			Updater::scoreTime = Integer::parseInt(modedata.substring(modedata.indexOf(u";"_s) + 1));
		}
	} else {
		mode = Integer::parseInt(modedata);
		if (mode == 4) {
			Updater::scoreTime = 300;
		}
	}

	Settings::setIdx(u"mode"_s, mode);

	bool hasEffects = false;
	int potionIdx = 10;
	if (oldSave) {
		hasEffects = data->size() > 10 && data->get(data->size() - 2).contains(u"PotionEffects["_s);
		potionIdx = data->size() - 2;
	} else {
		hasEffects = !data->get(10).equals(u"PotionEffects[]"_s);
	} // Newer save

	if (hasEffects) {
		Array<String> effects = data->get(potionIdx).replace(u"PotionEffects["_s, u""_s).replace(u"]"_s, u""_s).split(u":"_s);

		for (int i = 0; i < effects.length; i++) {
			Array<String> effect = effects[i].split(u";"_s);
			String pName = effect[0];
			if (oldSave) {
				pName = pName.replace(u"P."_s, u"Potion"_s);
			}
			PotionItem::applyPotion(player, PotionType::valueOf(pName), Integer::parseInt(effect[1]));
		}
	}

	String colors = data->get(oldSave ? data->size() - 1 : 11).replace(u"["_s, u""_s).replace(u"]"_s, u""_s);
	Array<String> color = colors.split(u";"_s);
	player->shirtColor = Integer::parseInt(color[0] + color[1] + color[2]);
}

void LegacyLoad::loadInventory(String filename, Inventory* inventory) {
	deathChest = new DeathChest();
	loadFromFile(location + filename + extension);
	inventory->clearInv();

	for (int i = 0; i < data->size(); i++) {
		String item = data->get(i);
		if (i == 0 && oldSave && item.contains(u";"_s)) {
			item = item.replace(u";0"_s, u";1"_s);
		}
		loadItemToInventory(item, inventory);
	}

	if (playerac > 0 && inventory == Game::player->getInventory()) {
		for (int i = 0; i < playerac; i++) {
			loadItem(inventory, Items::get(u"arrow"_s));
		}
		playerac = 0;
	}
}

void LegacyLoad::loadItemToInventory(String item, Inventory* inventory) {
	if (item.contains(u";"_s)) {
		Array<String> curData = item.split(u";"_s);
		String itemName = curData[0];
		if (oldSave) {
			itemName = subOldName(itemName);
		}

		//System.out.println("Item to fetch: " + itemName + "; count=" + curData[1]);
		Item* newItem = Items::get(itemName);
		int count = Integer::parseInt(curData[1]);
		for (int i = 0; i < count; i++) {
			loadItem(inventory, newItem);
		}
	} else {
		if (oldSave) {
			item = subOldName(item);
		}
		Item* toAdd = Items::get(item);
		loadItem(inventory, toAdd);
	}
}

void LegacyLoad::loadItem(Inventory* inventory, Item* item) {
	if (inventory->add(item) != nullptr) {
		deathChest->getInventory()->add(item->copy());
	}
}

String LegacyLoad::subOldName(String oldName) {
	//System.out.println("Old name: " + oldName);
	String newName = oldName.replace(u"P."_s, u"Potion"_s).replace(u"Fish Rod"_s, u"Fishing Rod"_s).replace(u"bed"_s, u"Bed"_s);
	newName = Load::subOldName(newName, worldVer);
	//System.out.println("New name: " + newName);
	return newName;
}

void LegacyLoad::loadEntities(String filename, Player* player) {
	loadFromFile(location + filename + extension);

	for (int i = 0; i < Game::levels.length; i++) {
		Game::levels[i]->clearEntities();
	}

	for (int i = 0; i < data->size(); i++) {
		List<String>* info = Arrays::asList<String>(data->get(i)
				.substring(data->get(i).indexOf(u"["_s) + 1, data->get(i).indexOf(u"]"_s))
				.split(u":"_s)); // This gets everything inside the "[...]" after the entity name.

		String entityName = data->get(i)
								.substring(0, data->get(i).indexOf(u"["_s))
								.replace(u"bed"_s, u"Bed"_s)
								.replace(u"II"_s, u""_s); // This gets the text before "[", which is the entity name.
		int x = Integer::parseInt(info->get(0));
		int y = Integer::parseInt(info->get(1));

		int mobLvl = 0;
		try {
			if (Class::forName(u"EnemyMob"_s)->isAssignableFrom(Class::forName(entityName))) {
				mobLvl = Integer::parseInt(info->get(info->size() - 2));
			}
		} catch (ClassNotFoundException* ignored) {
			(void)ignored;
		}

		Entity* newEntity = getEntity(entityName, player, mobLvl);

		if (newEntity != nullptr) { // the method never returns null, but...
			int currentlevel = 0;
			if (instanceOf<Mob>(newEntity)) {
				Mob* mob = cast<Mob>(newEntity);
				mob->health = Integer::parseInt(info->get(2));
				currentlevel = Integer::parseInt(info->get(info->size() - 1));
				Game::levels[currentlevel]->add(mob, x, y);
			} else if (instanceOf<Chest>(newEntity)) {
				Chest* chest = cast<Chest>(newEntity);
				bool isDeathChest = instanceOf<DeathChest>(chest);
				bool isDungeonChest = instanceOf<DungeonChest>(chest);
				List<String>* chestInfo = info->subList(2, info->size() - 1);

				int endIdx = chestInfo->size() - (isDeathChest || isDungeonChest ? 1 : 0);
				for (int idx = 0; idx < endIdx; idx++) {
					String itemData = chestInfo->get(idx);
					if (worldVer->compareTo(new Version(u"1.9.1"_s)) < 0) {
						// if this world is before 1.9.1
						if (itemData.equals(u""_s)) {
							continue;
						}
					} // this skips any null items
					loadItemToInventory(itemData, chest->getInventory());
				}

				if (isDeathChest) {
					cast<DeathChest>(chest)->time = Integer::parseInt(
						chestInfo->get(chestInfo->size() - 1).replace(u"tl;"_s, u""_s)); // "tl;" is only for old save support
				} else if (isDungeonChest) {
					cast<DungeonChest>(chest)->setLocked(Boolean::parseBoolean(chestInfo->get(chestInfo->size() - 1)));
				}

				currentlevel = Integer::parseInt(info->get(info->size() - 1));
				Game::levels[currentlevel]->add(instanceOf<DeathChest>(chest)     ? (Entity*)chest
												: instanceOf<DungeonChest>(chest) ? (Entity*)cast<DungeonChest>(chest)
																				  : (Entity*)chest,
					x, y);
			} else if (instanceOf<Spawner>(newEntity)) {
				MobAi* mob = cast<MobAi>(getEntity(info->get(2), player, Integer::parseInt(info->get(3))));
				currentlevel = Integer::parseInt(info->get(info->size() - 1));
				if (mob != nullptr) {
					Game::levels[currentlevel]->add(new Spawner(mob), x, y);
				}
			} else {
				currentlevel = Integer::parseInt(info->get(2));
				Game::levels[currentlevel]->add(newEntity, x, y);
			}
		} // End of entity not null conditional
	}
}

Entity* LegacyLoad::getEntity(String string, Player* player, int mobLevel) {
	switch (indexOfString(string,
		{u"Player"_s, u"Cow"_s, u"Sheep"_s, u"Pig"_s, u"Zombie"_s, u"Slime"_s, u"Creeper"_s, u"Skeleton"_s, u"Knight"_s, u"Snake"_s,
			u"AirWizard"_s, u"Spawner"_s, u"Workbench"_s, u"Chest"_s, u"DeathChest"_s, u"DungeonChest"_s, u"Anvil"_s, u"Enchanter"_s,
			u"Loom"_s, u"Furnace"_s, u"Oven"_s, u"Bed"_s, u"Tnt"_s, u"Lantern"_s, u"IronLantern"_s, u"GoldLantern"_s})) {
		case 0: // "Player"
			return player;
		case 1: // "Cow"
			return new Cow();
		case 2: // "Sheep"
			return new Sheep();
		case 3: // "Pig"
			return new Pig();
		case 4: // "Zombie"
			return new Zombie(mobLevel);
		case 5: // "Slime"
			return new Slime(mobLevel);
		case 6: // "Creeper"
			return new Creeper(mobLevel);
		case 7: // "Skeleton"
			return new Skeleton(mobLevel);
		case 8: // "Knight"
			return new Knight(mobLevel);
		case 9: // "Snake"
			return new Snake(mobLevel);
		case 10: // "AirWizard"
			if (mobLevel > 1) {
				return nullptr;
			}
			return new AirWizard();
		case 11: // "Spawner"
			return new Spawner(new Zombie(1));
		case 12: // "Workbench"
			return new Crafter(Crafter::Type::Workbench);
		case 13: // "Chest"
			return new Chest();
		case 14: // "DeathChest"
			return new DeathChest();
		case 15: // "DungeonChest"
			return new DungeonChest((Random*)nullptr);
		case 16: // "Anvil"
			return new Crafter(Crafter::Type::Anvil);
		case 17: // "Enchanter"
			return new Crafter(Crafter::Type::Enchanter);
		case 18: // "Loom"
			return new Crafter(Crafter::Type::Loom);
		case 19: // "Furnace"
			return new Crafter(Crafter::Type::Furnace);
		case 20: // "Oven"
			return new Crafter(Crafter::Type::Oven);
		case 21: // "Bed"
			return new Bed();
		case 22: // "Tnt"
			return new Tnt();
		case 23: // "Lantern"
			return new Lantern(Lantern::Type::NORM);
		case 24: // "IronLantern"
			return new Lantern(Lantern::Type::IRON);
		case 25: // "GoldLantern"
			return new Lantern(Lantern::Type::GOLD);
		default:
			Logger::tag(u"SaveLoad/LegacyLoad"_s)->warn(box(u"Unknown or outdated entity requested: "_s + string));
			return nullptr;
	}
}

} // namespace minicraft
