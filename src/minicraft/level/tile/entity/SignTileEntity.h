#pragma once

#include "minicraft/entity/Entity.h"
#include "runtime/Runtime.h"

namespace minicraft {

class Screen;

class SignTileEntity : public Entity {
	/** Shows or hides the text for the player whose turn it is. */
	void showTo();

public:
	SignTileEntity();
	void render(Screen* screen) override;
	bool isSolid() override;
	void tick() override;
};

} // namespace minicraft
