#include "minicraft/level/tile/farming/FarmTile.h"

#include "minicraft/core/io/Sound.h"
#include "minicraft/entity/Direction.h"
#include "minicraft/entity/mob/Player.h"
#include "minicraft/gfx/Screen.h"
#include "minicraft/gfx/SpriteAnimation.h"
#include "minicraft/gfx/SpriteLinker.h"
#include "minicraft/item/Item.h"
#include "minicraft/item/ToolItem.h"
#include "minicraft/item/ToolType.h"
#include "minicraft/level/Level.h"
#include "minicraft/level/tile/Tile.h"
#include "minicraft/level/tile/Tiles.h"
#include "minicraft/level/tile/WaterTile.h"
#include "minicraft/util/AdvancementElement.h"

namespace minicraft {

SpriteAnimation* FarmTile::sprite = nullptr;
SpriteAnimation* FarmTile::spriteMoist = nullptr;

void FarmTile::initClass() {
	static bool initialized = false;
	if (initialized)
		return;
	initialized = true;
	SpriteAnimation::initClass();
	SpriteLinker::SpriteType::initClass();

	sprite = new SpriteAnimation(SpriteLinker::SpriteType::Tile, u"farmland"_s);
	spriteMoist = new SpriteAnimation(SpriteLinker::SpriteType::Tile, u"farmland_moist"_s);
}

FarmTile::FarmTile(String name) : Tile(name, sprite) {}

FarmTile::FarmTile(String name, SpriteAnimation* sprite) : Tile(name, sprite) {}

bool FarmTile::interact(Level* level, int xt, int yt, Player* player, Item* item, Direction* attackDir) {
	if (instanceOf<ToolItem>(item)) {
		ToolItem* tool = cast<ToolItem>(item);
		if (tool->type == ToolType::Shovel) {
			if (player->payStamina(4 - tool->level) && tool->payDurability()) {
				int data = level->getData(xt, yt);
				level->setTile(xt, yt, Tiles::get(u"Dirt"_s));
				Sound::play(u"monsterhurt"_s);
				AdvancementElement::AdvancementTrigger::ItemUsedOnTileTrigger::INSTANCE->trigger(
					new AdvancementElement::AdvancementTrigger::ItemUsedOnTileTrigger::ItemUsedOnTileTriggerConditionHandler::
						ItemUsedOnTileTriggerConditions(item, this, data, xt, yt, level->depth));
				return true;
			}
		}
	}
	return false;
}

bool FarmTile::tick(Level* level, int xt, int yt) {
	int moisture = level->getData(xt, yt) & 7;
	if (Arrays::stream<Tile*>(level->getAreaTiles(xt, yt, 4))->anyMatch(lambda<Predicate<Tile*>>([=, this](Tile* t) -> bool {
			return instanceOf<WaterTile>(t);
		}))) {                                          // Contains water.
		if (moisture < 7 && random->nextInt(10) == 0) { // hydrating
			level->setData(xt, yt, moisture + 1);
			return true;
		}
	} else if (moisture > 0 && random->nextInt(10) == 0) { // drying
		level->setData(xt, yt, moisture - 1);
		return true;
	} else if (moisture == 0 && random->nextInt(10) == 0) {
		level->setTile(xt, yt, Tiles::get(u"dirt"_s));
		return true;
	}

	return false;
}

void FarmTile::render(Screen* screen, Level* level, int x, int y) {
	if ((level->getData(x, y) & 7) > 0) {
		spriteMoist->render(screen, level, x, y);
	} else {
		sprite->render(screen, level, x, y);
	}
}

} // namespace minicraft
