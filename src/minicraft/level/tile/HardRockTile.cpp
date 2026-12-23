#include "minicraft/level/tile/HardRockTile.h"

#include "minicraft/core/Game.h"
#include "minicraft/core/io/Sound.h"
#include "minicraft/entity/Direction.h"
#include "minicraft/entity/Entity.h"
#include "minicraft/entity/mob/Mob.h"
#include "minicraft/entity/mob/Player.h"
#include "minicraft/entity/particle/SmashParticle.h"
#include "minicraft/entity/particle/TextParticle.h"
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

SpriteAnimation* HardRockTile::topLvlSprite = nullptr;
SpriteAnimation* HardRockTile::undergroundLvlSprite = nullptr;

void HardRockTile::initClass() {
	static bool initialized = false;
	if (initialized)
		return;
	initialized = true;
	SpriteAnimation::initClass();
	SpriteLinker::SpriteType::initClass();

	topLvlSprite = (new SpriteAnimation(SpriteLinker::SpriteType::Tile, u"hardrock"_s))
					   ->setConnectionChecker(lambda<SpriteAnimation::TileConnectionChecker>(
						   [=](Level* level, int x, int y, Tile* tile, bool side) -> bool { return instanceOf<HardRockTile>(tile); }))
					   ->setSingletonWithConnective(true);
	undergroundLvlSprite =
		(new SpriteAnimation(SpriteLinker::SpriteType::Tile, u"lava_hardrock"_s))
			->setConnectionChecker(lambda<SpriteAnimation::TileConnectionChecker>(
				[=](Level* level, int x, int y, Tile* tile, bool side) -> bool { return instanceOf<HardRockTile>(tile); }))
			->setSingletonWithConnective(true);
}

HardRockTile::HardRockTile(String name) : Tile(name, topLvlSprite) {}

bool HardRockTile::mayPass(Level* level, int x, int y, Entity* e) {
	return false;
}

bool HardRockTile::hurt(Level* level, int x, int y, Mob* source, int dmg, Direction* attackDir) {
	hurt(level, x, y, 0);
	return true;
}

bool HardRockTile::interact(Level* level, int xt, int yt, Player* player, Item* item, Direction* attackDir) {
	if (Game::isMode(u"minicraft.settings.mode.creative"_s)) {
		return false; // Go directly to hurt method
	}
	if (instanceOf<ToolItem>(item)) {
		ToolItem* tool = cast<ToolItem>(item);

		// If we are hitting with a gem pickaxe.
		if (tool->type == ToolType::Pickaxe && tool->level == 4) {
			if (player->payStamina(2) && tool->payDurability()) {
				int data = level->getData(xt, yt);
				hurt(level, xt, yt, tool->getDamage());
				AdvancementElement::AdvancementTrigger::ItemUsedOnTileTrigger::INSTANCE->trigger(
					new AdvancementElement::AdvancementTrigger::ItemUsedOnTileTrigger::ItemUsedOnTileTriggerConditionHandler::
						ItemUsedOnTileTriggerConditions(item, this, data, xt, yt, level->depth));
				return true;
			}
		} else {
			Game::notifications->add(u"minicraft.notification.gem_pickaxe_required"_s);
		}
	}
	return false;
}

void HardRockTile::hurt(Level* level, int x, int y, int dmg) {
	int damage = level->getData(x, y) + dmg;
	int hrHealth = 200;
	if (Game::isMode(u"minicraft.settings.mode.creative"_s)) {
		dmg = damage = hrHealth;
	}
	level->add(new SmashParticle(x << 4, y << 4));
	Sound::play(u"monsterhurt"_s);

	level->add(new TextParticle(u""_s + dmg, (x << 4) + 8, (y << 4) + 8, Color::RED));
	if (damage >= hrHealth) {
		if (level->depth == 0) {
			level->setTile(x, y, Tiles::get(u"dirt"_s));
		} else {
			level->setTile(x, y, Tiles::get(u"Ashed Dirt"_s));
		}
		level->dropItem((x << 4) + 8, (y << 4) + 8, 1, 3, Array<Item*> {Items::get(u"Stone"_s)});
		level->dropItem((x << 4) + 8, (y << 4) + 8, 0, 1, Array<Item*> {Items::get(u"Coal"_s)});
	} else {
		level->setData(x, y, damage);
	}
}

void HardRockTile::render(Screen* screen, Level* level, int x, int y) {
	if (level->depth <= -3) {
		sprite = undergroundLvlSprite;
		Tiles::get(u"Ashed Dirt"_s)->render(screen, level, x, y);
	} else {
		Tiles::get(u"dirt"_s)->render(screen, level, x, y);
	}
	Tile::render(screen, level, x, y);
}

bool HardRockTile::tick(Level* level, int xt, int yt) {
	int damage = level->getData(xt, yt);
	if (damage > 0) {
		level->setData(xt, yt, damage - 1);
		return true;
	}
	return false;
}

} // namespace minicraft
