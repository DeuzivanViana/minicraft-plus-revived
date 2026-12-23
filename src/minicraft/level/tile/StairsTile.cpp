#include "minicraft/level/tile/StairsTile.h"

#include "minicraft/core/Game.h"
#include "minicraft/core/io/Sound.h"
#include "minicraft/entity/Direction.h"
#include "minicraft/entity/Entity.h"
#include "minicraft/entity/furniture/Furniture.h"
#include "minicraft/entity/mob/Player.h"
#include "minicraft/gfx/Screen.h"
#include "minicraft/gfx/SpriteAnimation.h"
#include "minicraft/gfx/SpriteLinker.h"
#include "minicraft/item/Item.h"
#include "minicraft/item/PowerGloveItem.h"
#include "minicraft/level/Level.h"
#include "minicraft/level/tile/Tile.h"
#include "minicraft/level/tile/Tiles.h"
#include "minicraft/util/AdvancementElement.h"

namespace minicraft {

SpriteAnimation* StairsTile::down = nullptr;
SpriteAnimation* StairsTile::up = nullptr;

void StairsTile::initClass() {
	static bool initialized = false;
	if (initialized)
		return;
	initialized = true;
	SpriteAnimation::initClass();
	SpriteLinker::SpriteType::initClass();

	down = new SpriteAnimation(SpriteLinker::SpriteType::Tile, u"stairs_down"_s);
	up = new SpriteAnimation(SpriteLinker::SpriteType::Tile, u"stairs_up"_s);
}

StairsTile::StairsTile(String name, bool leadsUp) : Tile(name, leadsUp ? up : down) {
	maySpawn_ = false;
}

void StairsTile::render(Screen* screen, Level* level, int x, int y) {
	if (level->depth == 1) {
		Tiles::get(u"cloud"_s)->render(screen, level, x, y);
	} else {
		Tiles::get(u"dirt"_s)->render(screen, level, x, y);
	}
	sprite->render(screen, level, x, y);
}

bool StairsTile::mayPass(Level* level, int x, int y, Entity* e) {
	return !(instanceOf<Furniture>(e));
}

bool StairsTile::interact(Level* level, int xt, int yt, Player* player, Item* item, Direction* attackDir) {
	Tile::interact(level, xt, yt, player, item, attackDir);

	// Makes it so you can remove the stairs if you are in creative and debug mode.
	if (instanceOf<PowerGloveItem>(item) && Game::isMode(u"minicraft.settings.mode.creative"_s)) {
		int data = level->getData(xt, yt);
		level->setTile(xt, yt, Tiles::get(u"Grass"_s));
		Sound::play(u"monsterhurt"_s);
		AdvancementElement::AdvancementTrigger::ItemUsedOnTileTrigger::INSTANCE->trigger(
			new AdvancementElement::AdvancementTrigger::ItemUsedOnTileTrigger::ItemUsedOnTileTriggerConditionHandler::
				ItemUsedOnTileTriggerConditions(item, this, data, xt, yt, level->depth));
		return true;
	} else {
		return false;
	}
}

} // namespace minicraft
