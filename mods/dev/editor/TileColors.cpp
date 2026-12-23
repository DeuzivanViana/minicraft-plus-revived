#include "dev/editor/TileColors.h"

#include "minicraft/gfx/Screen.h"
#include "minicraft/level/Level.h"
#include "minicraft/level/tile/Tile.h"
#include "platform/Image.h"

#include <unordered_map>

namespace dev {

using namespace minicraft;

static unsigned int measure(Tile* tile, Level* level, int x, int y) {
	static platform::Image* image = new platform::Image(Screen::w, Screen::h);
	static Screen* screen = new Screen(image);
	screen->clear(0);
	screen->setOffset(x * 16, y * 16);
	tile->render(screen, level, x, y);
	screen->flush();

	unsigned int red = 0, green = 0, blue = 0;
	for (int row = 0; row < 16; row++) {
		for (int column = 0; column < 16; column++) {
			auto color = static_cast<unsigned int>(image->getPixels()[row * Screen::w + column]);
			red += color >> 16 & 0xFF;
			green += color >> 8 & 0xFF;
			blue += color & 0xFF;
		}
	}
	return 0xFF000000u | red / 256 << 16 | green / 256 << 8 | blue / 256;
}

unsigned int TileColors::get(Tile* tile, Level* level, int x, int y) {
	// The same block looks different on each level.
	static std::unordered_map<int, unsigned int> colors;
	auto [entry, isNew] = colors.try_emplace(tile->id * 16 + level->depth + 8);
	if (isNew)
		entry->second = measure(tile, level, x, y);
	return entry->second;
}

} // namespace dev
