#pragma once

#include "runtime/Runtime.h"

namespace minicraft {

class InputHandler;
class Screen;
class TutorialElement;

class TutorialDisplayHandler : public Object {
public:
	class ControlGuide;

private:
	static ArrayList<TutorialElement*>* tutorialElements;
	static TutorialElement* currentOngoingElement;
	static void loadTutorialFile(String filename);
	static void loadTutorialElement(String criterionName, JSONObject* json);
	static ArrayList<TutorialDisplayHandler::ControlGuide*>* controlGuides;
	static TutorialDisplayHandler::ControlGuide* currentGuide;

public:
	class ControlGuide : public Object {
	public:
		static int animation;
		int duration = 0; // The duration pressing the key; in ticks.

	private:
		String key; // From mapping.

	public:
		Supplier<String>* display = nullptr;
		int interactedDuration = 0;
		ControlGuide(int duration, String key, Supplier<String>* display);
		void tick();
	};

	/**
	 * Updating all data by the newly completed element.
	 */
	static void updateCompletedElement(TutorialElement* element);

private:
	static void refreshAll();
	static void getNextTutorial();

public:
	static void skipCurrent();
	static bool inTutorial();
	static bool inQuests();
	static void turnOffTutorials();

private:
	static void turnOffGuides();

public:
	static void tick(InputHandler* input);

	/**
	 * Rendering directly on the GUI/HUD.
	 */
	static void render(Screen* screen);
	static void reset(bool initial);
	static void load(JSONObject* json);

	/**
	 * Saving and writing all data into the given JSONObject.
	 */
	static void save(JSONObject* json);

	/** Runs the static initializers of this class once. */
	static void initClass();
};

} // namespace minicraft
