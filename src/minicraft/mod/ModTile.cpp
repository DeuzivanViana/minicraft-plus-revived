#include "minicraft/mod/ModTile.h"

#include "minicraft/core/Game.h"
#include "minicraft/core/io/Sound.h"
#include "minicraft/entity/mob/Player.h"
#include "minicraft/entity/particle/SmashParticle.h"
#include "minicraft/entity/particle/TextParticle.h"
#include "minicraft/gfx/Color.h"
#include "minicraft/gfx/SpriteAnimation.h"
#include "minicraft/gfx/SpriteLinker.h"
#include "minicraft/item/Items.h"
#include "minicraft/item/ToolItem.h"
#include "minicraft/item/ToolType.h"
#include "minicraft/level/Level.h"
#include "minicraft/level/tile/Tiles.h"

namespace minicraft {

ModTile::ModTile(String name, const Properties& properties)
	: Tile(name, new SpriteAnimation(SpriteLinker::SpriteType::Tile, name.toLowerCase())), properties(properties) {}

void ModTile::render(Screen* screen, Level* level, int x, int y) {
	if (properties.behind != nullptr) {
		Tiles::get(properties.behind)->render(screen, level, x, y);
	}
	sprite->render(screen, level, x, y);
}

bool ModTile::mayPass(Level* level, int x, int y, Entity* e) {
	return !properties.solid && Tile::mayPass(level, x, y, e);
}

int ModTile::getLightRadius(Level* level, int x, int y) {
	return properties.light;
}

bool ModTile::hurt(Level* level, int x, int y, Mob* source, int dmg, Direction* attackDir) {
	hurt(level, x, y, properties.tool == nullptr ? dmg : 0);
	return true;
}

bool ModTile::interact(Level* level, int xt, int yt, Player* player, Item* item, Direction* attackDir) {
	if (properties.tool == nullptr || !instanceOf<ToolItem>(item) || Game::isMode(u"minicraft.settings.mode.creative"_s)) {
		return false; // Goes on to `hurt`
	}
	ToolItem* tool = cast<ToolItem>(item);
	if (tool->type != properties.tool || !player->payStamina(6 - tool->level) || !tool->payDurability()) {
		return false;
	}
	hurt(level, xt, yt, tool->getDamage());
	return true;
}

void ModTile::hurt(Level* level, int x, int y, int dmg) {
	int damage = level->getData(x, y) + dmg;
	if (Game::isMode(u"minicraft.settings.mode.creative"_s)) {
		dmg = damage = properties.health;
	}

	level->add(new SmashParticle(x << 4, y << 4));
	Sound::play(u"monsterhurt"_s);
	level->add(new TextParticle(u""_s + dmg, (x << 4) + 8, (y << 4) + 8, Color::RED));
	if (damage < properties.health) {
		level->setData(x, y, damage);
		return;
	}
	level->setTile(x, y, Tiles::get(properties.leaves));
	for (const Drop& drop : properties.drops) {
		level->dropItem((x << 4) + 8, (y << 4) + 8, drop.min, drop.max, Array<Item*> {Items::get(drop.item)});
	}
}

} // namespace minicraft
