#pragma once

#include "minicraft/screen/Display.h"
#include "runtime/Runtime.h"

namespace minicraft {

class InputHandler;
class ListEntry;
class Menu;
class OnScreenKeyboardMenu;
class Screen;

/**
 * Light-weighted exitable display with single menu.
 */
class PopupDisplay : public Display {
public:
	class PopupActionCallback;
	class PopupConfig;

private:
	// Using Color codes for coloring in title and plain text messages.
	ArrayList<PopupDisplay::PopupActionCallback*>* callbacks = nullptr;

public:
	PopupDisplay(PopupDisplay::PopupConfig* config, Array<String> messages);
	PopupDisplay(PopupDisplay::PopupConfig* config, bool clearScreen, Array<String> messages);
	PopupDisplay(PopupDisplay::PopupConfig* config, bool clearScreen, bool menuFrame, Array<String> messages);
	PopupDisplay(PopupDisplay::PopupConfig* config, Array<ListEntry*> entries);
	PopupDisplay(PopupDisplay::PopupConfig* config, bool clearScreen, Array<ListEntry*> entries);
	PopupDisplay(PopupDisplay::PopupConfig* config, bool clearScreen, bool menuFrame, Array<ListEntry*> entries);
	OnScreenKeyboardMenu* onScreenKeyboardMenu = nullptr;
	void render(Screen* screen) override;
	void tick(InputHandler* input) override;

private:
	bool tickCallbacks(InputHandler* input);

public:
	class PopupActionCallback : public Object {
	public:
		class ActionCallback;

		String key;
		PopupDisplay::PopupActionCallback::ActionCallback* callback = nullptr;
		class ActionCallback : public Interface {
		public:
			virtual bool acts(Menu* popupMenu) = 0;

			/** Implements this interface by calling a lambda. */
			template <class F, class Base = ActionCallback> class Lambda : public Base {
				F function;

			public:
				explicit Lambda(F function) : function(function) {}
				bool acts(Menu* popupMenu) override { return function(popupMenu); }
			};
		};

		/**
		 * The callback acts when the key clicked.
		 * @param key The key of the callback trigger.
		 * @param callback The callback, when the return value is `true`, no more input check
		 * 	will be done. It continues if `false`.
		 */
		PopupActionCallback(String key, PopupDisplay::PopupActionCallback::ActionCallback* callback);
	};

	class PopupConfig : public Object {
	public:
		String title;
		ArrayList<PopupDisplay::PopupActionCallback*>* callbacks = nullptr;
		int entrySpacing = 0;
		PopupConfig(String title, ArrayList<PopupDisplay::PopupActionCallback*>* callbacks, int entrySpacing);
	};
};

} // namespace minicraft
