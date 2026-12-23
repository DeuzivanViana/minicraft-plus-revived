#include "dev/panels/PerformancePanel.h"

#include "dev/game/GameActions.h"
#include "dev/game/Simulation.h"

#include "minicraft/core/Game.h"
#include "minicraft/core/Initializer.h"
#include "minicraft/entity/Entity.h"
#include "minicraft/level/Level.h"

#include <algorithm>
#include <gc.h>
#include <imgui.h>
#include <map>
#include <numeric>
#include <vector>

namespace dev {

using namespace minicraft;

/** Draws a graph with its average and highest value. */
static void drawTimes(const char* name, const float* times, int count, int first) {
	float highest = *std::max_element(times, times + count);
	float average = std::accumulate(times, times + count, 0.f) / static_cast<float>(count);
	ImGui::Text("%s: %.2f ms on average, %.2f ms at most", name, average, highest);
	ImGui::PushID(name);
	ImGui::PlotLines("##graph", times, count, first, nullptr, 0, Math::max(highest, 1.f), ImVec2(-FLT_MIN, ImGui::GetFontSize() * 3));
	ImGui::PopID();
}

void PerformancePanel::draw(SDL_Renderer*) {
	frameTimes[nextFrame] = ImGui::GetIO().DeltaTime * 1000;
	nextFrame = (nextFrame + 1) % HISTORY;
	frames = Math::min(frames + 1, HISTORY);

	if (!ImGui::BeginTable("columns", 2))
		return;
	ImGui::TableNextColumn();
	drawTimes("Frame", frameTimes, frames, frames < HISTORY ? 0 : nextFrame);
	drawTimes("Tick", Simulation::getTickTimes().data(), Simulation::HISTORY, Simulation::getNextTick());

	ImGui::TableNextColumn();
	ImGui::Text("%d frames and %d ticks per second", Initializer::fra, Initializer::tik);
	const double megabyte = 1024 * 1024;
	ImGui::Text("Memory of the game: %.1f of %.1f MB", static_cast<double>(GC_get_heap_size() - GC_get_free_bytes()) / megabyte,
		static_cast<double>(GC_get_heap_size()) / megabyte);
	ImGui::Text("Cleanings of the memory: %lu", static_cast<unsigned long>(GC_get_gc_no()));
	ImGui::SameLine();
	if (ImGui::SmallButton("Clean now"))
		GC_gcollect();

	if (GameActions::isWorldOpen()) {
		std::map<std::string, int> counts;
		Array<Entity*> entities = Game::levels[Game::currentLevel]->getEntityArray();
		for (Entity* entity : entities)
			counts[Class::of(entity)->getSimpleName().toUtf8()]++;
		std::vector<std::pair<std::string, int>> sorted(counts.begin(), counts.end());
		std::stable_sort(sorted.begin(), sorted.end(), [](const auto& a, const auto& b) { return a.second > b.second; });
		ImGui::SeparatorText("Entities");
		ImGui::Text("%d in total", entities.length);
		for (const auto& [name, count] : sorted)
			ImGui::Text("%5d %s", count, name.c_str());
	}
	ImGui::EndTable();
}

} // namespace dev
