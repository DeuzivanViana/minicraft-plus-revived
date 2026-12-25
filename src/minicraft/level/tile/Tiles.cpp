#include "minicraft/level/tile/Tiles.h"

#include "minicraft/core/CrashHandler.h"
#include "minicraft/item/DyeItem.h"
#include "minicraft/level/tile/AshedDirtTile.h"
#include "minicraft/level/tile/BossDoorTile.h"
#include "minicraft/level/tile/BossFloorTile.h"
#include "minicraft/level/tile/BossWallTile.h"
#include "minicraft/level/tile/CactusTile.h"
#include "minicraft/level/tile/CloudTile.h"
#include "minicraft/level/tile/ConnectTile.h"
#include "minicraft/level/tile/DecorTile.h"
#include "minicraft/level/tile/DirtTile.h"
#include "minicraft/level/tile/DoorTile.h"
#include "minicraft/level/tile/ExplodedTile.h"
#include "minicraft/level/tile/FenceTile.h"
#include "minicraft/level/tile/FloorTile.h"
#include "minicraft/level/tile/FlowerTile.h"
#include "minicraft/level/tile/GrassTile.h"
#include "minicraft/level/tile/HardRockTile.h"
#include "minicraft/level/tile/HoleTile.h"
#include "minicraft/level/tile/InfiniteFallTile.h"
#include "minicraft/level/tile/LavaStoneWallTile.h"
#include "minicraft/level/tile/LavaTile.h"
#include "minicraft/level/tile/MaterialTile.h"
#include "minicraft/level/tile/OreTile.h"
#include "minicraft/level/tile/PathTile.h"
#include "minicraft/level/tile/RockTile.h"
#include "minicraft/level/tile/SandTile.h"
#include "minicraft/level/tile/SaplingTile.h"
#include "minicraft/level/tile/SignTile.h"
#include "minicraft/level/tile/StairsTile.h"
#include "minicraft/level/tile/Tile.h"
#include "minicraft/level/tile/TorchTile.h"
#include "minicraft/level/tile/TreeTile.h"
#include "minicraft/level/tile/WallTile.h"
#include "minicraft/level/tile/WaterTile.h"
#include "minicraft/level/tile/WoolTile.h"
#include "minicraft/level/tile/farming/CarrotTile.h"
#include "minicraft/level/tile/farming/FarmTile.h"
#include "minicraft/level/tile/farming/HeavenlyBerriesTile.h"
#include "minicraft/level/tile/farming/HellishBerriesTile.h"
#include "minicraft/level/tile/farming/PotatoTile.h"
#include "minicraft/level/tile/farming/TomatoTile.h"
#include "minicraft/level/tile/farming/WheatTile.h"
#include "minicraft/level/tile/MissingTile.h"
#include "minicraft/mod/ContentName.h"
#include "minicraft/util/Logging.h"

namespace minicraft {

static constexpr int FIRST_MOD_ID = 256; // The tiles of the game itself end with 255.

ArrayList<String>* Tiles::oldids = nullptr;
HashMap<Short, Tile*>* Tiles::tiles = nullptr;
Set<Short>* Tiles::explosionBlacklist = nullptr;
HashMap<String, Tile*>* Tiles::tilesByName = nullptr;
Array<Tile*> Tiles::tilesById;

void Tiles::initClass() {
	static bool initialized = false;
	if (initialized)
		return;
	initialized = true;

	oldids = new ArrayList<String>();
	tiles = new HashMap<Short, Tile*>();

	for (int i = 0; i < 32768; i++) {
		oldids->add((String) nullptr);
	}

	oldids->set(0, u"grass"_s);
	oldids->set(1, u"rock"_s);
	oldids->set(2, u"water"_s);
	oldids->set(3, u"flower"_s);
	oldids->set(4, u"tree"_s);
	oldids->set(5, u"dirt"_s);
	oldids->set(41, u"white wool"_s);
	oldids->set(42, u"red wool"_s);
	oldids->set(43, u"blue wool"_s);
	oldids->set(45, u"green wool"_s);
	oldids->set(127, u"yellow wool"_s);
	oldids->set(56, u"black wool"_s);
	oldids->set(6, u"sand"_s);
	oldids->set(7, u"cactus"_s);
	oldids->set(8, u"hole"_s);
	oldids->set(9, u"tree Sapling"_s);
	oldids->set(10, u"cactus Sapling"_s);
	oldids->set(11, u"farmland"_s);
	oldids->set(12, u"wheat"_s);
	oldids->set(13, u"lava"_s);
	oldids->set(14, u"stairs Down"_s);
	oldids->set(15, u"stairs Up"_s);
	oldids->set(17, u"cloud"_s);
	oldids->set(30, u"explode"_s);
	oldids->set(31, u"Wood Planks"_s);
	oldids->set(33, u"plank wall"_s);
	oldids->set(34, u"stone wall"_s);
	oldids->set(35, u"wood door"_s);
	oldids->set(36, u"wood door"_s);
	oldids->set(37, u"stone door"_s);
	oldids->set(38, u"stone door"_s);
	oldids->set(39, u"lava brick"_s);
	oldids->set(32, u"Stone Bricks"_s);
	oldids->set(120, u"Obsidian"_s);
	oldids->set(121, u"Obsidian wall"_s);
	oldids->set(122, u"Obsidian door"_s);
	oldids->set(123, u"Obsidian door"_s);
	oldids->set(18, u"hard Rock"_s);
	oldids->set(19, u"iron Ore"_s);
	oldids->set(24, u"Lapis"_s);
	oldids->set(20, u"gold Ore"_s);
	oldids->set(21, u"gem Ore"_s);
	oldids->set(22, u"cloud Cactus"_s);
	oldids->set(16, u"infinite Fall"_s);

	// Light/torch versions, for compatibility with before 1.9.4-dev3. (were removed in making dev3)
	oldids->set(100, u"grass"_s);
	oldids->set(101, u"sand"_s);
	oldids->set(102, u"tree"_s);
	oldids->set(103, u"cactus"_s);
	oldids->set(104, u"water"_s);
	oldids->set(105, u"dirt"_s);
	oldids->set(107, u"flower"_s);
	oldids->set(108, u"stairs Up"_s);
	oldids->set(109, u"stairs Down"_s);
	oldids->set(110, u"Wood Planks"_s);
	oldids->set(111, u"Stone Bricks"_s);
	oldids->set(112, u"wood door"_s);
	oldids->set(113, u"wood door"_s);
	oldids->set(114, u"stone door"_s);
	oldids->set(115, u"stone door"_s);
	oldids->set(116, u"Obsidian door"_s);
	oldids->set(117, u"Obsidian door"_s);
	oldids->set(119, u"hole"_s);
	oldids->set(57, u"white wool"_s);
	oldids->set(58, u"red wool"_s);
	oldids->set(59, u"blue wool"_s);
	oldids->set(60, u"green wool"_s);
	oldids->set(61, u"yellow wool"_s);
	oldids->set(62, u"black wool"_s);
	oldids->set(63, u"Obsidian"_s);
	oldids->set(64, u"tree Sapling"_s);
	oldids->set(65, u"cactus Sapling"_s);

	oldids->set(44, u"torch grass"_s);
	oldids->set(40, u"torch sand"_s);
	oldids->set(46, u"torch dirt"_s);
	oldids->set(47, u"torch wood planks"_s);
	oldids->set(48, u"torch stone bricks"_s);
	oldids->set(49, u"torch Obsidian"_s);
	oldids->set(50, u"torch wool"_s);
	oldids->set(51, u"torch red wool"_s);
	oldids->set(52, u"torch blue wool"_s);
	oldids->set(53, u"torch green wool"_s);
	oldids->set(54, u"torch yellow wool"_s);
	oldids->set(55, u"torch black wool"_s);

	explosionBlacklist = Collections::unmodifiableSet(new HashSet<Short>(Arrays::asList<Short>(
		Array<Short> {Short((int16_t)4), Short((int16_t)5), Short((int16_t)22), Short((int16_t)28), Short((int16_t)31), Short((int16_t)34),
			Short((int16_t)44), Short((int16_t)46), Short((int16_t)47), Short((int16_t)48), Short((int16_t)49)})));
	// Stairs Up
	// Stairs Down
	// Hard Rock
	// Obsidian Door
	// Obsidian
	// Obsidian Wall
	// Raw Obsidian
	// Ornate Obsidian
	// Boss Wall
	// Boss Floor
	// Boss Door
}

void Tiles::initTileList() {
	Logging::TILES->debug(box(u"Initializing tile list..."_s));

	tiles->put(Short((int16_t)0), new GrassTile(u"Grass"_s));
	tiles->put(Short((int16_t)1), new DirtTile(u"Dirt"_s));
	tiles->put(Short((int16_t)2), new FlowerTile(u"Flower"_s));
	tiles->put(Short((int16_t)3), new HoleTile(u"Hole"_s));
	tiles->put(Short((int16_t)4), new StairsTile(u"Stairs Up"_s, true));
	tiles->put(Short((int16_t)5), new StairsTile(u"Stairs Down"_s, false));
	tiles->put(Short((int16_t)6), new WaterTile(u"Water"_s));
	// This is out of order because of lava buckets
	tiles->put(Short((int16_t)17), new LavaTile(u"Lava"_s));

	tiles->put(Short((int16_t)7), new RockTile(u"Rock"_s));
	tiles->put(Short((int16_t)8), new TreeTile(u"Tree"_s));
	tiles->put(Short((int16_t)9), new SaplingTile(u"Tree Sapling"_s, Tiles::get(u"Grass"_s), Tiles::get(u"Tree"_s)));
	tiles->put(Short((int16_t)10), new SandTile(u"Sand"_s));
	tiles->put(Short((int16_t)11), new CactusTile(u"Cactus"_s));
	tiles->put(Short((int16_t)12), new SaplingTile(u"Cactus Sapling"_s, Tiles::get(u"Sand"_s), Tiles::get(u"Cactus"_s)));
	OreTile::OreType::initClass(); // The items of the ores refer to the tiles above.
	tiles->put(Short((int16_t)13), new OreTile(OreTile::OreType::Iron));
	tiles->put(Short((int16_t)14), new OreTile(OreTile::OreType::Gold));
	tiles->put(Short((int16_t)15), new OreTile(OreTile::OreType::Gem));
	tiles->put(Short((int16_t)16), new OreTile(OreTile::OreType::Lapis));

	tiles->put(Short((int16_t)18), new FloorTile(Tile::Material::LavaStone));
	tiles->put(Short((int16_t)19), new ExplodedTile(u"Explode"_s));
	tiles->put(Short((int16_t)20), new FarmTile(u"Farmland"_s));
	tiles->put(Short((int16_t)21), new WheatTile(u"Wheat"_s));
	tiles->put(Short((int16_t)22), new HardRockTile(u"Hard Rock"_s));
	tiles->put(Short((int16_t)23), new InfiniteFallTile(u"Infinite Fall"_s));
	tiles->put(Short((int16_t)24), new CloudTile(u"Cloud"_s));
	tiles->put(Short((int16_t)25), new OreTile(OreTile::OreType::Cloud));
	tiles->put(Short((int16_t)26), new DoorTile(Tile::Material::Wood));
	tiles->put(Short((int16_t)27), new DoorTile(Tile::Material::Stone));
	tiles->put(Short((int16_t)28), new DoorTile(Tile::Material::Obsidian));
	tiles->put(Short((int16_t)29), new FloorTile(Tile::Material::Wood));
	tiles->put(Short((int16_t)30), new FloorTile(Tile::Material::Stone));
	tiles->put(Short((int16_t)31), new FloorTile(Tile::Material::Obsidian));
	tiles->put(Short((int16_t)32), new WallTile(Tile::Material::Wood));
	tiles->put(Short((int16_t)33), new WallTile(Tile::Material::Stone));
	tiles->put(Short((int16_t)34), new WallTile(Tile::Material::Obsidian));
	tiles->put(Short((int16_t)35), new WoolTile(DyeItem::DyeColor::WHITE));
	// These are out of order because of the changes on wool and color system.
	tiles->put(Short((int16_t)37), new WoolTile(DyeItem::DyeColor::RED));
	tiles->put(Short((int16_t)38), new WoolTile(DyeItem::DyeColor::BLUE));
	tiles->put(Short((int16_t)39), new WoolTile(DyeItem::DyeColor::GREEN));
	tiles->put(Short((int16_t)40), new WoolTile(DyeItem::DyeColor::YELLOW));
	tiles->put(Short((int16_t)41), new WoolTile(DyeItem::DyeColor::BLACK));
	tiles->put(Short((int16_t)60), new WoolTile(DyeItem::DyeColor::BROWN));
	tiles->put(Short((int16_t)61), new WoolTile(DyeItem::DyeColor::PURPLE));
	tiles->put(Short((int16_t)62), new WoolTile(DyeItem::DyeColor::CYAN));
	tiles->put(Short((int16_t)63), new WoolTile(DyeItem::DyeColor::LIGHT_GRAY));
	tiles->put(Short((int16_t)64), new WoolTile(DyeItem::DyeColor::GRAY));
	tiles->put(Short((int16_t)65), new WoolTile(DyeItem::DyeColor::PINK));
	tiles->put(Short((int16_t)66), new WoolTile(DyeItem::DyeColor::LIME));
	tiles->put(Short((int16_t)67), new WoolTile(DyeItem::DyeColor::LIGHT_BLUE));
	tiles->put(Short((int16_t)68), new WoolTile(DyeItem::DyeColor::MAGENTA));
	tiles->put(Short((int16_t)69), new WoolTile(DyeItem::DyeColor::ORANGE));

	tiles->put(Short((int16_t)36), new PathTile(u"Path"_s));

	tiles->put(Short((int16_t)42), new PotatoTile(u"Potato"_s));
	tiles->put(Short((int16_t)43), new MaterialTile(Tile::Material::Stone));
	tiles->put(Short((int16_t)44), new MaterialTile(Tile::Material::Obsidian));
	tiles->put(Short((int16_t)45), new DecorTile(DecorTile::decorType::ORNATE_STONE));
	tiles->put(Short((int16_t)46), new DecorTile(DecorTile::decorType::ORNATE_OBSIDIAN));
	tiles->put(Short((int16_t)47), new BossWallTile());
	tiles->put(Short((int16_t)48), new BossFloorTile());
	tiles->put(Short((int16_t)49), new BossDoorTile());
	tiles->put(Short((int16_t)50), new TomatoTile(u"Tomato"_s));
	tiles->put(Short((int16_t)51), new CarrotTile(u"Carrot"_s));
	tiles->put(Short((int16_t)52), new HeavenlyBerriesTile(u"Heavenly Berries"_s));
	tiles->put(Short((int16_t)53), new HellishBerriesTile(u"Hellish Berries"_s));
	tiles->put(Short((int16_t)54), new FenceTile(Tile::Material::Wood));
	tiles->put(Short((int16_t)55), new FenceTile(Tile::Material::Stone));
	tiles->put(Short((int16_t)56), new FenceTile(Tile::Material::Obsidian));
	tiles->put(Short((int16_t)57), new TorchTile());
	tiles->put(Short((int16_t)58), new SignTile());
	tiles->put(Short((int16_t)59), new DecorTile(DecorTile::decorType::ORNATE_WOOD));
	tiles->put(Short((int16_t)70), new AshedDirtTile());
	tiles->put(Short((int16_t)71), new DecorTile(DecorTile::decorType::LAVA_STONE));
	tiles->put(Short((int16_t)72), new LavaStoneWallTile());
	tiles->put(Short((int16_t)73), new MaterialTile(Tile::Material::LavaStone));

	// WARNING: don't use this tile for anything!
	tiles->put(Short((int16_t)255), new ConnectTile());

	for (int16_t i = 0; i < 256; i++) {
		if (tiles->get(Short(i)) == nullptr) {
			continue;
		}
		tiles->get(Short(i))->id = (int16_t)i;
	}
	index();
}

void Tiles::add(Tile* tile) {
	if (!ContentName::isFromMod(tile->name) || contains(tile->name)) {
		throw new IllegalArgumentException(u"The name of the tile is invalid or already used: "_s + tile->name);
	}
	int id = tilesById.length; // The tiles of the game itself end with 255.
	if (id > INT16_MAX) {
		throw new IllegalStateException(u"There are too many tiles"_s);
	}
	Logging::TILES->debug(box(u"Adding "_s + tile->name + u" to tile list with id "_s + id));
	tile->id = (int16_t)id;
	tiles->put(Short(tile->id), tile);
	tilesByName->put(tile->name, tile);
	tilesById = Arrays::copyOf(tilesById, id + 1);
	tilesById[id] = tile;
}

void Tiles::removeMods() {
	for (int id = FIRST_MOD_ID; id < tilesById.length; id++) {
		Tile* tile = tilesById[id];
		tiles->remove(Short(tile->id));
		tilesByName->remove(tile->name);
		tile->removeSprite();
	}
	tilesById = Arrays::copyOf(tilesById, FIRST_MOD_ID);
	MissingTile::forgetAll();
}

bool Tiles::contains(String name) {
	return tilesByName->containsKey(name.toUpperCase());
}

Tile* Tiles::get(String name) {
	//System.out.println("Getting from tile list: " + name);

	name = name.toUpperCase();

	//System.out.println("Fetching tile " + name);

	Tile* getting = nullptr;

	if (name.contains(u"_"_s)) {
		name = name.substring(0, name.indexOf(u"_"_s));
	}

	if (tilesByName != nullptr) {
		getting = tilesByName->get(name);
	} else { // The list is still being filled.
		for (Tile* t : *tiles->values()) {
			if (t != nullptr && t->name.equals(name)) {
				getting = t;
				break;
			}
		}
	}

	if (getting == nullptr) {
		Logging::TILES->info(box(u"Invalid tile requested: "_s + name));
		getting = tiles->get(Short((int16_t)0));
	}

	return getting;
}

Tile* Tiles::get(int16_t id) {
	//System.out.println("Requesting tile by id: " + id);
	if (id >= 0 && id < tilesById.length && tilesById[id] != nullptr) {
		return tilesById[id];
	} else if (tiles->get(Short(id)) != nullptr) {
		return tiles->get(Short(id));
	} else {
		Logging::TILES->info(box(u"Unknown tile id requested: "_s + id));
		return tiles->get(Short((int16_t)0));
	}
}

String Tiles::getName(String descriptName) {
	if (!descriptName.contains(u"_"_s)) {
		return descriptName;
	}
	int data = 0;
	Array<String> parts = descriptName.split(u"_"_s);
	descriptName = parts[0];
	data = Integer::parseInt(parts[1]);
	return get(descriptName)->getName(data);
}

void Tiles::index() {
	tilesByName = new HashMap<String, Tile*>();
	int last = 0;
	for (Tile* tile : *tiles->values()) {
		if (tile == nullptr) {
			continue;
		}
		if (!tilesByName->containsKey(tile->name)) { // The first one is the one that a search in the list would find.
			tilesByName->put(tile->name, tile);
		}
		last = Math::max(last, (int)tile->id);
	}
	tilesById = newArray<Tile*>(last + 1);
	for (Tile* tile : *tiles->values()) {
		if (tile != nullptr && tile->id >= 0) {
			tilesById[tile->id] = tile;
		}
	}
}

HashMap<Short, Tile*>* Tiles::getAll() {
	return new HashMap<Short, Tile*>(tiles);
}

} // namespace minicraft
