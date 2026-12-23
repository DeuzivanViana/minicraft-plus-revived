#include "dev/panels/InspectorPanel.h"

#include "dev/game/GameActions.h"

#include "minicraft/core/Game.h"
#include "minicraft/entity/ItemEntity.h"
#include "minicraft/entity/ItemHolder.h"
#include "minicraft/entity/mob/Player.h"
#include "minicraft/item/Inventory.h"
#include "minicraft/item/Item.h"
#include "minicraft/item/StackableItem.h"
#include "minicraft/level/ChunkManager.h"
#include "minicraft/level/Level.h"
#include "minicraft/level/tile/Tile.h"

#include <imgui.h>

namespace dev {

using namespace minicraft;

void InspectorPanel::draw(SDL_Renderer*) {
	if (Entity* entity = selection->getEntity()) {
		drawEntity(entity);
	} else if (selection->hasTile()) {
		drawTile();
	} else {
		ImGui::TextWrapped("Choose an entity in Entities, or click the game with the Select tool.");
	}
}

/** Lists the items of an inventory. */
static void drawInventory(Inventory* inventory) {
	ImGui::SeparatorText("Inventory");
	for (int i = 0; i < inventory->invSize(); i++) {
		Item* item = inventory->get(i);
		ImGui::PushID(i);
		if (ImGui::SmallButton("Remove"))
			GameActions::run([=]() { inventory->removeItem(item); });
		ImGui::SameLine();
		if (instanceOf<StackableItem>(item)) {
			ImGui::SetNextItemWidth(ImGui::GetFontSize() * 4);
			ImGui::DragInt("##count", &cast<StackableItem>(item)->count, .2f, 1, 1000, "%d", ImGuiSliderFlags_AlwaysClamp);
			ImGui::SameLine();
		}
		ImGui::TextUnformatted(item->getName().toUtf8().c_str());
		ImGui::PopID();
	}
	if (inventory->invSize() == 0)
		ImGui::TextDisabled("Empty");
}

void InspectorPanel::drawEntity(Entity* entity) {
	ImGui::Text("%s #%d", Class::of(entity)->getSimpleName().toUtf8().c_str(), entity->eid);
	const bool isPlayer = entity == Game::player;

	ImGui::BeginDisabled(isPlayer);
	if (ImGui::Button("Go to")) {
		GameActions::run([=]() {
			Game::player->x = entity->x;
			Game::player->y = entity->y;
		});
	}
	ImGui::SameLine();
	if (ImGui::Button("Bring here")) {
		GameActions::run([=]() {
			entity->x = Game::player->x;
			entity->y = Game::player->y + 16;
		});
	}
	ImGui::SameLine();
	if (ImGui::Button("Kill"))
		GameActions::run([=]() { entity->die(); });
	ImGui::SetItemTooltip("Drops what the entity leaves behind");
	ImGui::SameLine();
	if (ImGui::Button("Delete"))
		GameActions::run([=]() { entity->remove(); });
	ImGui::EndDisabled();

	ImGui::SeparatorText("Position");
	int position[] = {entity->x, entity->y};
	if (ImGui::DragInt2("Pixels", position)) {
		entity->x = position[0];
		entity->y = position[1];
	}
	ImGui::Text("Block %d, %d", entity->x >> 4, entity->y >> 4);

	ImGui::SeparatorText("State");
	if (instanceOf<Mob>(entity)) {
		Mob* mob = cast<Mob>(entity);
		ImGui::DragInt("Health", &mob->health, .2f, 1, 1000, "%d", ImGuiSliderFlags_AlwaysClamp);
		ImGui::DragInt("Most health", &mob->maxHealth, .2f, 1, 1000, "%d", ImGuiSliderFlags_AlwaysClamp);
		ImGui::DragInt("Hurt time", &mob->hurtTime, .2f, 0, 600, "%d", ImGuiSliderFlags_AlwaysClamp);
		if (!isPlayer)
			ImGui::DragInt("Speed", &mob->speed, .05f, 0, 10, "%d", ImGuiSliderFlags_AlwaysClamp);
		ImGui::Text("Age: %d ticks", mob->tickTime);
	}
	ImGui::DragInt("Burning", &entity->burningDuration, 1, 0, 6000, "%d ticks", ImGuiSliderFlags_AlwaysClamp);
	ImGui::Text(
		"Solid: %s | swims: %s | light: %d", entity->isSolid() ? "yes" : "no", entity->canSwim() ? "yes" : "no", entity->getLightRadius());
	if (instanceOf<ItemEntity>(entity))
		ImGui::Text("Item: %s", cast<ItemEntity>(entity)->item->getName().toUtf8().c_str());
	ImGui::TextWrapped("%s", entity->toString().toUtf8().c_str());

	if (isPlayer) {
		drawInventory(Game::player->getInventory());
	} else if (auto* holder = dynamic_cast<ItemHolder*>(entity)) {
		if (Inventory* inventory = holder->getInventory())
			drawInventory(inventory);
	}
}

void InspectorPanel::drawTile() {
	Level* level = Game::levels[Game::currentLevel];
	int x = selection->tileX, y = selection->tileY;
	Tile* tile = level->getTile(x, y);
	ImGui::Text("Block: %s (id %d)", tile->name.toUtf8().c_str(), tile->id);
	ImGui::Text(
		"Position %d, %d | chunk %d, %d", x, y, Math::floorDiv(x, ChunkManager::CHUNK_SIZE), Math::floorDiv(y, ChunkManager::CHUNK_SIZE));
	int data = level->getData(x, y);
	if (ImGui::InputInt("Data", &data))
		GameActions::run([=]() { level->setData(x, y, data); });
	ImGui::SetItemTooltip("Damage, growth or kind, depending on the block");
	ImGui::Text("Player can pass: %s", tile->mayPass(level, x, y, Game::player) ? "yes" : "no");
	ImGui::Text("Creatures can appear: %s", tile->maySpawn() ? "yes" : "no");
	ImGui::Text("Light: %d", tile->getLightRadius(level, x, y));
	ImGui::Text("Entities here: %d", level->getEntitiesInTiles(x, y, 0)->size());
	if (ImGui::Button("Go to")) {
		GameActions::run([=]() {
			Game::player->x = x * 16 + 8;
			Game::player->y = y * 16 + 8;
		});
	}
}

} // namespace dev
