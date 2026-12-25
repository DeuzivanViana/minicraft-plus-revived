#include "dev/panels/ModsPanel.h"

#include "dev/game/ModFiles.h"

#include "minicraft/mod/ContentMod.h"
#include "minicraft/mod/ContentMods.h"

#include <imgui.h>

namespace dev {

using namespace minicraft;

void ModsPanel::draw(SDL_Renderer*) {
	if (ImGui::Button("Reload"))
		ModFiles::reload();
	ImGui::SetItemTooltip("Loads all mods again. A world is saved and opened again, and guests have to leave.");
	ImGui::SameLine();
	ImGui::Checkbox("Reload when a file changes", &ModFiles::watching);
	if (ModFiles::hasFailed())
		ImGui::TextColored(ImVec4(1, .4f, .4f, 1), "The mods were not loaded, because the world could not be saved.");
	if (ContentMods::getAll()->isEmpty())
		ImGui::TextWrapped("There are no mods in %s", ContentMods::getFolder()->getPath().toUtf8().c_str());
	if (!ImGui::BeginTable("mods", 3, ImGuiTableFlags_RowBg | ImGuiTableFlags_Resizable | ImGuiTableFlags_ScrollY))
		return;
	ImGui::TableSetupColumn("Mod", ImGuiTableColumnFlags_WidthStretch, 1);
	ImGui::TableSetupColumn("Version", ImGuiTableColumnFlags_WidthFixed);
	ImGui::TableSetupColumn("State", ImGuiTableColumnFlags_WidthStretch, 3);
	ImGui::TableHeadersRow();
	for (ContentMod* mod : *ContentMods::getAll()) {
		ImGui::TableNextColumn();
		ImGui::TextUnformatted(mod->name.toUtf8().c_str());
		ImGui::TableNextColumn();
		ImGui::TextUnformatted(mod->version.toUtf8().c_str());
		ImGui::TableNextColumn();
		if (!mod->error.isEmpty()) {
			ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1, .4f, .4f, 1));
			ImGui::TextWrapped("%s", mod->error.toUtf8().c_str());
			ImGui::PopStyleColor();
		} else {
			ImGui::TextDisabled(mod->enabled ? "on" : "off");
		}
	}
	ImGui::EndTable();
}

} // namespace dev
