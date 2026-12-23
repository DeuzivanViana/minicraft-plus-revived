#include "dev/panels/SpritesPanel.h"

#include "minicraft/core/Renderer.h"
#include "minicraft/gfx/MinicraftImage.h"

#include <SDL3/SDL.h>
#include <algorithm>
#include <imgui.h>
#include <string>
#include <vector>

namespace dev {

using namespace minicraft;

void SpritesPanel::draw(SDL_Renderer* renderer) {
	ImGui::SetNextItemWidth(ImGui::GetFontSize() * 8);
	if (ImGui::Combo("##type", &type, "Items\0Interface\0Blocks\0Entities\0"))
		selected = 0;
	SpriteLinker::SpriteType* sheetType = SpriteLinker::SpriteType::values()[type];
	std::vector<std::string> names;
	for (const String& key : *Renderer::spriteLinker->getSheetKeys(sheetType))
		names.push_back(key.toUtf8());
	std::sort(names.begin(), names.end());
	if (names.empty())
		return;
	selected = Math::min(selected, static_cast<int>(names.size()) - 1);

	ImGui::SameLine();
	ImGui::SetNextItemWidth(ImGui::GetFontSize() * 8);
	ImGui::SliderFloat("Zoom", &zoom, 1, 16, "%.0fx");
	if (ImGui::BeginChild("sheets", ImVec2(ImGui::GetFontSize() * 13, 0), ImGuiChildFlags_Borders)) {
		for (int i = 0; i < static_cast<int>(names.size()); i++) {
			if (ImGui::Selectable(names[static_cast<std::size_t>(i)].c_str(), i == selected))
				selected = i;
		}
	}
	ImGui::EndChild();
	ImGui::SameLine();

	MinicraftImage* sheet = Renderer::spriteLinker->getSheet(sheetType, String::fromUtf8(names[static_cast<std::size_t>(selected)]));
	if (sheet != nullptr && sheet != shown) {
		if (texture)
			SDL_DestroyTexture(texture);
		texture = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STATIC, sheet->width, sheet->height);
		std::vector<Uint32> pixels(static_cast<std::size_t>(sheet->width * sheet->height));
		for (std::size_t i = 0; i < pixels.size(); i++) {
			auto color = static_cast<Uint32>(sheet->pixels[static_cast<int>(i)]);
			// The game uses the highest bits only to tell whether a pixel is transparent.
			pixels[i] = color >> 24 ? color | 0xFF000000u : 0;
		}
		SDL_UpdateTexture(texture, nullptr, pixels.data(), sheet->width * 4);
		SDL_SetTextureBlendMode(texture, SDL_BLENDMODE_BLEND);
		SDL_SetTextureScaleMode(texture, SDL_SCALEMODE_NEAREST);
		shown = sheet;
	}
	if (ImGui::BeginChild("sheet", ImVec2(0, 0), ImGuiChildFlags_Borders, ImGuiWindowFlags_HorizontalScrollbar) && texture && shown) {
		ImGui::Text("%d x %d pixels", shown->width, shown->height);
		ImGui::Image(static_cast<ImTextureID>(reinterpret_cast<intptr_t>(texture)),
			ImVec2(static_cast<float>(shown->width) * zoom, static_cast<float>(shown->height) * zoom));
	}
	ImGui::EndChild();
}

} // namespace dev
