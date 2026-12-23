#pragma once

#include "minicraft/screen/Menu.h"
#include "runtime/Runtime.h"

namespace minicraft {

class InputHandler;
class Level;

class SignDisplayMenu : public Menu {
	int levelDepth = 0;
	int x = 0;
	int y = 0;

public:
	SignDisplayMenu(Level* level, int x, int y);

	/** Checks if this sign's coordinates differ from the given ones. */
	bool differsFrom(int levelDepth, int x, int y);

	/** Checks if this sign's coordinates match the given ones. */
	bool matches(int levelDepth, int x, int y);
	void tick(InputHandler* input) override;
};

} // namespace minicraft
