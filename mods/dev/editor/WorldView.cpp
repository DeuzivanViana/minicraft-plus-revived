#include "dev/editor/WorldView.h"

#include "dev/editor/Selection.h"

#include "minicraft/core/Renderer.h"
#include "minicraft/entity/mob/Player.h"
#include "minicraft/gfx/Rectangle.h"
#include "minicraft/gfx/Screen.h"
#include "minicraft/level/ChunkManager.h"
#include "minicraft/level/Level.h"
#include "minicraft/level/tile/Tile.h"

#include <SDL3/SDL_rect.h>

namespace dev {

using namespace minicraft;

void WorldView::setRoom(ImVec2 newPosition, ImVec2 newSize) {
	roomPosition = newPosition;
	roomSize = newSize;
}

void WorldView::place(SDL_FRect& area) {
	if (roomSize.x >= 1 && roomSize.y >= 1) {
		const float width = static_cast<float>(Renderer::WIDTH), height = static_cast<float>(Renderer::HEIGHT);
		float scale = Math::min(roomSize.x / width, roomSize.y / height);
		area.w = width * scale;
		area.h = height * scale;
		area.x = roomPosition.x + (roomSize.x - area.w) / 2;
		area.y = roomPosition.y + (roomSize.y - area.h) / 2;
	}
	position = ImVec2(area.x, area.y);
	size = ImVec2(area.w, area.h);
}

float WorldView::getScale() {
	return size.x / static_cast<float>(Renderer::WIDTH);
}

/** The world position of the top left corner of the screen, as in Renderer::renderLevel. */
static int getScrollX() {
	return Game::player->x - Screen::w / 2;
}
static int getScrollY() {
	return Game::player->y - (Screen::h - 8) / 2;
}

ImVec2 WorldView::toWindow(int worldX, int worldY) {
	return ImVec2(position.x + static_cast<float>(worldX - getScrollX()) * getScale(),
		position.y + static_cast<float>(worldY - getScrollY()) * getScale());
}

void WorldView::toWorld(ImVec2 point, int& worldX, int& worldY) {
	worldX = static_cast<int>((point.x - position.x) / getScale()) + getScrollX();
	worldY = static_cast<int>((point.y - position.y) / getScale()) + getScrollY();
}

bool WorldView::contains(ImVec2 point) {
	return point.x >= position.x && point.y >= position.y && point.x < position.x + size.x && point.y < position.y + size.y;
}

ImDrawList* WorldView::beginDrawing() {
	ImDrawList* list = ImGui::GetBackgroundDrawList();
	list->PushClipRect(position, ImVec2(position.x + size.x, position.y + size.y));
	return list;
}

void WorldView::endDrawing() {
	ImGui::GetBackgroundDrawList()->PopClipRect();
}

void WorldView::drawMenu() {
	ImGui::MenuItem("Hitboxes", nullptr, &hitboxes);
	ImGui::MenuItem("Names", nullptr, &names);
	ImGui::MenuItem("Light sources", nullptr, &light);
	ImGui::MenuItem("Blocks that stop the player", nullptr, &solidBlocks);
	ImGui::MenuItem("Grid of blocks", nullptr, &blockGrid);
	ImGui::MenuItem("Grid of chunks", nullptr, &chunkGrid);
}

void WorldView::drawGrid(ImDrawList* list, int step, ImU32 color) {
	int left = getScrollX(), top = getScrollY();
	for (int x = Math::floorDiv(left, step) * step; x <= left + Screen::w; x += step) {
		list->AddLine(toWindow(x, top), toWindow(x, top + Screen::h), color);
	}
	for (int y = Math::floorDiv(top, step) * step; y <= top + Screen::h; y += step) {
		list->AddLine(toWindow(left, y), toWindow(left + Screen::w, y), color);
	}
}

void WorldView::draw(Selection* selection) {
	Level* level = Game::levels[Game::currentLevel];
	ImDrawList* list = beginDrawing();
	int tileX0 = getScrollX() >> 4, tileY0 = getScrollY() >> 4;
	int tileX1 = (getScrollX() + Screen::w) >> 4, tileY1 = (getScrollY() + Screen::h) >> 4;

	if (light || solidBlocks) {
		for (int y = tileY0; y <= tileY1; y++) {
			for (int x = tileX0; x <= tileX1; x++) {
				Tile* tile = level->getTile(x, y);
				if (solidBlocks && !tile->mayPass(level, x, y, Game::player)) {
					list->AddRectFilled(toWindow(x * 16, y * 16), toWindow(x * 16 + 16, y * 16 + 16), IM_COL32(255, 60, 60, 80));
				}
				int radius = light ? tile->getLightRadius(level, x, y) : 0;
				if (radius > 0) {
					list->AddCircle(
						toWindow(x * 16 + 8, y * 16 + 8), static_cast<float>(radius * 8) * getScale(), IM_COL32(255, 220, 90, 160));
				}
			}
		}
	}
	if (blockGrid)
		drawGrid(list, 16, IM_COL32(255, 255, 255, 50));
	if (chunkGrid)
		drawGrid(list, ChunkManager::CHUNK_SIZE * 16, IM_COL32(80, 200, 255, 220));

	if (hitboxes || names || light) {
		for (Entity* entity : level->getEntityArray()) {
			if (entity->x < getScrollX() - 64 || entity->x > getScrollX() + Screen::w + 64 || entity->y < getScrollY() - 64
				|| entity->y > getScrollY() + Screen::h + 64)
				continue;
			minicraft::Rectangle* bounds = entity->getBounds();
			ImVec2 start = toWindow(bounds->getLeft(), bounds->getTop());
			if (hitboxes)
				list->AddRect(start, toWindow(bounds->getRight(), bounds->getBottom()), IM_COL32(80, 255, 120, 255));
			if (names) {
				std::string name = Class::of(entity)->getSimpleName().toUtf8();
				ImVec2 corner(start.x, start.y - ImGui::GetFontSize());
				list->AddText(ImVec2(corner.x + 1, corner.y + 1), IM_COL32_BLACK, name.c_str());
				list->AddText(corner, IM_COL32_WHITE, name.c_str());
			}
			if (light && entity->getLightRadius() > 0) {
				list->AddCircle(toWindow(entity->x, entity->y), static_cast<float>(entity->getLightRadius() * 8) * getScale(),
					IM_COL32(255, 220, 90, 255));
			}
		}
	}

	const ImU32 selected = IM_COL32(255, 170, 30, 255);
	if (Entity* entity = selection->getEntity()) {
		minicraft::Rectangle* bounds = entity->getBounds();
		list->AddRect(toWindow(bounds->getLeft() - 2, bounds->getTop() - 2), toWindow(bounds->getRight() + 2, bounds->getBottom() + 2),
			selected, 0.f, 2.f);
	} else if (selection->hasTile()) {
		int x = selection->tileX * 16, y = selection->tileY * 16;
		list->AddRect(toWindow(x, y), toWindow(x + 16, y + 16), selected, 0.f, 2.f);
	}
	endDrawing();
}

} // namespace dev
