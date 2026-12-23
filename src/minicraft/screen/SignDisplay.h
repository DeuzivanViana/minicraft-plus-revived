#pragma once

#include "minicraft/screen/Display.h"
#include "runtime/Runtime.h"

namespace minicraft {

class ClipboardHandler;
class InputHandler;
class Level;
class OnScreenKeyboardMenu;
class Point;
class Screen;

class SignDisplay : public Display {
public:
	class SignEditor;

	static constexpr int MAX_TEXT_LENGTH = 20;
	static constexpr int MAX_ROW_COUNT = 4;

private:
	// TODO make this into an attached attribute of a sign tile.
	static HashMap<MapEntry<Integer, Point*>*, List<String>*>* signTexts; // The lines of signs should be immutable when stored.

public:
	static void resetSignTexts();
	static void loadSignTexts(Map<MapEntry<Integer, Point*>*, List<String>*>* signTexts);
	static Map<MapEntry<Integer, Point*>*, List<String>*>* getSignTexts();
	static void updateSign(int levelDepth, int x, int y, List<String>* lines);
	static void removeSign(int levelDepth, int x, int y);
	static List<String>* getSign(int levelDepth, int x, int y);

private:
	int levelDepth = 0;
	int x = 0;
	int y = 0;
	SignDisplay::SignEditor* editor = nullptr;

public:
	SignDisplay(Level* level, int x, int y);
	bool isTyping() override { return true; }
	class SignEditor : public Object {
		SignDisplay* outer;
		ClipboardHandler* clipboard = nullptr;
		ArrayList<StringBuilder*>* rows = nullptr;
		int cursorX = 0;
		int cursorY = 0;
		int caretFrameCountDown = 60;
		bool caretShown = true;

	public:
		SignEditor(SignDisplay* outer, List<String>* lines);
		List<String>* getLines();
		void tick(InputHandler* input);
		void render(Screen* screen);

	private:
		void updateCaretAnimation();
		void insertChars(String chars);

		/**
		 * Inserts a character to be inserted at the current cursor position. Cursor position is handled when needed.
		 * This controls whether the procedure should be terminated depending on how the characters are handled.
		 * @param c A printable or line break (line feed) or backspace `\b` character to be inserted. Regex: `[\p{Print`\b\n]+}
		 * @return `true` if the char is handled and valid to be continuing processing the following chars;
		 * otherwise, the procedure of processing characters is terminated.
		 */
		bool insertChar(char16_t c);
	};

	OnScreenKeyboardMenu* onScreenKeyboardMenu = nullptr;
	void render(Screen* screen) override;
	void tick(InputHandler* input) override;

	/** Runs the static initializers of this class once. */
	static void initClass();
};

} // namespace minicraft
