#pragma once

#include "runtime/Runtime.h"

namespace minicraft {

class Point;
class Rectangle;
class RelPos;
class Screen;

class FontStyle : public Object {
	/// this specifies the x and y offsets for each binary value in the "shadow location byte", and is what causes each value to progress in a circle.
	static Array<int> shadowPosMap;
	/**
	 * The shadowing technique uses binary strings to specify where to outline a string of text. It was going to be a straight byte, since there are 8 positions, but since it's going to be a string anyway, I decided to make it accept a string.
	 * Each position is specified fairly simply: it goes clockwise, starting from the top. Then it goes top right, right, bottom right, bottom, etc. up to top left. It's kind of like a compass, with a position for N, NE, E, etc.
	 * For an example, for the default shadow, the string is "00010000". though, becuase of the way it's designed, the trailing zeros may be dropped, so it could just be "0001". This doesn't quite read like binary, but it doesn't have to, so whatever. :P
	 */
	int mainColor = 0;
	int shadowColor = 0;
	String shadowType;
	Point* anchor = nullptr;
	RelPos* relTextPos = nullptr; // Aligns the complete block of text with the anchor.

	// Used only when drawing paragraphs:
	RelPos* relLinePos =
		nullptr; // When setup for a paragraph with multiple lines, this determines the alignment of each line within the bounds of the paragraph.
	Array<String> configuredPara;
	Rectangle* paraBounds = nullptr;
	int padX = 0;
	int padY = 0;

public:
	FontStyle();
	explicit FontStyle(int mainColor);

	// TODO make a constructor that takes another FontStyle and just copies all the protected fields.

	/// Actually draws the text.
	void draw(String msg, Screen* screen);
	void configureForParagraph(Array<String> para, int spacing);
	void setupParagraphLine(Array<String> para, int line, int spacing);
	void drawParagraphLine(Array<String> para, int line, int spacing, Screen* screen);

	/* -- All the font modifier methods are below. They all return the current FontStyle instance for chaining. -- */

	/**
	 * Sets the color of the text itself.
	 */
	FontStyle* setColor(int col);

	/**
	 * sets the x position of the text anchor. This causes the text to be left-justified, if alignment is reset.
	 */
	FontStyle* setXPos(int pos);
	FontStyle* setXPos(int pos, bool resetAlignment);

	/**
	 * sets the y position of the text anchor. This sets the y pos to be the top of the block, if alignment is reset.
	 */
	FontStyle* setYPos(int pos);
	FontStyle* setYPos(int pos, bool resetAlignment);
	FontStyle* setAnchor(int x, int y);

	/**
	 * Sets the position of the text box relative to the anchor.
	 */
	FontStyle* setRelTextPos(RelPos* relPos);
	FontStyle* setRelTextPos(RelPos* relPos, bool setBoth);

	/**
	 * Sets the position of a paragraph of text relative to the anchor.
	 */
	FontStyle* setRelLinePos(RelPos* relPos);

	/**
	 * This enables text shadowing, and sets the shadow color and type. It is a convenience method that offers a preset for text outlines, and a single shadow in a standard direction.
	 */
	FontStyle* setShadowType(int color, bool full);

	/**
	 * This is what acutally sets the values described above. It also allows custom shadows.
	 */
	FontStyle* setShadowType(int color, String type);
	int getColor();

	/** Runs the static initializers of this class once. */
	static void initClass();
};

} // namespace minicraft
