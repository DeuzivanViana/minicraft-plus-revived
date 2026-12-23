#include "minicraft/level/Structure.h"

#include "minicraft/core/Renderer.h"
#include "minicraft/entity/Direction.h"
#include "minicraft/entity/Entity.h"
#include "minicraft/entity/furniture/Crafter.h"
#include "minicraft/entity/furniture/DungeonChest.h"
#include "minicraft/entity/furniture/Furniture.h"
#include "minicraft/entity/furniture/KnightStatue.h"
#include "minicraft/entity/furniture/Lantern.h"
#include "minicraft/gfx/Point.h"
#include "minicraft/gfx/SpriteLinker.h"
#include "minicraft/level/ChunkManager.h"
#include "minicraft/level/Level.h"
#include "minicraft/level/tile/Tile.h"
#include "minicraft/level/tile/Tiles.h"

namespace minicraft {

Structure* Structure::dungeonGate = nullptr;
Structure* Structure::dungeonLock = nullptr;
Structure* Structure::dungeonBossRoom = nullptr;
Structure* Structure::lavaPool = nullptr;
Structure* Structure::ornateLavaPool = nullptr;
Structure* Structure::dungeonGarden = nullptr;
Structure* Structure::dungeonChest = nullptr;
Structure* Structure::dungeonSpawner = nullptr;
Structure* Structure::mobDungeonCenter = nullptr;
Structure* Structure::mobDungeonNorth = nullptr;
Structure* Structure::mobDungeonSouth = nullptr;
Structure* Structure::mobDungeonEast = nullptr;
Structure* Structure::mobDungeonWest = nullptr;
Structure* Structure::airWizardHouse = nullptr;
Structure* Structure::villageHouseNormal = nullptr;
Structure* Structure::villageHouseTwoDoor = nullptr;
Structure* Structure::villageRuinedOverlay1 = nullptr;
Structure* Structure::villageRuinedOverlay2 = nullptr;

void Structure::initClass() {
	static bool initialized = false;
	if (initialized)
		return;
	initialized = true;
	Direction::initClass();
	Renderer::initClass();
	SpriteLinker::SpriteType::initClass();
	Lantern::Type::initClass();
	Crafter::Type::initClass();

	dungeonGate = new Structure();
	dungeonGate->setData(u"O:Obsidian,D:Obsidian Door,W:Obsidian Wall"_s, u"WWDWW\nWOOOW\nDOOOD\nWOOOW\nWWDWW"_s);
	dungeonGate->addFurniture(-1, -1, new Lantern(Lantern::Type::IRON));

	dungeonLock = new Structure();
	dungeonLock->setData(u"O:Obsidian,W:Obsidian Wall"_s, u"WWWWW\nWOOOW\nWOOOW\nWOOOW\nWWWWW"_s);
	dungeonBossRoom = new Structure();
	dungeonBossRoom->setData(u"O:Obsidian Boss Floor,D:Obsidian Boss Door,W:Obsidian Boss Wall"_s,
		u"WWWWDWWWW\nWOOOOOOOW\nWOOOOOOOW\nWOOOOOOOW\nDOOOOOOOD\nWOOOOOOOW\nWOOOOOOOW\nWOOOOOOOW\nWWWWDWWWW"_s);
	dungeonBossRoom->addFurniture(0, 0, new KnightStatue(5000));

	dungeonSpawner = new Structure();
	dungeonSpawner->setData(
		u"F:Grass,W:Obsidian Wall,O:Ornate Obsidian,D:Obsidian Door"_s, u"WWWDWWW\nWOOOOOW\nWOFFFOW\nDOFFFOD\nWOFFFOW\nWOOOOOW\nWWWDWWW"_s);

	lavaPool = new Structure();
	lavaPool->setData(u"L:Lava"_s, u"LL\nLL"_s);

	ornateLavaPool = new Structure();
	ornateLavaPool->setData(
		u"L:Lava,W:Obsidian Wall,O:Ornate Obsidian,D:Obsidian Door"_s, u"WWWDWWW\nWOOOOOW\nWOLLLOW\nDOLLLOD\nWOLLLOW\nWOOOOOW\nWWWDWWW"_s);

	dungeonGarden = new Structure();
	dungeonGarden->setData(u"F:Flower,W:Obsidian Wall,O:Ornate Obsidian,D:Obsidian Door"_s,
		u"WWWDWWW\nWOOOOOW\nWOFFFOW\nDOFFFOD\nWOFFFOW\nWOOOOOW\nWWWDWWW"_s);

	dungeonChest = new Structure();
	dungeonChest->setData(
		u"F:Grass,W:Obsidian Wall,O:Ornate Obsidian,D:Obsidian Door"_s, u"WWWDWWW\nWOOOOOW\nWOFFFOW\nDOFFFOD\nWOFFFOW\nWOOOOOW\nWWWDWWW"_s);
	dungeonChest->addFurniture(0, 0, new DungeonChest((Random*)nullptr));

	mobDungeonCenter = new Structure();
	mobDungeonCenter->setData(u"B:Stone Bricks,W:Stone Wall"_s, u"WWBWW\nWBBBW\nBBBBB\nWBBBW\nWWBWW"_s);
	mobDungeonNorth = new Structure();
	mobDungeonNorth->setData(u"B:Stone Bricks,W:Stone Wall"_s, u"WWWWW\nWBBBB\nBBBBB\nWBBBB\nWWWWW"_s);
	mobDungeonSouth = new Structure();
	mobDungeonSouth->setData(u"B:Stone Bricks,W:Stone Wall"_s, u"WWWWW\nBBBBW\nBBBBB\nBBBBW\nWWWWW"_s);
	mobDungeonEast = new Structure();
	mobDungeonEast->setData(u"B:Stone Bricks,W:Stone Wall"_s, u"WBBBW\nWBBBW\nWBBBW\nWBBBW\nWWBWW"_s);
	mobDungeonWest = new Structure();
	mobDungeonWest->setData(u"B:Stone Bricks,W:Stone Wall"_s, u"WWBWW\nWBBBW\nWBBBW\nWBBBW\nWBBBW"_s);

	airWizardHouse = new Structure();
	airWizardHouse->setData(u"F:Wood Planks,W:Wood Wall,D:Wood Door"_s, u"WWWWWWW\nWFFFFFW\nDFFFFFW\nWFFFFFW\nWWWWWWW"_s);
	airWizardHouse->addFurniture(-2, 0, new Lantern(Lantern::Type::GOLD));
	airWizardHouse->addFurniture(0, 0, new Crafter(Crafter::Type::Enchanter));

	villageHouseNormal = new Structure();
	villageHouseNormal->setData(u"F:Wood Planks,W:Wood Wall,D:Wood Door,G:Grass"_s, u"WWWWW\nWFFFW\nWFFFD\nWFFFG\nWWWWW"_s);

	villageHouseTwoDoor = new Structure();
	villageHouseTwoDoor->setData(u"F:Wood Planks,W:Wood Wall,D:Wood Door,G:Grass"_s, u"WWWWW\nWFFFW\nDFFFW\nWFFFW\nWWDWW"_s);

	villageRuinedOverlay1 = new Structure();
	villageRuinedOverlay1->setData(u"G:Grass,F:Wood Planks"_s, u"**FG*\nF*GG*\n*G**F\nG*G**\n***G*"_s);

	villageRuinedOverlay2 = new Structure();
	villageRuinedOverlay2->setData(u"G:Grass,F:Wood Planks"_s, u"F**G*\n*****\n*GG**\nF**G*\n*F**G"_s);
}

Structure::Structure() {
	tiles = new HashSet<Structure::TilePoint*>();
	furniture = new HashMap<Point*, Furniture*>();
}

Structure::Structure(Structure* struct_) {
	this->tiles = struct_->tiles;
	this->furniture = struct_->furniture;
}

void Structure::setTile(int x, int y, Tile* tile) {
	tiles->add(new Structure::TilePoint(x, y, tile));
}

void Structure::addFurniture(int x, int y, Furniture* furniture) {
	this->furniture->put(new Point(x, y), furniture);
}

void Structure::draw(Level* level, int xt, int yt) {
	draw(level, xt, yt, lambda<Consumer<Furniture*>>([=, this](Furniture* f) {}));
}

void Structure::draw(Level* level, int xt, int yt, Consumer<Furniture*>* furnitureHandler) {
	for (Structure::TilePoint* p : *tiles) {
		level->setTile(xt + p->x, yt + p->y, p->t);
	}

	for (Point* p : *furniture->keySet()) {
		Furniture* fur = furniture->get(p)->copy();
		furnitureHandler->accept(fur);
		level->add(fur, xt + p->x, yt + p->y, true);
	}
}

void Structure::draw(ChunkManager* map, int xt, int yt) {
	for (Structure::TilePoint* p : *tiles) {
		map->setTile(xt + p->x, yt + p->y, p->t, 0);
	}
}

void Structure::setData(String keys, String data) {
	// So, the keys are single letters, each letter represents a tile
	HashMap<String, String>* keyPairs = new HashMap<String, String>();
	Array<String> stringKeyPairs = keys.split(u","_s);

	// Puts all the keys in the keyPairs HashMap
	for (int i = 0; i < stringKeyPairs.length; i++) {
		Array<String> thisKey = stringKeyPairs[i].split(u":"_s);
		keyPairs->put(thisKey[0], thisKey[1]);
	}

	Array<String> dataLines = data.split(u"\n"_s);
	int width = dataLines[0].length();
	int height = dataLines.length;

	for (int i = 0; i < dataLines.length; i++) {
		for (int c = 0; c < dataLines[i].length(); c++) {
			if (dataLines[i].charAt(c) != u'*') {
				Tile* tile = Tiles::get(keyPairs->get(String::valueOf(dataLines[i].charAt(c))));
				this->setTile(-width / 2 + i, -height / 2 + c, tile);
			}
		}
	}
}

Structure::TilePoint::TilePoint(int x, int y, Tile* tile) {
	this->x = x;
	this->y = y;
	this->t = tile;
}

bool Structure::TilePoint::equals(Object* o) {
	if (!(instanceOf<Structure::TilePoint>(o))) {
		return false;
	}
	Structure::TilePoint* p = cast<Structure::TilePoint>(o);
	return x == p->x && y == p->y && t->id == p->t->id;
}

int Structure::TilePoint::hashCode() {
	return x + y * 51 + t->id * 131;
}

} // namespace minicraft
