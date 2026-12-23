#include "minicraft/level/tile/DoorTile.h"

#include "minicraft/core/io/Sound.h"
#include "minicraft/entity/Direction.h"
#include "minicraft/entity/Entity.h"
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

DoorTile::DoorTile(Tile::Material* type) : DoorTile(type, (String) nullptr) {}

DoorTile::DoorTile(Tile::Material* type, String name) : Tile(type->name() + u" "_s + (name == nullptr ? u"Door"_s : name), nullptr) {
	this->type = type;
	switch (type->ordinal()) {
		case Tile::Material::ORD_Wood:
			closedSprite = new SpriteAnimation(SpriteLinker::SpriteType::Tile, u"wood_door"_s);
			openSprite = new SpriteAnimation(SpriteLinker::SpriteType::Tile, u"wood_door_opened"_s);
			break;
		case Tile::Material::ORD_Stone:
			closedSprite = new SpriteAnimation(SpriteLinker::SpriteType::Tile, u"stone_door"_s);
			openSprite = new SpriteAnimation(SpriteLinker::SpriteType::Tile, u"stone_door_opened"_s);
			break;
		case Tile::Material::ORD_Obsidian:
			closedSprite = new SpriteAnimation(SpriteLinker::SpriteType::Tile, u"obsidian_door"_s);
			openSprite = new SpriteAnimation(SpriteLinker::SpriteType::Tile, u"obsidian_door_opened"_s);
			break;
	}
	sprite = closedSprite;
}

void DoorTile::render(Screen* screen, Level* level, int x, int y) {
	bool closed = level->getData(x, y) == 0;
	SpriteAnimation* curSprite = closed ? closedSprite : openSprite;
	curSprite->render(screen, level, x, y);
}

bool DoorTile::interact(Level* level, int xt, int yt, Player* player, Item* item, Direction* attackDir) {
	if (instanceOf<ToolItem>(item)) {
		ToolItem* tool = cast<ToolItem>(item);
		if (tool->type == type->getRequiredTool()) {
			if (player->payStamina(4 - tool->level) && tool->payDurability()) {
				int data = level->getData(xt, yt);
				level->setTile(xt, yt, Tiles::get((int16_t)(id + 3))); // Will get the corresponding floor tile.
				Sound::play(u"monsterhurt"_s);
				level->dropItem((xt << 4) + 8, (yt << 4) + 8, Items::get(type->name() + u" Door"_s));
				AdvancementElement::AdvancementTrigger::ItemUsedOnTileTrigger::INSTANCE->trigger(
					new AdvancementElement::AdvancementTrigger::ItemUsedOnTileTrigger::ItemUsedOnTileTriggerConditionHandler::
						ItemUsedOnTileTriggerConditions(item, this, data, xt, yt, level->depth));
				return true;
			}
		}
	}
	return false;
}

bool DoorTile::hurt(Level* level, int x, int y, Mob* source, int dmg, Direction* attackDir) {
	if (instanceOf<Player>(source)) {
		bool closed = level->getData(x, y) == 0;
		level->setData(x, y, closed ? 1 : 0);
	}
	return false;
}

bool DoorTile::mayPass(Level* level, int x, int y, Entity* e) {
	bool closed = level->getData(x, y) == 0;
	return !closed;
}

} // namespace minicraft
