#include "dev/editor/MouseTool.h"

#include "dev/editor/Selection.h"
#include "dev/editor/WorldView.h"
#include "dev/game/Creatures.h"
#include "dev/game/GameActions.h"
#include "dev/game/TileEditor.h"

#include "minicraft/core/Game.h"
#include "minicraft/entity/mob/Player.h"
#include "minicraft/gfx/Rectangle.h"
#include "minicraft/level/Level.h"
#include "minicraft/level/tile/Tile.h"

namespace dev {

using namespace minicraft;

void MouseTool::drawChoice() {
	const char* names[] = {"Select", "Paint", "Rectangle", "Create", "Teleport"};
	const char* help[] = {"Click an entity or a block to inspect it. Drag an entity to move it.",
		"Places the block chosen in Blocks. The right button picks a block.",
		"Fills an area with the block chosen in Blocks. The right button picks a block.", "Creates the creature chosen in Creatures.",
		"Moves the player."};
	for (int i = 0; i < 5; i++) {
		ImGui::SameLine();
		ImGui::RadioButton(names[i], &mode, i);
		ImGui::SetItemTooltip("%s", help[i]);
	}
}

void MouseTool::select(Selection* selection, int x, int y) {
	Entity* found = nullptr;
	for (Entity* entity : Game::levels[Game::currentLevel]->getEntityArray()) {
		minicraft::Rectangle* bounds = entity->getBounds();
		// Sprites are larger than the hitboxes, mostly upwards.
		bool hit = x >= bounds->getLeft() - 4 && x <= bounds->getRight() + 4 && y >= bounds->getTop() - 8 && y <= bounds->getBottom() + 4;
		if (hit && (found == nullptr || entity->y > found->y))
			found = entity;
	}
	// The camera follows the player, so dragging them would never end.
	dragged = found == Game::player ? nullptr : found;
	if (found == nullptr) {
		selection->selectTile(x >> 4, y >> 4);
	} else {
		selection->select(found);
		grabX = x - found->x;
		grabY = y - found->y;
	}
}

void MouseTool::update(WorldView* view, Selection* selection) {
	const bool down = ImGui::IsMouseDown(ImGuiMouseButton_Left);
	const bool over = view->contains(ImGui::GetMousePos()) && !ImGui::GetIO().WantCaptureMouse;
	if (Game::getDisplay() != nullptr || (!over && !active))
		return;

	int x = 0, y = 0;
	view->toWorld(ImGui::GetMousePos(), x, y);
	const int tileX = x >> 4, tileY = y >> 4;
	const bool clicked = over && ImGui::IsMouseClicked(ImGuiMouseButton_Left);
	const bool released = active && !down;
	if (clicked) {
		active = true;
		startX = lastX = tileX;
		startY = lastY = tileY;
	}
	const bool places = mode == PAINT || mode == RECTANGLE;
	if (places && over && ImGui::IsMouseClicked(ImGuiMouseButton_Right))
		tile = Game::levels[Game::currentLevel]->getTile(tileX, tileY);

	int left = tileX, top = tileY, right = tileX, bottom = tileY; // The blocks that are marked
	switch (mode) {
		case SELECT:
			if (clicked)
				select(selection, x, y);
			if (active && down && dragged != nullptr && ImGui::IsMouseDragging(ImGuiMouseButton_Left)) {
				dragged->x = x - grabX;
				dragged->y = y - grabY;
			}
			break;
		case PAINT:
			left -= brushRadius;
			top -= brushRadius;
			right += brushRadius;
			bottom += brushRadius;
			if (tile == nullptr)
				break;
			if (clicked)
				TileEditor::begin();
			if (clicked || (active && down && (tileX != lastX || tileY != lastY)))
				TileEditor::fill(left, top, right, bottom, tile);
			lastX = tileX;
			lastY = tileY;
			break;
		case RECTANGLE:
			if (!active)
				break;
			left = Math::min(startX, tileX);
			top = Math::min(startY, tileY);
			right = Math::max(startX, tileX);
			bottom = Math::max(startY, tileY);
			if (released && tile != nullptr) {
				TileEditor::begin();
				TileEditor::fill(left, top, right, bottom, tile);
			}
			break;
		case CREATE:
			if (clicked)
				Creatures::create(String::fromUtf8(creature), creatureLevel, x, y);
			break;
		default:
			if (clicked) {
				GameActions::run([=]() {
					Game::player->x = x;
					Game::player->y = y;
				});
			}
			break;
	}
	if (!down) {
		active = false;
		dragged = nullptr;
	}

	view->beginDrawing()->AddRect(
		view->toWindow(left * 16, top * 16), view->toWindow(right * 16 + 16, bottom * 16 + 16), IM_COL32(255, 255, 0, 200));
	view->endDrawing();
	if (places && over)
		ImGui::SetTooltip("%s", tile != nullptr ? tile->name.toUtf8().c_str() : "Choose a block in Blocks");
}

} // namespace dev
