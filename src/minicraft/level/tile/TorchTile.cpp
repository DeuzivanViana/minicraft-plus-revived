#include "minicraft/level/tile/TorchTile.h"

#include "minicraft/core/io/Sound.h"
#include "minicraft/entity/Direction.h"
#include "minicraft/entity/mob/Player.h"
#include "minicraft/gfx/Screen.h"
#include "minicraft/gfx/SpriteAnimation.h"
#include "minicraft/gfx/SpriteLinker.h"
#include "minicraft/item/Item.h"
#include "minicraft/item/Items.h"
#include "minicraft/item/PowerGloveItem.h"
#include "minicraft/level/Level.h"
#include "minicraft/level/tile/Tile.h"
#include "minicraft/level/tile/Tiles.h"
#include "minicraft/util/AdvancementElement.h"

namespace minicraft {

TorchTile::TorchTile() : Tile(u"Torch"_s, new SpriteAnimation(SpriteLinker::SpriteType::Tile, u"torch"_s)) {}

bool TorchTile::connectsToSand(Level* level, int x, int y) {
	return Tiles::get((int16_t)level->getData(x, y))->connectsToSand(level, x, y);
}

bool TorchTile::connectsToFluid(Level* level, int x, int y) {
	return Tiles::get((int16_t)level->getData(x, y))->connectsToFluid(level, x, y);
}

bool TorchTile::connectsToGrass(Level* level, int x, int y) {
	return Tiles::get((int16_t)level->getData(x, y))->connectsToGrass(level, x, y);
}

void TorchTile::render(Screen* screen, Level* level, int x, int y) {
	Tiles::get((int16_t)level->getData(x, y))->render(screen, level, x, y);
	sprite->render(screen, level, x, y);
}

int TorchTile::getLightRadius(Level* level, int x, int y) {
	return 5;
}

bool TorchTile::interact(Level* level, int xt, int yt, Player* player, Item* item, Direction* attackDir) {
	if (instanceOf<PowerGloveItem>(item)) {
		int data = level->getData(xt, yt);
		level->setTile(xt, yt, Tiles::get((int16_t)data));
		Sound::play(u"monsterhurt"_s);
		level->dropItem((xt << 4) + 8, (yt << 4) + 8, Items::get(u"Torch"_s));
		AdvancementElement::AdvancementTrigger::ItemUsedOnTileTrigger::INSTANCE->trigger(
			new AdvancementElement::AdvancementTrigger::ItemUsedOnTileTrigger::ItemUsedOnTileTriggerConditionHandler::
				ItemUsedOnTileTriggerConditions(item, this, data, xt, yt, level->depth));
		return true;
	} else {
		return false;
	}
}

} // namespace minicraft
