#pragma once

#include "minicraft/screen/Menu.h"
#include "runtime/Runtime.h"

namespace minicraft {

class InputHandler;
class Screen;

class OnScreenKeyboardMenu : public Menu {
public:
	class VirtualKey;
	class StickyVirtualKey;
	class OnScreenKeyboardMenuTickActionCompleted;
	class OnScreenKeyboardMenuBackspaceButtonActed;

private:
	static Menu::Builder* builder;
	static Menu::Builder* getBuilder();

public:
	OnScreenKeyboardMenu();

	/**
	 * This checks if there is any controller connected. If true, create the instance. No otherwise.
	 * @return The created menu instance. `null` if there is no controller connected.
	 */
	static OnScreenKeyboardMenu* checkAndCreateMenu();
	class VirtualKey : public Object {
		OnScreenKeyboardMenu* outer;

	public:
		char16_t output = 0;
		VirtualKey(OnScreenKeyboardMenu* outer, char16_t out);
		virtual void press();
	};

	class StickyVirtualKey : public OnScreenKeyboardMenu::VirtualKey {
		OnScreenKeyboardMenu* outer;
		bool sticky = false;
		Consumer<Boolean>* stickyListener = nullptr;

	public:
		StickyVirtualKey(OnScreenKeyboardMenu* outer, Consumer<Boolean>* stickyListener);
		void press() override;
	};

private:
	Array<Array<OnScreenKeyboardMenu::VirtualKey*>> keysF;      // Forge keyboard (alphabets)
	Array<Array<OnScreenKeyboardMenu::VirtualKey*>> keysB;      // Back keyboard (symbols)
	OnScreenKeyboardMenu::VirtualKey* spaceBar = nullptr;       // The space bar key.
	OnScreenKeyboardMenu::VirtualKey* backspace = nullptr;      // The backspace key.
	OnScreenKeyboardMenu::StickyVirtualKey* shiftKey = nullptr; // The sticky shift key.
	bool shiftPressed = false;
	int x = 0;
	int y = 0;
	int keyPressed = 0; // Controls whether to render the selected key as pressed.
	void initKeyboard();
	void setShiftPressed(bool pressed);

public:
	void tick(InputHandler* input) override;

private:
	bool visible = true;

public:
	void setVisible(bool visible);
	bool isVisible();
	void render(Screen* screen) override;
	class OnScreenKeyboardMenuTickActionCompleted : public RuntimeException {};

	class OnScreenKeyboardMenuBackspaceButtonActed : public RuntimeException {};

	/** Runs the static initializers of this class once. */
	static void initClass();
};

} // namespace minicraft
