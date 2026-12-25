#include "dev/editor/Editor.h"

#include "dev/game/GameActions.h"
#include "dev/game/Simulation.h"
#include "dev/game/TileEditor.h"
#include "dev/panels/BlocksPanel.h"
#include "dev/panels/CreaturesPanel.h"
#include "dev/panels/EntitiesPanel.h"
#include "dev/panels/InspectorPanel.h"
#include "dev/panels/ItemsPanel.h"
#include "dev/panels/LogPanel.h"
#include "dev/panels/MapPanel.h"
#include "dev/panels/ModEditorPanel.h"
#include "dev/panels/ModsPanel.h"
#include "dev/panels/PerformancePanel.h"
#include "dev/panels/PlayerPanel.h"
#include "dev/panels/SpritesPanel.h"
#include "dev/panels/WorldPanel.h"

#include "minicraft/core/Initializer.h"
#include "minicraft/core/Updater.h"
#include "minicraft/entity/mob/Player.h"
#include "minicraft/level/Level.h"
#include "minicraft/level/tile/Tile.h"
#include "minicraft/saveload/Save.h"
#include "minicraft/screen/ResourcePackDisplay.h"
#include "minicraft/screen/WorldSelectDisplay.h"

#include <imgui_internal.h> // For the default layout and the bars

namespace dev {

using namespace minicraft;

Editor::Editor() {
	panels->add(new EntitiesPanel(selection));
	panels->add(new WorldPanel());
	panels->add(new PlayerPanel());
	panels->add(new ItemsPanel());
	panels->add(new CreaturesPanel(mouseTool));
	panels->add(new BlocksPanel(mouseTool));
	panels->add(new InspectorPanel(selection));
	panels->add(new MapPanel());
	panels->add(new LogPanel());
	panels->add(new ModsPanel());
	panels->add(new ModEditorPanel());
	panels->add(new PerformancePanel());
	panels->add(new SpritesPanel());
}

void Editor::draw(SDL_Renderer* renderer, bool& open) {
	drawMenuBar(open);
	drawToolbar();
	drawStatusBar();

	ImGuiID dockSpace = ImGui::GetID("editor");
	if (resetLayout || ImGui::DockBuilderGetNode(dockSpace) == nullptr)
		buildLayout(dockSpace);
	resetLayout = false;
	ImGui::DockSpaceOverViewport(dockSpace, nullptr, ImGuiDockNodeFlags_PassthruCentralNode | ImGuiDockNodeFlags_NoDockingOverCentralNode);
	if (ImGuiDockNode* center = ImGui::DockBuilderGetCentralNode(dockSpace))
		view->setRoom(center->Pos, center->Size);

	const bool worldOpen = GameActions::isWorldOpen();
	for (Panel* panel : *panels) {
		if (!panel->visible)
			continue;
		if (ImGui::Begin(panel->getTitle(), &panel->visible)) {
			if (worldOpen || !panel->needsWorld()) {
				panel->draw(renderer);
			} else {
				ImGui::TextWrapped("Create or load a world to use this panel.");
			}
		}
		ImGui::End();
	}

	if (worldOpen) {
		view->draw(selection);
		mouseTool->update(view, selection);
	}
}

void Editor::drawMenuBar(bool& open) {
	if (!ImGui::BeginMainMenuBar())
		return;
	if (ImGui::BeginMenu("World")) {
		if (ImGui::MenuItem("Save", nullptr, false, GameActions::isWorldOpen())) {
			GameActions::run([]() { new Save(WorldSelectDisplay::getWorldName()); });
		}
		if (ImGui::MenuItem("Undo blocks", nullptr, false, TileEditor::canUndo()))
			TileEditor::undo();
		if (ImGui::MenuItem("Reload resources", nullptr, false, GameActions::isWorldOpen())) {
			GameActions::run([]() { ResourcePackDisplay::reloadResources(); });
		}
		ImGui::Separator();
		if (ImGui::MenuItem("Close editor", "F10"))
			open = false;
		ImGui::EndMenu();
	}
	if (ImGui::BeginMenu("View")) {
		view->drawMenu();
		ImGui::EndMenu();
	}
	if (ImGui::BeginMenu("Panels")) {
		for (Panel* panel : *panels)
			ImGui::MenuItem(panel->getTitle(), nullptr, &panel->visible);
		ImGui::Separator();
		if (ImGui::MenuItem("Reset layout")) {
			for (Panel* panel : *panels)
				panel->visible = true;
			resetLayout = true;
		}
		ImGui::EndMenu();
	}
	ImGui::EndMainMenuBar();
}

static constexpr ImGuiWindowFlags BAR_FLAGS = ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoDocking;

void Editor::drawToolbar() {
	float height = ImGui::GetFrameHeight() + ImGui::GetStyle().WindowPadding.y * 2;
	if (ImGui::BeginViewportSideBar("##toolbar", ImGui::GetMainViewport(), ImGuiDir_Up, height, BAR_FLAGS)) {
		const bool paused = Simulation::isPaused();
		float width = ImGui::CalcTextSize("Continue").x + ImGui::GetStyle().FramePadding.x * 2;
		if (ImGui::Button(paused ? "Continue" : "Pause", ImVec2(width, 0)))
			Simulation::setPaused(!paused);
		ImGui::SetItemTooltip("F5");
		ImGui::SameLine();
		if (ImGui::Button("Step"))
			Simulation::step();
		ImGui::SetItemTooltip("Runs one tick (F6)");
		ImGui::SameLine();
		ImGui::SetNextItemWidth(ImGui::GetFontSize() * 8);
		ImGui::SliderFloat("##speed", &Updater::gamespeed, .1f, 20, "Speed %.1fx", ImGuiSliderFlags_Logarithmic);
		ImGui::SameLine();
		if (ImGui::Button("1x"))
			Updater::gamespeed = 1;
		ImGui::SameLine(0, ImGui::GetFontSize() * 1.5f);
		ImGui::AlignTextToFramePadding();
		ImGui::TextDisabled("Tool:");
		mouseTool->drawChoice();
		ImGui::SameLine(0, ImGui::GetFontSize() * 1.5f);
		ImGui::BeginDisabled(!TileEditor::canUndo());
		if (ImGui::Button("Undo"))
			TileEditor::undo();
		ImGui::EndDisabled();
	}
	ImGui::End();
}

void Editor::drawStatusBar() {
	float height = ImGui::GetTextLineHeight() + ImGui::GetStyle().WindowPadding.y * 2;
	if (ImGui::BeginViewportSideBar("##status", ImGui::GetMainViewport(), ImGuiDir_Down, height, BAR_FLAGS)) {
		ImGui::Text("%d fps", Initializer::getCurFps());
		if (GameActions::isWorldOpen()) {
			Player* player = Game::player;
			Level* level = Game::levels[Game::currentLevel];
			int x = player->x >> 4, y = player->y >> 4;
			ImGui::SameLine();
			ImGui::Text("| %s | block %d, %d: %s | time %d%s", Level::getLevelName(level->depth).toUtf8().c_str(), x, y,
				level->getTile(x, y)->name.toUtf8().c_str(), Updater::tickCount, Simulation::isPaused() ? " | paused" : "");
		}
		if (!GameActions::getLastError().empty()) {
			ImGui::SameLine();
			ImGui::TextColored(ImVec4(1, .4f, .4f, 1), "| Failed: %s", GameActions::getLastError().c_str());
		}
	}
	ImGui::End();
}

void Editor::buildLayout(ImGuiID dockSpace) {
	ImGui::DockBuilderRemoveNode(dockSpace);
	ImGui::DockBuilderAddNode(dockSpace, ImGuiDockNodeFlags_DockSpace);
	ImGui::DockBuilderSetNodeSize(dockSpace, ImGui::GetMainViewport()->WorkSize);
	ImGuiID center = dockSpace;
	ImGuiID places[4];
	places[Panel::LEFT] = ImGui::DockBuilderSplitNode(center, ImGuiDir_Left, .24f, nullptr, &center);
	places[Panel::RIGHT] = ImGui::DockBuilderSplitNode(center, ImGuiDir_Right, .32f, nullptr, &center);
	places[Panel::BOTTOM] = ImGui::DockBuilderSplitNode(center, ImGuiDir_Down, .3f, nullptr, &center);
	places[Panel::RIGHT_BOTTOM] = ImGui::DockBuilderSplitNode(places[Panel::RIGHT], ImGuiDir_Down, .4f, nullptr, &places[Panel::RIGHT]);
	for (Panel* panel : *panels)
		ImGui::DockBuilderDockWindow(panel->getTitle(), places[panel->getPlace()]);
	ImGui::DockBuilderFinish(dockSpace);
}

} // namespace dev
