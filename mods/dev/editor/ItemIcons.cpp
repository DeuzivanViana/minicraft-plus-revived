#include "dev/editor/ItemIcons.h"

#include "minicraft/gfx/MinicraftImage.h"
#include "minicraft/gfx/Sprite.h"
#include "minicraft/gfx/SpriteLinker.h"
#include "minicraft/item/Item.h"

#include <SDL3/SDL.h>
#include <imgui.h>
#include <vector>

namespace dev {

using namespace minicraft;

void ItemIcons::load(SDL_Renderer* renderer, ArrayList<Item*>* items) {
	if (texture)
		SDL_DestroyTexture(texture);
	rows = (items->size() + COLUMNS - 1) / COLUMNS;
	const int width = COLUMNS * SIZE;
	std::vector<Uint32> pixels(static_cast<std::size_t>(width * rows * SIZE));
	for (int i = 0; i < items->size(); i++) {
		SpriteLinker::LinkedSprite* linked = items->get(i)->sprite;
		Sprite* sprite = linked ? linked->getSprite() : nullptr;
		if (!sprite || sprite->spritePixels.length == 0)
			continue;
		Sprite::Px* part = sprite->spritePixels[0][0];
		if (!part->sheet)
			continue;
		for (int y = 0; y < SIZE; y++) {
			for (int x = 0; x < SIZE; x++) {
				int color = part->sheet->pixels[part->x * SIZE + x + (part->y * SIZE + y) * part->sheet->width];
				if (color >> 24 == 0)
					continue; // Transparent
				int target = i % COLUMNS * SIZE + x + (i / COLUMNS * SIZE + y) * width;
				pixels[static_cast<std::size_t>(target)] = 0xFF000000u | (static_cast<Uint32>(color) & 0xFFFFFFu);
			}
		}
	}
	texture = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STATIC, width, rows * SIZE);
	if (!texture)
		return;
	SDL_UpdateTexture(texture, nullptr, pixels.data(), width * 4);
	SDL_SetTextureBlendMode(texture, SDL_BLENDMODE_BLEND);
}

bool ItemIcons::drawButton(int index, float size, bool selected) {
	if (!texture)
		return ImGui::Button("?", ImVec2(size, size));
	ImVec2 cell(1.f / COLUMNS, 1.f / static_cast<float>(rows));
	ImVec2 start(static_cast<float>(index % COLUMNS) * cell.x, static_cast<float>(index / COLUMNS) * cell.y);
	// ImGui smooths textures by default, which would blur the sprites.
	SDL_SetTextureScaleMode(texture, SDL_SCALEMODE_NEAREST);
	ImVec4 background = selected ? ImVec4(.8f, .6f, .1f, 1) : ImVec4(0, 0, 0, 0);
	return ImGui::ImageButton("icon", static_cast<ImTextureID>(reinterpret_cast<intptr_t>(texture)), ImVec2(size, size), start,
		ImVec2(start.x + cell.x, start.y + cell.y), background);
}

} // namespace dev
