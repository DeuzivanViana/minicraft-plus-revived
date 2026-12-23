#include "dev/panels/CreaturesPanel.h"

#include "dev/game/Creatures.h"
#include "dev/game/GameActions.h"

#include "minicraft/core/Game.h"
#include "minicraft/entity/mob/Mob.h"
#include "minicraft/entity/mob/Player.h"
#include "minicraft/level/Level.h"

#include <imgui.h>

namespace dev {

using namespace minicraft;

void CreaturesPanel::draw(SDL_Renderer*) {
	int mobs = 0;
	for (Entity* entity : Game::levels[Game::currentLevel]->getEntityArray()) {
		if (instanceOf<Mob>(entity) && !instanceOf<Player>(entity))
			mobs++;
	}
	ImGui::Text("Creatures on this level: %d", mobs);

	ImGui::SetNextItemWidth(-FLT_MIN);
	if (ImGui::ListBox("##creature", &tool->creature, Creatures::NAMES, Creatures::COUNT, Creatures::COUNT))
		tool->mode = MouseTool::CREATE;
	ImGui::SliderInt("Strength", &tool->creatureLevel, 1, 4);

	int x = Game::player->x, y = Game::player->y + 24;
	if (ImGui::Button("Create below the player"))
		Creatures::create(tool->creature, tool->creatureLevel, x, y);
	ImGui::SameLine();
	if (ImGui::Button("Create a spawner"))
		Creatures::createSpawner(tool->creature, tool->creatureLevel, x, y);

	ImGui::Separator();
	if (ImGui::Button("Remove enemies"))
		GameActions::run([]() { Game::levels[Game::currentLevel]->removeAllEnemies(); });
	ImGui::SameLine();
	if (ImGui::Button("Remove all creatures")) {
		GameActions::run([]() {
			for (Entity* entity : Game::levels[Game::currentLevel]->getEntityArray()) {
				if (instanceOf<Mob>(entity) && !instanceOf<Player>(entity))
					entity->remove();
			}
		});
	}
}

} // namespace dev
