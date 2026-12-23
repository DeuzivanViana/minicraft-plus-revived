#pragma once

#include "minicraft/screen/Display.h"
#include "minicraft/screen/entry/InputEntry.h"
#include "minicraft/screen/entry/SelectEntry.h"
#include "runtime/Runtime.h"

namespace minicraft {

class Action;
class InputHandler;
class OnScreenKeyboardMenu;
class Screen;

class WorldGenDisplay : public Display {
public:
	class CustomInputEntry;
	class CustomSelectEntry;
	class CustomInputEntry2;
	class CustomSelectEntry2;

private:
	static Pattern* detailedFilenamePattern;
	static String worldNameRegex;
	static InputEntry* worldSeed;

public:
	static OptionalLong* getSeed();
	static InputEntry* makeWorldNameInput(String prompt, List<String>* takenNames, String initValue, bool isGen);
	WorldGenDisplay();
	OnScreenKeyboardMenu* onScreenKeyboardMenu = nullptr;
	void render(Screen* screen) override;
	void tick(InputHandler* input) override;

	/** Runs the static initializers of this class once. */
	static void initClass();

	class CustomInputEntry : public InputEntry {
		List<String>* takenNames;
		bool isGen;

	public:
		CustomInputEntry(List<String>* takenNames, bool isGen, String prompt, String regex, int maxLen, String initValue);

	private:
		String lastName;

	public:
		bool isValid() override;
		String getUserInput() override;
		void render(Screen* screen, int x, int y, bool isSelected) override;
		using ListEntry::render;
	};

	class CustomSelectEntry : public SelectEntry {
		WorldGenDisplay* outer;

	public:
		CustomSelectEntry(WorldGenDisplay* outer, String text, Action* onSelect);
		int getColor(bool isSelected) override;
	};

	class CustomInputEntry2 : public InputEntry {
		WorldGenDisplay* outer;

	public:
		CustomInputEntry2(WorldGenDisplay* outer, String prompt, String regex, int maxLen);
		bool isValid() override;
	};

	class CustomSelectEntry2 : public SelectEntry {
		WorldGenDisplay* outer;

	public:
		CustomSelectEntry2(WorldGenDisplay* outer, String text, Action* onSelect);
		void render(Screen* screen, int x, int y, bool isSelected) override;
		using ListEntry::render;
	};
};

} // namespace minicraft
