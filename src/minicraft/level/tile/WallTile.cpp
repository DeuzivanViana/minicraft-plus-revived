#include "minicraft/level/tile/WallTile.h"

#include "minicraft/core/Game.h"
#include "minicraft/core/io/Localization.h"
#include "minicraft/core/io/Sound.h"
#include "minicraft/entity/Direction.h"
#include "minicraft/entity/Entity.h"
#include "minicraft/entity/mob/AirWizard.h"
#include "minicraft/entity/mob/Mob.h"
#include "minicraft/entity/mob/Player.h"
#include "minicraft/entity/particle/SmashParticle.h"
#include "minicraft/entity/particle/TextParticle.h"
#include "minicraft/gfx/Color.h"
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

SpriteAnimation* WallTile::wood = nullptr;
SpriteAnimation* WallTile::stone = nullptr;
SpriteAnimation* WallTile::obsidian = nullptr;

void WallTile::initClass() {
	static bool initialized = false;
	if (initialized)
		return;
	initialized = true;
	SpriteAnimation::initClass();
	SpriteLinker::SpriteType::initClass();

	wood = (new SpriteAnimation(SpriteLinker::SpriteType::Tile, u"wood_wall"_s))
			   ->setConnectionChecker(lambda<SpriteAnimation::TileConnectionChecker>(
				   [=](Level* level, int x, int y, Tile* tile, bool side) -> bool { return instanceOf<WallTile>(tile); }));
	stone = (new SpriteAnimation(SpriteLinker::SpriteType::Tile, u"stone_wall"_s))
				->setConnectionChecker(lambda<SpriteAnimation::TileConnectionChecker>(
					[=](Level* level, int x, int y, Tile* tile, bool side) -> bool { return instanceOf<WallTile>(tile); }));
	obsidian = (new SpriteAnimation(SpriteLinker::SpriteType::Tile, u"obsidian_wall"_s))
				   ->setConnectionChecker(lambda<SpriteAnimation::TileConnectionChecker>(
					   [=](Level* level, int x, int y, Tile* tile, bool side) -> bool { return instanceOf<WallTile>(tile); }));
}

WallTile::WallTile(Tile::Material* type) : WallTile(type, (String) nullptr) {}

WallTile::WallTile(Tile::Material* type, String name) : Tile(type->name() + u" "_s + (name == nullptr ? u"Wall"_s : name), nullptr) {
	this->type = type;
	switch (type->ordinal()) {
		case Tile::Material::ORD_Wood:
			sprite = wood;
			break;
		case Tile::Material::ORD_Stone:
			sprite = stone;
			break;
		case Tile::Material::ORD_Obsidian:
			sprite = obsidian;
			break;
	}
}

bool WallTile::mayPass(Level* level, int x, int y, Entity* e) {
	return false;
}

bool WallTile::hurt(Level* level, int x, int y, Mob* source, int dmg, Direction* attackDir) {
	if (Game::isMode(u"minicraft.settings.mode.creative"_s) || level->depth != -3 || type != Tile::Material::Obsidian
		|| AirWizard::beaten) {
		hurt(level, x, y, 0);
		return true;
	} else {
		Game::notifications->add(Localization::getLocalized(obrickMsg, Array<Object*>()));
		return false;
	}
}

bool WallTile::interact(Level* level, int xt, int yt, Player* player, Item* item, Direction* attackDir) {
	if (Game::isMode(u"minicraft.settings.mode.creative"_s)) {
		return false;
	} // Go directly to hurt method
	if (instanceOf<ToolItem>(item)) {
		ToolItem* tool = cast<ToolItem>(item);
		if (tool->type == type->getRequiredTool()) {
			if (level->depth != -3 || type != Tile::Material::Obsidian || AirWizard::beaten) {
				if (player->payStamina(4 - tool->level) && tool->payDurability()) {
					int data = level->getData(xt, yt);
					hurt(level, xt, yt, tool->getDamage());
					AdvancementElement::AdvancementTrigger::ItemUsedOnTileTrigger::INSTANCE->trigger(
						new AdvancementElement::AdvancementTrigger::ItemUsedOnTileTrigger::ItemUsedOnTileTriggerConditionHandler::
							ItemUsedOnTileTriggerConditions(item, this, data, xt, yt, level->depth));
					return true;
				}
			} else {
				Game::notifications->add(obrickMsg);
			}
		}
	}
	return false;
}

void WallTile::hurt(Level* level, int x, int y, int dmg) {
	int damage = level->getData(x, y) + dmg;
	int sbwHealth = 100;
	if (Game::isMode(u"minicraft.settings.mode.creative"_s)) {
		dmg = damage = sbwHealth;
	}

	level->add(new SmashParticle(x << 4, y << 4));
	Sound::play(u"monsterhurt"_s);

	level->add(new TextParticle(u""_s + dmg, (x << 4) + 8, (y << 4) + 8, Color::RED));
	if (damage >= sbwHealth) {
		String itemName = u""_s;
		String tilename = u""_s;
		switch (type->ordinal()) {
			// Get what tile to set and what item to drop
			case Tile::Material::ORD_Wood: {
				itemName = u"Plank"_s;
				tilename = u"Wood Planks"_s;
				break;
			}
			case Tile::Material::ORD_Stone: {
				itemName = u"Stone Brick"_s;
				tilename = u"Stone Bricks"_s;
				break;
			}
			case Tile::Material::ORD_Obsidian: {
				itemName = u"Obsidian Brick"_s;
				tilename = u"Obsidian"_s;
				break;
			}
		}

		level->dropItem((x << 4) + 8, (y << 4) + 8, 1, 3 - type->ordinal(), Array<Item*> {Items::get(itemName)});
		level->setTile(x, y, Tiles::get(tilename));
	} else {
		level->setData(x, y, damage);
	}
}

bool WallTile::tick(Level* level, int xt, int yt) {
	int damage = level->getData(xt, yt);
	if (damage > 0) {
		level->setData(xt, yt, damage - 1);
		return true;
	}
	return false;
}

String WallTile::getName(int data) {
	return Tile::Material::values_[data]->name() + u" Wall"_s;
}

} // namespace minicraft
