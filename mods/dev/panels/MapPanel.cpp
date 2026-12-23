#include "dev/panels/MapPanel.h"

#include "dev/editor/TileColors.h"
#include "dev/game/GameActions.h"

#include "minicraft/core/Game.h"
#include "minicraft/entity/mob/EnemyMob.h"
#include "minicraft/entity/mob/Player.h"
#include "minicraft/level/ChunkManager.h"
#include "minicraft/level/Level.h"

#include <SDL3/SDL.h>
#include <imgui.h>
#include <vector>

namespace dev {

using namespace minicraft;

void MapPanel::update(SDL_Renderer* renderer) {
	if (!texture) {
		texture = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STATIC, SIZE, SIZE);
		if (!texture)
			return;
		SDL_SetTextureScaleMode(texture, SDL_SCALEMODE_NEAREST);
	}
	Level* level = Game::levels[Game::currentLevel];
	left = (Game::player->x >> 4) - SIZE / 2;
	top = (Game::player->y >> 4) - SIZE / 2;
	std::vector<Uint32> pixels(SIZE * SIZE, 0xFF000000u);
	for (int y = 0; y < SIZE; y++) {
		for (int x = 0; x < SIZE;) {
			int tileX = left + x, tileY = top + y;
			int chunkX = Math::floorDiv(tileX, ChunkManager::CHUNK_SIZE), chunkY = Math::floorDiv(tileY, ChunkManager::CHUNK_SIZE);
			// Reading a block of a chunk that does not exist would create it.
			bool exists = level->chunkManager->getChunkStage(chunkX, chunkY) == ChunkManager::CHUNK_STAGE_DONE;
			int end = Math::min(SIZE, (chunkX + 1) * ChunkManager::CHUNK_SIZE - left);
			for (; x < end; x++) {
				if (!exists)
					continue;
				pixels[static_cast<std::size_t>(y * SIZE + x)] = TileColors::get(level->getTile(left + x, tileY), level, left + x, tileY);
			}
		}
	}
	SDL_UpdateTexture(texture, nullptr, pixels.data(), SIZE * 4);
}

void MapPanel::draw(SDL_Renderer* renderer) {
	if (--updates < 0) {
		update(renderer);
		updates = 30;
	}
	if (!texture)
		return;

	ImVec2 room = ImGui::GetContentRegionAvail();
	float side = Math::max(32.f, Math::min(room.x, room.y - ImGui::GetTextLineHeightWithSpacing()));
	float scale = side / SIZE;
	ImVec2 start = ImGui::GetCursorScreenPos();
	ImGui::Image(static_cast<ImTextureID>(reinterpret_cast<intptr_t>(texture)), ImVec2(side, side));
	const bool hovered = ImGui::IsItemHovered();

	ImDrawList* list = ImGui::GetWindowDrawList();
	list->PushClipRect(start, ImVec2(start.x + side, start.y + side), true);
	for (Entity* entity : Game::levels[Game::currentLevel]->getEntityArray()) {
		if (!instanceOf<Mob>(entity))
			continue;
		ImVec2 point(start.x + (static_cast<float>(entity->x) / 16 - static_cast<float>(left)) * scale,
			start.y + (static_cast<float>(entity->y) / 16 - static_cast<float>(top)) * scale);
		ImU32 color = entity == Game::player         ? IM_COL32_WHITE
					  : instanceOf<EnemyMob>(entity) ? IM_COL32(255, 60, 60, 255)
													 : IM_COL32(90, 220, 255, 255);
		list->AddCircleFilled(point, entity == Game::player ? 4.f : 2.f, color);
	}
	list->PopClipRect();

	if (!hovered) {
		ImGui::TextDisabled("Click to teleport");
		return;
	}
	int x = left + static_cast<int>((ImGui::GetMousePos().x - start.x) / scale);
	int y = top + static_cast<int>((ImGui::GetMousePos().y - start.y) / scale);
	ImGui::Text("Block %d, %d", x, y);
	if (ImGui::IsMouseClicked(ImGuiMouseButton_Left)) {
		GameActions::run([=]() {
			Game::player->x = x * 16 + 8;
			Game::player->y = y * 16 + 8;
		});
	}
}

} // namespace dev
