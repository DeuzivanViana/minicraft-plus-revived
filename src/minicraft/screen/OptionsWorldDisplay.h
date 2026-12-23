#pragma once

#include "minicraft/screen/Display.h"
#include "runtime/Runtime.h"

namespace minicraft {

class InputHandler;
class ListEntry;

class OptionsWorldDisplay : public Display {
	bool prevHwaValue = false;

public:
	OptionsWorldDisplay();
	void tick(InputHandler* input) override;

private:
	List<ListEntry*>* getEntries();

public:
	void onExit() override;
};

} // namespace minicraft
