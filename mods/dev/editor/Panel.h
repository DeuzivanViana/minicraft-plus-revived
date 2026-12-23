#pragma once

#include "dev/Runtime.h"

struct SDL_Renderer;

namespace dev {

/** A window of the editor. */
class Panel : public Object {
public:
	/** Where a panel is until the user moves it. */
	enum Place { LEFT, RIGHT, RIGHT_BOTTOM, BOTTOM };

	bool visible = true;

	virtual const char* getTitle() = 0;
	virtual Place getPlace() = 0;
	/** Returns whether the panel only works while a world is being played. */
	virtual bool needsWorld() { return true; }
	virtual void draw(SDL_Renderer* renderer) = 0;
};

} // namespace dev
