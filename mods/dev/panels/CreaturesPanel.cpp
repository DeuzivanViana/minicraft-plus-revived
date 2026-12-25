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
	if (ImGui::BeginListBox("##creature", ImVec2(-FLT_MIN, ImGui::GetTextLineHeightWithSpacing() * 12))) {
		for (String entry : *Creatures::getNames()) {
			const std::string name = entry.toUtf8();
			if (ImGui::Selectable(name.c_str(), name == tool->creature)) {
				tool->creature = name;
				tool->mode = MouseTool::CREATE;
			}
		}
		ImGui::EndListBox();
	}
	const String creature = String::fromUtf8(tool->creature);
	const bool ofMod = Creatures::isOfMod(creature);
	ImGui::BeginDisabled(ofMod);
	ImGui::SliderInt("Strength", &tool->creatureLevel, 1, 4);
	ImGui::EndDisabled();

	int x = Game::player->x, y = Game::player->y + 24;
	if (ImGui::Button("Create below the player"))
		Creatures::create(creature, tool->creatureLevel, x, y);
	ImGui::SameLine();
	ImGui::BeginDisabled(ofMod);
	if (ImGui::Button("Create a spawner"))
		Creatures::createSpawner(creature, tool->creatureLevel, x, y);
	ImGui::EndDisabled();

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
