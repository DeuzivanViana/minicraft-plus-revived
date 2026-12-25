#pragma once

#include "minicraft/touch/TouchLayout.h"
#include "runtime/Json.h"
#include "runtime/Runtime.h"

namespace minicraft {

/** Where a mod wants the touch buttons, and which buttons it adds. See docs/modding-interface.md for the format of `touch.json`. */
class TouchArrangement : public Object {
public:
	/** A button that is not one of the game. */
	class Extra : public Object {
	public:
		String action; // For `InputHandler`
		String icon;   // The name of an item, or null
		String label;
	};

	/** One of the two settings of the player. A mod can leave one as it is in the game. */
	struct Side {
		bool isGiven = false;
		TouchLayout::Arrangement places;
		Array<Extra*> extras = newArray<Extra*>(0);
	};
	Side fullScreen, sidePanels;

	/**
	 * Throws an `IOException` if a needed button is missing, or if a button would be outside of a small phone or on top of another one.
	 * @param mod The id of the mod, for the names of its keys
	 */
	static TouchArrangement* read(JSONObject* object, String mod);

	const Side& get(TouchLayout::Mode mode) const { return mode == TouchLayout::FullScreen ? fullScreen : sidePanels; }
};

} // namespace minicraft
