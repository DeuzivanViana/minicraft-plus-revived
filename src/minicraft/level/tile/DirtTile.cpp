#include "minicraft/level/tile/DirtTile.h"

#include "minicraft/core/io/Sound.h"
#include "minicraft/entity/Direction.h"
#include "minicraft/entity/mob/Player.h"
#include "minicraft/gfx/Color.h"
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

Array<SpriteAnimation*> DirtTile::levelSprite;

void DirtTile::initClass() {
	static bool initialized = false;
	if (initialized)
		return;
	initialized = true;
	SpriteAnimation::initClass();
	SpriteLinker::SpriteType::initClass();

	levelSprite = Array<SpriteAnimation*> {new SpriteAnimation(SpriteLinker::SpriteType::Tile, u"dirt"_s),
		new SpriteAnimation(SpriteLinker::SpriteType::Tile, u"gray_dirt"_s),
		new SpriteAnimation(SpriteLinker::SpriteType::Tile, u"purple_dirt"_s)};
}

DirtTile::DirtTile(String name) : Tile(name, levelSprite[0]) {
	maySpawn_ = true;
}

int DirtTile::dCol(int depth) {
	switch (depth) {
		case 1:
			return Color::get(1, 194, 194, 194); // Sky.
		case 0:
			return Color::get(1, 129, 105, 83); // Surface.
		case -4:
			return Color::get(1, 76, 30, 100); // Dungeons.
		default:
			return Color::get(1, 102); // Caves.
	}
}

int DirtTile::dIdx(int depth) {
	switch (depth) {
		case 0:
			return 0; // Surface
		case -4:
			return 2; // Dungeons
		default:
			return 1; // Caves
	}
}

void DirtTile::render(Screen* screen, Level* level, int x, int y) {
	levelSprite[dIdx(level->depth)]->render(screen, level, x, y);
}

bool DirtTile::interact(Level* level, int xt, int yt, Player* player, Item* item, Direction* attackDir) {
	if (instanceOf<ToolItem>(item)) {
		ToolItem* tool = cast<ToolItem>(item);
		if (tool->type == ToolType::Shovel) {
			if (player->payStamina(4 - tool->level) && tool->payDurability()) {
				int data = level->getData(xt, yt);
				level->setTile(xt, yt, Tiles::get(u"Hole"_s));
				Sound::play(u"monsterhurt"_s);
				level->dropItem((xt << 4) + 8, (yt << 4) + 8, Items::get(u"Dirt"_s));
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
				AdvancementElement::AdvancementTrigger::ItemUsedOnTileTrigger::INSTANCE->trigger(
					new AdvancementElement::AdvancementTrigger::ItemUsedOnTileTrigger::ItemUsedOnTileTriggerConditionHandler::
						ItemUsedOnTileTriggerConditions(item, this, data, xt, yt, level->depth));
				return true;
			}
		}
	}
	return false;
}

} // namespace minicraft
