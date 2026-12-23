#include "minicraft/level/tile/BossDoorTile.h"

#include "minicraft/core/Game.h"
#include "minicraft/core/io/Localization.h"
#include "minicraft/core/io/Sound.h"
#include "minicraft/entity/Direction.h"
#include "minicraft/entity/mob/Mob.h"
#include "minicraft/entity/mob/ObsidianKnight.h"
#include "minicraft/entity/mob/Player.h"
#include "minicraft/item/Item.h"
#include "minicraft/item/ToolItem.h"
#include "minicraft/item/ToolType.h"
#include "minicraft/level/Level.h"
#include "minicraft/level/tile/Tile.h"

namespace minicraft {

BossDoorTile::BossDoorTile() : DoorTile(Tile::Material::Obsidian, u"Boss Door"_s) {}

bool BossDoorTile::interact(Level* level, int xt, int yt, Player* player, Item* item, Direction* attackDir) {
	if ((!ObsidianKnight::beaten || ObsidianKnight::active) && !Game::isMode(u"minicraft.settings.mode.creative"_s)) {
		if (instanceOf<ToolItem>(item)) {
			ToolItem* tool = cast<ToolItem>(item);
			if (tool->type == type->getRequiredTool()) {
				if (player->payStamina(1)) {
					Game::notifications->add(Localization::getLocalized(doorMsg, Array<Object*>()));
					Sound::play(u"monsterhurt"_s);
					return true;
				}
			}
		}

		return false;
	}

	return DoorTile::interact(level, xt, yt, player, item, attackDir);
}

bool BossDoorTile::hurt(Level* level, int x, int y, Mob* source, int dmg, Direction* attackDir) {
	if (instanceOf<Player>(source)) {
		if (ObsidianKnight::active && !Game::isMode(u"minicraft.settings.mode.creative"_s)) {
			Game::notifications->add(doorMsg);
			return true;
		}
	}

	return DoorTile::hurt(level, x, y, source, dmg, attackDir);
}

} // namespace minicraft
