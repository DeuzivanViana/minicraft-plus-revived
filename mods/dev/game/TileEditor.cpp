#include "dev/game/TileEditor.h"

#include "dev/game/GameActions.h"

#include "minicraft/core/Game.h"
#include "minicraft/level/Level.h"
#include "minicraft/level/tile/Tile.h"

namespace dev {

using namespace minicraft;

/** What a block was before it was changed. */
struct OldTile : public Object {
	Level* level;
	int x, y;
	Tile* tile;
	int data;

	OldTile(Level* level, int x, int y) : level(level), x(x), y(y), tile(level->getTile(x, y)), data(level->getData(x, y)) {}
};

using Change = ArrayList<OldTile*>;

static constexpr int MAX_CHANGES = 100;
static ArrayList<Change*>* changes = nullptr;

static bool isLoaded(Level* level) {
	for (Level* loaded : Game::levels) {
		if (loaded == level)
			return true;
	}
	return false;
}

void TileEditor::begin() {
	GameActions::run([]() {
		if (changes == nullptr)
			changes = new ArrayList<Change*>();
		if (!changes->isEmpty() && changes->get(changes->size() - 1)->isEmpty())
			return;
		if (changes->size() == MAX_CHANGES)
			changes->remove(0);
		changes->add(new Change());
	});
}

void TileEditor::fill(int x0, int y0, int x1, int y1, Tile* tile) {
	GameActions::run([=]() {
		Level* level = Game::levels[Game::currentLevel];
		Change* change = changes->get(changes->size() - 1);
		for (int y = Math::min(y0, y1); y <= Math::max(y0, y1); y++) {
			for (int x = Math::min(x0, x1); x <= Math::max(x0, x1); x++) {
				if (level->getTile(x, y) == tile)
					continue;
				change->add(new OldTile(level, x, y));
				level->setTile(x, y, tile);
			}
		}
	});
}

bool TileEditor::canUndo() {
	return changes != nullptr && !changes->isEmpty() && !changes->get(0)->isEmpty();
}

void TileEditor::undo() {
	GameActions::run([]() {
		while (!changes->isEmpty()) {
			Change* change = changes->get(changes->size() - 1);
			changes->remove(changes->size() - 1);
			if (change->isEmpty())
				continue;
			// The last block first, because one stroke can change the same block twice.
			for (int i = change->size() - 1; i >= 0; i--) {
				OldTile* old = change->get(i);
				if (isLoaded(old->level))
					old->level->setTile(old->x, old->y, old->tile, old->data);
			}
			return;
		}
	});
}

} // namespace dev
