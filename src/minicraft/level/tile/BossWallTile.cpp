#include "minicraft/level/tile/BossWallTile.h"

#include "minicraft/core/Game.h"
#include "minicraft/core/io/Localization.h"
#include "minicraft/core/io/Sound.h"
#include "minicraft/entity/Direction.h"
#include "minicraft/entity/mob/ObsidianKnight.h"
#include "minicraft/entity/mob/Player.h"
#include "minicraft/gfx/SpriteAnimation.h"
#include "minicraft/gfx/SpriteLinker.h"
#include "minicraft/item/Item.h"
#include "minicraft/item/ToolItem.h"
#include "minicraft/item/ToolType.h"
#include "minicraft/level/Level.h"
#include "minicraft/level/tile/Tile.h"
#include "minicraft/level/tile/WallTile.h"

namespace minicraft {

SpriteAnimation* BossWallTile::obsidian = nullptr;

void BossWallTile::initClass() {
	static bool initialized = false;
	if (initialized)
		return;
	initialized = true;
	WallTile::initClass();
	SpriteAnimation::initClass();
	SpriteLinker::SpriteType::initClass();

	obsidian = (new SpriteAnimation(SpriteLinker::SpriteType::Tile, u"obsidian_wall"_s))
				   ->setConnectionChecker(lambda<SpriteAnimation::TileConnectionChecker>(
					   [=](Level* level, int x, int y, Tile* tile, bool side) -> bool { return instanceOf<WallTile>(tile); }));
}

BossWallTile::BossWallTile() : WallTile(Tile::Material::Obsidian, u"Boss Wall"_s) {
	sprite = obsidian; // Renewing the connectivity.
}

bool BossWallTile::interact(Level* level, int xt, int yt, Player* player, Item* item, Direction* attackDir) {
	if ((!ObsidianKnight::beaten || ObsidianKnight::active) && !Game::isMode(u"minicraft.settings.mode.creative"_s)) {
		if (instanceOf<ToolItem>(item)) {
			ToolItem* tool = cast<ToolItem>(item);
			if (tool->type == type->getRequiredTool()) {
				if (player->payStamina(1)) {
					Game::notifications->add(Localization::getLocalized(wallMsg, Array<Object*>()));
					Sound::play(u"monsterhurt"_s);
					return true;
				}
			}
		}

		return false;
	}

	return WallTile::interact(level, xt, yt, player, item, attackDir);
}

} // namespace minicraft
