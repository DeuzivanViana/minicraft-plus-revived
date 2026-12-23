#include "dev/panels/BlocksPanel.h"

#include "dev/game/TileEditor.h"

#include "minicraft/core/Game.h"
#include "minicraft/entity/mob/Player.h"
#include "minicraft/level/tile/Tile.h"
#include "minicraft/level/tile/Tiles.h"

namespace dev {

using namespace minicraft;

void BlocksPanel::draw(SDL_Renderer*) {
	ImGui::Text("Block: %s", tool->tile ? tool->tile->name.toUtf8().c_str() : "none");
	ImGui::SliderInt("Radius", &tool->brushRadius, 0, 8);
	ImGui::BeginDisabled(!tool->tile);
	if (ImGui::Button("Place around the player")) {
		int x = Game::player->x >> 4, y = Game::player->y >> 4, radius = tool->brushRadius;
		TileEditor::begin();
		TileEditor::fill(x - radius, y - radius, x + radius, y + radius, tool->tile);
	}
	ImGui::EndDisabled();

	ImGui::SetNextItemWidth(-FLT_MIN);
	ImGui::InputTextWithHint("##filter", "Search blocks", filter.InputBuf, IM_ARRAYSIZE(filter.InputBuf));
	filter.Build();
	if (ImGui::BeginChild("blocks", ImVec2(0, 0), ImGuiChildFlags_Borders)) {
		int id = 0;
		for (Tile* tile : *Tiles::getAll()->values()) {
			std::string name = tile->name.toUtf8();
			ImGui::PushID(id++);
			if (filter.PassFilter(name.c_str()) && ImGui::Selectable(name.c_str(), tile == tool->tile)) {
				tool->tile = tile;
				if (tool->mode != MouseTool::RECTANGLE)
					tool->mode = MouseTool::PAINT;
			}
			ImGui::PopID();
		}
	}
	ImGui::EndChild();
}

} // namespace dev
