#include "minicraft/item/SummonItem.h"

#include "minicraft/core/Game.h"
#include "minicraft/core/io/Localization.h"
#include "minicraft/entity/Direction.h"
#include "minicraft/entity/Entity.h"
#include "minicraft/entity/furniture/KnightStatue.h"
#include "minicraft/entity/mob/AirWizard.h"
#include "minicraft/entity/mob/ObsidianKnight.h"
#include "minicraft/entity/mob/Player.h"
#include "minicraft/gfx/SpriteLinker.h"
#include "minicraft/item/Item.h"
#include "minicraft/level/Level.h"
#include "minicraft/level/tile/Tile.h"

namespace minicraft {

ArrayList<Item*>* SummonItem::getAllInstances() {
	ArrayList<Item*>* items = new ArrayList<Item*>();

	items->add(
		new SummonItem(u"Totem of Air"_s, new SpriteLinker::LinkedSprite(SpriteLinker::SpriteType::Item, u"air_totem"_s), u"Air Wizard"_s));
	items->add(new SummonItem(u"Obsidian Poppet"_s, new SpriteLinker::LinkedSprite(SpriteLinker::SpriteType::Item, u"knight_statue"_s),
		u"Obsidian Knight"_s)); //TODO: Obsidian Poppet Textures

	return items;
}

SummonItem::SummonItem(String name, SpriteLinker::LinkedSprite* sprite, String mob) : SummonItem(name, sprite, 1, mob) {}

SummonItem::SummonItem(String name, SpriteLinker::LinkedSprite* sprite, int count, String mob) : StackableItem(name, sprite, count) {
	this->mob = mob;
}

bool SummonItem::interactOn(Tile* tile, Level* level, int xt, int yt, Player* player, Direction* attackDir) {
	bool success = false;

	switch (indexOfString(mob, {u"Air Wizard"_s, u"Obsidian Knight"_s})) {
		case 0: // "Air Wizard"
			// Check if we are on the right level
			if (level->depth == 1) {
				if (!AirWizard::active) {
					// Pay stamina
					if (player->payStamina(2)) {
						AirWizard* aw = new AirWizard();
						level->add(aw, player->x + 8, player->y + 8, false);
						Logger::tag(u"SummonItem"_s)->debug(box(u"Summoned new Air Wizard"_s));
						success = true;
					}
				} else {
					Game::notifications->add(Localization::getLocalized(u"minicraft.notification.boss_limit"_s, Array<Object*>()));
				}
			} else {
				Game::notifications->add(Localization::getLocalized(u"minicraft.notification.wrong_level_sky"_s, Array<Object*>()));
			}

			break;
		case 1: // "Obsidian Knight"
			// Check if we are on the right level and tile
			if (level->depth == -4) {
				// If the player nears the center.
				if (isInArena(player->x >> 4, player->y >> 4, level)) {
					if (!ObsidianKnight::active) {
						bool exists = false;
						for (Entity* e : level->getEntityArray()) {
							if (instanceOf<KnightStatue>(e)) {
								exists = true;
								break;
							}
						}

						if (!exists) { // Prevent unintended behaviors
							// Pay stamina
							if (player->payStamina(2)) {
								level->add(new KnightStatue(5000), level->w / 2, level->h / 2, true);
								Logger::tag(u"SummonItem"_s)->debug(box(u"Summoned new Knight Statue"_s));
								success = true;
							}
						} else {
							Game::notifications->add(
								Localization::getLocalized(u"minicraft.notification.knight_statue_exists"_s, Array<Object*>()));
						}
					} else {
						Game::notifications->add(Localization::getLocalized(u"minicraft.notification.boss_limit"_s, Array<Object*>()));
					}
				} else {
					Game::notifications->add(Localization::getLocalized(u"minicraft.notification.spawn_on_boss_tile"_s, Array<Object*>()));
				}
			} else {
				Game::notifications->add(Localization::getLocalized(u"minicraft.notification.wrong_level_dungeon"_s, Array<Object*>()));
			}
			break;
		default:
			Logger::tag(u"SummonItem"_s)->warn(u"Could not create SummonItem with mob, {}"_s, Array<Object*> {box(mob)});
			break;
	}

	return StackableItem::interactOn(success);
}

bool SummonItem::interactsWithWorld() {
	return false;
}

SummonItem* SummonItem::copy() {
	return new SummonItem(getName(), sprite, count, mob);
}

bool SummonItem::isInArena(int xt, int yt, Level* level) {
	int x0 = level->w / 2 - 3;
	int y0 = level->h / 2 - 3;
	return xt >= x0 && yt >= y0 && xt < x0 + 7 && yt < y0 + 7;
}

} // namespace minicraft
