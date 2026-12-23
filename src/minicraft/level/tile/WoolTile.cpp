#include "minicraft/level/tile/WoolTile.h"

#include "minicraft/core/io/Sound.h"
#include "minicraft/entity/Direction.h"
#include "minicraft/entity/Entity.h"
#include "minicraft/entity/mob/Player.h"
#include "minicraft/gfx/SpriteAnimation.h"
#include "minicraft/gfx/SpriteLinker.h"
#include "minicraft/item/DyeItem.h"
#include "minicraft/item/Item.h"
#include "minicraft/item/Items.h"
#include "minicraft/item/ToolItem.h"
#include "minicraft/item/ToolType.h"
#include "minicraft/level/Level.h"
#include "minicraft/level/tile/Tile.h"
#include "minicraft/level/tile/Tiles.h"
#include "minicraft/util/AdvancementElement.h"

namespace minicraft {

HashMap<DyeItem::DyeColor*, SpriteAnimation*>* WoolTile::sprites = nullptr;

void WoolTile::initClass() {
	static bool initialized = false;
	if (initialized)
		return;
	initialized = true;
	DyeItem::DyeColor::initClass();
	SpriteAnimation::initClass();
	SpriteLinker::SpriteType::initClass();

	sprites = new HashMap<DyeItem::DyeColor*, SpriteAnimation*>();

	for (DyeItem::DyeColor* color : DyeItem::DyeColor::values()) {
		sprites->put(color, new SpriteAnimation(SpriteLinker::SpriteType::Tile, color->toString().toLowerCase() + u"_wool"_s));
	}
}

WoolTile::WoolTile(DyeItem::DyeColor* color) : Tile(color->toString().replace(u'_', u' ') + u" Wool"_s, sprites->get(color)) {}

bool WoolTile::interact(Level* level, int xt, int yt, Player* player, Item* item, Direction* attackDir) {
	if (instanceOf<ToolItem>(item)) {
		ToolItem* tool = cast<ToolItem>(item);
		if (tool->type == ToolType::Shears) {
			if (player->payStamina(3 - tool->level) && tool->payDurability()) {
				int data = level->getData(xt, yt);
				level->setTile(xt, yt, Tiles::get(u"Hole"_s));
				Sound::play(u"monsterhurt"_s);
				level->dropItem((xt << 4) + 8, (yt << 4) + 8, Items::get(name));
				AdvancementElement::AdvancementTrigger::ItemUsedOnTileTrigger::INSTANCE->trigger(
					new AdvancementElement::AdvancementTrigger::ItemUsedOnTileTrigger::ItemUsedOnTileTriggerConditionHandler::
						ItemUsedOnTileTriggerConditions(item, this, data, xt, yt, level->depth));
				return true;
			}
		}
	}
	return false;
}

bool WoolTile::mayPass(Level* level, int x, int y, Entity* e) {
	return e->canWool();
}

} // namespace minicraft
