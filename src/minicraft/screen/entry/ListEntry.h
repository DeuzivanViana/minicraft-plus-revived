#pragma once

#include "runtime/Runtime.h"

namespace minicraft {

class InputHandler;
class Screen;

class ListEntry : public Object {
public:
	static int COL_UNSLCT;
	static int COL_SLCT;

private:
	bool selectable = true;
	bool visible = true;

public:
	/**
	 * Ticks the entry. Used to handle input from the InputHandler
	 * @param input InputHandler used to get player input.
	 */
	virtual void tick(InputHandler* input) = 0;
	void render(Screen* screen, int x, int y, bool isSelected, String contain, int containColor);

	/**
	 * Renders the entry to the given screen.
	 * Coordinate origin is in the top left corner of the entry space.
	 * @param screen Screen to render the entry to
	 * @param x X coordinate
	 * @param y Y coordinate
	 * @param isSelected true if the entry is selected, false otherwise
	 */
	virtual void render(Screen* screen, int x, int y, bool isSelected);

	/**
	 * Returns the current color depending on if the entry is selected.
	 * @param isSelected true if the entry is selected, false otherwise
	 * @return the current entry color
	 */
	virtual int getColor(bool isSelected);

	/**
	 * Calculates the width of the entry.
	 * @return the entry's width
	 */
	virtual int getWidth();

	/**
	 * Calculates the height of the entry.
	 * @return the entry's height
	 */
	static int getHeight();

	/**
	 * Determines if this entry can be selected.
	 * @return true if it is visible and can be selected, false otherwise.
	 */
	bool isSelectable();

	/**
	 * Returns whether the entry is visible or not.
	 * @return true if the entry is visible, false otherwise
	 */
	bool isVisible();

	/**
	 * Changes if the entry can be selected or not.
	 * @param selectable true if the entry can be selected, false if not
	 */
	void setSelectable(bool selectable);

	/**
	 * Changes if the entry is visible or not.
	 * @param visible true if the entry should be visible, false if not
	 */
	void setVisible(bool visible);
	String toString() override = 0;

	/** Runs the static initializers of this class once. */
	static void initClass();
};

} // namespace minicraft
