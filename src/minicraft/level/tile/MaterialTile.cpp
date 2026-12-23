#include "minicraft/level/tile/MaterialTile.h"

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
#include "minicraft/level/tile/Tile.h"
#include "minicraft/level/tile/Tiles.h"
#include "minicraft/util/AdvancementElement.h"

namespace minicraft {

MaterialTile::MaterialTile(Tile::Material* type)
	: Tile(type == Tile::Material::Stone       ? u"Stone"_s
		   : type == Tile::Material::Obsidian  ? u"Raw Obsidian"_s
		   : type == Tile::Material::LavaStone ? u"Lava Stone"_s
											   : type->name(),
		  (SpriteAnimation*)nullptr) {
	this->type = type;
	maySpawn_ = true;
	switch (type->ordinal()) {
		case Tile::Material::ORD_Stone:
			sprite = new SpriteAnimation(SpriteLinker::SpriteType::Tile, u"stone"_s);
			break;
		case Tile::Material::ORD_Obsidian:
			sprite = new SpriteAnimation(SpriteLinker::SpriteType::Tile, u"obsidian"_s);
			break;
		case Tile::Material::ORD_LavaStone:
			sprite = new SpriteAnimation(SpriteLinker::SpriteType::Tile, u"lava_stone"_s);
			break;
		default:
	}
}

bool MaterialTile::interact(Level* level, int xt, int yt, Player* player, Item* item, Direction* attackDir) {
	if (instanceOf<ToolItem>(item)) {
		ToolItem* tool = cast<ToolItem>(item);
		if (tool->type == type->getRequiredTool()) {
			if (player->payStamina(4 - tool->level) && tool->payDurability()) {
				int data = level->getData(xt, yt);
				if (level->depth == 1) {
					level->setTile(xt, yt, Tiles::get(u"Cloud"_s));
				} else {
					level->setTile(xt, yt, Tiles::get(u"Hole"_s));
				}
				Item* drop = nullptr;
				switch (type->ordinal()) {
					case Tile::Material::ORD_Stone:
						drop = Items::get(u"Stone"_s);
						break;
					case Tile::Material::ORD_Obsidian:
						drop = Items::get(u"Raw Obsidian"_s);
						break;
					case Tile::Material::ORD_LavaStone:
						drop = Items::get(u"Lava Stone"_s);
						break;
					default:
						throw new IllegalStateException(u"Unexpected value: "_s + type);
				}
				Sound::play(u"monsterhurt"_s);
				level->dropItem((xt << 4) + 8, (yt << 4) + 8, drop);
				AdvancementElement::AdvancementTrigger::ItemUsedOnTileTrigger::INSTANCE->trigger(
					new AdvancementElement::AdvancementTrigger::ItemUsedOnTileTrigger::ItemUsedOnTileTriggerConditionHandler::
						ItemUsedOnTileTriggerConditions(item, this, data, xt, yt, level->depth));
				return true;
			}
		}
	}
	return false;
}

bool MaterialTile::mayPass(Level* level, int x, int y, Entity* e) {
	return true;
}

} // namespace minicraft
