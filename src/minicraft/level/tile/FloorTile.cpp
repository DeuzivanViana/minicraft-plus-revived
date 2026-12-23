#include "minicraft/level/tile/FloorTile.h"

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

FloorTile::FloorTile(Tile::Material* type) : FloorTile(type, (String) nullptr) {}

FloorTile::FloorTile(Tile::Material* type, String name)
	: Tile(type == Tile::Material::Wood        ? u"Wood Planks"_s
		   : type == Tile::Material::Obsidian  ? u"Obsidian"_s + (name == nullptr ? u""_s : u" "_s + name)
		   : type == Tile::Material::LavaStone ? u"Lava Stone Bricks"_s
											   : type->name() + u" "_s + (name == nullptr ? u"Bricks"_s : name),
		  nullptr) {
	this->type = type;
	maySpawn_ = true;
	switch (type->ordinal()) {
		case Tile::Material::ORD_Wood:
			sprite = new SpriteAnimation(SpriteLinker::SpriteType::Tile, u"wood_floor"_s);
			break;
		case Tile::Material::ORD_Stone:
			sprite = new SpriteAnimation(SpriteLinker::SpriteType::Tile, u"stone_floor"_s);
			break;
		case Tile::Material::ORD_Obsidian:
			sprite = new SpriteAnimation(SpriteLinker::SpriteType::Tile, u"obsidian_floor"_s);
			break;
		case Tile::Material::ORD_LavaStone:
			sprite = new SpriteAnimation(SpriteLinker::SpriteType::Tile, u"lavabrick_floor"_s);
	}
}

bool FloorTile::interact(Level* level, int xt, int yt, Player* player, Item* item, Direction* attackDir) {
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
					case Tile::Material::ORD_Wood:
						drop = Items::get(u"Plank"_s);
						break;
					default:
						drop = Items::get(type->name() + u" Brick"_s);
						break;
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

bool FloorTile::mayPass(Level* level, int x, int y, Entity* e) {
	return true;
}

} // namespace minicraft
