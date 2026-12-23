#include "dev/panels/EntitiesPanel.h"

#include "minicraft/core/Game.h"
#include "minicraft/entity/Entity.h"
#include "minicraft/entity/particle/Particle.h"
#include "minicraft/level/Level.h"

#include <map>
#include <vector>

namespace dev {

using namespace minicraft;

void EntitiesPanel::draw(SDL_Renderer*) {
	ImGui::SetNextItemWidth(-FLT_MIN);
	ImGui::InputTextWithHint("##filter", "Search types", filter.InputBuf, IM_ARRAYSIZE(filter.InputBuf));
	filter.Build();
	ImGui::Checkbox("Show particles", &particles);

	Array<Entity*> entities = Game::levels[Game::currentLevel]->getEntityArray();
	std::map<std::string, std::vector<int>> types; // The positions of the entities of each type
	for (int i = 0; i < entities.length; i++) {
		if (!particles && instanceOf<Particle>(entities[i]))
			continue;
		types[Class::of(entities[i])->getSimpleName().toUtf8()].push_back(i);
	}

	if (ImGui::BeginChild("entities")) {
		for (const auto& [type, positions] : types) {
			if (!filter.PassFilter(type.c_str()))
				continue;
			if (!ImGui::TreeNodeEx(
					type.c_str(), ImGuiTreeNodeFlags_SpanAvailWidth, "%s (%d)", type.c_str(), static_cast<int>(positions.size())))
				continue;
			for (int position : positions) {
				Entity* entity = entities[position];
				ImGui::PushID(entity);
				char label[64];
				std::snprintf(label, sizeof label, "#%d at %d, %d", entity->eid, entity->x >> 4, entity->y >> 4);
				if (ImGui::Selectable(label, selection->getEntity() == entity))
					selection->select(entity);
				ImGui::PopID();
			}
			ImGui::TreePop();
		}
	}
	ImGui::EndChild();
}

} // namespace dev
