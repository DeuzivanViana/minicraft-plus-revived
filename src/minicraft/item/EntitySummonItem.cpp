#include "minicraft/item/EntitySummonItem.h"

#include "minicraft/entity/Direction.h"
#include "minicraft/entity/Entity.h"
#include "minicraft/entity/mob/Player.h"
#include "minicraft/entity/vehicle/Boat.h"
#include "minicraft/gfx/SpriteLinker.h"
#include "minicraft/item/Item.h"
#include "minicraft/item/StackableItem.h"
#include "minicraft/level/Level.h"
#include "minicraft/level/tile/Tile.h"

namespace minicraft {

ArrayList<Item*>* EntitySummonItem::getAllInstances() {
	ArrayList<Item*>* items = new ArrayList<Item*>();
	items->add(new EntitySummonItem(u"Boat"_s, new SpriteLinker::LinkedSprite(SpriteLinker::SpriteType::Item, u"boat"_s),
		lambda<Function<Direction*, Entity*>>([=](Direction* arg) -> Entity* { return new Boat(arg); })));
	return items;
}

EntitySummonItem::EntitySummonItem(String name, SpriteLinker::LinkedSprite* sprite, Function<Direction*, Entity*>* entitySupplier)
	: StackableItem(name, sprite) {
	this->entitySupplier = entitySupplier;
}

bool EntitySummonItem::interactOn(Tile* tile, Level* level, int xt, int yt, Player* player, Direction* attackDir) {
	level->add(entitySupplier->apply(attackDir), player->x + 12 * attackDir->getX(), player->y + 12 * attackDir->getY());
	return true;
}

bool EntitySummonItem::interactsWithWorld() {
	return false;
}

StackableItem* EntitySummonItem::copy() {
	return new EntitySummonItem(getName(), sprite, entitySupplier);
}

} // namespace minicraft
