#include "minicraft/level/tile/BossFloorTile.h"

#include "minicraft/core/Game.h"
#include "minicraft/core/io/Localization.h"
#include "minicraft/core/io/Sound.h"
#include "minicraft/entity/Direction.h"
#include "minicraft/entity/mob/ObsidianKnight.h"
#include "minicraft/entity/mob/Player.h"
#include "minicraft/item/Item.h"
#include "minicraft/item/ToolItem.h"
#include "minicraft/item/ToolType.h"
#include "minicraft/level/Level.h"
#include "minicraft/level/tile/Tile.h"

namespace minicraft {

BossFloorTile::BossFloorTile() : FloorTile(Tile::Material::Obsidian, u"Boss Floor"_s) {}

bool BossFloorTile::interact(Level* level, int xt, int yt, Player* player, Item* item, Direction* attackDir) {
	if ((!ObsidianKnight::beaten || ObsidianKnight::active) && !Game::isMode(u"minicraft.settings.mode.creative"_s)) {
		if (instanceOf<ToolItem>(item)) {
			ToolItem* tool = cast<ToolItem>(item);
			if (tool->type == type->getRequiredTool()) {
				if (player->payStamina(1)) {
					Game::notifications->add(Localization::getLocalized(floorMsg, Array<Object*>()));
					Sound::play(u"monsterhurt"_s);
					return true;
				}
			}
		}

		return false;
	}

	return FloorTile::interact(level, xt, yt, player, item, attackDir);
}

} // namespace minicraft
