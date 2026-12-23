#pragma once

#include "runtime/Runtime.h"

namespace minicraft {

class ChunkManager;
class Furniture;
class Level;
class Point;
class Tile;

// this stores structures that can be drawn at any location.
class Structure : public Object {
public:
	class TilePoint;

private:
	HashSet<Structure::TilePoint*>* tiles = nullptr;
	HashMap<Point*, Furniture*>* furniture = nullptr;

public:
	Structure();
	explicit Structure(Structure* struct_);
	void setTile(int x, int y, Tile* tile);
	void addFurniture(int x, int y, Furniture* furniture);
	void draw(Level* level, int xt, int yt);
	void draw(Level* level, int xt, int yt, Consumer<Furniture*>* furnitureHandler);
	void draw(ChunkManager* map, int xt, int yt);
	void setData(String keys, String data);
	class TilePoint : public Object {
	public:
		int x = 0;
		int y = 0;
		Tile* t = nullptr;
		TilePoint(int x, int y, Tile* tile);
		bool equals(Object* o) override;
		int hashCode() override;
	};

	static Structure* dungeonGate;
	static Structure* dungeonLock;
	static Structure* dungeonBossRoom;
	static Structure* lavaPool;
	static Structure* ornateLavaPool;
	static Structure* dungeonGarden;
	static Structure* dungeonChest;
	static Structure* dungeonSpawner;

	// All the "mobDungeon" structures are for the spawner structures
	static Structure* mobDungeonCenter;
	static Structure* mobDungeonNorth;
	static Structure* mobDungeonSouth;
	static Structure* mobDungeonEast;
	static Structure* mobDungeonWest;
	static Structure* airWizardHouse;

	// Used for random villages
	static Structure* villageHouseNormal;
	static Structure* villageHouseTwoDoor;
	static Structure* villageRuinedOverlay1;
	static Structure* villageRuinedOverlay2;

	/** Runs the static initializers of this class once. */
	static void initClass();
};

} // namespace minicraft
