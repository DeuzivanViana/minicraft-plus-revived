#include "dev/panels/LogPanel.h"

#include "dev/game/LogHistory.h"

namespace dev {

void LogPanel::draw(SDL_Renderer*) {
	ImGui::SetNextItemWidth(ImGui::GetFontSize() * 7);
	ImGui::Combo("##level", &minimumLevel, "Trace\0Debug\0Info\0Warnings\0Errors\0");
	ImGui::SameLine();
	ImGui::SetNextItemWidth(ImGui::GetFontSize() * 14);
	ImGui::InputTextWithHint("##filter", "Search messages", filter.InputBuf, IM_ARRAYSIZE(filter.InputBuf));
	filter.Build();
	ImGui::SameLine();
	const bool copy = ImGui::Button("Copy");
	ImGui::SameLine();
	if (ImGui::Button("Clear"))
		LogHistory::clear();

	if (ImGui::BeginChild("messages", ImVec2(0, 0), ImGuiChildFlags_Borders, ImGuiWindowFlags_HorizontalScrollbar)) {
		const ImVec4 colors[] = {
			ImVec4(.5f, .5f, .5f, 1), ImVec4(.6f, .75f, .9f, 1), ImVec4(1, 1, 1, 1), ImVec4(1, .8f, .3f, 1), ImVec4(1, .4f, .4f, 1)};
		if (copy)
			ImGui::LogToClipboard();
		LogHistory::read([&](const std::deque<LogHistory::Entry>& entries) {
			for (const LogHistory::Entry& entry : entries) {
				if (entry.level < minimumLevel || !filter.PassFilter(entry.text.c_str()))
					continue;
				ImGui::PushStyleColor(ImGuiCol_Text, colors[entry.level]);
				ImGui::TextUnformatted(entry.text.c_str());
				ImGui::PopStyleColor();
			}
		});
		if (copy)
			ImGui::LogFinish();
		// Follows new messages, unless the user scrolled up.
		if (ImGui::GetScrollY() >= ImGui::GetScrollMaxY())
			ImGui::SetScrollHereY(1);
	}
	ImGui::EndChild();
}

} // namespace dev
