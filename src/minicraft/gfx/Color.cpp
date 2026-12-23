#include "minicraft/gfx/Color.h"

namespace minicraft {

int Color::TRANSPARENT = 0;
int Color::WHITE = 0;
int Color::GRAY = 0;
int Color::DARK_GRAY = 0;
int Color::BLACK = 0;
int Color::RED = 0;
int Color::GREEN = 0;
int Color::BLUE = 0;
int Color::YELLOW = 0;
int Color::MAGENTA = 0;
int Color::CYAN = 0;
String Color::TRANSPARENT_CODE;
String Color::WHITE_CODE;
String Color::GRAY_CODE;
String Color::DARK_GRAY_CODE;
String Color::BLACK_CODE;
String Color::RED_CODE;
String Color::GREEN_CODE;
String Color::BLUE_CODE;
String Color::YELLOW_CODE;
String Color::MAGENTA_CODE;
String Color::CYAN_CODE;

void Color::initClass() {
	static bool initialized = false;
	if (initialized)
		return;
	initialized = true;

	TRANSPARENT = Color::get(0, 0);
	WHITE = Color::get(1, 255);
	GRAY = Color::get(1, 153);
	DARK_GRAY = Color::get(1, 51);
	BLACK = Color::get(1, 0);
	RED = Color::get(1, 198, 44, 44);
	GREEN = Color::get(1, 77, 212, 77);
	BLUE = Color::get(1, 32, 32, 136);
	YELLOW = Color::get(1, 255, 255, 0);
	MAGENTA = Color::get(1, 255, 0, 255);
	CYAN = Color::get(1, 90, 204, 204);
	TRANSPARENT_CODE = Color::toStringCode(TRANSPARENT);
	WHITE_CODE = Color::toStringCode(WHITE);
	GRAY_CODE = Color::toStringCode(GRAY);
	DARK_GRAY_CODE = Color::toStringCode(DARK_GRAY);
	BLACK_CODE = Color::toStringCode(BLACK);
	RED_CODE = Color::toStringCode(RED);
	GREEN_CODE = Color::toStringCode(GREEN);
	BLUE_CODE = Color::toStringCode(BLUE);
	YELLOW_CODE = Color::toStringCode(YELLOW);
	MAGENTA_CODE = Color::toStringCode(MAGENTA);
	CYAN_CODE = Color::toStringCode(CYAN);
}

int Color::get(int a, int r, int g, int b) {
	return (a << 24) + (r << 16) + (g << 8) + (b);
}

int Color::get(int a, int copy) {
	return get(a, copy, copy, copy);
}

String Color::toStringCode(int color) {
	return String(Array<char16_t> {COLOR_CHAR, (char16_t)((color >> 24) & 0xFF), (char16_t)((color >> 16) & 0xFF),
		(char16_t)((color >> 8) & 0xFF), (char16_t)(color & 0xFF)});
	// Alpha
	// Red
	// Blue
	// Green
}

int Color::get(String color) {
	// Omit color character if it's present
	int leading = color.length() == 5 ? 1 : 0;
	return Color::get(
		(int)color.charAt(leading), (int)color.charAt(1 + leading), (int)color.charAt(2 + leading), (int)color.charAt(3 + leading));
}

int Color::limit(int num, int min, int max) {
	if (num < min) {
		num = min;
	}
	if (num > max) {
		num = max;
	}
	return num;
}

int Color::rgb(int red, int green, int blue) {
	// rgbInt array -> rgbReadable
	red = limit(red, 0, 250);
	green = limit(green, 0, 250);
	blue = limit(blue, 0, 250);

	return red / 50 * 100 + green / 50 * 10 + blue / 50; // This is: rgbReadable
}

int Color::tint(int color, int amount, bool isSpriteCol) {
	if (isSpriteCol) {
		Array<int> rgbBytes =
			separateEncodedSprite(color); // This just separates the four 8-bit sprite colors; they are still in base-6 added form.
		for (int i = 0; i < rgbBytes.length; i++) {
			rgbBytes[i] = tint(rgbBytes[i], amount);
		}
		return rgbBytes[0] << 24 | rgbBytes[1] << 16 | rgbBytes[2] << 8 | rgbBytes[3]; // This is: rgb4Sprite
	} else {
		return tint(color, amount); // This is: rgbByte
	}
}

int Color::tint(int rgbByte, int amount) {
	if (rgbByte == 255) {
		return 255;
	} // See description of bit shifting above; it will hold the 255 value, not -1

	Array<int> rgb = decodeRGB(rgbByte); // This returns the rgb values as 0-5 numbers.
	for (int i = 0; i < rgb.length; i++) {
		rgb[i] = limit(rgb[i] + amount, 0, 5);
	}

	return rgb[0] * 36 + rgb[1] * 6 + rgb[2]; // This is: rgbByte
}

Array<int> Color::separateEncodedSprite(int rgb4Sprite) {
	return separateEncodedSprite(rgb4Sprite, false);
}

Array<int> Color::separateEncodedSprite(int rgb4Sprite, bool convertToReadable) {
	// The numbers are stored, most to least shifted, as d, c, b, a.
	int a = (rgb4Sprite >> 24) & 0xFF; // See note at top; this is to remove left-hand 1's.
	int b = (rgb4Sprite & 0x00'FF'00'00) >> 16;
	int c = (rgb4Sprite & 0x00'00'FF'00) >> 8;
	int d = (rgb4Sprite & 0x00'00'00'FF);

	if (convertToReadable) {
		// They become rgbReadable
		a = unGet(a);
		b = unGet(b);
		c = unGet(c);
		d = unGet(d);
	} // Else, they are rgbByte

	return Array<int> {a, b, c, d};
}

Array<int> Color::decodeRGB(int rgbByte) {
	int r = (rgbByte / 36) % 6;
	int g = (rgbByte / 6) % 6;
	int b = rgbByte % 6;
	return Array<int> {r, g, b};
}

int Color::unGet(int rgbByte) {
	// rgbByte -> rgbReadable
	Array<int> cols = decodeRGB(rgbByte);
	return cols[0] * 100 + cols[1] * 10 + cols[2];
}

int Color::upgrade(int rgbMinicraft) {
	return rgbMinicraft & 0xFF'FF'FF;
}

int Color::tintColor(int rgbInt, int amount) {
	if (rgbInt < 0) {
		return rgbInt;
	} // This is "transparent".

	Array<int> comps = decodeRGBColor(rgbInt);

	for (int i = 0; i < comps.length; i++) {
		comps[i] = limit(comps[i] + amount, 0, 255);
	}

	return comps[0] << 16 | comps[1] << 8 | comps[2];
}

Array<int> Color::decodeRGBColor(int rgbInt) {
	int r = (rgbInt & 0xFF'00'00) >> 16;
	int g = (rgbInt & 0x00'FF'00) >> 8;
	int b = (rgbInt & 0x00'00'FF);

	return Array<int> {r, g, b};
}

float Color::getLightnessFromRGB(int color) {
	int r = (color >> 16) & 0xFF;
	int g = (color >> 8) & 0xFF;
	int b = color & 0xFF;
	return (Math::max(Math::max(r, g), b) + Math::min(Math::min(r, g), b)) / 510.0f;
}

void Color::main(Array<String> args) {
	int r = 0;
	int g = 0;
	int b = 0;

	r = Integer::parseInt(args[0]);
	g = Integer::parseInt(args[1]);
	b = Integer::parseInt(args[2]);

	System::out->println(rgb(r, g, b));
}

String Color::toString(int col) {
	return Arrays::toString(Color::separateEncodedSprite(col, true));
}

} // namespace minicraft
