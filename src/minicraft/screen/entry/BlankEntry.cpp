#include "minicraft/screen/entry/BlankEntry.h"

#include "minicraft/core/io/InputHandler.h"
#include "minicraft/gfx/MinicraftImage.h"
#include "minicraft/gfx/Screen.h"

namespace minicraft {

BlankEntry::BlankEntry() {
	setSelectable(false);
}

void BlankEntry::tick(InputHandler* input) {}

void BlankEntry::render(Screen* screen, int x, int y, bool isSelected) {}

int BlankEntry::getWidth() {
	return MinicraftImage::boxWidth;
}

String BlankEntry::toString() {
	return u" "_s;
}

} // namespace minicraft
