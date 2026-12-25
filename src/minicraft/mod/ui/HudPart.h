#pragma once

namespace minicraft {

/** A part of the status display, which a mod can move or hide. It is where the game draws it while this object exists. */
class HudPart {
	bool visible = true;

public:
	explicit HudPart(const char* name);
	~HudPart();
	HudPart(const HudPart&) = delete;
	HudPart& operator=(const HudPart&) = delete;
	bool isVisible() const { return visible; }
};

} // namespace minicraft
