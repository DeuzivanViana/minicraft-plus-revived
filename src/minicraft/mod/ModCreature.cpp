#include "minicraft/mod/ModCreature.h"

#include "minicraft/core/Updater.h"
#include "minicraft/core/io/Settings.h"
#include "minicraft/core/io/Sound.h"
#include "minicraft/entity/Direction.h"
#include "minicraft/entity/mob/Player.h"
#include "minicraft/gfx/Screen.h"
#include "minicraft/item/Items.h"
#include "minicraft/level/ChunkManager.h"
#include "minicraft/level/Level.h"
#include "minicraft/mod/script/ModScripts.h"

namespace minicraft {

static ArrayList<ModCreature::Kind*>* spawning = nullptr;
static bool hasBosses = false; // Saves looking for them when there are none

ModCreature::ModCreature(Kind* kind)
	: MobAi(kind->sprites, kind->health, kind->boss ? 0 : 60 * Updater::normSpeed, 60, 200), kind(kind), data(new HashMap<String, Object*>()) {
	setRadius(kind->size / 4, kind->size * 3 / 16); // 4 and 3, like the creatures of the game, for 16 pixels
	speed = kind->speed;
	hasBosses |= kind->boss;
}

void ModCreature::tick() {
	MobAi::tick();
	if (isRemoved() || level == nullptr || skipTick() || kind->scripts == nullptr) {
		return;
	}
	if (++scriptTime == 0) {
		kind->scripts->add(this);
		kind->scripts->call(kind->script, "spawned", {ModScripts::toValue(this)});
		if (isRemoved()) {
			return;
		}
	}
	if (kind->controlled) {
		kind->scripts->call(kind->script, "tick", {ModScripts::toValue(this)});
		if (kind->scripts->isStopped()) {
			stop();
		}
	}
}

void ModCreature::render(Screen* screen) {
	Array<SpriteLinker::LinkedSprite*> frames = sprites[dir->getDir()];
	screen->render(x - kind->size / 2, y - kind->size + 5, frames[modulo(walkDist >> 3, frames.length)]->getSprite(), hurtTime > 0);
}

void ModCreature::handleDespawn() {
	if (!kind->boss) {
		MobAi::handleDespawn();
	}
}

void ModCreature::randomizeWalkDir(bool byChance) {
	if (!kind->controlled) {
		MobAi::randomizeWalkDir(byChance);
	}
}

void ModCreature::walk(int targetX, int targetY, bool away) {
	int sign = away ? -1 : 1;
	xmov = sign * ((targetX > x) - (targetX < x));
	ymov = sign * ((targetY > y) - (targetY < y));
}

void ModCreature::stop() {
	xmov = ymov = 0;
}

void ModCreature::touchedBy(Entity* entity) {
	MobAi::touchedBy(entity);
	if (!instanceOf<Player>(entity)) {
		return;
	}
	Player* player = cast<Player>(entity);
	if (kind->touchDamage > 0) {
		player->hurt(this, kind->touchDamage * (Settings::get(u"diff"_s)->equals(box(u"minicraft.settings.difficulty.hard"_s)) ? 2 : 1));
	}
	if (kind->scripts != nullptr) {
		kind->scripts->call(kind->script, "touched", {ModScripts::toValue(this), ModScripts::toValue(player)});
	}
}

void ModCreature::doHurt(int damage, Direction* attackDir) {
	int before = health;
	Mob* by = attacker == this ? nullptr : attacker;
	MobAi::doHurt(damage, attackDir);
	if (health < before && kind->scripts != nullptr) {
		kind->scripts->call(kind->script, "hurt", {ModScripts::toValue(this), before - health, ModScripts::toValue(by)});
	}
}

void ModCreature::die() {
	for (const ModTile::Drop& drop : kind->drops) {
		level->dropItem(x, y, drop.min, drop.max, Array<Item*> {Items::get(drop.item)});
	}
	if (kind->boss) {
		Sound::play(u"bossdeath"_s);
	}
	if (kind->scripts != nullptr) {
		kind->scripts->call(kind->script, "died", {ModScripts::toValue(this)});
	}
	if (!isRemoved()) { // The script may have removed it.
		MobAi::die(kind->score, 1);
	}
}

void ModCreature::setData(String key, Object* value) {
	Object* before = data->get(key);
	if (value == nullptr) {
		data->remove(key);
		return;
	}
	data->put(key, value);
	if (data->size() > MAX_DATA_VALUES || getDataAsJson()->toString().toUtf8().size() > MAX_DATA_SIZE) {
		if (before == nullptr) {
			data->remove(key);
		} else {
			data->put(key, before);
		}
		throw new IllegalArgumentException(u"\"data\" can only have "_s + MAX_DATA_VALUES + u" values and "_s + MAX_DATA_SIZE + u" bytes"_s);
	}
}

JSONObject* ModCreature::getDataAsJson() {
	auto* json = new JSONObject();
	for (auto* entry : *data->entrySet()) {
		json->put(entry->getKey(), entry->getValue());
	}
	return json;
}

String ModCreature::saveData() {
	if (data->isEmpty()) {
		return u"-"_s;
	}
	auto* text = new StringBuilder(); // JSON has the characters that separate the fields of a save, so its bytes are written as digits.
	for (char byte : getDataAsJson()->toString().toUtf8()) {
		int value = byte & 0xFF;
		text->append(static_cast<char16_t>(u"0123456789abcdef"[value >> 4]))->append(static_cast<char16_t>(u"0123456789abcdef"[value & 15]));
	}
	return text->toString();
}

void ModCreature::load(String savedHealth, String savedData) {
	try {
		health = Math::max(1, Math::min(Integer::parseInt(savedHealth), maxHealth));
	} catch (NumberFormatException*) {
		health = maxHealth;
	}
	if (savedData.length() > MAX_DATA_SIZE * 2 || savedData.length() % 2 != 0) {
		return;
	}
	try {
		std::string text;
		for (int i = 0; i < savedData.length(); i += 2) {
			text += static_cast<char>(Integer::parseInt(savedData.substring(i, i + 2), 16));
		}
		auto* json = new JSONObject(String::fromUtf8(text));
		for (String key : *json->keySet()) {
			Object* value = json->opt(key);
			if (isBoxed<bool>(value) || isBoxed<String>(value)) {
				setData(key, value);
			} else {
				setData(key, box(json->getDouble(key)));
			}
		}
	} catch (Exception*) {
		data->clear();
	}
}

ModCreature* ModCreature::find(Level* level, Kind* kind) {
	if (kind == nullptr && !hasBosses) {
		return nullptr;
	}
	for (Entity* entity : level->getEntitiesToSave()) { // Also those that were added in this tick
		if (instanceOf<ModCreature>(entity) && !entity->isRemoved()) {
			ModCreature* creature = cast<ModCreature>(entity);
			if (kind == nullptr ? creature->kind->boss : creature->kind == kind) {
				return creature;
			}
		}
	}
	return nullptr;
}

void ModCreature::addSpawn(Kind* kind) {
	if (spawning == nullptr) {
		spawning = new ArrayList<Kind*>();
	}
	spawning->add(kind);
}

void ModCreature::removeSpawns() {
	spawning = nullptr;
	hasBosses = false;
}

void ModCreature::trySpawn(Level* level) {
	if (spawning == nullptr) {
		return;
	}
	static Random* random = new Random(); // Its own, so that the creatures of the game appear as without mods
	bool night = Updater::getTime() == Updater::Time::Night;
	for (Kind* kind : *spawning) {
		const Spawn& spawn = kind->spawn;
		bool here = level->depth > 0 ? spawn.sky : level->depth == 0 ? spawn.surface : level->depth == -4 ? spawn.dungeon : spawn.caves;
		if (!here || !(night ? spawn.night : spawn.day)) {
			continue;
		}
		for (Player* player : level->getPlayers()) {
			if (random->nextInt(6000) >= spawn.chance) { // With 100 about once in a second, while there are few creatures
				continue;
			}
			for (int i = 0; i < 10; i++) {
				int x = player->x + (random->nextInt(ChunkManager::CHUNK_SIZE * 2) - ChunkManager::CHUNK_SIZE) * 16;
				int y = player->y + (random->nextInt(ChunkManager::CHUNK_SIZE * 2) - ChunkManager::CHUNK_SIZE) * 16;
				if (level->isGenerated(x >> 4, y >> 4) && checkStartPos(level, x, y, 60, 13)) {
					level->add(new ModCreature(kind), x, y);
					break;
				}
			}
		}
	}
}

} // namespace minicraft
