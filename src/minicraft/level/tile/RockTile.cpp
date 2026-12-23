#include "minicraft/level/tile/RockTile.h"

#include "minicraft/core/Game.h"
#include "minicraft/core/io/Settings.h"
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

SpriteAnimation* RockTile::sprite = nullptr;

void RockTile::initClass() {
	static bool initialized = false;
	if (initialized)
		return;
	initialized = true;
	SpriteAnimation::initClass();
	SpriteLinker::SpriteType::initClass();

	sprite = (new SpriteAnimation(SpriteLinker::SpriteType::Tile, u"rock"_s))
				 ->setConnectionChecker(lambda<SpriteAnimation::TileConnectionChecker>(
					 [=](Level* level, int x, int y, Tile* tile, bool side) -> bool { return instanceOf<RockTile>(tile); }))
				 ->setSingletonWithConnective(true);
}

RockTile::RockTile(String name) : Tile(name, sprite) {}

void RockTile::render(Screen* screen, Level* level, int x, int y) {
	Tiles::get(u"dirt"_s)->render(screen, level, x, y);
	sprite->render(screen, level, x, y);
}

bool RockTile::mayPass(Level* level, int x, int y, Entity* e) {
	return false;
}

bool RockTile::hurt(Level* level, int x, int y, Mob* source, int dmg, Direction* attackDir) {
	dropCoal = false; // Can only be reached when player hits w/o pickaxe, so remove ability to get coal
	hurt(level, x, y, dmg);
	return true;
}

bool RockTile::interact(Level* level, int xt, int yt, Player* player, Item* item, Direction* attackDir) {
	if (instanceOf<ToolItem>(item)) {
		ToolItem* tool = cast<ToolItem>(item);
		if (tool->type == ToolType::Pickaxe && player->payStamina(5 - tool->level) && tool->payDurability()) {
			int data = level->getData(xt, yt);
			// Drop coal since we use a pickaxe.
			dropCoal = true;
			hurt(level, xt, yt, tool->getDamage());
			AdvancementElement::AdvancementTrigger::ItemUsedOnTileTrigger::INSTANCE->trigger(
				new AdvancementElement::AdvancementTrigger::ItemUsedOnTileTrigger::ItemUsedOnTileTriggerConditionHandler::
					ItemUsedOnTileTriggerConditions(item, this, data, xt, yt, level->depth));
			return true;
		}
	}
	return false;
}

void RockTile::hurt(Level* level, int x, int y, int dmg) {
	damage = level->getData(x, y) + dmg;

	if (Game::isMode(u"minicraft.settings.mode.creative"_s)) {
		dmg = damage = maxHealth;
		dropCoal = true;
	}

	level->add(new SmashParticle(x << 4, y << 4));
	Sound::play(u"monsterhurt"_s);

	level->add(new TextParticle(u""_s + dmg, (x << 4) + 8, (y << 4) + 8, Color::RED));
	if (damage >= maxHealth) {
		int stone = 1;
		if (dropCoal) {
			stone += random->nextInt(3) + 1;

			int coal = 1;
			if (!Settings::get(u"diff"_s)->equals(box(u"minicraft.settings.difficulty.hard"_s))) {
				coal += 1;
			}

			level->dropItem((x << 4) + 8, (y << 4) + 8, 0, coal, Array<Item*> {Items::get(u"Coal"_s)});
		}

		level->dropItem((x << 4) + 8, (y << 4) + 8, stone, Array<Item*> {Items::get(u"Stone"_s)});
		level->setTile(x, y, Tiles::get(u"Dirt"_s));
	} else {
		level->setData(x, y, damage);
	}
}

bool RockTile::tick(Level* level, int xt, int yt) {
	damage = level->getData(xt, yt);
	if (damage > 0) {
		level->setData(xt, yt, damage - 1);
		return true;
	}
	return false;
}

} // namespace minicraft
