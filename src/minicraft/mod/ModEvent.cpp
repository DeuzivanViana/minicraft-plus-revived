#include "minicraft/mod/ModEvent.h"

#include "minicraft/core/Game.h"
#include "minicraft/core/Updater.h"
#include "minicraft/core/World.h"
#include "minicraft/core/io/Localization.h"
#include "minicraft/entity/mob/Player.h"
#include "minicraft/item/Inventory.h"
#include "minicraft/item/Item.h"
#include "minicraft/item/Items.h"
#include "minicraft/level/Level.h"
#include "minicraft/level/tile/Tile.h"
#include "minicraft/mod/ContentMod.h"
#include "minicraft/mod/JsonReader.h"
#include "minicraft/mod/ModLand.h"
#include "minicraft/mod/script/ModScripts.h"
#include "minicraft/multiplayer/Host.h"

namespace minicraft {

static constexpr int SPAWN_TIME = 10, WAVE_PAUSE = 120, MAX_ABSENCE = 30 * 60; // In ticks

static ArrayList<ModEvent::Kind*>* kinds = nullptr;
static ModEvent* current = nullptr;
static Updater::Time* lastTime = nullptr; // Null: the world was just opened.

ModEvent::Kind* ModEvent::Kind::read(JsonReader* entry, String fullName, ContentMod* mod) {
	auto* kind = new Kind();
	kind->name = fullName;
	kind->level = ModLand::findLevel(entry->getText(u"level"_s, 10));
	if (entry->has(u"time"_s)) {
		String time = entry->getText(u"time"_s, 10);
		for (Updater::Time* known : Updater::Time::values()) {
			if (known->name().toLowerCase().equals(time)) {
				kind->time = time;
			}
		}
		if (kind->time == nullptr) {
			throw new IOException(u"\"time\" has to be morning, day, evening or night"_s);
		}
		kind->chance = entry->getInt(u"chance"_s, 1, 100);
	}
	kind->seconds = entry->getInt(u"seconds"_s, 10, 3600, 300);
	JSONArray* waves = entry->getArray(u"waves"_s, MAX_WAVES);
	if (waves->length() == 0) {
		throw new IOException(u"\"waves\" needs at least one wave"_s);
	}
	kind->waves = newArray<Array<Group>>(waves->length());
	for (int i = 0; i < waves->length(); i++) {
		auto* wave = new JsonReader(waves->getJSONObject(i));
		auto* counts = new JsonReader(wave->getObject(u"creatures"_s));
		wave->finish();
		Array<String> names = counts->getKeys();
		kind->waves[i] = Array<Group>(names.length);
		int size = 0;
		for (int j = 0; j < names.length; j++) {
			kind->waves[i][j] = {mod->findCreature(names[j]), counts->getInt(names[j], 1, MAX_WAVE_SIZE)};
			size += kind->waves[i][j].count;
		}
		if (size < 1 || size > MAX_WAVE_SIZE) {
			throw new IOException(u"Each wave needs 1 to "_s + MAX_WAVE_SIZE + u" creatures"_s);
		}
	}
	kind->prize = mod->readDrops(entry, u"prize"_s);
	entry->finish();
	return kind;
}

ModEvent::ModEvent(Kind* kind, Level* level) : kind(kind), level(level), ticksLeft(kind->seconds * Updater::normSpeed) {
	startWave();
}

void ModEvent::startWave() {
	creatures->clear();
	for (const Group& group : kind->waves[wave]) {
		for (int i = 0; i < group.count; i++) {
			waiting->add(group.kind);
		}
	}
}

int ModEvent::getCreaturesLeft() {
	int left = waiting->size();
	for (ModCreature* creature : *creatures) {
		left += !creature->isRemoved();
	}
	return left;
}

int ModEvent::getPercentLeft() {
	int all = 0;
	for (const Group& group : kind->waves[wave]) {
		all += group.count;
	}
	return getCreaturesLeft() * 100 / all;
}

String ModEvent::getTitle() {
	return Localization::getLocalized(kind->name, Array<Object*>()) + u" ("_s + getWave() + u"/"_s + kind->waves.length + u")"_s;
}

void ModEvent::spawn() {
	static Random* random = new Random(); // Its own, so that the rest of the game goes on as without mods
	Array<Player*> players = level->getPlayers();
	Player* player = players[random->nextInt(players.length)];
	for (int i = 0; i < 20; i++) {
		const double angle = random->nextDouble() * 2 * Math::PI, distance = (6 + random->nextInt(8)) * 16;
		const int x = player->x + toInt(Math::cos(angle) * distance), y = player->y + toInt(Math::sin(angle) * distance);
		if (!level->isGenerated(x >> 4, y >> 4)) {
			continue;
		}
		auto* creature = new ModCreature(waiting->get(0));
		if (level->getTile(x >> 4, y >> 4)->mayPass(level, x >> 4, y >> 4, creature)) {
			waiting->remove(0);
			creatures->add(creature);
			level->add(creature, x, y);
			return;
		}
	}
}

void ModEvent::givePrize() {
	auto* random = new Random();
	for (Player* player : level->getPlayers()) {
		for (const ModTile::Drop& drop : kind->prize) {
			const int amount = drop.min + random->nextInt(drop.max - drop.min + 1);
			for (int i = 0; i < amount; i++) {
				player->tryAddToInvOrDrop(Items::get(drop.item)->copy());
			}
		}
	}
}

void ModEvent::tickWave() {
	absence = level->getPlayers().length == 0 ? absence + 1 : 0;
	if (--ticksLeft <= 0 || absence > MAX_ABSENCE) {
		end(false);
		return;
	}
	if (absence > 0) {
		return;
	}
	if (pause > 0) {
		if (--pause == 0) {
			wave++;
			startWave();
		}
		return;
	}
	if (!waiting->isEmpty() && ticksLeft % SPAWN_TIME == 0) {
		spawn();
	}
	if (getCreaturesLeft() > 0) {
		return;
	}
	if (wave + 1 < kind->waves.length) {
		pause = WAVE_PAUSE;
	} else {
		givePrize();
		end(true);
	}
}

static void announce(const char16_t* key, ModEvent::Kind* kind) {
	Host::forEachPlayer([&] {
		Game::notifications->add(Localization::getLocalized(String(key, std::char_traits<char16_t>::length(key)),
			Array<Object*> {box(Localization::getLocalized(kind->name, Array<Object*>()))}));
	});
}

void ModEvent::end(bool won) {
	current = nullptr;
	if (!won) {
		for (ModCreature* creature : *creatures) {
			if (!creature->isRemoved()) {
				creature->remove();
			}
		}
	}
	announce(won ? u"minicraft.notification.event_won" : u"minicraft.notification.event_over", kind);
	ModScripts::callWorlds("eventEnded", {kind->name.toUtf8(), won});
}

bool ModEvent::start(Kind* kind) {
	Level* level = Game::levels[World::lvlIdx(kind->level)];
	if (current != nullptr || level == nullptr || level->getPlayers().length == 0) {
		return false;
	}
	current = new ModEvent(kind, level);
	announce(u"minicraft.notification.event_start", kind);
	ModScripts::callWorlds("eventStarted", {kind->name.toUtf8()});
	return true;
}

void ModEvent::stop() {
	if (current != nullptr) {
		current->end(false);
	}
}

ModEvent* ModEvent::getCurrent() {
	return current;
}

void ModEvent::add(Kind* kind) {
	if (kinds == nullptr) {
		kinds = new ArrayList<Kind*>();
	}
	kinds->add(kind);
}

void ModEvent::removeMods() {
	kinds = nullptr;
	forgetWorld();
}

void ModEvent::forgetWorld() {
	current = nullptr;
	lastTime = nullptr;
}

void ModEvent::tick() {
	Updater::Time* time = Updater::getTime();
	if (lastTime == nullptr) {
		lastTime = time;
		ModScripts::callWorlds("opened", {});
	}
	if (time != lastTime) {
		lastTime = time;
		static Random* random = new Random();
		String name = time->name().toLowerCase();
		if (kinds != nullptr && Updater::pastDay1) { // The first night is as quiet as without mods.
			for (Kind* kind : *kinds) {
				if (current == nullptr && kind->time != nullptr && kind->time.equals(name) && random->nextInt(100) < kind->chance) {
					start(kind);
				}
			}
		}
		ModScripts::callWorlds("timeChanged", {name.toUtf8()});
	}
	if (current != nullptr) {
		current->tickWave();
	}
	ModScripts::callWorlds("tick", {});
}

} // namespace minicraft
