#include "dev/editor/Selection.h"

#include "minicraft/core/Game.h"
#include "minicraft/entity/Entity.h"

namespace dev {

using namespace minicraft;

void Selection::select(Entity* newEntity) {
	entity = newEntity;
	tileLevel = nullptr;
}

void Selection::selectTile(int x, int y) {
	entity = nullptr;
	tileLevel = Game::levels[Game::currentLevel];
	tileX = x;
	tileY = y;
}

Entity* Selection::getEntity() {
	if (entity != nullptr && (entity->isRemoved() || entity->getLevel() != Game::levels[Game::currentLevel]))
		entity = nullptr;
	return entity;
}

bool Selection::hasTile() {
	return tileLevel != nullptr && tileLevel == Game::levels[Game::currentLevel];
}

} // namespace dev
