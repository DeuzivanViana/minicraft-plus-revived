#include "minicraft/level/tile/SignTile.h"

#include "minicraft/core/Game.h"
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
#include "minicraft/level/tile/entity/SignTileEntity.h"
#include "minicraft/screen/Display.h"
#include "minicraft/screen/SignDisplay.h"
#include "minicraft/util/AdvancementElement.h"

namespace minicraft {

SignTile::SignTile() : Tile(u"Sign"_s, new SpriteAnimation(SpriteLinker::SpriteType::Tile, u"sign"_s)) {}

bool SignTile::connectsToSand(Level* level, int x, int y) {
	return Tiles::get((int16_t)level->getData(x, y))->connectsToSand(level, x, y);
}

bool SignTile::connectsToFluid(Level* level, int x, int y) {
	return Tiles::get((int16_t)level->getData(x, y))->connectsToFluid(level, x, y);
}

bool SignTile::connectsToGrass(Level* level, int x, int y) {
	return Tiles::get((int16_t)level->getData(x, y))->connectsToGrass(level, x, y);
}

void SignTile::render(Screen* screen, Level* level, int x, int y) {
	Tiles::get((int16_t)level->getData(x, y))->render(screen, level, x, y);
	sprite->render(screen, level, x, y);
}

bool SignTile::interact(Level* level, int xt, int yt, Player* player, Item* item, Direction* attackDir) {
	if (item != nullptr) {
		if (instanceOf<ToolItem>(item) && cast<ToolItem>(item)->type == ToolType::Axe) {
			int data = level->getData(xt, yt);
			level->setTile(xt, yt, Tiles::get((int16_t)data));
			SignDisplay::removeSign(level->depth, xt, yt);
			Sound::play(u"monsterhurt"_s);
			level->dropItem(xt * 16 + 8, yt * 16 + 8, Items::get(u"Sign"_s));
			AdvancementElement::AdvancementTrigger::ItemUsedOnTileTrigger::INSTANCE->trigger(
				new AdvancementElement::AdvancementTrigger::ItemUsedOnTileTrigger::ItemUsedOnTileTriggerConditionHandler::
					ItemUsedOnTileTriggerConditions(item, this, data, xt, yt, level->depth));
			return true;
		}
	} else { // TODO Add a way to lock signs
		Game::setDisplay(new SignDisplay(level, xt, yt));
		return true;
	}

	return false;
}

bool SignTile::hurt(Level* level, int x, int y, Mob* source, int dmg, Direction* attackDir) {
	if (instanceOf<Player>(source)) {
		Game::setDisplay(new SignDisplay(level, x, y));
		return true;
	}

	return false;
}

void SignTile::onTileSet(Level* level, int x, int y) {
	level->add(new SignTileEntity(), x, y, true);
}

} // namespace minicraft
