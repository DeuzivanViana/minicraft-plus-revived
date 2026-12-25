#include "minicraft/level/tile/Tile.h"

#include "minicraft/core/Game.h"
#include "minicraft/core/World.h"
#include "minicraft/entity/Direction.h"
#include "minicraft/entity/Entity.h"
#include "minicraft/entity/mob/Mob.h"
#include "minicraft/entity/mob/Player.h"
#include "minicraft/entity/vehicle/Boat.h"
#include "minicraft/gfx/Screen.h"
#include "minicraft/gfx/SpriteAnimation.h"
#include "minicraft/item/Item.h"
#include "minicraft/item/ToolType.h"
#include "minicraft/level/Level.h"
#include "minicraft/level/tile/LavaTile.h"
#include "minicraft/level/tile/WaterTile.h"

namespace minicraft {

int Tile::tickCount = 0;

Tile::Tile(String name, SpriteAnimation* sprite) {
	random = new Random();
	this->name = name.toUpperCase();
	this->sprite = sprite;
}

void Tile::removeSprite() {
	if (sprite != nullptr) {
		sprite->destroy();
	}
}

int Tile::getDefaultData() {
	return 0;
}

void Tile::render(Screen* screen, Level* level, int x, int y) {
	sprite->render(screen, level, x, y);
}

bool Tile::maySpawn() {
	return maySpawn_;
}

void Tile::onTileSet(Level* level, int x, int y) {}

bool Tile::mayPass(Level* level, int x, int y, Entity* e) {
	// Prevents boats, etc. in the water/lava going on the land,
	// but allows boats go into water/lava from land.
	return !(instanceOf<Boat>(e)) || (instanceOf<WaterTile>(this) && cast<Boat>(e)->isInWater())
		   || (instanceOf<LavaTile>(this) && cast<Boat>(e)->isInLava())
		   || !(instanceOf<WaterTile>(this) || instanceOf<LavaTile>(this) || cast<Boat>(e)->isInWater() || cast<Boat>(e)->isInLava());
}

int Tile::getLightRadius(Level* level, int x, int y) {
	return 0;
}

bool Tile::hurt(Level* level, int x, int y, Mob* source, int dmg, Direction* attackDir) {
	return false;
}

void Tile::hurt(Level* level, int x, int y, int dmg) {}

void Tile::bumpedInto(Level* level, int xt, int yt, Entity* entity) {}

bool Tile::tick(Level* level, int xt, int yt) {
	return false;
}

void Tile::steppedOn(Level* level, int xt, int yt, Entity* entity) {}

bool Tile::interact(Level* level, int xt, int yt, Player* player, Item* item, Direction* attackDir) {
	return false;
}

bool Tile::onExplode(Level* level, int xt, int yt) {
	return false;
}

bool Tile::connectsToGrass(Level* level, int x, int y) {
	return false;
}

bool Tile::connectsToSand(Level* level, int x, int y) {
	return false;
}

bool Tile::connectsToFluid(Level* level, int x, int y) {
	return false;
}

int Tile::getData(String data) {
	try {
		return Integer::parseInt(data);
	} catch (NumberFormatException* ex) {
		(void)ex;
		return 0;
	}
}

bool Tile::matches(int thisData, String tileInfo) {
	return name.equals(tileInfo.split(u"_"_s)[0]);
}

String Tile::getName(int data) {
	return name;
}

String Tile::getData(int depth, int x, int y) {
	try {
		int8_t lvlidx = (int8_t)World::lvlIdx(depth);
		Level* curLevel = Game::levels[lvlidx];
		int pos = x + curLevel->w * y;

		int tileid = curLevel->getTile(x, y)->id;
		int tiledata = curLevel->getData(x, y);

		return lvlidx + u";"_s + pos + u";"_s + tileid + u";"_s + tiledata;
	} catch (NullPointerException* ignored) {
		(void)ignored;
	} catch (IndexOutOfBoundsException* ignored) {
		(void)ignored;
	}

	return u""_s;
}

bool Tile::equals(Object* other) {
	if (!(instanceOf<Tile>(other))) {
		return false;
	}
	Tile* o = cast<Tile>(other);
	return name.equals(o->name);
}

int Tile::hashCode() {
	return name.hashCode();
}

Tile::Material* Tile::Material::Wood = nullptr;
Tile::Material* Tile::Material::Stone = nullptr;
Tile::Material* Tile::Material::Obsidian = nullptr;
Tile::Material* Tile::Material::LavaStone = nullptr;
Array<Tile::Material*> Tile::Material::values_;

Array<Tile::Material*> Tile::Material::values() {
	return {Wood, Stone, Obsidian, LavaStone};
}

Tile::Material* Tile::Material::valueOf(String name) {
	return enumValueOf(values(), name);
}

void Tile::Material::initClass() {
	static bool initialized = false;
	if (initialized)
		return;
	initialized = true;
	ToolType::initClass();

	Wood = new Tile::Material(u"Wood"_s, 0, ToolType::Axe);
	Stone = new Tile::Material(u"Stone"_s, 1, ToolType::Pickaxe);
	Obsidian = new Tile::Material(u"Obsidian"_s, 2, ToolType::Pickaxe);
	LavaStone = new Tile::Material(u"LavaStone"_s, 3, ToolType::Pickaxe);
	values_ = Tile::Material::values();
}

Tile::Material::Material(String enumName, int enumOrdinal, ToolType* requiredTool) : Enum(enumName, enumOrdinal) {
	this->requiredTool = requiredTool;
}

ToolType* Tile::Material::getRequiredTool() {
	return requiredTool;
}

} // namespace minicraft
