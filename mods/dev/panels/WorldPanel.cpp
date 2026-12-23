#include "dev/panels/WorldPanel.h"

#include "dev/game/Cheats.h"
#include "dev/game/GameActions.h"

#include "minicraft/core/Updater.h"
#include "minicraft/core/World.h"
#include "minicraft/core/io/Settings.h"
#include "minicraft/item/Recipe.h"
#include "minicraft/item/Recipes.h"
#include "minicraft/level/Level.h"
#include "minicraft/screen/CraftingDisplay.h"

#include <imgui.h>

namespace dev {

using namespace minicraft;

/** Shows a setting of the world whose values are texts. */
static void drawSetting(const char* label, const String& setting, const String& prefix, std::initializer_list<const char*> names) {
	int current = Settings::getIdx(setting);
	if (!ImGui::BeginCombo(label, names.begin()[current]))
		return;
	for (int i = 0; i < static_cast<int>(names.size()); i++) {
		if (ImGui::Selectable(names.begin()[i], i == current)) {
			String value = prefix + String::fromUtf8(std::string(names.begin()[i])).toLowerCase();
			GameActions::run([=]() { Settings::set(setting, box(value)); });
		}
	}
	ImGui::EndCombo();
}

static void unlockAllRecipes() {
	for (ArrayList<Recipe*>* recipes : {Recipes::craftRecipes, Recipes::workbenchRecipes, Recipes::anvilRecipes, Recipes::ovenRecipes,
			 Recipes::furnaceRecipes, Recipes::enchantRecipes, Recipes::loomRecipes, Recipes::dyeVatRecipes}) {
		for (Recipe* recipe : *recipes)
			CraftingDisplay::unlockRecipe(recipe);
	}
}

void WorldPanel::draw(SDL_Renderer*) {
	ImGui::SeparatorText("Time");
	int time = Updater::tickCount;
	if (ImGui::SliderInt("Time of day", &time, 0, Updater::dayLength - 1))
		GameActions::run([=]() { Updater::setTime(time); });
	const char* times[] = {"Morning", "Day", "Evening", "Night"};
	for (int i = 0; i < 4; i++) {
		if (i)
			ImGui::SameLine();
		if (ImGui::Button(times[i]))
			GameActions::run([=]() { Updater::changeTimeOfDay(Updater::Time::values()[i]); });
	}
	ImGui::Checkbox("Stop the time", &Cheats::stopTime);

	ImGui::SeparatorText("Rules");
	drawSetting("Game mode", u"mode"_s, u"minicraft.settings.mode."_s, {"Survival", "Creative", "Hardcore", "Score"});
	drawSetting("Difficulty", u"diff"_s, u"minicraft.settings.difficulty."_s, {"Easy", "Normal", "Hard"});
	if (ImGui::Button("Unlock all recipes"))
		GameActions::run(unlockAllRecipes);

	ImGui::SeparatorText("Level");
	for (int index : {4, 3, 2, 1, 0, 5}) { // From top to bottom
		String name = Level::getLevelName(World::idxToDepth[index]);
		if (ImGui::RadioButton(name.toUtf8().c_str(), Game::currentLevel == index) && Game::currentLevel != index) {
			GameActions::run([=]() { World::changeLevel(index - Game::currentLevel); });
		}
	}

	ImGui::SeparatorText("World");
	ImGui::Text("Seed: %lld", static_cast<long long>(World::getWorldSeed()));
}

} // namespace dev
