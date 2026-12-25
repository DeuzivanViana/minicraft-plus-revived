#include "minicraft/saveload/Save.h"

#include "minicraft/core/Game.h"
#include "minicraft/core/Updater.h"
#include "minicraft/core/World.h"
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
#include "minicraft/entity/mob/AirWizard.h"
#include "minicraft/entity/mob/EnemyMob.h"
#include "minicraft/entity/mob/Mob.h"
#include "minicraft/entity/mob/MobAi.h"
#include "minicraft/entity/mob/ObsidianKnight.h"
#include "minicraft/entity/mob/Player.h"
#include "minicraft/entity/mob/Sheep.h"
#include "minicraft/entity/particle/Particle.h"
#include "minicraft/entity/particle/TextParticle.h"
#include "minicraft/entity/vehicle/Boat.h"
#include "minicraft/gfx/Point.h"
#include "minicraft/item/ArmorItem.h"
#include "minicraft/item/Inventory.h"
#include "minicraft/item/Item.h"
#include "minicraft/item/PotionType.h"
#include "minicraft/item/Recipe.h"
#include "minicraft/level/ChunkManager.h"
#include "minicraft/level/Level.h"
#include "minicraft/level/tile/Tile.h"
#include "minicraft/level/tile/Tiles.h"
#include "minicraft/mod/ModCreature.h"
#include "minicraft/mod/ModProjectile.h"
#include "minicraft/mod/WorldNotes.h"
#include "minicraft/multiplayer/Host.h"
#include "minicraft/saveload/Load.h"
#include "minicraft/saveload/SaveWriter.h"
#include "minicraft/saveload/Version.h"
#include "minicraft/screen/AchievementsDisplay.h"
#include "minicraft/screen/CraftingDisplay.h"
#include "minicraft/screen/LoadingDisplay.h"
#include "minicraft/screen/MultiplayerDisplay.h"
#include "minicraft/screen/QuestsDisplay.h"
#include "minicraft/screen/ResourcePackDisplay.h"
#include "minicraft/screen/SignDisplay.h"
#include "minicraft/screen/SkinDisplay.h"
#include "minicraft/screen/TutorialDisplayHandler.h"
#include "minicraft/screen/WorldSelectDisplay.h"
#include "minicraft/screen/entry/ArrayEntry.h"
#include "minicraft/util/AdvancementElement.h"
#include "minicraft/util/Logging.h"

namespace minicraft {

String Save::extension = u".miniplussave"_s;

Save::Save(File* worldFolder) {
	location = Game::gameDir;
	data = new ArrayList<String>();

	if (worldFolder->getParent().equals(u"saves"_s)) {
		String worldName = worldFolder->getName();
		if (!worldName.toLowerCase().equals(worldName)) {
			Logging::SAVELOAD->debug(box(u"Renaming world in "_s + worldFolder + u" to lowercase"_s));
			String path = worldFolder->toString();
			path = path.substring(0, path.lastIndexOf(worldName));
			File* newFolder = new File(path + worldName.toLowerCase());
			if (worldFolder->renameTo(newFolder)) {
				worldFolder = newFolder;
			} else {
				Logging::SAVELOAD->error(box(u"Failed to rename world folder "_s + worldFolder + u" to "_s + newFolder));
			}
		}
	}

	folder = worldFolder;
	location = worldFolder->getPath() + u"/"_s;

	folder->mkdirs();
}

Save::Save(String worldname, bool notify) : Save(new File(Game::gameDir + u"/saves/"_s + worldname + u"/"_s)) {
	batch = new SaveBatch(worldname, notify);
	writeGame(u"Game"_s);
	writeWorld(u"Level"_s);
	writePlayer(u"Player"_s, Game::player);
	writeInventory(u"Inventory"_s, Game::player);
	writeEntities(u"Entities"_s);
	Host::save([this](String filename, List<String>* values) { writeToFile(location + filename + extension, values); });

	WorldNotes::write(location, batch);

	batch->unsavedTicks = Updater::unsavedTicks;
	SaveWriter::submit(batch);

	Updater::asTick = 0;
	Updater::unsavedTicks = 0;
	Updater::saving = false;
}

Save::Save() : Save(new File(Game::gameDir + u"/"_s)) {
	if (Game::VERSION->isDev()) { // Is dev build
		Logging::SAVELOAD->debug(box(u"In dev build: Searching for old preferences..."_s));
		Version* prefVer = nullptr;
		File* prefFile = new File(location, u"Preferences.json"_s); // Only this is checked when checking existence.
		File* unlocFile = new File(location, u"Unlocks.json"_s);
		try {
			JSONObject* json = new JSONObject(Load::loadFromFile(location + u"Preferences.json"_s, false));
			prefVer = new Version(json->getString(u"version"_s));
		} catch (FileNotFoundException* e) {
			(void)e;
			Logging::SAVELOAD->debug(box(u"Preferences.json is not found, ignoring..."_s));
			prefVer = nullptr;
		} catch (IOException* e) {
			(void)e;
			Logging::SAVELOAD->error(e, u"Unable to load Preferences.json, saving aborted"_s);
			return;
		}

		if (prefVer != nullptr && prefVer->compareTo(Game::VERSION) < 0) {
			Logging::SAVELOAD->info(box(u"Old preferences detected, backup performing..."_s));
			File* prefBackupFile = new File(location + u"Preferences.json.bak"_s);
			if (prefBackupFile->exists()) {
				Logging::SAVELOAD->info(box(u"Overwriting old Preferences.json backup..."_s));
			}
			if (prefBackupFile->remove()) {
				Logging::SAVELOAD->trace(box(u"Preferences.json.bak is deleted."_s));
			}
			if (prefFile->renameTo(prefBackupFile)) {
				Logging::SAVELOAD->trace(box(u"Preferences.json is renamed to Preferences.json.bak"_s));
			}
			File* unlocBackupFile = new File(location + u"Unlocks.json.bak"_s);
			if (unlocBackupFile->exists()) {
				Logging::SAVELOAD->info(box(u"Overwriting old Unlocks.json backup..."_s));
			}
			if (unlocBackupFile->remove()) {
				Logging::SAVELOAD->trace(box(u"Unlocks.json.bak is deleted."_s));
			}
			if (unlocFile->renameTo(unlocBackupFile)) {
				Logging::SAVELOAD->trace(box(u"Unlocks.json is renamed to Unlocks.json.bak"_s));
			}
		}
	}

	Logging::SAVELOAD->debug(box(u"Writing preferences and unlocks..."_s));
	writePrefs();
	writeUnlocks();
}

Save::Save(Player* player, bool writePlayer) : Save(new File(Game::gameDir + u"/saves/"_s + WorldSelectDisplay::getWorldName() + u"/"_s)) {
	// This is simply for access to writeToFile.

	if (writePlayer) {
		this->writePlayer(u"Player"_s, player);
		writeInventory(u"Inventory"_s, player);
	}
}

String Save::join(String filename, List<String>* values) {
	StringBuilder* text = new StringBuilder();
	for (String value : *values) {
		text->append(value)->append(u","_s);
	}
	if (filename.contains(u"Level5"_s) && !values->isEmpty()) {
		text->append(u","_s);
	}
	return text->toString();
}

void Save::writeToFile(String filename, List<String>* savedata) {
	String text = join(filename, savedata);
	if (batch != nullptr) {
		batch->add(filename, text);
	} else {
		try {
			Files::replace(filename, text);
		} catch (IOException* ex) {
			ex->printStackTrace();
		}
	}

	data->clear();
}

void Save::writeJSON(String filename, String json) {
	if (batch != nullptr) {
		batch->add(location + filename, json);
	} else {
		try {
			writeJSONToFile(location + filename, json);
		} catch (IOException* e) {
			e->printStackTrace();
			Logging::SAVELOAD->error(box(u"Unable to write "_s + filename + u"."_s));
		}
	}
}

void Save::writeJSONToFile(String filename, String json) {
	Files::replace(filename, json);
}

void Save::writeGame(String filename) {
	data->add(String::valueOf(Game::VERSION));
	data->add(String::valueOf(World::getWorldSeed()));
	data->add(Settings::getIdx(u"mode"_s)
			  + (Game::isMode(u"minicraft.settings.mode.score"_s) ? u";"_s + Updater::scoreTime + u";"_s + Settings::get(u"scoretime"_s)
																  : u""_s));
	data->add(String::valueOf(Updater::tickCount));
	data->add(String::valueOf(Updater::gameTime));
	data->add(String::valueOf(Settings::getIdx(u"diff"_s)));
	data->add(String::valueOf(AirWizard::beaten));
	data->add(String::valueOf(Settings::get(u"quests"_s)));
	data->add(String::valueOf(Settings::get(u"tutorials"_s)));
	data->add(String::valueOf(ObsidianKnight::beaten));
	writeToFile(location + filename + extension, data);
}

void Save::writePrefs() {
	JSONObject* json = new JSONObject();

	json->put(u"version"_s, box(String::valueOf(Game::VERSION)));
	json->put(u"sound"_s, box(String::valueOf(Settings::get(u"sound"_s))));
	json->put(u"autosave"_s, box(String::valueOf(Settings::get(u"autosave"_s))));
	json->put(u"fps"_s, box(String::valueOf(Settings::get(u"fps"_s))));
	json->put(u"lang"_s, box(Localization::getSelectedLocale()->toLanguageTag()));
	json->put(u"skin"_s, box(String::valueOf(box(SkinDisplay::getSelectedSkin()))));
	json->put(u"savedIP"_s, box(MultiplayerDisplay::savedIP));
	json->put(u"savedUUID"_s, box(MultiplayerDisplay::savedUUID));
	json->put(u"savedUsername"_s, box(MultiplayerDisplay::savedUsername));
	json->put(u"keymap"_s, new JSONArray(box(Game::input->getSavedKeys())));
	json->put(u"resourcePacks"_s, new JSONArray(ResourcePackDisplay::getLoadedPacks()));
	json->put(u"showquests"_s, box(String::valueOf(Settings::get(u"showquests"_s))));
	json->put(u"hwa"_s, box(String::valueOf(Settings::get(u"hwa"_s))));
	json->put(u"touchlayout"_s, Integer(Settings::getIdx(u"touchlayout"_s)));
	json->put(u"touchmargin"_s, Settings::get(u"touchmargin"_s));

	// Save json
	writeJSON(u"Preferences.json"_s, json->toString(indent));
}

void Save::writeUnlocks() {
	JSONObject* json = new JSONObject();

	JSONArray* scoretimes = new JSONArray();
	if (Settings::getEntry(u"scoretime"_s)->getValueVisibility(box(10))) {
		scoretimes->put(10);
	}
	if (Settings::getEntry(u"scoretime"_s)->getValueVisibility(box(120))) {
		scoretimes->put(120);
	}
	json->put(u"visibleScoreTimes"_s, scoretimes);

	json->put(u"unlockedAchievements"_s, new JSONArray(box(AchievementsDisplay::getUnlockedAchievements())));

	writeJSON(u"Unlocks.json"_s, json->toString(indent));
}

void Save::writeWorld(String filename) {
	LoadingDisplay::setMessage(u"minicraft.displays.loading.message.levels"_s);
	for (int l = 0; l < Game::levels.length; l++) {
		/*String worldSize = String.valueOf(Settings.get("size"));
		data.add(worldSize);
		data.add(worldSize);
		data.add(Long.toString(World.levels[l].getSeed()));
		data.add(String.valueOf(World.levels[l].depth));

		for (int x = 0; x < World.levels[l].w; x++) {
		for (int y = 0; y < World.levels[l].h; y++) {
		data.add(String.valueOf(World.levels[l].getTile(x, y).name));
		}
		}

		writeToFile(location + filename + l + extension, data);*/
		List<String>* index = new ArrayList<String>();
		ChunkManager* c = Game::levels[l]->chunkManager;
		for (Point* p : *c->getAllChunks()) {
			if (c->getChunkStage(p->x, p->y) != ChunkManager::CHUNK_STAGE_DONE) {
				continue;
			}
			index->add(String::valueOf(p->x));
			index->add(String::valueOf(p->y));
			ChunkManager::Chunk* chunk = c->getChunk(p->x, p->y);
			if (chunk->changed) {
				writeChunk(location + filename + l, chunk);
			}
		}
		writeToFile(location + filename + l + u"/index"_s + extension, index);
	}

	{ // Advancements
		JSONObject* fileObj = new JSONObject();
		fileObj->put(u"Version"_s, box(Game::VERSION->toString()));
		TutorialDisplayHandler::save(fileObj);
		AdvancementElement::saveRecipeUnlockingElements(fileObj);
		QuestsDisplay::save(fileObj);
		writeJSON(u"advancements.json"_s, fileObj->toString(4));
	}

	{ // Sign Data
		JSONObject* fileObj = new JSONObject();
		fileObj->put(u"Version"_s, box(Game::VERSION->toString()));
		JSONArray* dataObj = new JSONArray();
		SignDisplay::getSignTexts()->forEach(
			lambda<BiConsumer<MapEntry<Integer, Point*>*, List<String>*>>([=, this](MapEntry<Integer, Point*>* key, List<String>* value) {
				dataObj->put((new JSONObject())
						->put(u"level"_s, box(key->getKey()))
						->put(u"x"_s, key->getValue()->x)
						->put(u"y"_s, key->getValue()->y)
						->put(u"lines"_s, value));
			}));
		fileObj->put(u"signs"_s, dataObj);
		writeJSON(u"signs.json"_s, fileObj->toString(4));
	}
}

/** Returns a function that makes the text of a chunk: its tiles from top to bottom, and then from left to right. */
template<class F> static Supplier<String>* chunkText(String path, Array<int16_t> values, F toText) {
	return lambda<Supplier<String>>([=]() {
		constexpr int SIZE = ChunkManager::CHUNK_SIZE;
		List<String>* texts = new ArrayList<String>(SIZE * SIZE);
		for (int x = 0; x < SIZE; x++) {
			for (int y = 0; y < SIZE; y++) {
				texts->add(toText(values[x + y * SIZE]));
			}
		}
		return Save::join(path, texts);
	});
}

void Save::writeChunk(String folder, ChunkManager::Chunk* chunk) {
	String name = str(chunk->x) + u"."_s + chunk->y + extension;
	String dataPath = folder + u"/d."_s + name;
	String tilesPath = folder + u"/t."_s + name;
	// The game goes on while the chunk is written, so the text is made from copies.
	batch->add(dataPath, chunkText(dataPath, Arrays::copyOf(chunk->data, chunk->data.length), [](int value) { return String::valueOf(value); }));
	batch->add(tilesPath, chunkText(tilesPath, Arrays::copyOf(chunk->ids, chunk->ids.length), [](int id) { return Tiles::get(id)->name; }));
	batch->chunks->add(chunk);
	chunk->changed = false;
}

void Save::writePlayer(String filename, Player* player) {
	LoadingDisplay::setMessage(u"Player"_s);
	writePlayer(player, data);
	writeToFile(location + filename + extension, data);
}

void Save::writePlayer(Player* player, List<String>* data) {
	data->clear();
	data->add(String::valueOf(player->x));
	data->add(String::valueOf(player->y));
	data->add(String::valueOf(player->spawnx));
	data->add(String::valueOf(player->spawny));
	data->add(String::valueOf(player->health));
	data->add(String::valueOf(Player::extraHealth));
	data->add(String::valueOf(player->hunger));
	data->add(String::valueOf(player->armor));
	data->add(String::valueOf(player->armorDamageBuffer));
	data->add(String::valueOf(player->curArmor == nullptr ? (Object*)box(u"NULL"_s) : (Object*)box(player->curArmor->getName())));
	data->add(String::valueOf(player->getScore()));
	data->add(String::valueOf(Game::currentLevel));

	StringBuilder* subdata = new StringBuilder(u"PotionEffects["_s);

	for (MapEntry<PotionType*, Integer>* potion : *player->potioneffects->entrySet()) {
		subdata->append(potion->getKey())->append(u";"_s)->append(box(potion->getValue()))->append(u":"_s);
	}

	if (player->potioneffects->size() > 0) {
		subdata = new StringBuilder(subdata->substring(0, subdata->length() - (1)) + u"]"_s);
	} else {
		// Cuts off extra ":" and appends "]"
		subdata->append(u"]"_s);
	}
	data->add(subdata->toString());

	data->add(String::valueOf(player->shirtColor));

	JSONObject* unlockedRecipes = new JSONObject();
	for (Recipe* recipe : *CraftingDisplay::getUnlockedRecipes()) {
		JSONArray* costs = new JSONArray();
		recipe->getCosts()->forEach(lambda<BiConsumer<String, Integer>>([=](String c, Integer i) { costs->put(box(c + u"_"_s + i)); }));
		unlockedRecipes->put(recipe->getProduct()->getName() + u"_"_s + recipe->getAmount(), costs);
	}
	data->add(unlockedRecipes->toString());
}

void Save::writeInventory(String filename, Player* player) {
	writeInventory(player, data);
	writeToFile(location + filename + extension, data);
}

void Save::writeInventory(Player* player, List<String>* data) {
	data->clear();
	if (player->activeItem != nullptr) {
		data->add(player->activeItem->getData());
	}

	Inventory* inventory = player->getInventory();

	for (int i = 0; i < inventory->invSize(); i++) {
		data->add(inventory->get(i)->getData());
	}
}

void Save::writeEntities(String filename) {
	LoadingDisplay::setMessage(u"minicraft.displays.loading.message.entities"_s);
	for (int l = 0; l < Game::levels.length; l++) {
		for (Entity* e : Game::levels[l]->getEntitiesToSave()) {
			String saved = writeEntity(e, true);
			if (saved.length() > 0) {
				data->add(saved);
			}
		}
		data->addAll(Game::levels[l]->missingEntities);
	}

	writeToFile(location + filename + extension, data);
}

String Save::writeEntity(Entity* e, bool isLocalSave) {
	String name = Class::of(e)->getName();
	name = name.substring(name.lastIndexOf((int)u'.') + 1);
	StringBuilder* extradata = new StringBuilder();

	// Don't even write ItemEntities or particle effects; Spark... will probably is saved, eventually; it presents an unfair cheat to remove the sparks by reloading the Game.

	if (isLocalSave
		&& (instanceOf<ItemEntity>(e) || instanceOf<Arrow>(e) || instanceOf<Spark>(e) || instanceOf<FireSpark>(e)
			|| instanceOf<Particle>(e) || instanceOf<ModProjectile>(e))) {
		// Write these only when sending a world, not writing it. (RemotePlayers are saved separately, when their info is received.)
		return u""_s;
	}

	if (!isLocalSave) {
		extradata->append(u":"_s)->append(e->eid);
	}

	if (instanceOf<Mob>(e)) {
		Mob* m = cast<Mob>(e);
		extradata->append(u":"_s)->append(m->health);
		if (instanceOf<ModCreature>(e)) {
			name = cast<ModCreature>(m)->getKind()->name;
			extradata->append(u":"_s)->append(cast<ModCreature>(m)->saveData());
		} else if (instanceOf<EnemyMob>(e)) {
			extradata->append(u":"_s)->append(cast<EnemyMob>(m)->lvl);
		} else if (instanceOf<Sheep>(e)) {
			extradata->append(u":"_s)->append(cast<Sheep>(m)->cut);
		} // Saves if the sheep is cut. If not, we could reload the save and the wool would regenerate.
	} else if (instanceOf<Chest>(e)) {
		Chest* chest = cast<Chest>(e);

		for (int ii = 0; ii < chest->getInventory()->invSize(); ii++) {
			Item* item = chest->getInventory()->get(ii);
			extradata->append(u":"_s)->append(item->getData());
		}

		if (instanceOf<DeathChest>(chest)) {
			extradata->append(u":"_s)->append(cast<DeathChest>(chest)->time);
		}
		if (instanceOf<DungeonChest>(chest)) {
			extradata->append(u":"_s)->append(cast<DungeonChest>(chest)->isLocked());
		}
	} else if (instanceOf<Spawner>(e)) {
		Spawner* egg = cast<Spawner>(e);
		String mobname = Class::of(egg->mob)->getName();
		mobname = mobname.substring(mobname.lastIndexOf(u"."_s) + 1);
		extradata->append(u":"_s)->append(mobname)->append(u":"_s)->append(
			instanceOf<EnemyMob>(egg->mob) ? cast<EnemyMob>(egg->mob)->lvl : 1);
	} else if (instanceOf<Lantern>(e)) {
		extradata->append(u":"_s)->append(cast<Lantern>(e)->type->ordinal());
	} else if (instanceOf<Crafter>(e)) {
		name = cast<Crafter>(e)->type->name();
	} else if (instanceOf<KnightStatue>(e)) {
		extradata->append(u":"_s)->append(cast<KnightStatue>(e)->getBossHealth());
	} else if (instanceOf<Bed>(e)) {
		name = cast<Bed>(e)->name;
	} else if (instanceOf<Boat>(e)) {
		extradata->append(u":"_s)->append(cast<Boat>(e)->getDir()->getDir());
	}

	if (!isLocalSave) {
		if (instanceOf<ItemEntity>(e)) {
			extradata->append(u":"_s)->append(cast<ItemEntity>(e)->getData());
		}
		if (instanceOf<Arrow>(e)) {
			extradata->append(u":"_s)->append(cast<Arrow>(e)->getData());
		}
		if (instanceOf<Spark>(e)) {
			extradata->append(u":"_s)->append(cast<Spark>(e)->getData());
		}
		if (instanceOf<TextParticle>(e)) {
			extradata->append(u":"_s)->append(cast<TextParticle>(e)->getData());
		}
	}
	//else // is a local save

	int depth = 0;
	if (e->getLevel() == nullptr) {
		Logging::SAVELOAD->warn(box(u"Saving entity with no level reference: "_s + e + u"; setting level to surface"_s));
	} else {
		depth = e->getLevel()->depth;
	}

	extradata->append(u":"_s)->append(World::lvlIdx(depth));

	return name + u"["_s + e->x + u":"_s + e->y + extradata + u"]"_s;
}

} // namespace minicraft
