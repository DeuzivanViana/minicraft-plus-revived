#include "minicraft/level/tile/FlowerTile.h"

#include "minicraft/core/io/Sound.h"
#include "minicraft/entity/Direction.h"
#include "minicraft/entity/mob/Mob.h"
#include "minicraft/entity/mob/Player.h"
#include "minicraft/gfx/Screen.h"
#include "minicraft/gfx/SpriteAnimation.h"
#include "minicraft/gfx/SpriteLinker.h"
#include "minicraft/item/Item.h"
#include "minicraft/item/Items.h"
#include "minicraft/item/ToolItem.h"
#include "minicraft/item/ToolType.h"
#include "minicraft/level/Level.h"
#include "minicraft/level/tile/Tile.h"
#include "minicraft/level/tile/Tiles.h"
#include "minicraft/util/AdvancementElement.h"

namespace minicraft {

FlowerTile::FlowerTile(String name) : Tile(name, nullptr) {
	maySpawn_ = true;
}

bool FlowerTile::connectsToGrass(Level* level, int x, int y) {
	return true;
}

bool FlowerTile::tick(Level* level, int xt, int yt) {
	// TODO revise this method.
	if (random->nextInt(30) != 0) {
		return false;
	} // Skips every 31 tick.

	int xn = xt;
	int yn = yt;

	if (random->nextBoolean()) {
		xn += random->nextInt(2) * 2 - 1;
	} else {
		yn += random->nextInt(2) * 2 - 1;
	}

	if (level->getTile(xn, yn) == Tiles::get(u"Dirt"_s)) {
		level->setTile(xn, yn, Tiles::get(u"Grass"_s));
	}
	return false;
}

void FlowerTile::render(Screen* screen, Level* level, int x, int y) {
	Tiles::get(u"Grass"_s)->render(screen, level, x, y);
	FlowerTile::FlowerVariant::values()[level->getData(x, y)]->sprite->render(screen, level, x, y);
}

bool FlowerTile::interact(Level* level, int x, int y, Player* player, Item* item, Direction* attackDir) {
	if (instanceOf<ToolItem>(item)) {
		ToolItem* tool = cast<ToolItem>(item);
		if (tool->type == ToolType::Shovel) {
			if (player->payStamina(2 - tool->level) && tool->payDurability()) {
				int data = level->getData(x, y);
				level->setTile(x, y, Tiles::get(u"Grass"_s));
				Sound::play(u"monsterhurt"_s);
				level->dropItem((x << 4) + 8, (y << 4) + 8, Items::get(FlowerTile::FlowerVariant::values()[level->getData(x, y)]->name_));
				AdvancementElement::AdvancementTrigger::ItemUsedOnTileTrigger::INSTANCE->trigger(
					new AdvancementElement::AdvancementTrigger::ItemUsedOnTileTrigger::ItemUsedOnTileTriggerConditionHandler::
						ItemUsedOnTileTriggerConditions(item, this, data, x, y, level->depth));
				return true;
			}
		}
	}
	return false;
}

bool FlowerTile::hurt(Level* level, int x, int y, Mob* source, int dmg, Direction* attackDir) {
	level->dropItem((x << 4) + 8, (y << 4) + 8, Items::get(FlowerTile::FlowerVariant::values()[level->getData(x, y)]->name_));
	level->setTile(x, y, Tiles::get(u"Grass"_s));
	return true;
}

FlowerTile::FlowerVariant* FlowerTile::FlowerVariant::OXEYE_DAISY = nullptr;
FlowerTile::FlowerVariant* FlowerTile::FlowerVariant::ROSE = nullptr;
FlowerTile::FlowerVariant* FlowerTile::FlowerVariant::SUNFLOWER = nullptr;
FlowerTile::FlowerVariant* FlowerTile::FlowerVariant::ALLIUM = nullptr;
FlowerTile::FlowerVariant* FlowerTile::FlowerVariant::BLUE_ORCHID = nullptr;
FlowerTile::FlowerVariant* FlowerTile::FlowerVariant::CORNFLOWER = nullptr;
FlowerTile::FlowerVariant* FlowerTile::FlowerVariant::DANDELION = nullptr;
FlowerTile::FlowerVariant* FlowerTile::FlowerVariant::HYDRANGEA = nullptr;
FlowerTile::FlowerVariant* FlowerTile::FlowerVariant::IRIS = nullptr;
FlowerTile::FlowerVariant* FlowerTile::FlowerVariant::ORANGE_TULIP = nullptr;
FlowerTile::FlowerVariant* FlowerTile::FlowerVariant::PINK_TULIP = nullptr;
FlowerTile::FlowerVariant* FlowerTile::FlowerVariant::RED_TULIP = nullptr;
FlowerTile::FlowerVariant* FlowerTile::FlowerVariant::WHITE_TULIP = nullptr;
FlowerTile::FlowerVariant* FlowerTile::FlowerVariant::PEONY = nullptr;
FlowerTile::FlowerVariant* FlowerTile::FlowerVariant::PERIWINKLE = nullptr;
FlowerTile::FlowerVariant* FlowerTile::FlowerVariant::PINK_LILY = nullptr;
FlowerTile::FlowerVariant* FlowerTile::FlowerVariant::WHITE_LILY = nullptr;
FlowerTile::FlowerVariant* FlowerTile::FlowerVariant::POPPY = nullptr;
FlowerTile::FlowerVariant* FlowerTile::FlowerVariant::VIOLET = nullptr;

Array<FlowerTile::FlowerVariant*> FlowerTile::FlowerVariant::values() {
	return {OXEYE_DAISY, ROSE, SUNFLOWER, ALLIUM, BLUE_ORCHID, CORNFLOWER, DANDELION, HYDRANGEA, IRIS, ORANGE_TULIP, PINK_TULIP, RED_TULIP,
		WHITE_TULIP, PEONY, PERIWINKLE, PINK_LILY, WHITE_LILY, POPPY, VIOLET};
}

FlowerTile::FlowerVariant* FlowerTile::FlowerVariant::valueOf(String name) {
	return enumValueOf(values(), name);
}

void FlowerTile::FlowerVariant::initClass() {
	static bool initialized = false;
	if (initialized)
		return;
	initialized = true;
	SpriteAnimation::initClass();
	SpriteLinker::SpriteType::initClass();

	OXEYE_DAISY = new FlowerTile::FlowerVariant(
		u"OXEYE_DAISY"_s, 0, u"Oxeye Daisy"_s, new SpriteAnimation(SpriteLinker::SpriteType::Tile, u"oxeye_daisy"_s));
	ROSE = new FlowerTile::FlowerVariant(u"ROSE"_s, 1, u"Rose"_s, new SpriteAnimation(SpriteLinker::SpriteType::Tile, u"rose"_s));
	SUNFLOWER = new FlowerTile::FlowerVariant(
		u"SUNFLOWER"_s, 2, u"Sunflower"_s, new SpriteAnimation(SpriteLinker::SpriteType::Tile, u"sunflower"_s));
	ALLIUM = new FlowerTile::FlowerVariant(u"ALLIUM"_s, 3, u"Allium"_s, new SpriteAnimation(SpriteLinker::SpriteType::Tile, u"allium"_s));
	BLUE_ORCHID = new FlowerTile::FlowerVariant(
		u"BLUE_ORCHID"_s, 4, u"Blue Orchid"_s, new SpriteAnimation(SpriteLinker::SpriteType::Tile, u"blue_orchid"_s));
	CORNFLOWER = new FlowerTile::FlowerVariant(
		u"CORNFLOWER"_s, 5, u"Cornflower"_s, new SpriteAnimation(SpriteLinker::SpriteType::Tile, u"cornflower"_s));
	DANDELION = new FlowerTile::FlowerVariant(
		u"DANDELION"_s, 6, u"Dandelion"_s, new SpriteAnimation(SpriteLinker::SpriteType::Tile, u"dandelion"_s));
	HYDRANGEA = new FlowerTile::FlowerVariant(
		u"HYDRANGEA"_s, 7, u"Hydrangea"_s, new SpriteAnimation(SpriteLinker::SpriteType::Tile, u"hydrangea"_s));
	IRIS = new FlowerTile::FlowerVariant(u"IRIS"_s, 8, u"Iris"_s, new SpriteAnimation(SpriteLinker::SpriteType::Tile, u"iris"_s));
	ORANGE_TULIP = new FlowerTile::FlowerVariant(
		u"ORANGE_TULIP"_s, 9, u"Orange Tulip"_s, new SpriteAnimation(SpriteLinker::SpriteType::Tile, u"orange_tulip"_s));
	PINK_TULIP = new FlowerTile::FlowerVariant(
		u"PINK_TULIP"_s, 10, u"Pink Tulip"_s, new SpriteAnimation(SpriteLinker::SpriteType::Tile, u"pink_tulip"_s));
	RED_TULIP = new FlowerTile::FlowerVariant(
		u"RED_TULIP"_s, 11, u"Red Tulip"_s, new SpriteAnimation(SpriteLinker::SpriteType::Tile, u"red_tulip"_s));
	WHITE_TULIP = new FlowerTile::FlowerVariant(
		u"WHITE_TULIP"_s, 12, u"White Tulip"_s, new SpriteAnimation(SpriteLinker::SpriteType::Tile, u"white_tulip"_s));
	PEONY = new FlowerTile::FlowerVariant(u"PEONY"_s, 13, u"Peony"_s, new SpriteAnimation(SpriteLinker::SpriteType::Tile, u"peony"_s));
	PERIWINKLE = new FlowerTile::FlowerVariant(
		u"PERIWINKLE"_s, 14, u"Periwinkle"_s, new SpriteAnimation(SpriteLinker::SpriteType::Tile, u"periwinkle"_s));
	PINK_LILY = new FlowerTile::FlowerVariant(
		u"PINK_LILY"_s, 15, u"Pink Lily"_s, new SpriteAnimation(SpriteLinker::SpriteType::Tile, u"pink_lily"_s));
	WHITE_LILY = new FlowerTile::FlowerVariant(
		u"WHITE_LILY"_s, 16, u"White Lily"_s, new SpriteAnimation(SpriteLinker::SpriteType::Tile, u"white_lily"_s));
	POPPY = new FlowerTile::FlowerVariant(u"POPPY"_s, 17, u"Poppy"_s, new SpriteAnimation(SpriteLinker::SpriteType::Tile, u"poppy"_s));
	VIOLET = new FlowerTile::FlowerVariant(u"VIOLET"_s, 18, u"Violet"_s, new SpriteAnimation(SpriteLinker::SpriteType::Tile, u"violet"_s));
}

FlowerTile::FlowerVariant::FlowerVariant(String enumName, int enumOrdinal, String name, SpriteAnimation* sprite)
	: Enum(enumName, enumOrdinal) {
	this->name_ = name;
	this->sprite = sprite;
}

String FlowerTile::FlowerVariant::getName() {
	return name_;
}

} // namespace minicraft
