#pragma once

#include "minicraft/screen/entry/ListEntry.h"
#include "runtime/Runtime.h"

namespace minicraft {

class InputHandler;
class Screen;

class BlankEntry : public ListEntry {
public:
	BlankEntry();
	void tick(InputHandler* input) override;
	void render(Screen* screen, int x, int y, bool isSelected) override;
	int getWidth() override;
	String toString() override;
	using ListEntry::render;
};

} // namespace minicraft
