#include "minicraft/level/tile/LavaBrickTile.h"

#include "minicraft/core/io/Sound.h"
#include "minicraft/entity/Direction.h"
#include "minicraft/entity/Entity.h"
#include "minicraft/entity/mob/Mob.h"
#include "minicraft/entity/mob/Player.h"
#include "minicraft/gfx/SpriteAnimation.h"
#include "minicraft/gfx/SpriteLinker.h"
#include "minicraft/item/Item.h"
#include "minicraft/item/ToolItem.h"
#include "minicraft/item/ToolType.h"
#include "minicraft/level/Level.h"
#include "minicraft/level/tile/Tile.h"
#include "minicraft/level/tile/Tiles.h"
#include "minicraft/util/AdvancementElement.h"

namespace minicraft {

LavaBrickTile::LavaBrickTile(String name) : Tile(name, new SpriteAnimation(SpriteLinker::SpriteType::Tile, u"missing_tile"_s)) {}

bool LavaBrickTile::interact(Level* level, int xt, int yt, Player* player, Item* item, Direction* attackDir) {
	if (instanceOf<ToolItem>(item)) {
		ToolItem* tool = cast<ToolItem>(item);
		if (tool->type == ToolType::Pickaxe) {
			if (player->payStamina(4 - tool->level) && tool->payDurability()) {
				int data = level->getData(xt, yt);
				level->setTile(xt, yt, Tiles::get(u"Lava"_s));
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

void LavaBrickTile::bumpedInto(Level* level, int x, int y, Entity* entity) {
	if (instanceOf<Mob>(entity)) {
		cast<Mob>(entity)->hurt(this, x, y, 3);
	}
}

bool LavaBrickTile::mayPass(Level* level, int x, int y, Entity* e) {
	return e->canWool();
}

} // namespace minicraft
