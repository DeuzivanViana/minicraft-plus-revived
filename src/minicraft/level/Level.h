#pragma once

#include "minicraft/level/tile/TreeTile.h"
#include "runtime/Runtime.h"

namespace minicraft {

class ChunkManager;
class Entity;
class Item;
class ItemEntity;
class Player;
class Point;
class Rectangle;
class Screen;
class Tile;

class Level : public Object {
public:
	/** The lines of the save with the entities of mods that are not installed. */
	List<String>* missingEntities = new ArrayList<String>();

	class TileCheck;
	class CustomToIntFunction;

private:
	Random* random = nullptr;
	static Array<String> levelNames;

public:
	static String getLevelName(int depth);
	static String getDepthString(int depth);

private:
	static constexpr int MOB_SPAWN_FACTOR =
		100; // The chance of a mob actually trying to spawn when trySpawn is called equals: mobCount / maxMobCount * MOB_SPAWN_FACTOR. so, it basically equals the chance, 1/number, of a mob spawning when the mob cap is reached. I hope that makes sense...

public:
	int w = 0; // Width and height of the level
	int h = 0; // Width and height of the level

private:
	int64_t seed = 0; // The used seed that was used to generate the world

public:
	ChunkManager* chunkManager = nullptr; // A collection of chunks with it's own interface

private:
	Level* parentLevel = nullptr; // reference to parent level
	Level* childLevel = nullptr;  // The level below

public:
	Array<TreeTile::TreeType*> treeTypes; // An array of tree types
	int depth = 0;                        // Depth level of the level
	int monsterDensity = 16; // Affects the number of monsters that are on the level, bigger the number the less monsters spawn.
	int maxMobCount = 0;
	int chestCount = 0;
	int mobCount = 0;

private:
	Object* entityLock = nullptr;     // I will be using this lock to avoid concurrency exceptions in entities and sparks set
	Set<Entity*>* entities = nullptr; // A list of all the entities in the world
	Set<Player*>* players = nullptr;  // A list of all the players in the world
	List<Entity*>* entitiesToAdd =
		nullptr; /// entities that will be added to the level on next tick are stored here. This is for the sake of multithreading optimization. (hopefully)
	List<Entity*>* entitiesToRemove =
		nullptr; /// entities that will be removed from the level on next tick are stored here. This is for the sake of multithreading optimization. (hopefully)

	// Creates a sorter for all the entities to be rendered.
	//private static Comparator<Entity> spriteSorter = Comparator.comparingInt(e -> e.y); // Broken
	static Comparator<Entity*>* spriteSorter;

public:
	Array<Entity*> getEntitiesToSave();

	// This is a solely a debug method I made, to make printing repetitive stuff easier.
	// Should be changed to accept prepend and entity, or a tile (as an Object). It will get the coordinates and class name from the object, and will divide coords by 16 if passed an entity.
	void printLevelLoc(String prefix, int x, int y);
	void printLevelLoc(String prefix, int x, int y, String suffix);
	void printTileLocs(Tile* t);
	void printEntityLocs(Class* c);

private:
	void updateMobCap();

public:
	Level(int w, int h, int64_t seed, int level, Level* parentLevel, bool makeWorld);
	Level(int w, int h, int level, Level* parentLevel, bool makeWorld);

	/**
	 * Level which the world is contained in
	 */
	Level(int w, int h, int level, Level* parentLevel);
	int64_t getSeed();

protected:
	static ChunkManager* genStructuresToMap(ChunkManager* map, Level* level);

public:
	void checkAirWizard();

private:
	void checkAirWizard(bool check);

public:
	void checkChestCount();

private:
	void checkChestCount(bool check);
	void tickEntity(Entity* entity);

	static constexpr int LOAD_DISTANCE = 3;
	/** How long a tick may link chunks, in nanoseconds. The others wait for the next tick. */
	static constexpr int64_t MAX_LINK_TIME = 3000000;
	/** Returns whether the chunks that the links of this one can change are generated. The center is the chunk of the player. */
	bool canLinkChunk(int x, int y, int centerX, int centerY);
	/** Joins the stairs of a chunk with the ones of the level above, and completes it. */
	void linkChunk(int x, int y);
	/** Joins the stairs of a chunk with the ones of the level above. The surroundings of existing stairs only change with `isNew`. */
	void linkStairs(int x, int y, bool isNew);

public:
	void tick(bool fullTick);
	void loadChunksAround(int tileX, int tileY);
	/** Joins the stairs in the chunk of the tile with the ones of the level above. Both chunks have to be complete. */
	void repairStairs(int tileX, int tileY);
	/** Returns whether the chunk of the tile is complete. */
	bool isGenerated(int tileX, int tileY);
	/** Returns whether everything that the screen can show around a tile is generated. */
	bool isAreaReady(int tileX, int tileY);
	bool entityNearPlayer(Entity* entity);
	double distanceOfClosestPlayer(Entity* entity);
	void printEntityStatus(String entityMessage, Entity* entity, Array<String> searching);
	void dropItem(int x, int y, int mincount, int maxcount, Array<Item*> items);
	void dropItem(int x, int y, int count, Array<Item*> items);
	void dropItem(int x, int y, Array<Item*> items);
	ItemEntity* dropItem(int x, int y, Item* i);
	void renderBackground(Screen* screen, int xScroll, int yScroll);
	void renderSprites(Screen* screen, int xScroll, int yScroll);
	void renderLight(Screen* screen, int xScroll, int yScroll, int brightness);

private:
	void sortAndRender(Screen* screen, List<Entity*>* list);

public:
	TreeTile::TreeType* getTreeType(int x, int y);
	Tile* getTile(int x, int y);

	/**
	 * @deprecated Currently unused, but this should be prevented being used.
	 */
	void setTile(int x, int y, String tilewithdata);
	void setTile(int x, int y, Tile* t);
	void setTile(int x, int y, Tile* t, int dataVal);
	int getData(int x, int y);
	void setData(int x, int y, int val);
	void add(Entity* e);
	void add(Entity* entity, int x, int y);
	void add(Entity* entity, int x, int y, bool tileCoords);
	void remove(Entity* e);

private:
	/**
	 * Natural spawn.
	 */
	void trySpawn();

public:
	void removeAllEnemies();
	void clearEntities();
	Array<Entity*> getEntityArray();
	List<Entity*>* getEntitiesInTiles(int xt, int yt, int radius);
	List<Entity*>* getEntitiesInTiles(int xt, int yt, int radius, bool includeGiven, Array<Class*> entityClasses);

	/**
	 * Get entities in a certain area on the level.
	 * @param xt0 Left
	 * @param yt0 Top
	 * @param xt1 Right
	 * @param yt1 Bottom
	 */
	List<Entity*>* getEntitiesInTiles(int xt0, int yt0, int xt1, int yt1);

	/**
	 * Get entities in a certain area on the level, and filter them by class.
	 * @param xt0           Left
	 * @param yt0           Top
	 * @param xt1           Right
	 * @param yt1           Bottom
	 * @param includeGiven  If we should accept entities that match the provided entityClasses. If false, we ignore the provided entityClasses.
	 * @param entityClasses Entities to accept.
	 * @return A list of entities in the area.
	 */
	List<Entity*>* getEntitiesInTiles(int xt0, int yt0, int xt1, int yt1, bool includeGiven, Array<Class*> entityClasses);

	/**
	 * Check if there is an entity on the specified tile.
	 * @param x The x position of the tile.
	 * @param y The y position of the tile
	 * @return True if there is an entity on the tile.
	 */
	bool isEntityOnTile(int x, int y);
	List<Entity*>* getEntitiesInRect(Rectangle* area);
	List<Entity*>* getEntitiesInRect(Predicate<Entity*>* filter, Rectangle* area);

	/// Finds all entities that are an instance of the given entity.
	Array<Entity*> getEntitiesOfClass(Class* targetClass);
	Array<Player*> getPlayers();
	Player* getClosestPlayer(int x, int y);

	/**
	 * Calculates maximum position can be reached by an entity with the front boundary of hit box by tile hit box.
	 * @param sgn                    One-dimensional direction of displacement
	 * @param d                      Displacement vector
	 * @param hitBoxLeft             The left boundary of hit box
	 * @param hitBoxRight            The right boundary of hit box
	 * @param hitBoxFront            The front boundary of hit box
	 * @param frontTilePassableCheck The check of whether the front boundary of hit box hits the tile hit box;
	 *                               the first parameter takes the front tile position and second one takes the horizontal position
	 * @return The maximum front position can be reached by tile hit box check
	 */
	static int calculateMaxFrontClosestTile(
		int sgn, int d, int hitBoxLeft, int hitBoxRight, int hitBoxFront, BiPredicate<Integer, Integer>* frontTilePassableCheck);
	Array<Point*> getAreaTilePositions(int x, int y, int r);
	Array<Point*> getAreaTilePositions(int x, int y, int rx, int ry);
	Array<Tile*> getAreaTiles(int x, int y, int r);
	Array<Tile*> getAreaTiles(int x, int y, int rx, int ry);
	void setAreaTiles(int xt, int yt, int r, Tile* tile, int data);
	void setAreaTiles(int xt, int yt, int r, Tile* tile, int data, bool overwriteStairs);
	void setAreaTiles(int xt, int yt, int r, Tile* tile, int data, Level::TileCheck* condition);
	class TileCheck : public Interface {
	public:
		virtual bool check(Tile* t, int x, int y) = 0;

		/** Implements this interface by calling a lambda. */
		template <class F, class Base = TileCheck> class Lambda : public Base {
			F function;

		public:
			explicit Lambda(F function) : function(function) {}
			bool check(Tile* t, int x, int y) override { return function(t, x, y); }
		};
	};

	List<Point*>* getMatchingTiles(Tile* search);
	List<Point*>* getMatchingTiles(Array<Tile*> search);
	List<Point*>* getMatchingTiles(Level::TileCheck* condition);
	bool isLight(int x, int y);

private:
	void generateSpawnerStructures();
	void generateVillages();
	void generateDungeonStructures();

public:
	/**
	 * Regenerating/repairing the boss room in the dungeon.
	 */
	void regenerateBossRoom();
	String toString() override;

	/** Runs the static initializers of this class once. */
	static void initClass();

	class CustomToIntFunction : public Object, public ToIntFunction<Entity*> {
	public:
		CustomToIntFunction();
		int applyAsInt(Entity* e) override;
	};
};

} // namespace minicraft
