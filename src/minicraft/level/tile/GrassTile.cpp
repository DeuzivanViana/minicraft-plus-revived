#include "minicraft/level/tile/GrassTile.h"

#include "minicraft/core/io/Sound.h"
#include "minicraft/entity/Direction.h"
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

SpriteAnimation* GrassTile::sprite = nullptr;

void GrassTile::initClass() {
	static bool initialized = false;
	if (initialized)
		return;
	initialized = true;
	SpriteAnimation::initClass();
	SpriteLinker::SpriteType::initClass();

	sprite = (new SpriteAnimation(SpriteLinker::SpriteType::Tile, u"grass"_s))
				 ->setConnectionChecker(lambda<SpriteAnimation::TileConnectionChecker>(
					 [=](Level* level, int x, int y, Tile* tile, bool side) -> bool { return tile->connectsToGrass(level, x, y); }))
				 ->setSingletonWithConnective(true);
}

GrassTile::GrassTile(String name) : Tile(name, sprite) {
	maySpawn_ = true;
}

bool GrassTile::connectsToGrass(Level* level, int x, int y) {
	return true;
}

bool GrassTile::tick(Level* level, int xt, int yt) {
	// TODO revise this method.
	if (random->nextInt(40) != 0) {
		return false;
	}

	int xn = xt;
	int yn = yt;

	if (random->nextBoolean()) {
		xn += random->nextInt(2) * 2 - 1;
	} else {
		yn += random->nextInt(2) * 2 - 1;
	}

	if (level->getTile(xn, yn) == Tiles::get(u"Dirt"_s)) {
		level->setTile(xn, yn, this);
	}
	return false;
}

void GrassTile::render(Screen* screen, Level* level, int x, int y) {
	Tiles::get(u"dirt"_s)->render(screen, level, x, y);
	sprite->render(screen, level, x, y);
}

bool GrassTile::interact(Level* level, int xt, int yt, Player* player, Item* item, Direction* attackDir) {
	if (instanceOf<ToolItem>(item)) {
		ToolItem* tool = cast<ToolItem>(item);
		if (tool->type == ToolType::Shovel) {
			if (player->payStamina(4 - tool->level) && tool->payDurability()) {
				int data = level->getData(xt, yt);
				level->setTile(xt, yt, Tiles::get(u"Dirt"_s));
				Sound::play(u"monsterhurt"_s);
				if (random->nextInt(5) == 0) { // 20% chance to drop Grass seeds
					level->dropItem((xt << 4) + 8, (yt << 4) + 8, 1, Array<Item*> {Items::get(u"Grass Seeds"_s)});
				}
				AdvancementElement::AdvancementTrigger::ItemUsedOnTileTrigger::INSTANCE->trigger(
					new AdvancementElement::AdvancementTrigger::ItemUsedOnTileTrigger::ItemUsedOnTileTriggerConditionHandler::
						ItemUsedOnTileTriggerConditions(item, this, data, xt, yt, level->depth));
				return true;
			}
		}
		if (tool->type == ToolType::Hoe) {
			if (player->payStamina(4 - tool->level) && tool->payDurability()) {
				int data = level->getData(xt, yt);
				level->setTile(xt, yt, Tiles::get(u"Farmland"_s));
				Sound::play(u"monsterhurt"_s);
				if (random->nextInt(5) != 0) { // 80% chance to drop Wheat seeds
					level->dropItem((xt << 4) + 8, (yt << 4) + 8, Items::get(u"Wheat Seeds"_s));
				}
				AdvancementElement::AdvancementTrigger::ItemUsedOnTileTrigger::INSTANCE->trigger(
					new AdvancementElement::AdvancementTrigger::ItemUsedOnTileTrigger::ItemUsedOnTileTriggerConditionHandler::
						ItemUsedOnTileTriggerConditions(item, this, data, xt, yt, level->depth));
				return true;
			}
		}
		if (tool->type == ToolType::Pickaxe) {
			if (player->payStamina(4 - tool->level) && tool->payDurability()) {
				level->setTile(xt, yt, Tiles::get(u"Path"_s));
				Sound::play(u"monsterhurt"_s);
			}
		}
	}
	return false;
}

} // namespace minicraft
