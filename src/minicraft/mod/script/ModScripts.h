#pragma once

#include "runtime/Runtime.h"
#include "script/Environment.h"

namespace minicraft {

class ContentMod;
class Entity;
class Level;
class Mob;
class ModCreature;
class ModProjectile;
class ModScreen;
class ModSource;
class ModUi;

/**
 * The scripts of one mod, and the API through which they reach the game. The API is a promise to mods: only change it together with
 * `ContentMod::API_VERSION`, and describe it in docs/modding.md.
 *
 * An error of a script stops all scripts of its mod until the mods are loaded again. The content of the mod stays in the world.
 */
class ModScripts : public Object {
public:
	static constexpr int MAX_SCRIPT_SIZE = 256 << 10, MAX_CREATURES = 200, MAX_PROJECTILES = 500, MAX_ACTIONS = 200;

private:
	ContentMod* mod;
	ModSource* source;
	script::Environment* environment;
	bool stopped = false;
	int actions = 0; // Sounds, messages and items of this tick
	int entityType = 0, dataType = 0, uiType = 0;
	ModUi* ui = nullptr; // Only while a function gets one
	ModScreen* screen = nullptr; // Which screen it belongs to, or null
	int uiNumber = 0; // Of `ui`, so that scripts cannot use an old one
	ArrayList<ModCreature*>* creatures;
	ArrayList<ModProjectile*>* projectiles;

	std::string readScript(const std::string& name);
	void stop(const std::string& message);
	/** Wraps a function of the API, so that nothing more happens after the scripts were stopped. */
	script::Function guarded(script::Function function);
	void addEntityType();
	void addDataType();
	void addWorld();
	/** Events, and what a mod remembers about the world. */
	void addWorldEvents();
	/** What the mod knows about itself: options and translations. */
	void addMod();
	void addPlayerMethods(script::ObjectType& type);
	/** A field that only players have. Returns false if there is no such field. */
	bool getPlayerField(Mob* mob, const std::string& field, script::Value& value);
	void addChatMethods(script::ObjectType& type);
	void addCommandWorld();
	void addUiType();
	/** The `ui` with which a method was called. */
	ModUi* requireUi(const script::Arguments& arguments);
	ModScreen* requireScreen(const script::Arguments& arguments);
	script::Function onUi(std::function<script::Value(ModUi*, const script::Arguments&)> function);

	/** Counts something that would disturb in large numbers. Returns false if it should be left out. */
	bool mayAct(int amount = 1);
	Mob* mob(const script::Arguments& arguments, size_t index);
	/** A creature of this mod. */
	ModCreature* creature(const script::Arguments& arguments);
	script::Value getField(Entity* entity, const std::string& field);
	bool shoot(Mob* owner, const std::string& name, double speedX, double speedY);
	script::Value spawn(const script::Arguments& arguments);

public:
	ModScripts(ContentMod* mod, ModSource* source);

	/** Runs a script for the first time, while the mod is loaded. Throws an `IOException` if it fails. */
	void load(String name);
	/** Whether a loaded script has a function. */
	bool has(String name, const char* function);
	/** The mod is now part of the game. */
	void start();
	/** The mod is turned off while the game goes on. */
	void remove();
	/** The mod is not used, because something else in it is wrong. */
	void discard();

	/** Frees the scripts of all mods. Creatures and items that still know them do nothing anymore. */
	static void discardAll();

	/** Calls a function of a script, if it has it. Returns nil if it fails or the scripts were stopped. */
	script::Value call(String name, const char* function, const std::vector<script::Value>& arguments);
	/** Lets a function describe an interface: `function(ui, player, text)`. The screen is null if it is not for one. */
	script::Value runUi(String name, String function, ModUi* ui, ModScreen* screen, String text);
	bool isStopped() { return stopped; }
	/** Counts a creature of this mod. */
	void add(ModCreature* creature);

	/** What a script gets for a creature or a player. Null becomes nil. */
	static script::Value toValue(Entity* entity);
	/** Calls a function of the world script of each mod that has one. */
	static void callWorlds(const char* function, const std::vector<script::Value>& arguments);
	/** Has to be called at the start of each tick of the game. */
	static void startTick();
};

} // namespace minicraft
