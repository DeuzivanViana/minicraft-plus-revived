#include "minicraft/mod/ContentMod.h"

#include "minicraft/core/Renderer.h"
#include "minicraft/core/io/Localization.h"
#include "minicraft/core/io/Sound.h"
#include "minicraft/entity/EntityRegistry.h"
#include "minicraft/gfx/MinicraftImage.h"
#include "minicraft/gfx/SpriteLinker.h"
#include "minicraft/item/ArmorItem.h"
#include "minicraft/item/FoodItem.h"
#include "minicraft/item/Items.h"
#include "minicraft/item/Recipe.h"
#include "minicraft/item/Recipes.h"
#include "minicraft/item/StackableItem.h"
#include "minicraft/item/TileItem.h"
#include "minicraft/item/ToolItem.h"
#include "minicraft/item/ToolType.h"
#include "minicraft/level/LevelGen.h"
#include "minicraft/level/biome/Biomes.h"
#include "minicraft/level/tile/Tiles.h"
#include "minicraft/mod/ContentName.h"
#include "minicraft/mod/JsonReader.h"
#include "minicraft/mod/chat/Chat.h"
#include "minicraft/mod/ModRules.h"
#include "minicraft/mod/ModTile.h"
#include "minicraft/mod/ScriptedItem.h"
#include "minicraft/mod/script/ModScripts.h"
#include "minicraft/mod/ui/MenuLayout.h"
#include "minicraft/touch/TouchArrangement.h"
#include "minicraft/util/Logging.h"
#include "platform/Image.h"

namespace minicraft {

static bool isId(String id) {
	return id.length() <= 32 && id.matches(u"^[a-z0-9][a-z0-9-]*$"_s);
}

/** Runs a part of the loading and names the place in the message of its errors. */
template<class F> static void at(String place, F action) {
	try {
		action();
	} catch (Exception* e) {
		throw new IOException(place + u": "_s + e->getMessage());
	}
}

void ContentMod::createLists() {
	itemTextures = new HashMap<String, MinicraftImage*>();
	tileTextures = new HashMap<String, MinicraftImage*>();
	entityTextures = new HashMap<String, MinicraftImage*>();
	sounds = new HashMap<String, Sound*>();
	titles = new HashMap<String, String>();
	texts = new HashMap<String, String>();
	itemNames = new HashMap<String, String>();
	tileNames = new HashMap<String, String>();
	creatureNames = new HashMap<String, String>();
	projectileNames = new HashMap<String, String>();
	biomeNames = new HashMap<String, String>();
	eventNames = new HashMap<String, String>();
	events = new ArrayList<ModEvent::Kind*>();
	features = new ArrayList<ModLand::Feature*>();
	structures = new ArrayList<ModLand::Structure*>();
	biomes = new HashMap<String, ModLand::GroundBiome*>();
	creatures = new HashMap<String, ModCreature::Kind*>();
	projectiles = new HashMap<String, ModProjectile::Kind*>();
	items = new ArrayList<Item*>();
	tiles = new ArrayList<Tile*>();
	recipes = new HashMap<String, ArrayList<Recipe*>*>();
}

ContentMod::ContentMod(File* file) {
	createLists();
	this->file = file;
	id = name = file->getName();
	version = u""_s;
	try {
		source = ModSource::open(file);
		readInformation();
		readTexts();
	} catch (Exception* e) {
		error = e->getMessage();
	}
}

ContentMod::ContentMod(platform::ByteStream* archive) {
	createLists();
	source = ModSource::open(archive, u"The file"_s);
	readInformation();
	readTexts();
}

void ContentMod::readInformation() {
	at(u"mod.json"_s, [&] {
		auto* reader = new JsonReader(new JSONObject(source->read(u"mod.json"_s, MAX_JSON_SIZE)->readString()));
		api = reader->getInt(u"api"_s, 1, INT32_MAX);
		if (api > API_VERSION) {
			throw new IOException(u"This mod needs a newer version of the game"_s);
		}
		String givenId = reader->getText(u"id"_s, 32);
		if (!isId(givenId)) {
			throw new IOException(u"\"id\" can only have small letters, digits and -"_s);
		}
		String givenName = reader->getText(u"name"_s, 40), givenVersion = reader->getText(u"version"_s, 20);
		description = reader->getText(u"description"_s, 300, u""_s);
		author = reader->getText(u"author"_s, 40, u""_s);
		if (reader->has(u"interface"_s)) {
			if (api < 3) {
				throw new IOException(u"\"interface\" needs \"api\" 3"_s);
			}
			interfaceScript = reader->getText(u"interface"_s, 100);
		}
		if (reader->has(u"world"_s)) {
			if (api < 4) {
				throw new IOException(u"\"world\" needs \"api\" 4"_s);
			}
			worldScript = reader->getText(u"world"_s, 100);
		}
		JSONArray* givenKeys = reader->getArray(u"keys"_s, MAX_KEYS);
		if (givenKeys->length() > 0 && interfaceScript == nullptr) {
			throw new IOException(u"\"keys\" need an \"interface\""_s);
		}
		for (int i = 0; i < givenKeys->length(); i++) {
			auto* entry = new JsonReader(givenKeys->getJSONObject(i));
			auto* key = new Key();
			key->name = entry->getText(u"name"_s, 20);
			key->key = entry->getText(u"key"_s, 20).toUpperCase();
			key->title = entry->getText(u"title"_s, 24);
			entry->finish();
			if (!isId(key->name) || !key->key.matches(u"^[A-Z0-9_-]+$"_s)) {
				throw new IOException(u"Entry "_s + (i + 1) + u" of \"keys\" has a wrong name or key"_s);
			}
			key->action = (givenId + u"/"_s + key->name).toUpperCase();
			keys->add(key);
		}
		JSONArray *givenOptions = reader->getArray(u"options"_s, ModOption::MAX_OPTIONS), *givenNeeds = reader->getArray(u"needs"_s, MAX_NEEDS);
		if (api < 4 && givenOptions->length() + givenNeeds->length() > 0) {
			throw new IOException(u"\"options\" and \"needs\" need \"api\" 4"_s);
		}
		for (int i = 0; i < givenOptions->length(); i++) {
			at(u"Entry "_s + (i + 1) + u" of \"options\""_s, [&] {
				ModOption* option = ModOption::read(new JsonReader(givenOptions->getJSONObject(i)));
				for (ModOption* other : *options) {
					if (other->name.equals(option->name)) {
						throw new IOException(u"The name \""_s + option->name + u"\" is used twice"_s);
					}
				}
				options->add(option);
			});
		}
		for (int i = 0; i < givenNeeds->length(); i++) {
			auto* entry = new JsonReader(givenNeeds->getJSONObject(i));
			auto* need = new Need();
			need->id = entry->getText(u"id"_s, 32);
			need->version = entry->getText(u"version"_s, 20, u""_s);
			entry->finish();
			if (!isId(need->id) || need->id.equals(givenId) || (!need->version.isEmpty() && !need->version.matches(u"^[0-9]{1,6}(\\.[0-9]{1,6})*$"_s))) {
				throw new IOException(u"Entry "_s + (i + 1) + u" of \"needs\" has a wrong id or version"_s);
			}
			needs->add(need);
		}
		reader->finish();
		id = givenId;
		name = givenName;
		version = givenVersion;
	});
	if (source->has(u"icon.png"_s)) {
		at(u"icon.png"_s, [&] { icon = new MinicraftImage(platform::ImageFile::read(source->read(u"icon.png"_s, MAX_TEXTURE_SIZE), 16, 16), 16, 16); });
	}
}

bool ContentMod::isAtLeast(String wanted) {
	Array<String> parts = version.split(u"\\."_s), wantedParts = wanted.split(u"\\."_s);
	auto read = [](const Array<String>& texts, int index) {
		int number = 0; // Only the digits at the start count, so "2.1-beta" is like 2.1.
		for (int i = 0; index < texts.length && i < Math::min(texts[index].length(), 6) && texts[index].charAt(i) >= u'0' && texts[index].charAt(i) <= u'9'; i++) {
			number = number * 10 + (texts[index].charAt(i) - u'0');
		}
		return number;
	};
	for (int i = 0; i < wantedParts.length; i++) {
		if (read(parts, i) != read(wantedParts, i)) {
			return read(parts, i) > read(wantedParts, i);
		}
	}
	return true;
}

void ContentMod::setNames() {
	for (auto* title : *titles->entrySet()) {
		Localization::setName(title->getKey(), translate(title->getValue()));
	}
	for (Key* key : *keys) {
		Localization::setName(key->action, translate(key->title));
	}
}

String ContentMod::translate(String text) {
	String translated = texts->get(text);
	return translated == nullptr ? text : translated;
}

void ContentMod::readTexts() {
	texts->clear();
	String path = u"lang/"_s + Localization::getSelectedLocale()->toLanguageTag().toLowerCase() + u".json"_s;
	if (source == nullptr || !source->has(path)) {
		return;
	}
	try {
		auto* read = new JSONObject(source->read(path, MAX_JSON_SIZE)->readString());
		for (String text : *read->keySet()) {
			texts->put(text, read->getString(text));
		}
	} catch (Exception* e) { // Better in English than not at all
		texts->clear();
		Logging::GAMEHANDLER->warn(u"{} of the mod {} is damaged: {}"_s, Array<Object*> {box(path), box(id), box(e->getMessage())});
	}
}

void ContentMod::updateLanguage() {
	readTexts();
	if (loaded) {
		setNames();
	}
}

void ContentMod::readSounds() {
	ArrayList<String>* names = source->list(u"sounds"_s, u".wav"_s);
	if (names->size() > MAX_SOUNDS) {
		throw new IOException(u"There are more than "_s + MAX_SOUNDS + u" sounds"_s);
	}
	int size = 0;
	for (String name : *names) {
		String path = u"sounds/"_s + name + u".wav"_s;
		at(path, [&] {
			if (name.length() > 40 || !name.matches(u"^[a-z0-9][a-z0-9 -]*$"_s)) {
				throw new IOException(u"The name can only have small letters, digits, spaces and -"_s);
			}
			platform::ByteStream* stream = source->read(path, MAX_SOUND_SIZE);
			size += stream->bytes.length;
			if (size > MAX_SOUNDS_SIZE) {
				throw new IOException(u"All sounds together are too large"_s);
			}
			sounds->put(id + u"/"_s + name, Sound::read(stream));
		});
	}
}

String ContentMod::getSoundKey(String name) {
	return sounds->containsKey(id + u"/"_s + name) ? id + u"/"_s + name : name;
}

Array<uint8_t> ContentMod::readSound(String key) {
	if (!sounds->containsKey(key)) {
		return nullptr;
	}
	try {
		return source->read(u"sounds/"_s + key.substring(id.length() + 1) + u".wav"_s, MAX_SOUND_SIZE)->bytes;
	} catch (IOException* e) { // It was deleted since then.
		(void)e;
		return nullptr;
	}
}

void ContentMod::load() {
	try {
		readContent();
	} catch (Exception* e) {
		error = e->getMessage();
		if (scripts != nullptr) {
			scripts->discard();
		}
		Logging::GAMEHANDLER->warn(u"The mod {} is off: {}"_s, Array<Object*> {box(id), box(error)});
		return;
	}
	// Everything was checked, so nothing from here on can fail.
	setNames();
	for (Tile* tile : *tiles) {
		Tiles::add(tile);
	}
	for (Item* item : *items) {
		Items::add(item);
	}
	for (auto* entry : *recipes->entrySet()) {
		Recipes::getStation(entry->getKey())->addAll(entry->getValue());
	}
	for (ModCreature::Kind* kind : *creatures->values()) {
		EntityRegistry::add(kind->name, lambda<Function<Integer, Entity*>>([=](Integer) -> Entity* { return new ModCreature(kind); }));
		if (kind->spawn.chance > 0) {
			ModCreature::addSpawn(kind);
		}
	}
	for (ModLand::Feature* feature : *features) {
		ModLand::add(feature);
	}
	for (ModLand::Structure* structure : *structures) {
		ModLand::add(structure);
	}
	for (auto* biome : *biomes->entrySet()) {
		ModLand::add(biome->getKey(), biome->getValue());
	}
	for (ModEvent::Kind* event : *events) {
		ModEvent::add(event);
	}
	if (rules != nullptr) {
		ModRules::add(*rules);
	}
	if (scripts != nullptr) {
		scripts->start();
	}
	loaded = true;
	applyResources();
	Logging::GAMEHANDLER->info(u"Mod loaded: {} {}"_s, Array<Object*> {box(id), box(version)});
}

bool ContentMod::hasWorldContent() {
	if (source == nullptr) {
		return false; // It cannot be loaded.
	}
	if (worldScript != nullptr) {
		return true;
	}
	for (String file : Array<String> {u"items.json"_s, u"tiles.json"_s, u"recipes.json"_s, u"creatures.json"_s, u"projectiles.json"_s, u"features.json"_s, u"structures.json"_s, u"biomes.json"_s, u"rules.json"_s, u"events.json"_s}) {
		if (source->has(file)) {
			return true;
		}
	}
	return false;
}

void ContentMod::unload() {
	loaded = false;
	if (scripts != nullptr) {
		scripts->remove();
	}
}

void ContentMod::removeRecipes() {
	for (auto* entry : *recipes->entrySet()) {
		for (Recipe* recipe : *entry->getValue()) {
			ArrayList<Recipe*>* station = Recipes::getStation(entry->getKey());
			for (int i = station->size() - 1; i >= 0; i--) { // By the object, because two mods can have the same recipe
				if (station->get(i) == recipe) {
					station->remove(i);
				}
			}
		}
	}
}

void ContentMod::applyResources() {
	for (auto* sound : *sounds->entrySet()) {
		Sound::add(sound->getKey(), sound->getValue());
	}
	for (auto* texture : *itemTextures->entrySet()) {
		Renderer::spriteLinker->setSprite(SpriteLinker::SpriteType::Item, texture->getKey(), texture->getValue());
	}
	for (auto* texture : *tileTextures->entrySet()) {
		Renderer::spriteLinker->setSprite(SpriteLinker::SpriteType::Tile, texture->getKey(), texture->getValue());
	}
	for (auto* texture : *entityTextures->entrySet()) {
		Renderer::spriteLinker->setSprite(SpriteLinker::SpriteType::Entity, texture->getKey(), texture->getValue());
	}
}

JSONArray* ContentMod::readList(String file, int maxEntries) {
	if (!source->has(file)) {
		return new JSONArray();
	}
	auto* list = new JSONArray(source->read(file, MAX_JSON_SIZE)->readString());
	if (list->length() > maxEntries) {
		throw new IOException(u"There are more than "_s + maxEntries + u" entries"_s);
	}
	return list;
}

void ContentMod::readContent() {
	readSounds();
	JSONArray *itemList = nullptr, *tileList = nullptr, *recipeList = nullptr, *creatureList = nullptr, *projectileList = nullptr;
	at(u"items.json"_s, [&] { itemList = readList(u"items.json"_s, MAX_ITEMS); });
	at(u"tiles.json"_s, [&] { tileList = readList(u"tiles.json"_s, MAX_TILES); });
	at(u"recipes.json"_s, [&] { recipeList = readList(u"recipes.json"_s, MAX_RECIPES); });

	at(u"creatures.json"_s, [&] { creatureList = readList(u"creatures.json"_s, MAX_CREATURES); });
	at(u"projectiles.json"_s, [&] { projectileList = readList(u"projectiles.json"_s, MAX_PROJECTILES); });
	if (api < 2 && creatureList->length() + projectileList->length() > 0) {
		throw new IOException(u"Creatures and projectiles need \"api\": 2 in mod.json"_s);
	}

	// All names are collected first, so that the content can name each other in any order.
	auto* itemReaders = new ArrayList<JsonReader*>();
	auto* tileReaders = new ArrayList<JsonReader*>();
	auto* creatureReaders = new ArrayList<JsonReader*>();
	auto* projectileReaders = new ArrayList<JsonReader*>();
	auto readNames = [&](String file, JSONArray* list, ArrayList<JsonReader*>* readers, HashMap<String, String>* names, auto readTextureOf) {
		for (int i = 0; i < list->length(); i++) {
			at(file + u", entry "_s + (i + 1), [&] {
				auto* reader = new JsonReader(list->getJSONObject(i));
				readers->add(reader);
				readTextureOf(readName(reader, names));
			});
		}
	};
	readNames(u"tiles.json"_s, tileList, tileReaders, tileNames, [&](String fullName) { tileTextures->put(fullName.toLowerCase(), readTexture(u"tile"_s, fullName, 16, 16)); });
	readNames(u"items.json"_s, itemList, itemReaders, itemNames, [&](String fullName) { itemTextures->put(fullName.toLowerCase(), readTexture(u"item"_s, fullName, 8, 8)); });
	readNames(u"projectiles.json"_s, projectileList, projectileReaders, projectileNames, [&](String fullName) {
		entityTextures->put(ModProjectile::Kind::getSpriteKey(fullName), readTexture(u"projectile"_s, fullName, 8, 8));
	});
	readNames(u"creatures.json"_s, creatureList, creatureReaders, creatureNames, [](String) {}); // The size of the texture is not known yet.
	if (Tiles::getAll()->size() + tileReaders->size() > INT16_MAX / 2) { // The other half is left for missing tiles.
		throw new IOException(u"All mods together have too many tiles"_s);
	}

	for (JsonReader* reader : *tileReaders) {
		String fullName = id + u"/"_s + reader->getText(u"name"_s, ContentName::MAX_LENGTH);
		at(u"tiles.json, "_s + fullName, [&] { readTile(reader, fullName); });
	}
	for (JsonReader* reader : *projectileReaders) {
		String fullName = id + u"/"_s + reader->getText(u"name"_s, ContentName::MAX_LENGTH);
		at(u"projectiles.json, "_s + fullName, [&] { readProjectile(reader, fullName); });
	}
	for (JsonReader* reader : *creatureReaders) {
		String fullName = id + u"/"_s + reader->getText(u"name"_s, ContentName::MAX_LENGTH);
		at(u"creatures.json, "_s + fullName, [&] { readCreature(reader, fullName); });
	}
	for (JsonReader* reader : *itemReaders) {
		String fullName = id + u"/"_s + reader->getText(u"name"_s, ContentName::MAX_LENGTH);
		at(u"items.json, "_s + fullName, [&] { readItem(reader, fullName); });
	}
	for (int i = 0; i < recipeList->length(); i++) {
		at(u"recipes.json, entry "_s + (i + 1), [&] { readRecipe(new JsonReader(recipeList->getJSONObject(i))); });
	}
	readLand();
	readWorld();
	at(u"commands.json"_s, [&] {
		JSONArray* list = readList(u"commands.json"_s, Chat::MAX_COMMANDS);
		if (api < 3 && list->length() > 0) {
			throw new IOException(u"Commands need \"api\": 3 in mod.json"_s);
		}
		for (int i = 0; i < list->length(); i++) {
			ChatCommand* command = ChatCommand::read(new JsonReader(list->getJSONObject(i)));
			if (scripts == nullptr) {
				scripts = new ModScripts(this, source);
			}
			scripts->load(command->script);
			if (!scripts->has(command->script, command->name.toUtf8().c_str())) {
				throw new IOException(u"The script \""_s + command->script + u"\" has no function \""_s + command->name + u"\""_s);
			}
			command->scripts = scripts;
			command->mod = this;
			commands->add(command);
		}
	});
	if (source->has(u"menus.json"_s)) {
		at(u"menus.json"_s, [&] {
			if (api < 3) {
				throw new IOException(u"Menus need \"api\": 3 in mod.json"_s);
			}
			menus = new JSONObject(source->read(u"menus.json"_s, MAX_JSON_SIZE)->readString());
			MenuLayout::check(menus);
		});
	}
	if (source->has(u"touch.json"_s)) {
		at(u"touch.json"_s, [&] {
			if (api < 4) {
				throw new IOException(u"Touch buttons need \"api\": 4 in mod.json"_s);
			}
			touch = TouchArrangement::read(new JSONObject(source->read(u"touch.json"_s, MAX_JSON_SIZE)->readString()), id);
		});
	}
	if (interfaceScript != nullptr) {
		at(u"The interface"_s, [&] {
			if (scripts == nullptr) {
				scripts = new ModScripts(this, source);
			}
			scripts->load(interfaceScript);
		});
	}
}

void ContentMod::readLand() {
	JSONArray *featureList = nullptr, *structureList = nullptr, *biomeList = nullptr;
	at(u"features.json"_s, [&] { featureList = readList(u"features.json"_s, ModLand::MAX_FEATURES); });
	at(u"structures.json"_s, [&] { structureList = readList(u"structures.json"_s, ModLand::MAX_STRUCTURES); });
	at(u"biomes.json"_s, [&] { biomeList = readList(u"biomes.json"_s, ModLand::MAX_BIOMES); });
	if (api < 4 && featureList->length() + structureList->length() + biomeList->length() > 0) {
		throw new IOException(u"Features, structures and biomes need \"api\": 4 in mod.json"_s);
	}
	auto readAll = [&](String file, JSONArray* list, HashMap<String, String>* names, auto read) {
		for (int i = 0; i < list->length(); i++) {
			at(file + u", entry "_s + (i + 1), [&] {
				auto* reader = new JsonReader(list->getJSONObject(i));
				read(reader, readName(reader, names));
			});
		}
	};
	// The biomes are first, because the others can name them.
	readAll(u"biomes.json"_s, biomeList, biomeNames, [&](JsonReader* reader, String name) { biomes->put(name, ModLand::GroundBiome::read(reader, this)); });
	readAll(u"features.json"_s, featureList, new HashMap<String, String>(),
		[&](JsonReader* reader, String name) { features->add(ModLand::Feature::read(reader, name, this)); });
	readAll(u"structures.json"_s, structureList, new HashMap<String, String>(),
		[&](JsonReader* reader, String name) { structures->add(ModLand::Structure::read(reader, name, this)); });
}

void ContentMod::readWorld() {
	auto check = [&] {
		if (api < 4) {
			throw new IOException(u"This file needs \"api\": 4 in mod.json"_s);
		}
	};
	if (source->has(u"rules.json"_s)) {
		at(u"rules.json"_s, [&] {
			check();
			rules = ModRules::read(new JsonReader(new JSONObject(source->read(u"rules.json"_s, MAX_JSON_SIZE)->readString())));
		});
	}
	JSONArray* list = nullptr;
	at(u"events.json"_s, [&] {
		list = readList(u"events.json"_s, ModEvent::MAX_EVENTS);
		if (list->length() > 0) {
			check();
		}
	});
	for (int i = 0; i < list->length(); i++) {
		at(u"events.json, entry "_s + (i + 1), [&] {
			auto* reader = new JsonReader(list->getJSONObject(i));
			events->add(ModEvent::Kind::read(reader, readName(reader, eventNames), this));
		});
	}
	if (worldScript != nullptr) {
		at(u"The script of the world"_s, [&] {
			if (scripts == nullptr) {
				scripts = new ModScripts(this, source);
			}
			scripts->load(worldScript);
		});
	}
}

String ContentMod::readName(JsonReader* entry, HashMap<String, String>* names) {
	String given = entry->getText(u"name"_s, ContentName::MAX_LENGTH), fullName = id + u"/"_s + given;
	if (!ContentName::isFromMod(fullName) || !given.trim().equals(given)) {
		throw new IOException(u"The name \""_s + given + u"\" is not allowed. Use letters without accents, digits, spaces and -"_s);
	}
	if (names->containsKey(given.toUpperCase())) {
		throw new IOException(u"The name \""_s + given + u"\" is used twice"_s);
	}
	names->put(given.toUpperCase(), fullName);

	StringBuilder* title = new StringBuilder(); // Without one of its own, "ruby lamp" is shown as "Ruby Lamp".
	for (int i = 0; i < given.length(); i++) {
		title->append(i == 0 || given.charAt(i - 1) == u' ' ? given.substring(i, i + 1).toUpperCase() : given.substring(i, i + 1));
	}
	String shown = entry->getText(u"title"_s, 40, u""_s);
	if (!shown.isEmpty() || !titles->containsKey(fullName.toLowerCase())) {
		titles->put(fullName.toLowerCase(), shown.isEmpty() ? title->toString() : shown);
	}
	return fullName;
}

MinicraftImage* ContentMod::readTexture(String folder, String fullName, int width, int height) {
	String path = u"textures/"_s + folder + u"/"_s + fullName.toLowerCase().substring(id.length() + 1) + u".png"_s;
	MinicraftImage* image = nullptr;
	platform::ByteStream* stream = source->read(path, MAX_TEXTURE_SIZE);
	at(path, [&] { image = new MinicraftImage(platform::ImageFile::read(stream, width, height), width, height); });
	return image;
}

ContentMod* ContentMod::findOwner(String name, HashMap<String, String>* ContentMod::*names, String* found) {
	auto look = [&](ContentMod* mod, const String& shortName) {
		*found = (mod->*names)->get(shortName.toUpperCase());
		return *found != nullptr;
	};
	if (look(this, name.startsWith(id + u"/"_s) ? name.substring(id.length() + 1) : name)) {
		return this;
	}
	for (Need* need : *needs) {
		if (need->mod != nullptr && name.startsWith(need->id + u"/"_s) && look(need->mod, name.substring(need->id.length() + 1))) {
			return need->mod;
		}
	}
	return nullptr;
}

String ContentMod::find(String name, HashMap<String, String>* ContentMod::*names, bool known, String kind) {
	String found;
	if (findOwner(name, names, &found) != nullptr) {
		return found;
	}
	if (name.contains(u"/"_s) || !known) {
		throw new IOException(u"There is no "_s + kind + u" \""_s + name + u"\" in the game, in this mod or in those that it needs"_s);
	}
	return name;
}

String ContentMod::findItem(String name) {
	return find(name, &ContentMod::itemNames, Items::contains(name), u"item"_s);
}

Item* ContentMod::findItemOfAnyMod(String name) {
	if (name.contains(u"/"_s) && !name.startsWith(id + u"/"_s)) {
		return Items::contains(name) ? Items::get(name) : nullptr;
	}
	return Items::get(findItem(name));
}

String ContentMod::findTile(String name) {
	return find(name, &ContentMod::tileNames, Tiles::contains(name), u"tile"_s);
}

String ContentMod::findBiome(String name) {
	return find(name, &ContentMod::biomeNames, Biomes::getLayerBiomes(LevelGen::SURFACE_LEVEL)->getBiome(name) != nullptr, u"biome of the surface"_s);
}

ArrayList<ModCreature::Kind*>* ContentMod::getCreatures() {
	return new ArrayList<ModCreature::Kind*>(creatures->values());
}

ModCreature::Kind* ContentMod::findCreature(String name) {
	String found = find(name, &ContentMod::creatureNames, false, u"creature"_s);
	return findOwner(name, &ContentMod::creatureNames, &found)->creatures->get(found);
}

ModProjectile::Kind* ContentMod::findProjectile(String name) {
	String found = find(name, &ContentMod::projectileNames, false, u"projectile"_s);
	return findOwner(name, &ContentMod::projectileNames, &found)->projectiles->get(found);
}

ModEvent::Kind* ContentMod::findEvent(String name) {
	String found = find(name, &ContentMod::eventNames, false, u"event"_s);
	for (ModEvent::Kind* event : *findOwner(name, &ContentMod::eventNames, &found)->events) {
		if (event->name.equals(found)) {
			return event;
		}
	}
	return nullptr;
}

static ToolType* findToolType(String name) {
	for (ToolType* type : ToolType::values()) {
		if (type->name().equalsIgnoreCase(name) && !type->noLevel) {
			return type;
		}
	}
	throw new IOException(u"There is no tool \""_s + name + u"\""_s);
}

Array<ModTile::Drop> ContentMod::readDrops(JsonReader* entry, String field) {
	JSONArray* list = entry->getArray(field, 20);
	Array<ModTile::Drop> drops(list->length());
	for (int i = 0; i < list->length(); i++) {
		auto* reader = new JsonReader(list->getJSONObject(i));
		ModTile::Drop& drop = drops[i];
		drop.item = findItem(reader->getText(u"item"_s, 100));
		drop.min = reader->getInt(u"min"_s, 0, 100, 1);
		drop.max = reader->getInt(u"max"_s, drop.min, 100, Math::max(drop.min, 1));
		reader->finish();
	}
	return drops;
}

String ContentMod::readScript(JsonReader* entry) {
	if (!entry->has(u"script"_s)) {
		return nullptr;
	}
	if (api < 2) {
		throw new IOException(u"Scripts need \"api\": 2 in mod.json"_s);
	}
	String script = entry->getText(u"script"_s, 100);
	if (scripts == nullptr) {
		scripts = new ModScripts(this, source);
	}
	scripts->load(script);
	return script;
}

void ContentMod::readProjectile(JsonReader* entry, String fullName) {
	auto* kind = new ModProjectile::Kind();
	kind->name = fullName;
	kind->damage = entry->getInt(u"damage"_s, 0, 1000, 1);
	kind->lifetime = entry->getInt(u"lifetime"_s, 1, 1200, 120);
	kind->throughWalls = entry->getBoolean(u"through walls"_s, false);
	kind->sprite = new SpriteLinker::LinkedSprite(SpriteLinker::SpriteType::Entity, ModProjectile::Kind::getSpriteKey(fullName));
	entry->finish();
	projectiles->put(fullName, kind);
}

static ModCreature::Spawn readSpawn(JsonReader* entry) {
	ModCreature::Spawn spawn;
	spawn.chance = entry->getInt(u"chance"_s, 1, 100);
	JSONArray* levels = entry->getArray(u"levels"_s, 4);
	for (int i = 0; i < levels->length(); i++) {
		String level = levels->getString(i);
		bool* known = level.equals(u"sky"_s)       ? &spawn.sky
					  : level.equals(u"surface"_s) ? &spawn.surface
					  : level.equals(u"caves"_s)   ? &spawn.caves
					  : level.equals(u"dungeon"_s) ? &spawn.dungeon
												   : nullptr;
		if (known == nullptr) {
			throw new IOException(u"There is no level \""_s + level + u"\". Use sky, surface, caves or dungeon"_s);
		}
		*known = true;
	}
	if (levels->length() == 0) {
		throw new IOException(u"\"levels\" has to name at least one level"_s);
	}
	String time = entry->getText(u"time"_s, 10, u"any"_s);
	if (!time.equals(u"any"_s) && !time.equals(u"day"_s) && !time.equals(u"night"_s)) {
		throw new IOException(u"\"time\" has to be day, night or any"_s);
	}
	spawn.day = !time.equals(u"night"_s);
	spawn.night = !time.equals(u"day"_s);
	entry->finish();
	return spawn;
}

void ContentMod::readCreature(JsonReader* entry, String fullName) {
	auto* kind = new ModCreature::Kind();
	kind->name = fullName;
	kind->health = entry->getInt(u"health"_s, 1, 1000000);
	kind->size = entry->getInt(u"size"_s, 16, 48, 16);
	if (kind->size % 16 != 0) {
		throw new IOException(u"\"size\" has to be 16, 32 or 48"_s);
	}
	kind->speed = entry->getInt(u"speed"_s, 0, 4, 1);
	kind->touchDamage = entry->getInt(u"touch damage"_s, 0, 1000, 0);
	kind->score = entry->getInt(u"score"_s, 0, 1000000, 50);
	kind->boss = entry->getBoolean(u"boss"_s, false);
	kind->drops = readDrops(entry);
	if (entry->has(u"spawn"_s)) {
		if (kind->boss) {
			throw new IOException(u"A boss cannot have \"spawn\". Create it with a script"_s);
		}
		at(u"spawn"_s, [&] { kind->spawn = readSpawn(new JsonReader(entry->getObject(u"spawn"_s))); });
	}
	kind->script = readScript(entry);
	entry->finish();
	if (kind->script != nullptr) {
		kind->scripts = scripts;
		kind->controlled = scripts->has(kind->script, "tick");
	}
	String key = ModCreature::Kind::getSpriteKey(fullName);
	entityTextures->put(key, readTexture(u"creature"_s, fullName, kind->size * 4, kind->size));
	kind->sprites = Mob::compileMobSpriteAnimations(0, 0, key, kind->size / 8);
	creatures->put(fullName, kind);
}

void ContentMod::readTile(JsonReader* entry, String fullName) {
	ModTile::Properties properties;
	properties.solid = entry->getBoolean(u"solid"_s, true);
	properties.light = entry->getInt(u"light"_s, 0, 15, 0);
	properties.health = entry->getInt(u"health"_s, 1, 1000, 20);
	properties.leaves = findTile(entry->getText(u"leaves"_s, 100, u"dirt"_s));
	String tool = entry->getText(u"tool"_s, 20, u""_s), behind = entry->getText(u"behind"_s, 100, u""_s);
	if (!tool.isEmpty()) {
		properties.tool = findToolType(tool);
	}
	if (!behind.isEmpty()) {
		if (tileNames->containsKey(behind.toUpperCase()) || !Tiles::contains(behind)) { // Two tiles behind each other would never end.
			throw new IOException(u"\"behind\" has to be a tile of the game"_s);
		}
		properties.behind = behind;
	}
	properties.drops = readDrops(entry);
	entry->finish();
	tiles->add(new ModTile(fullName, properties));
}

void ContentMod::readItem(JsonReader* entry, String fullName) {
	auto* sprite = new SpriteLinker::LinkedSprite(SpriteLinker::SpriteType::Item, fullName.toLowerCase());
	String type = entry->getText(u"type"_s, 20);
	Item* item = nullptr;
	if (type.equals(u"material"_s)) {
		String script = readScript(entry);
		if (script == nullptr) {
			item = new StackableItem(fullName, sprite);
		} else {
			item = new ScriptedItem(fullName, sprite, 1, {scripts, script});
		}
	} else if (type.equals(u"food"_s)) {
		item = new FoodItem(fullName, sprite, entry->getInt(u"feed"_s, 1, 10));
	} else if (type.equals(u"armor"_s)) {
		item = new ArmorItem(fullName, sprite, static_cast<float>(entry->getInt(u"armor"_s, 1, 100)) / 100, entry->getInt(u"level"_s, 1, 10));
	} else if (type.equals(u"tool"_s)) {
		ToolType* tool = findToolType(entry->getText(u"tool"_s, 20));
		int level = entry->getInt(u"level"_s, 0, 4);
		int durability = entry->getInt(u"durability"_s, 1, 100000, tool->durability * (level + 1));
		int attack = entry->getInt(u"attack"_s, 0, 1000, 0);
		String script = readScript(entry);
		if (script == nullptr) {
			item = new ToolItem(fullName, sprite, tool, level, durability, attack);
		} else {
			item = new ScriptedTool(fullName, sprite, tool, level, durability, attack, {scripts, script});
		}
	} else if (type.equals(u"tile"_s)) {
		String tile = findTile(entry->getText(u"tile"_s, 100));
		JSONArray* places = entry->getArray(u"on"_s, 100);
		if (places->length() == 0) {
			throw new IOException(u"\"on\" has to name the tiles on which it can be placed"_s);
		}
		Array<String> validTiles(places->length());
		for (int i = 0; i < places->length(); i++) {
			validTiles[i] = findTile(places->getString(i));
		}
		item = new TileItem(fullName, sprite, new TileItem::TileModel(tile), validTiles);
	} else {
		throw new IOException(u"There is no type \""_s + type + u"\""_s);
	}
	entry->finish();
	items->add(item);
}

void ContentMod::readRecipe(JsonReader* entry) {
	String station = entry->getText(u"station"_s, 20);
	if (Recipes::getStation(station) == nullptr) {
		throw new IOException(u"There is no station \""_s + station + u"\""_s);
	}
	String product = findItem(entry->getText(u"makes"_s, 100));
	int amount = entry->getInt(u"amount"_s, 1, 100, 1);
	auto* needs = new JsonReader(entry->getObject(u"needs"_s));
	Array<String> names = needs->getKeys();
	if (names.length == 0 || names.length > 8) {
		throw new IOException(u"\"needs\" has to name 1 to 8 items"_s);
	}
	Array<String> costs(names.length);
	for (int i = 0; i < names.length; i++) {
		costs[i] = findItem(names[i]) + u"_"_s + needs->getInt(names[i], 1, 1000);
	}
	entry->finish();
	auto* recipe = new Recipe(product + u"_"_s + amount, costs);
	recipe->alwaysUnlocked = true;
	if (!recipes->containsKey(station)) {
		recipes->put(station, new ArrayList<Recipe*>());
	}
	recipes->get(station)->add(recipe);
}

} // namespace minicraft
