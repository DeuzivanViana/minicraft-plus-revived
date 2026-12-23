#pragma once

#include "dev/Runtime.h"

#include <imgui.h>

struct SDL_FRect;

namespace dev {

class Selection;

/** The area of the window that shows the game, and what is drawn over it. */
class WorldView : public Object {
	ImVec2 roomPosition, roomSize; // The part of the window that is free of panels
	ImVec2 position, size;         // The part of it that the game fills

public:
	bool hitboxes = false, names = false, light = false, solidBlocks = false, blockGrid = false, chunkGrid = false;

	void setRoom(ImVec2 newPosition, ImVec2 newSize);
	/** Fits the game into the free part of the window. */
	void place(SDL_FRect& area);

	/** Converts between the window and pixels of the world. */
	ImVec2 toWindow(int worldX, int worldY);
	void toWorld(ImVec2 point, int& worldX, int& worldY);
	bool contains(ImVec2 point);

	/** Returns what drawings over the game must use. They are cut at its edges. */
	ImDrawList* beginDrawing();
	void endDrawing();

	void drawMenu();
	void draw(Selection* selection);

private:
	float getScale();
	void drawGrid(ImDrawList* list, int step, ImU32 color);
};

} // namespace dev
