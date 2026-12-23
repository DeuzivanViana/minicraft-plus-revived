#include "minicraft/level/tile/SandTile.h"

#include "minicraft/core/io/Sound.h"
#include "minicraft/entity/Direction.h"
#include "minicraft/entity/Entity.h"
#include "minicraft/entity/mob/Mob.h"
#include "minicraft/entity/mob/Player.h"
#include "minicraft/entity/particle/SandParticle.h"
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

SpriteAnimation* SandTile::sprite = nullptr;

void SandTile::initClass() {
	static bool initialized = false;
	if (initialized)
		return;
	initialized = true;
	SpriteAnimation::initClass();
	SpriteLinker::SpriteType::initClass();

	sprite = (new SpriteAnimation(SpriteLinker::SpriteType::Tile, u"sand"_s))
				 ->setConnectionChecker(lambda<SpriteAnimation::TileConnectionChecker>(
					 [=](Level* level, int x, int y, Tile* tile, bool side) -> bool { return tile->connectsToSand(level, x, y); }))
				 ->setSingletonWithConnective(true);
}

SandTile::SandTile(String name) : Tile(name, sprite) {
	maySpawn_ = true;
}

bool SandTile::connectsToSand(Level* level, int x, int y) {
	return true;
}

void SandTile::render(Screen* screen, Level* level, int x, int y) {
	Tiles::get(u"dirt"_s)->render(screen, level, x, y);
	sprite->render(screen, level, x, y);
}

bool SandTile::tick(Level* level, int x, int y) {
	return false;
}

void SandTile::steppedOn(Level* level, int x, int y, Entity* entity) {
	if (instanceOf<Mob>(entity)) {
		if (cast<Mob>(entity)->walkDist % 8 == 0) { // Mob animation changes by every 2^3 in walkDist.
			int spawnX = entity->x - 4;             // Shifting is done to ensure that the center of particle is located
			int spawnY = entity->y - 4;             // at the center of the mob.
			switch (cast<Mob>(entity)->dir->ordinal()) {
				// Shifting along the orthogonal axis of direction.
				case Direction::ORD_NONE:
					// UNKNOWN
					return;
				case Direction::ORD_UP:
				case Direction::ORD_DOWN:
					// y-axis
					spawnX += (random->nextInt(2) + 2) * (((cast<Mob>(entity)->walkDist) >> 3) % 2 == 0 ? 1 : -1);
					break;
				case Direction::ORD_LEFT:
				case Direction::ORD_RIGHT:
					// x-axis
					spawnY += (random->nextInt(2) + 2) * (((cast<Mob>(entity)->walkDist) >> 3) % 2 == 0 ? 1 : -1);
					break;
			}

			level->add(new SandParticle(spawnX, spawnY));
		}
	}
}

bool SandTile::interact(Level* level, int xt, int yt, Player* player, Item* item, Direction* attackDir) {
	if (instanceOf<ToolItem>(item)) {
		ToolItem* tool = cast<ToolItem>(item);
		if (tool->type == ToolType::Shovel) {
			if (player->payStamina(4 - tool->level) && tool->payDurability()) {
				int data = level->getData(xt, yt);
				level->setTile(xt, yt, Tiles::get(u"Hole"_s));
				Sound::play(u"monsterhurt"_s);
				level->dropItem((xt << 4) + 8, (yt << 4) + 8, Items::get(u"Sand"_s));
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
