#include "minicraft/level/tile/CloudTile.h"

#include "minicraft/core/io/Sound.h"
#include "minicraft/entity/Direction.h"
#include "minicraft/entity/Entity.h"
#include "minicraft/entity/mob/Player.h"
#include "minicraft/gfx/SpriteAnimation.h"
#include "minicraft/gfx/SpriteLinker.h"
#include "minicraft/item/Item.h"
#include "minicraft/item/Items.h"
#include "minicraft/item/ToolItem.h"
#include "minicraft/item/ToolType.h"
#include "minicraft/level/Level.h"
#include "minicraft/level/tile/InfiniteFallTile.h"
#include "minicraft/level/tile/Tile.h"
#include "minicraft/level/tile/Tiles.h"
#include "minicraft/util/AdvancementElement.h"

namespace minicraft {

SpriteAnimation* CloudTile::sprite = nullptr;

void CloudTile::initClass() {
	static bool initialized = false;
	if (initialized)
		return;
	initialized = true;
	SpriteAnimation::initClass();
	SpriteLinker::SpriteType::initClass();

	sprite = (new SpriteAnimation(SpriteLinker::SpriteType::Tile, u"cloud"_s))
				 ->setConnectionChecker(lambda<SpriteAnimation::TileConnectionChecker>(
					 [=](Level* level, int x, int y, Tile* tile, bool side) -> bool { return !(instanceOf<InfiniteFallTile>(tile)); }))
				 ->setSingletonWithConnective(true);
}

CloudTile::CloudTile(String name) : Tile(name, sprite) {}

bool CloudTile::mayPass(Level* level, int x, int y, Entity* e) {
	return true;
}

bool CloudTile::interact(Level* level, int xt, int yt, Player* player, Item* item, Direction* attackDir) {
	// We don't want the tile to break when attacked with just anything, even in creative mode
	if (instanceOf<ToolItem>(item)) {
		ToolItem* tool = cast<ToolItem>(item);
		if (tool->type == ToolType::Shovel && player->payStamina(5)) {
			int data = level->getData(xt, yt);
			level->setTile(xt, yt, Tiles::get(u"Infinite Fall"_s)); // Would allow you to shovel cloud, I think.
			Sound::play(u"monsterhurt"_s);
			level->dropItem((xt << 4) + 8, (yt << 4) + 8, 1, 3, Array<Item*> {Items::get(u"Cloud"_s)});
			AdvancementElement::AdvancementTrigger::ItemUsedOnTileTrigger::INSTANCE->trigger(
				new AdvancementElement::AdvancementTrigger::ItemUsedOnTileTrigger::ItemUsedOnTileTriggerConditionHandler::
					ItemUsedOnTileTriggerConditions(item, this, data, xt, yt, level->depth));
			return true;
		}
	}
	return false;
}

} // namespace minicraft
