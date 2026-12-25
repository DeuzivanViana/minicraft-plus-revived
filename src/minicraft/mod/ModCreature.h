#pragma once

#include "minicraft/entity/mob/MobAi.h"
#include "minicraft/mod/ModTile.h"

namespace minicraft {

class ModScripts;

/** A creature or a boss of a mod. Its numbers come from `creatures.json`, and what it does from its script. */
class ModCreature : public MobAi {
public:
	/** Where and when creatures of a kind appear by themselves. */
	struct Spawn {
		int chance = 0; // 0: only scripts create it.
		bool sky = false, surface = false, caves = false, dungeon = false;
		bool day = true, night = true;
	};

	class Kind : public Object {
	public:
		String name;
		int health = 1, size = 16, speed = 1, touchDamage = 0, score = 50;
		bool boss = false;
		Array<ModTile::Drop> drops;
		Spawn spawn;
		Array<Array<SpriteLinker::LinkedSprite*>> sprites;
		ModScripts* scripts = nullptr;
		String script = nullptr; // Null: it walks at random.
		bool controlled = false; // Whether the script decides where it goes

		static String getSpriteKey(String name) { return u"creature/"_s + name.toLowerCase(); }
	};

	static constexpr int MAX_DATA_VALUES = 32, MAX_DATA_SIZE = 1024;

private:
	Kind* kind;
	HashMap<String, Object*>* data; // What the script remembers: numbers, texts and booleans
	int scriptTime = -1;            // The ticks since it was created or loaded

	JSONObject* getDataAsJson();

public:
	explicit ModCreature(Kind* kind);

	Kind* getKind() { return kind; }
	int getScriptTime() { return scriptTime; }
	Object* getData(String key) { return data->get(key); }
	/** Remembers a number, a text or a boolean, or forgets it if the value is null. Throws an `IllegalArgumentException` above the limits. */
	void setData(String key, Object* value);
	/** The data in one word that is safe in a save. */
	String saveData();
	/** Restores what was saved. What is damaged is left out. */
	void load(String savedHealth, String savedData);

	/** Goes towards a place, or away from it, until something else is said. */
	void walk(int targetX, int targetY, bool away);
	void stop();

	void tick() override;
	void render(Screen* screen) override;
	void handleDespawn() override;
	void randomizeWalkDir(bool byChance) override;
	void die() override;
	int getMaxLevel() override { return 1; }
	using MobAi::die;

	/** Finds a living creature of a kind, or any boss of a mod if the kind is null. */
	static ModCreature* find(Level* level, Kind* kind);
	/** Adds a kind to those that appear by themselves. */
	static void addSpawn(Kind* kind);
	/** Forgets all kinds that were added. */
	static void removeSpawns();
	/** Lets creatures of mods appear, after those of the game. Does nothing without such mods. */
	static void trySpawn(Level* level);

protected:
	void touchedBy(Entity* entity) override;
	void doHurt(int damage, Direction* attackDir) override;
};

} // namespace minicraft
