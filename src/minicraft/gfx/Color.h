#pragma once

#include "runtime/Runtime.h"

namespace minicraft {

class Color : public Object {
public:
	/* To explain this class, you have to know how Bit-Shifting works.
	David made a small post, so go here if you don't already know: http://minicraftforums.com/viewtopic.php?f=9&t=2256

	Note: this class still confuses me a bit, lol. -David

	On bit shifting: the new bits will always be zero, UNLESS it is a negative number aka the left-most bit is 1. Then, shifting right will fill with 1's, it seems.
	 */

	/*
	To provide a method to the madness, all methods ending in "Color" are copies of the methods of the same name without the "Color" part, except they convert the given value to 24bit Java RGB rather than the normal, minicraft 13-bit total RGB.
	Methods containing the word "get" deal with converting the minicraft rgb to something else, and unGet for the other way.

	Another point:

	rgbByte = int using 8 bits to store the r, g, and b.
	rgbInt = int using 24 bits to store r, g, and b, with 8 bits each; this is the classic 0-255 scale for each color component, compacted into one integer variable.
	rgb4Sprite = int using the 4 bytes in an int to store each of the 4 rgbBytes used for coloring a sprite.
	rgbReadable = int representing rgb in a readable decimal format, by having the values 0-5 in the 100s, 10s, and 1s place for r, g, and b respectively.
	rgbMinicraft = int using 12 bits for r, g, and b, 4 bits each, and one for transparency

	So, the methods ending in "Color" deal with rgbInts, while their counterparts deal with rgbBytes.
	 */
	static int TRANSPARENT;
	static int WHITE;
	static int GRAY;
	static int DARK_GRAY;
	static int BLACK;
	static int RED;
	static int GREEN;
	static int BLUE;
	static int YELLOW;
	static int MAGENTA;
	static int CYAN;
	static constexpr char16_t COLOR_CHAR = u'\u00a7';
	static String TRANSPARENT_CODE;
	static String WHITE_CODE;
	static String GRAY_CODE;
	static String DARK_GRAY_CODE;
	static String BLACK_CODE;
	static String RED_CODE;
	static String GREEN_CODE;
	static String BLUE_CODE;
	static String YELLOW_CODE;
	static String MAGENTA_CODE;
	static String CYAN_CODE;

	/**
	 * This returns a minicraftrgb.
	 * a should be between 0-1, r,g,and b should be 0-255
	 */
	static int get(int a, int r, int g, int b);
	static int get(int a, int copy);
	static String toStringCode(int color);
	static int get(String color);

private:
	static int limit(int num, int min, int max);

public:
	// This makes an int that you would pass to the get(a,b,c,d), or get(d), method, from three separate 8-bit r,g,b values.
	static int rgb(int red, int green, int blue);

	/**
	 * This method darkens or lightens a color by the specified amount.
	 */
	static int tint(int color, int amount, bool isSpriteCol);

private:
	static int tint(int rgbByte, int amount);

public:
	/**
	 * seperates a 4-part sprite color (rgb4Sprite) into it's original 4 component colors (which are each rgbBytes)
	 */
	/// Reverse of Color.get(a, b, c, d).
	static Array<int> separateEncodedSprite(int rgb4Sprite);
	static Array<int> separateEncodedSprite(int rgb4Sprite, bool convertToReadable);

	/**
	 * This turns a 216 scale rgb int into a 0-5 scale "concatenated" rgb int. (aka rgbByte -> r/g/b Readables)
	 */
	static Array<int> decodeRGB(int rgbByte);
	static int unGet(int rgbByte);

	/// This turns a 25-bit minicraft color into a 24-bit rgb color.
	static int upgrade(int rgbMinicraft);

protected:
	static int tintColor(int rgbInt, int amount);
	static Array<int> decodeRGBColor(int rgbInt);

public:
	/**
	 * Gets the lightness of the given 24-bit RGB color value.
	 * This is strictly calculated by L from RGB to HSL conversion.
	 * For other formula and method reference: https://stackoverflow.com/a/56678483.
	 * @return lightness, from 0 to 1 floating point number
	 */
	static float getLightnessFromRGB(int color);

	/// This is for color testing.
	static void main(Array<String> args);

	/// For sprite colors
	static String toString(int col);

	/** Runs the static initializers of this class once. */
	static void initClass();
};

} // namespace minicraft
