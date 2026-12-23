#pragma once

#include "minicraft/screen/Display.h"
#include "minicraft/screen/Menu.h"
#include "runtime/Runtime.h"

namespace minicraft {

class TouchAction;
class InputHandler;
class KeyInputEntry;
class Screen;

class KeyInputDisplay : public Display {
	static Menu::Builder* builder;
	static Array<KeyInputEntry*> getEntries();
	static HashSet<String>* getDuplicatedMappings();

public:
	KeyInputDisplay();
	void tick(InputHandler* input) override;
	Array<TouchAction*> getTouchActions() override;
	void render(Screen* screen) override;
};

} // namespace minicraft
