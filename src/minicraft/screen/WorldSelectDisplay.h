#pragma once

#include "minicraft/screen/Display.h"
#include "runtime/Runtime.h"

namespace minicraft {

class TouchAction;
class InputHandler;
class Screen;
class Version;

class WorldSelectDisplay : public Display {
	static ArrayList<String>* worldNames;
	static ArrayList<Version*>* worldVersions;
	static String worldsDir;
	static String worldName;
	static bool loadedWorld;

public:
	WorldSelectDisplay();
	void init(Display* parent) override;

private:
	void updateEntries();

public:
	void tick(InputHandler* input) override;
	Array<TouchAction*> getTouchActions() override;
	void render(Screen* screen) override;
	static void updateWorlds();
	/** Deletes the folder of a world. */
	static void deleteWorld(String name);
	static String getWorldName();
	static void setWorldName(String world, bool loaded);
	static bool hasLoadedWorld();
	static ArrayList<String>* getWorldNames();

	/** Runs the static initializers of this class once. */
	static void initClass();
};

} // namespace minicraft
