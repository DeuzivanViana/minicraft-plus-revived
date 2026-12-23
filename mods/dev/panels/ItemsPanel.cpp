#include "dev/panels/ItemsPanel.h"

#include "dev/game/GameActions.h"

#include "minicraft/core/Game.h"
#include "minicraft/entity/mob/Player.h"
#include "minicraft/item/Inventory.h"
#include "minicraft/item/Item.h"
#include "minicraft/item/Items.h"
#include "minicraft/item/StackableItem.h"
#include "minicraft/level/Level.h"

namespace dev {

using namespace minicraft;

Item* ItemsPanel::createItem(int index, int amount) {
	Item* item = Items::getAll()->get(index)->copy();
	if (instanceOf<StackableItem>(item))
		cast<StackableItem>(item)->count = amount;
	return item;
}

void ItemsPanel::draw(SDL_Renderer* renderer) {
	ArrayList<Item*>* items = Items::getAll();
	if (!loaded || ImGui::IsWindowAppearing()) {
		icons->load(renderer, items);
		loaded = true;
	}

	Inventory* inventory = Game::player->getInventory();
	ImGui::Text("Inventory: %d of %d slots", inventory->invSize(), inventory->getMaxSlots());
	ImGui::SameLine();
	if (ImGui::SmallButton("Empty it"))
		GameActions::run([]() { Game::player->getInventory()->clearInv(); });

	ImGui::SetNextItemWidth(-FLT_MIN);
	ImGui::InputTextWithHint("##filter", "Search items", filter.InputBuf, IM_ARRAYSIZE(filter.InputBuf));
	filter.Build();
	ImGui::SetNextItemWidth(ImGui::GetFontSize() * 9);
	ImGui::SliderInt("Amount", &amount, 1, 100);

	int item = selected, count = amount;
	ImGui::BeginDisabled(selected < 0);
	if (ImGui::Button("Give"))
		GameActions::run([=]() { Game::player->tryAddToInvOrDrop(createItem(item, count)); });
	ImGui::SameLine();
	if (ImGui::Button("Hold")) {
		GameActions::run([=]() {
			Game::player->resolveHeldItem(); // Puts the current item back into the inventory.
			Game::player->activeItem = createItem(item, count);
		});
	}
	ImGui::SameLine();
	if (ImGui::Button("Drop")) {
		GameActions::run([=]() { Game::player->getLevel()->dropItem(Game::player->x, Game::player->y, createItem(item, count)); });
	}
	ImGui::EndDisabled();
	ImGui::SameLine();
	ImGui::TextUnformatted(selected < 0 ? "Choose an item" : items->get(selected)->getName().toUtf8().c_str());
	ImGui::TextDisabled("A double click gives the item.");

	if (ImGui::BeginChild("items", ImVec2(0, 0), ImGuiChildFlags_Borders)) {
		const float size = ImGui::GetFontSize() * 2;
		const float step = size + ImGui::GetStyle().FramePadding.x * 2 + ImGui::GetStyle().ItemSpacing.x;
		const int columns = Math::max(1, static_cast<int>((ImGui::GetContentRegionAvail().x + ImGui::GetStyle().ItemSpacing.x) / step));
		int shown = 0;
		for (int i = 0; i < items->size(); i++) {
			std::string name = items->get(i)->getName().toUtf8();
			if (!filter.PassFilter(name.c_str()))
				continue;
			if (shown++ % columns)
				ImGui::SameLine();
			ImGui::PushID(i);
			if (icons->drawButton(i, size, i == selected))
				selected = i;
			if (ImGui::IsItemHovered()) {
				ImGui::SetTooltip("%s", name.c_str());
				if (ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left)) {
					GameActions::run([=]() { Game::player->tryAddToInvOrDrop(createItem(i, count)); });
				}
			}
			ImGui::PopID();
		}
		if (shown == 0)
			ImGui::TextUnformatted("No item has this name.");
	}
	ImGui::EndChild();
}

} // namespace dev
