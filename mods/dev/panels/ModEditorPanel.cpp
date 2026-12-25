#include "dev/panels/ModEditorPanel.h"

#include "dev/game/ModFiles.h"

#include "minicraft/mod/ContentMod.h"
#include "minicraft/mod/ContentMods.h"

#include <imgui.h>

namespace dev {

using namespace minicraft;

static const char* const TOOLS[] = {"shovel", "hoe", "sword", "pickaxe", "axe", "bow", "claymore"};
static const char* const ITEM_TYPES[] = {"material", "food", "armor", "tool"};
static const char* const SIZES[] = {"16", "32", "48"};

static String toText(const std::string& text) {
	return String::fromUtf8(text);
}

/** Does something that can fail, and shows how it went. */
template <class F> bool ModEditorPanel::attempt(const char* done, F action) {
	try {
		action();
		message = done;
		failed = false;
	} catch (Exception* e) {
		message = e->getMessage().toUtf8();
		failed = true;
	}
	return !failed;
}

void ModEditorPanel::open(const std::string& path) {
	attempt("", [&] {
		text = savedText = ModEditor::read(toText(mod), toText(path)).toUtf8();
		file = path;
	});
}

void ModEditorPanel::save() {
	if (attempt("Saved", [&] { ModEditor::write(toText(mod), toText(file), toText(text)); })) {
		savedText = text;
		loadAgain();
	}
}

void ModEditorPanel::loadAgain() {
	ModFiles::reload(mod);
}

int ModEditorPanel::readColor() {
	int value = 0;
	for (float part : color)
		value = value << 8 | static_cast<int>(part * 255 + .5f);
	return value;
}

void ModEditorPanel::drawChoice() {
	ArrayList<String>* mods = ModEditor::getMods();
	if (!mods->contains(toText(mod)))
		mod = file = "";
	ImGui::SetNextItemWidth(ImGui::GetFontSize() * 11);
	ImGui::BeginDisabled(isChanged());
	if (ImGui::BeginCombo("##mod", mod.empty() ? "Choose a mod" : mod.c_str())) {
		for (String folder : *mods) {
			const std::string entry = folder.toUtf8();
			if (ImGui::Selectable(entry.c_str(), entry == mod)) {
				mod = entry;
				text = savedText = "";
				open("mod.json");
			}
		}
		ImGui::EndCombo();
	}
	ImGui::EndDisabled();
	ImGui::SetItemTooltip("Mods in folders. Archives (.zip) have to be unpacked before.");
	ImGui::SameLine();
	if (ImGui::Button("New mod"))
		ImGui::OpenPopup("new mod");
	if (ImGui::BeginPopup("new mod")) {
		ImGui::InputTextWithHint("Id", "small letters, digits and -", newId, sizeof(newId));
		ImGui::InputText("Name", newName, sizeof(newName));
		if (ImGui::Button("Create") && attempt("Created", [&] { ModEditor::createMod(toText(newId), toText(newName)); })) {
			mod = newId;
			open("mod.json");
			newId[0] = newName[0] = 0;
			ModFiles::reload();
			ImGui::CloseCurrentPopup();
		}
		if (failed)
			ImGui::TextColored(ImVec4(1, .4f, .4f, 1), "%s", message.c_str());
		ImGui::EndPopup();
	}
}

/** Lets the text grow while the player writes. */
static int resize(ImGuiInputTextCallbackData* data) {
	if (data->EventFlag == ImGuiInputTextFlags_CallbackResize) {
		auto* text = static_cast<std::string*>(data->UserData);
		text->resize(static_cast<size_t>(data->BufTextLen));
		data->Buf = text->data();
	}
	return 0;
}

void ModEditorPanel::drawFile() {
	ImGui::BeginDisabled(isChanged()); // Nothing that was written gets lost.
	ImGui::SetNextItemWidth(ImGui::GetFontSize() * 14);
	if (ImGui::BeginCombo("##file", file.c_str())) {
		for (String path : *ModEditor::getFiles(toText(mod))) {
			const std::string entry = path.toUtf8();
			if (ImGui::Selectable(entry.c_str(), entry == file))
				open(entry);
		}
		ImGui::EndCombo();
	}
	ImGui::SameLine();
	if (ImGui::Button("New file"))
		ImGui::OpenPopup("new file");
	ImGui::EndDisabled();
	if (ImGui::BeginPopup("new file")) {
		ImGui::InputText("##name", newFile, sizeof(newFile));
		ImGui::TextDisabled("Like scripts/main.luau, events.json or lang/pt-br.json");
		if (ImGui::Button("Create")) {
			const std::string path = newFile;
			const bool exists = ModEditor::getFiles(toText(mod))->contains(toText(path));
			const bool isObject = path.starts_with("lang/") || path == "rules.json" || path == "touch.json" || path == "menus.json";
			if (exists || attempt("Created", [&] {
					ModEditor::write(toText(mod), toText(path), path.ends_with(".json") ? isObject ? u"{\n}\n"_s : u"[\n]\n"_s : u"\n"_s);
				})) {
				open(path);
				ImGui::CloseCurrentPopup();
			}
		}
		if (failed)
			ImGui::TextColored(ImVec4(1, .4f, .4f, 1), "%s", message.c_str());
		ImGui::EndPopup();
	}
	ImGui::SameLine();
	ImGui::BeginDisabled(!isChanged());
	const bool shortcut = ImGui::IsWindowFocused(ImGuiFocusedFlags_RootAndChildWindows) && ImGui::GetIO().KeyCtrl && ImGui::IsKeyPressed(ImGuiKey_S, false);
	if (ImGui::Button("Save") || (shortcut && isChanged()))
		save();
	ImGui::SetItemTooltip("Ctrl+S. The game loads the mod again. If it has things for the world, the world is saved and opened again.");
	ImGui::SameLine();
	if (ImGui::Button("Undo all")) {
		text = savedText;
	}
	ImGui::EndDisabled();

	ImGui::InputTextMultiline("##text", text.data(), text.capacity() + 1, ImVec2(-FLT_MIN, -FLT_MIN),
		ImGuiInputTextFlags_AllowTabInput | ImGuiInputTextFlags_CallbackResize, resize, &text);
}

void ModEditorPanel::drawCommonFields() {
	ImGui::PushItemWidth(ImGui::GetFontSize() * 18);
	ImGui::InputTextWithHint("Name", "small letters, like ruby sword", name, sizeof(name));
	ImGui::InputTextWithHint("Title", "what players see, or empty", title, sizeof(title));
	ImGui::ColorEdit3("Color of the first picture", color, ImGuiColorEditFlags_NoInputs);
	ImGui::SetItemTooltip("Paint over the picture in the folder textures of the mod later.");
}

void ModEditorPanel::drawItemForm() {
	drawCommonFields();
	ImGui::Combo("Type", &itemType, ITEM_TYPES, IM_ARRAYSIZE(ITEM_TYPES));
	if (itemType == 1)
		ImGui::SliderInt("Feeds", &item.feed, 1, 10);
	if (itemType == 2)
		ImGui::SliderInt("Armor", &item.armor, 1, 100);
	if (itemType == 3) {
		ImGui::Combo("Tool", &itemTool, TOOLS, IM_ARRAYSIZE(TOOLS));
		ImGui::SliderInt("More damage", &item.attack, 0, 100);
	}
	if (itemType >= 2)
		ImGui::SliderInt("Level", &item.level, itemType == 2 ? 1 : 0, itemType == 2 ? 10 : 4);
	ImGui::PopItemWidth();
	if (ImGui::Button("Add the item")) {
		item.name = toText(name);
		item.title = toText(title);
		item.type = toText(ITEM_TYPES[itemType]);
		item.tool = toText(TOOLS[itemTool]);
		item.color = readColor();
		if (attempt("Added. The panel Items can give it to you.", [&] { ModEditor::add(toText(mod), item); }))
			loadAgain();
	}
}

void ModEditorPanel::drawTileForm() {
	drawCommonFields();
	ImGui::Checkbox("Solid", &tile.solid);
	ImGui::SameLine();
	ImGui::Checkbox("With an item that places it", &tile.withItem);
	ImGui::SliderInt("Light", &tile.light, 0, 15);
	ImGui::SliderInt("Health", &tile.health, 1, 1000, "%d", ImGuiSliderFlags_Logarithmic);
	ImGui::Combo("Tool", &tileTool, "any\0shovel\0hoe\0sword\0pickaxe\0axe\0");
	ImGui::InputTextWithHint("Behind", "a block of the game, or empty", behind, sizeof(behind));
	ImGui::PopItemWidth();
	if (ImGui::Button("Add the block")) {
		tile.name = toText(name);
		tile.title = toText(title);
		tile.tool = tileTool == 0 ? u""_s : toText(TOOLS[tileTool - 1]);
		tile.behind = toText(behind);
		tile.color = readColor();
		if (attempt("Added. Its item is in the panel Items, and the block in Blocks.", [&] { ModEditor::add(toText(mod), tile); }))
			loadAgain();
	}
}

void ModEditorPanel::drawCreatureForm() {
	drawCommonFields();
	ImGui::SliderInt("Health", &creature.health, 1, 10000, "%d", ImGuiSliderFlags_Logarithmic);
	ImGui::SliderInt("Speed", &creature.speed, 0, 4);
	ImGui::SliderInt("Damage by touching", &creature.touchDamage, 0, 50);
	ImGui::Combo("Size", &creatureSize, SIZES, IM_ARRAYSIZE(SIZES));
	ImGui::InputTextWithHint("Drops", "an item, or empty", drop, sizeof(drop));
	ImGui::PopItemWidth();
	ImGui::Checkbox("Boss", &creature.boss);
	ImGui::SameLine();
	ImGui::Checkbox("With a script that follows players", &creature.withScript);
	ImGui::BeginDisabled(creature.boss);
	ImGui::TextUnformatted("Appears by itself:");
	for (auto [label, value] : {std::pair {"sky", &creature.sky}, {"surface", &creature.surface}, {"caves", &creature.caves}, {"dungeon", &creature.dungeon}}) {
		ImGui::SameLine();
		ImGui::Checkbox(label, value);
	}
	ImGui::SetNextItemWidth(ImGui::GetFontSize() * 12);
	ImGui::SliderInt("How often", &creature.chance, 1, 100);
	ImGui::EndDisabled();
	if (ImGui::Button("Add the creature")) {
		creature.name = toText(name);
		creature.title = toText(title);
		creature.drop = toText(drop);
		creature.size = (creatureSize + 1) * 16;
		creature.color = readColor();
		if (attempt("Added. The panel Creatures can create it.", [&] { ModEditor::add(toText(mod), creature); }))
			loadAgain();
	}
}

void ModEditorPanel::draw(SDL_Renderer*) {
	drawChoice();
	if (mod.empty()) {
		ImGui::TextWrapped("Choose a mod of the folder %s, or create one.", ContentMods::getFolder()->getPath().toUtf8().c_str());
		return;
	}
	for (ContentMod* loaded : *ContentMods::getAll()) {
		if (loaded->file == nullptr || loaded->file->getName().toUtf8() != mod)
			continue;
		if (!loaded->error.isEmpty()) {
			ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1, .4f, .4f, 1));
			ImGui::TextWrapped("%s", loaded->error.toUtf8().c_str());
			ImGui::PopStyleColor();
		} else if (!loaded->enabled) {
			ImGui::TextDisabled("This mod is off. Turn it on in Options, Mods.");
		}
	}
	if (!message.empty())
		ImGui::TextColored(failed ? ImVec4(1, .4f, .4f, 1) : ImVec4(.5f, .9f, .5f, 1), "%s", message.c_str());
	if (!ImGui::BeginTabBar("parts"))
		return;
	if (ImGui::BeginTabItem(isChanged() ? "Files *###files" : "Files###files")) {
		drawFile();
		ImGui::EndTabItem();
	}
	ImGui::BeginDisabled(isChanged()); // The forms write into the same files.
	auto drawTab = [&](const char* label, void (ModEditorPanel::*drawForm)()) {
		if (!ImGui::BeginTabItem(label))
			return;
		if (ImGui::BeginChild("form"))
			(this->*drawForm)();
		ImGui::EndChild();
		ImGui::EndTabItem();
	};
	const std::string before = message;
	drawTab("New item", &ModEditorPanel::drawItemForm);
	drawTab("New block", &ModEditorPanel::drawTileForm);
	drawTab("New creature", &ModEditorPanel::drawCreatureForm);
	ImGui::EndDisabled();
	ImGui::EndTabBar();
	if (message != before && !failed && !file.empty()) { // A form changed the files.
		const std::string kept = message;
		open(file);
		message = kept;
	}
}

} // namespace dev
