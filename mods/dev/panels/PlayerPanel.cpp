#include "dev/panels/PlayerPanel.h"

#include "dev/game/Cheats.h"
#include "dev/game/GameActions.h"

#include "minicraft/core/Updater.h"
#include "minicraft/entity/mob/Player.h"
#include "minicraft/item/PotionItem.h"
#include "minicraft/item/PotionType.h"

#include <imgui.h>

namespace dev {

using namespace minicraft;

void PlayerPanel::draw(SDL_Renderer*) {
	Player* player = Game::player;

	ImGui::SeparatorText("Cheats");
	ImGui::Checkbox("God mode", &Cheats::godMode);
	ImGui::Checkbox("Endless stamina", &Cheats::endlessStamina);
	ImGui::Checkbox("No hunger", &Cheats::noHunger);
	ImGui::Checkbox("Walk through everything", &Cheats::noclip);
	float speed = static_cast<float>(player->moveSpeed);
	if (ImGui::SliderFloat("Speed", &speed, 1, 10, "%.0f"))
		player->moveSpeed = speed;

	ImGui::SeparatorText("Stats");
	ImGui::SliderInt("Health", &player->health, 1, Player::baseHealth + Player::extraHealth);
	ImGui::SliderInt("Stamina", &player->stamina, 0, Player::maxStamina);
	ImGui::SliderInt("Hunger", &player->hunger, 0, Player::maxHunger);
	int extraHealth = Player::extraHealth;
	if (ImGui::SliderInt("Extra hearts", &extraHealth, 0, Player::maxHealth - Player::baseHealth)) {
		Player::extraHealth = extraHealth;
		player->health = Math::min(player->health, Player::baseHealth + extraHealth);
	}
	int score = player->getScore();
	if (ImGui::InputInt("Score", &score, 100, 1000))
		player->setScore(Math::max(score, 0));

	ImGui::SeparatorText("Potion effects");
	ImGui::SliderInt("Seconds", &potionSeconds, 5, 600);
	Array<PotionType*> types = PotionType::values();
	ImGui::PushID("potions");
	int shown = 0;
	for (PotionType* type : types) {
		if (type == PotionType::Awkward)
			continue; // It has no effect.
		bool active = player->potioneffects->containsKey(type);
		std::string name = type->name().toUtf8();
		int seconds = potionSeconds;
		if (type->duration == 0) { // It acts at once.
			if (ImGui::Button(name.c_str()))
				GameActions::run([=]() { PotionItem::applyPotion(Game::player, type, true); });
		} else if (ImGui::Checkbox(name.c_str(), &active)) {
			GameActions::run([=]() { PotionItem::applyPotion(Game::player, type, active ? seconds * Updater::normSpeed : 0); });
		}
		if (++shown % 3)
			ImGui::SameLine(static_cast<float>(shown % 3) * ImGui::GetContentRegionAvail().x / 3);
	}

	ImGui::PopID();
	ImGui::NewLine();
	ImGui::SeparatorText("Teleport");
	ImGui::InputInt("Block X", &targetX);
	ImGui::InputInt("Block Y", &targetY);
	int x = targetX, y = targetY;
	auto teleport = [](int tileX, int tileY) {
		GameActions::run([=]() {
			Game::player->x = tileX * 16 + 8;
			Game::player->y = tileY * 16 + 8;
		});
	};
	if (ImGui::Button("Go"))
		teleport(x, y);
	ImGui::SameLine();
	if (ImGui::Button("Use current position")) {
		targetX = player->x >> 4;
		targetY = player->y >> 4;
	}
	ImGui::SameLine();
	if (ImGui::Button("Go to spawn"))
		teleport(player->spawnx, player->spawny);
}

} // namespace dev
