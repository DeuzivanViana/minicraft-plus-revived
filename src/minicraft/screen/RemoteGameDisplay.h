#pragma once

#include "minicraft/screen/Display.h"

namespace minicraft {

/** The game of a host, as its guest sees it. It behaves like the running game, not like a menu. */
class RemoteGameDisplay : public Display {
public:
	RemoteGameDisplay();
	void init(Display* parent) override;
	void tick(InputHandler* input) override;
	void render(Screen* screen) override;

	Array<TouchAction*> getTouchActions() override;
	String tap(int x, int y) override;
	void scroll(int rows) override;
	bool usesPointer() override;
	void pointer(const Pointer& pointer) override;
	int getTouchRowHeight() override;
	bool isTyping() override;
	int getTypingBottom() override;
	bool coversWideScreen() override { return true; }
	Object* getTouchTarget() override;
};

} // namespace minicraft
