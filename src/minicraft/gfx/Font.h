#pragma once

#include "runtime/Runtime.h"

namespace minicraft {

class FontStyle;
class Screen;

class Font : public Object {
	// These are all the characters that will be translated to the screen. (The spaces are important)
	static constexpr String chars =
		u"ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789.,!?'\"-+=/\\%()<>:;^@ÁÉÍÓÚÑ¿¡ÃÊÇÔÕĞÇÜİÖŞÆØÅŰŐ[]#|{}_АБВГДЕЁЖЗИЙКЛМНОПРСТУФХЦЧШЩЪЫЬЭЮЯÀÂÄÈÎÌÏÒÙÛÝ*«»£$&€§ªºabcdefghijklmnopqrstuvwxyzáàãâäéèêëíìîïóòõôöúùûüçñýÿабвгдеёжзийклмнопрстуфхцчшщъыьэюяışő✓"_s;

public:
	/* The order of the letters in the chars string is represented in the order that they appear in the sprite-sheet. */
	static void draw(String msg, Screen* screen, int x, int y);

	/**
	 * Draws the message to the x & y coordinates on the screen.
	 */
	static void draw(String msg, Screen* screen, int x, int y, int whiteTint);
	static void drawColor(String message, Screen* screen, int x, int y);
	static void drawBackground(String msg, Screen* screen, int x, int y);
	static void drawBackground(String msg, Screen* screen, int x, int y, int whiteTint);
	static int textWidth(String text);

private:
	// Source: Apache commons-lang lang3 StringUtils
	static int countMatches(String str, char16_t ch);

public:
	static int textWidth(Array<String> para);
	static int textHeight();
	static void drawCentered(String msg, Screen* screen, int y, int color);

	/// note: the y centering values in the FontStyle object will be used as a paragraph y centering value instead.
	static void drawParagraph(String para, Screen* screen, FontStyle* style, int lineSpacing);
	static void drawParagraph(String para, Screen* screen, int w, int h, FontStyle* style, int lineSpacing);

	/// all the other drawParagraph() methods end up calling this one.
	static void drawParagraph(List<String>* lines, Screen* screen, FontStyle* style, int lineSpacing);
	static void drawParagraph(Screen* screen, FontStyle* style, int lineSpacing, Array<String> lines);
	static Array<String> getLines(String para, int w, int h, int lineSpacing);
	static Array<String> getLines(String para, int w, int h, int lineSpacing, bool keepEmptyRemainder);

private:
	// this returns the position index at which the given string should be split so that the first part is the longest line possible.
	// note, the index returned is exclusive; it should not be included in the line.
	static int getLine(String text, int maxWidth);
};

} // namespace minicraft
