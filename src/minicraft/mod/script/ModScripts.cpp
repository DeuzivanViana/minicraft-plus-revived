#include "minicraft/mod/script/ModScripts.h"

#include "minicraft/core/Game.h"
#include "minicraft/core/Updater.h"
#include "minicraft/core/World.h"
#include "minicraft/core/io/Localization.h"
#include "minicraft/core/io/Sound.h"
#include "minicraft/entity/Direction.h"
#include "minicraft/entity/furniture/Bed.h"
#include "minicraft/entity/mob/Player.h"
#include "minicraft/entity/particle/TextParticle.h"
#include "minicraft/gfx/Color.h"
#include "minicraft/item/Inventory.h"
#include "minicraft/item/Items.h"
#include "minicraft/item/StackableItem.h"
#include "minicraft/level/Level.h"
#include "minicraft/mod/ContentMod.h"
#include "minicraft/mod/ModCreature.h"
#include "minicraft/mod/ModEvent.h"
#include "minicraft/mod/ModOption.h"
#include "minicraft/mod/ModProjectile.h"
#include "minicraft/mod/ModSource.h"
#include "minicraft/mod/WorldNotes.h"
#include "minicraft/multiplayer/Host.h"
#include "minicraft/util/Logging.h"

namespace minicraft {

using script::Arguments;
using script::Error;
using script::Value;

static constexpr int MAX_POSITION = 100'000'000, MAX_AMOUNT = 1'000'000, MAX_NAME = 100, MAX_MESSAGE = 100;

static ArrayList<ModScripts*>* all = nullptr;
/** The creatures and players that scripts may still know, by their numbers. */
static HashMap<Integer, Entity*>* known = nullptr;

/** Whether it is alive and in the world that is open now. */
static bool isInWorld(Entity* entity) {
	return entity != nullptr && !entity->isRemoved() && entity->getLevel() != nullptr
		   && Game::levels[World::lvlIdx(entity->getLevel()->depth)] == entity->getLevel();
}

static Entity* findEntity(int64_t id) {
	Entity* entity = known == nullptr ? nullptr : known->get(Integer(static_cast<int>(id)));
	return isInWorld(entity) ? entity : nullptr;
}

static Mob* requireMob(int64_t id) {
	Entity* entity = findEntity(id);
	if (entity == nullptr) throw Error("this creature or player is not in the world anymore; ask isValid() first");
	return cast<Mob>(entity);
}

static std::string nameOf(Entity* entity) {
	if (instanceOf<ModCreature>(entity)) return cast<ModCreature>(entity)->getKind()->name.toUtf8();
	if (instanceOf<Player>(entity)) {
		String name = Host::getName(cast<Player>(entity));
		return (name == nullptr ? Host::getHostName() : name).toUtf8();
	}
	return Class::of(entity)->getSimpleName().toUtf8();
}

static Level* findLevel(const Arguments& arguments, size_t index) {
	Level* level = Game::levels[World::lvlIdx(arguments.integer(index, -4, 1))];
	if (level == nullptr) throw Error("no world is open");
	return level;
}

static String readMessage(const Arguments& arguments, size_t index) {
	String text = String::fromUtf8(arguments.text(index, MAX_MESSAGE));
	for (int i = 0; i < text.length(); i++) {
		if (text.charAt(i) < u' ') throw Error("a message can only have one line");
	}
	return text;
}

Value ModScripts::toValue(Entity* entity) {
	if (entity == nullptr) return {};
	if (known == nullptr) known = new HashMap<Integer, Entity*>();
	known->put(Integer(entity->eid), entity);
	return Value::object(0, entity->eid); // All mods have this type first.
}

ModScripts::ModScripts(ContentMod* mod, ModSource* source)
	: mod(mod), source(source), creatures(new ArrayList<ModCreature*>()), projectiles(new ArrayList<ModProjectile*>()) {
	environment = new script::Environment([this](const std::string& name) { return readScript(name); });
	addEntityType();
	addDataType();
	addUiType();
	addWorld();
	addWorldEvents();
	addCommandWorld();
	addMod();
	environment->addFunction("", "print", guarded([this](const Arguments& arguments) -> Value {
		if (!mayAct()) return {};
		std::string line;
		for (size_t i = 0; i < arguments.size(); i++) {
			const Value& value = arguments.get(i);
			if (i > 0) line += ' ';
			switch (value.kind) {
				case Value::Kind::Nil: line += "nil"; break;
				case Value::Kind::Boolean: line += value.boolean ? "true" : "false"; break;
				case Value::Kind::Number: line += (u""_s + value.number).toUtf8(); break;
				case Value::Kind::Text: line += value.text.substr(0, 1000); break;
				case Value::Kind::Object: {
					Entity* entity = value.type == entityType ? findEntity(value.id) : nullptr;
					line += entity == nullptr ? "(object)" : nameOf(entity);
					break;
				}
				default: line += "(table or function)"; break;
			}
		}
		Logging::GAMEHANDLER->info(u"[{}] {}"_s, Array<Object*> {box(this->mod->id), box(String::fromUtf8(line))});
		return {};
	}));
}

std::string ModScripts::readScript(const std::string& name) {
	String text = String::fromUtf8(name);
	if (text.length() > MAX_NAME || !text.matches(u"^[a-z0-9][a-z0-9 -]*$"_s)) {
		throw Error("\"" + name.substr(0, MAX_NAME) + "\" is not the name of a script. Use small letters, digits, spaces and -");
	}
	Array<uint8_t> bytes = source->read(u"scripts/"_s + text + u".luau"_s, MAX_SCRIPT_SIZE)->bytes;
	return std::string(bytes.begin(), bytes.end());
}

void ModScripts::load(String name) {
	try {
		environment->load(name.toUtf8());
	} catch (const Error& error) {
		throw new IOException(String::fromUtf8(error.what()));
	}
}

bool ModScripts::has(String name, const char* function) {
	try {
		return environment->has(name.toUtf8(), function);
	} catch (const Error& error) {
		throw new IOException(String::fromUtf8(error.what()));
	}
}

void ModScripts::start() {
	if (all == nullptr) all = new ArrayList<ModScripts*>();
	all->add(this);
	environment->startTick();
}

void ModScripts::remove() {
	if (all != nullptr) all->removeElement(this);
	discard();
}

void ModScripts::discard() {
	stopped = true;
	delete environment;
	environment = nullptr;
}

void ModScripts::discardAll() {
	if (all != nullptr) {
		for (ModScripts* scripts : *all) scripts->discard();
	}
	all = nullptr;
	known = nullptr;
}

Value ModScripts::call(String name, const char* function, const std::vector<Value>& arguments) {
	if (stopped || name == nullptr) return {};
	try {
		return environment->call(name.toUtf8(), function, arguments);
	} catch (const Error& error) {
		stop(error.what());
		return {};
	}
}

void ModScripts::callWorlds(const char* function, const std::vector<Value>& arguments) {
	if (all == nullptr) return;
	for (ModScripts* scripts : *all) {
		if (scripts->mod->worldScript != nullptr) scripts->call(scripts->mod->worldScript, function, arguments);
	}
}

void ModScripts::stop(const std::string& message) {
	if (stopped) return; // It was an error inside of another call.
	stopped = true;
	mod->error = String::fromUtf8(message);
	Logging::GAMEHANDLER->warn(u"The scripts of the mod {} were stopped: {}"_s, Array<Object*> {box(mod->id), box(mod->error)});
	Updater::notifyAll(Localization::getLocalized(u"minicraft.notification.mod_stopped"_s, Array<Object*> {box(mod->name)}));
}

script::Function ModScripts::guarded(script::Function function) {
	return [this, function = std::move(function)](const Arguments& arguments) {
		if (stopped) throw Error("the scripts of this mod were stopped");
		return function(arguments);
	};
}

bool ModScripts::mayAct(int amount) {
	if (actions + amount > MAX_ACTIONS) return false;
	actions += amount;
	return true;
}

void ModScripts::add(ModCreature* creature) {
	if (!creatures->contains(creature)) creatures->add(creature);
}

Mob* ModScripts::mob(const Arguments& arguments, size_t index) {
	return requireMob(arguments.object(index, entityType));
}

ModCreature* ModScripts::creature(const Arguments& arguments) {
	Mob* found = mob(arguments, 0);
	if (!instanceOf<ModCreature>(found) || cast<ModCreature>(found)->getKind()->scripts != this) {
		throw Error("this only works with creatures of this mod that have a script");
	}
	return cast<ModCreature>(found);
}

static Player* requirePlayer(Mob* mob) {
	if (!instanceOf<Player>(mob)) throw Error("this only works with players");
	return cast<Player>(mob);
}

Value ModScripts::getField(Entity* entity, const std::string& field) {
	Mob* mob = cast<Mob>(entity);
	if (field == "x") return mob->x;
	if (field == "y") return mob->y;
	if (field == "health") return mob->health;
	if (field == "maxHealth") return instanceOf<Player>(mob) ? Player::baseHealth + Player::extraHealth : mob->maxHealth;
	if (field == "name") return nameOf(mob);
	if (field == "level") return mob->getLevel()->depth;
	if (field == "isPlayer") return instanceOf<Player>(mob);
	if (field == "direction") return mob->dir->name().toLowerCase().toUtf8();
	if (field == "directionX") return mob->dir->getX();
	if (field == "directionY") return mob->dir->getY();
	if (field == "data") {
		if (!instanceOf<ModCreature>(mob) || cast<ModCreature>(mob)->getKind()->scripts != this) {
			throw Error("only creatures of this mod that have a script have \"data\"");
		}
		return Value::object(dataType, mob->eid);
	}
	if (Value value; getPlayerField(mob, field, value)) return value;
	throw Error("creatures and players have no field \"" + field + "\"");
}

bool ModScripts::shoot(Mob* owner, const std::string& name, double speedX, double speedY) {
	ModProjectile::Kind* kind = mod->findProjectile(String::fromUtf8(name));
	if (projectiles->size() >= MAX_PROJECTILES) return false;
	auto* projectile = new ModProjectile(kind, owner, speedX, speedY);
	projectiles->add(projectile);
	owner->getLevel()->add(projectile);
	return true;
}

void ModScripts::addEntityType() {
	script::ObjectType type;
	type.name = "creature";
	type.get = [this](int64_t id, const std::string& field) { return getField(requireMob(id), field); };
	auto add = [&](const char* name, script::Function function) { type.methods.emplace_back(name, guarded(std::move(function))); };

	add("isValid", [this](const Arguments& arguments) -> Value { return findEntity(arguments.object(0, entityType)) != nullptr; });
	add("distanceTo", [this](const Arguments& arguments) -> Value {
		Mob *from = mob(arguments, 0), *to = mob(arguments, 1);
		if (from->getLevel() != to->getLevel()) return HUGE_VAL;
		return Math::hypot(static_cast<double>(from->x) - to->x, static_cast<double>(from->y) - to->y);
	});
	add("hurt", [this](const Arguments& arguments) -> Value {
		Mob* target = mob(arguments, 0);
		target->hurt(target, arguments.integer(1, 0, MAX_AMOUNT), Direction::NONE);
		return {};
	});
	add("heal", [this](const Arguments& arguments) -> Value {
		Mob* target = mob(arguments, 0);
		const int amount = arguments.integer(1, 0, MAX_AMOUNT);
		const int max = static_cast<int>(getField(target, "maxHealth").number);
		if (amount > 0 && target->health < max) {
			target->health = Math::min(max, target->health + amount);
			if (mayAct()) target->getLevel()->add(new TextParticle(u""_s + amount, target->x, target->y, Color::GREEN));
		}
		return {};
	});
	add("nearestPlayer", [this](const Arguments& arguments) -> Value {
		if (Game::isMode(u"minicraft.settings.mode.creative"_s)) return {};
		Mob* from = mob(arguments, 0);
		return toValue(from->getLevel()->getClosestPlayer(from->x, from->y));
	});
	add("shoot", [this](const Arguments& arguments) -> Value {
		constexpr double MAX = ModProjectile::MAX_SPEED;
		return shoot(mob(arguments, 0), arguments.text(1, MAX_NAME), arguments.number(2, -MAX, MAX), arguments.number(3, -MAX, MAX));
	});
	add("shootAround", [this](const Arguments& arguments) -> Value {
		Mob* owner = mob(arguments, 0);
		const std::string name = arguments.text(1, MAX_NAME);
		const int count = arguments.integer(2, 1, 64);
		const double speed = arguments.get(3).isNil() ? 1 : arguments.number(3, 0, ModProjectile::MAX_SPEED);
		bool all = true;
		for (int i = 0; i < count; i++) {
			const double angle = 2 * Math::PI * i / count;
			all &= shoot(owner, name, Math::cos(angle) * speed, Math::sin(angle) * speed);
		}
		return all;
	});

	add("moveTowards", [this](const Arguments& arguments) -> Value {
		Mob* target = mob(arguments, 1);
		creature(arguments)->walk(target->x, target->y, false);
		return {};
	});
	add("moveAway", [this](const Arguments& arguments) -> Value {
		Mob* target = mob(arguments, 1);
		creature(arguments)->walk(target->x, target->y, true);
		return {};
	});
	add("stop", [this](const Arguments& arguments) -> Value {
		creature(arguments)->stop();
		return {};
	});
	add("teleport", [this](const Arguments& arguments) -> Value {
		const int x = arguments.integer(1, -MAX_POSITION, MAX_POSITION), y = arguments.integer(2, -MAX_POSITION, MAX_POSITION);
		if (Mob* target = mob(arguments, 0); instanceOf<Player>(target)) {
			auto* player = cast<Player>(target);
			if (Bed::inBed(player)) return false;
			player->stopRiding();
			player->x = x; // If the land is not there yet, the game waits for it.
			player->y = y;
			return true;
		}
		ModCreature* self = creature(arguments);
		if (!self->getLevel()->isGenerated(x >> 4, y >> 4)) return false;
		self->x = x;
		self->y = y;
		return true;
	});
	add("every", [this](const Arguments& arguments) -> Value {
		const int time = creature(arguments)->getScriptTime();
		return time > 0 && time % arguments.integer(1, 1, MAX_AMOUNT) == 0;
	});
	add("remove", [this](const Arguments& arguments) -> Value {
		creature(arguments)->remove();
		return {};
	});

	add("payStamina", [this](const Arguments& arguments) -> Value {
		return requirePlayer(mob(arguments, 0))->payStamina(arguments.integer(1, 0, Player::maxStamina));
	});
	add("give", [this](const Arguments& arguments) -> Value {
		Player* player = requirePlayer(mob(arguments, 0));
		Item* item = mod->findItemOfAnyMod(String::fromUtf8(arguments.text(1, MAX_NAME)));
		if (item == nullptr) return {};
		int amount = arguments.integer(2, 1, 100, 1);
		if (instanceOf<StackableItem>(item)) {
			cast<StackableItem>(item)->count = amount;
			amount = 1;
		}
		if (!mayAct(amount)) return {};
		for (int i = 0; i < amount; i++) {
			Item* rest = player->getInventory()->add(item->copy());
			if (rest != nullptr) player->getLevel()->dropItem(player->x, player->y, rest);
		}
		return {};
	});
	add("notify", [this](const Arguments& arguments) -> Value {
		Player* player = requirePlayer(mob(arguments, 0));
		String text = readMessage(arguments, 1);
		if (mayAct()) {
			Host::forEachPlayer([&] {
				if (Game::player == player) Game::notifications->add(text);
			});
		}
		return {};
	});
	addPlayerMethods(type);
	addChatMethods(type);
	entityType = environment->addType(std::move(type));
}

/** A value for a script that something remembered. */
static Value fromSaved(Object* value) {
	if (value == nullptr) return {};
	if (isBoxed<bool>(value)) return unbox<bool>(value);
	if (isBoxed<String>(value)) return unbox<String>(value).toUtf8();
	return unbox<double>(value);
}

/** A value of a script that can be remembered. Nil becomes null. */
static Object* toSaved(const Value& value, const std::string& place) {
	if (value.text.size() > ModCreature::MAX_DATA_SIZE) throw Error("this is too long for " + place);
	switch (value.kind) {
		case Value::Kind::Nil: return nullptr;
		case Value::Kind::Boolean: return box(value.boolean);
		case Value::Kind::Text: return box(String::fromUtf8(value.text));
		case Value::Kind::Number:
			if (!std::isfinite(value.number)) throw Error(place + " cannot have endless numbers");
			return box(value.number);
		default: throw Error(place + " can only have numbers, texts and booleans");
	}
}

void ModScripts::addDataType() {
	script::ObjectType type;
	type.name = "data";
	type.get = [](int64_t id, const std::string& field) -> Value {
		return fromSaved(cast<ModCreature>(requireMob(id))->getData(String::fromUtf8(field)));
	};
	type.set = [this](int64_t id, const std::string& field, const Value& value) {
		if (stopped) throw Error("the scripts of this mod were stopped");
		if (field.size() > ModCreature::MAX_DATA_SIZE) throw Error("this is too long for \"data\"");
		cast<ModCreature>(requireMob(id))->setData(String::fromUtf8(field), toSaved(value, "\"data\""));
	};
	dataType = environment->addType(std::move(type));
}

Value ModScripts::spawn(const Arguments& arguments) {
	ModCreature::Kind* kind = mod->findCreature(String::fromUtf8(arguments.text(0, MAX_NAME)));
	Level* level = findLevel(arguments, 1);
	const int x = arguments.integer(2, -MAX_POSITION, MAX_POSITION), y = arguments.integer(3, -MAX_POSITION, MAX_POSITION);
	if (creatures->size() >= MAX_CREATURES || !level->isGenerated(x >> 4, y >> 4) || (kind->boss && ModCreature::find(level, kind) != nullptr)) {
		return {};
	}
	auto* created = new ModCreature(kind);
	level->add(created, x, y);
	add(created);
	return toValue(created);
}

void ModScripts::addWorld() {
	auto add = [&](const char* name, script::Function function) { environment->addFunction("world", name, guarded(std::move(function))); };
	add("spawn", [this](const Arguments& arguments) { return spawn(arguments); });
	add("isAlive", [this](const Arguments& arguments) -> Value {
		ModCreature::Kind* kind = mod->findCreature(String::fromUtf8(arguments.text(0, MAX_NAME)));
		return ModCreature::find(findLevel(arguments, 1), kind) != nullptr;
	});
	add("creatures", [](const Arguments& arguments) -> Value {
		Level* level = findLevel(arguments, 0);
		const double x = arguments.number(1, -MAX_POSITION, MAX_POSITION), y = arguments.number(2, -MAX_POSITION, MAX_POSITION);
		const double radius = arguments.number(3, 0, 1000);
		std::vector<Value> found;
		for (Entity* entity : level->getEntitiesToSave()) {
			if (instanceOf<Mob>(entity) && !instanceOf<Player>(entity) && isInWorld(entity) && Math::hypot(entity->x - x, entity->y - y) <= radius) {
				found.push_back(toValue(entity));
			}
		}
		return Value::listOf(std::move(found));
	});
	add("time", [](const Arguments&) -> Value { return Updater::getTime()->name().toLowerCase().toUtf8(); });
	add("playSound", [this](const Arguments& arguments) -> Value {
		String name = mod->getSoundKey(String::fromUtf8(arguments.text(0, MAX_NAME)));
		if (mayAct()) Sound::play(name);
		return {};
	});
	add("notifyAll", [this](const Arguments& arguments) -> Value {
		String text = readMessage(arguments, 0);
		if (mayAct()) Host::forEachPlayer([&] { Game::notifications->add(text); });
		return {};
	});
	add("drop", [this](const Arguments& arguments) -> Value {
		Item* item = mod->findItemOfAnyMod(String::fromUtf8(arguments.text(0, MAX_NAME)));
		Level* level = findLevel(arguments, 1);
		const int x = arguments.integer(2, -MAX_POSITION, MAX_POSITION), y = arguments.integer(3, -MAX_POSITION, MAX_POSITION);
		const int amount = arguments.integer(4, 1, 100, 1);
		if (item != nullptr && level->isGenerated(x >> 4, y >> 4) && mayAct(amount)) level->dropItem(x, y, amount, Array<Item*> {item});
		return {};
	});
}

void ModScripts::addWorldEvents() {
	auto add = [&](const char* name, script::Function function) { environment->addFunction("world", name, guarded(std::move(function))); };
	add("startEvent", [this](const Arguments& arguments) -> Value { return ModEvent::start(mod->findEvent(String::fromUtf8(arguments.text(0, MAX_NAME)))); });
	add("stopEvent", [](const Arguments&) -> Value {
		ModEvent::stop();
		return {};
	});
	add("event", [](const Arguments&) -> Value {
		ModEvent* event = ModEvent::getCurrent();
		if (event == nullptr) return {};
		String name = event->getKind()->name;
		return Value::tableOf({{"name", name.toUtf8()}, {"title", Localization::getLocalized(name, Array<Object*>()).toUtf8()},
			{"wave", event->getWave()}, {"waves", event->getKind()->waves.length}, {"left", event->getCreaturesLeft()}, {"seconds", event->getSecondsLeft()}});
	});
	add("get", [this](const Arguments& arguments) -> Value { return fromSaved(WorldNotes::getValue(mod->id, String::fromUtf8(arguments.text(0, MAX_NAME)))); });
	add("set", [this](const Arguments& arguments) -> Value {
		WorldNotes::setValue(mod->id, String::fromUtf8(arguments.text(0, MAX_NAME)), toSaved(arguments.get(1), "world.set"));
		return {};
	});
}

void ModScripts::addMod() {
	environment->addFunction("mod", "option", [this](const Arguments& arguments) -> Value {
		String name = String::fromUtf8(arguments.text(0, MAX_NAME));
		for (ModOption* option : *mod->options) {
			if (!option->name.equals(name)) continue;
			if (option->type == ModOption::Type::Toggle) return option->get() == 1;
			if (option->type == ModOption::Type::Choice) return option->choices[option->get()].toUtf8();
			return option->get();
		}
		throw Error("mod.json has no option \"" + name.toUtf8() + "\"");
	});
	environment->addFunction("mod", "text", [this](const Arguments& arguments) -> Value {
		return mod->translate(String::fromUtf8(arguments.text(0, 4000))).toUtf8();
	});
}

template<class T> static void removeGone(ArrayList<T*>* list) {
	for (int i = list->size() - 1; i >= 0; i--) {
		if (!isInWorld(list->get(i))) list->remove(i);
	}
}

void ModScripts::startTick() {
	if (all == nullptr) return;
	for (ModScripts* scripts : *all) {
		scripts->environment->startTick();
		scripts->actions = 0;
		removeGone(scripts->creatures);
		removeGone(scripts->projectiles);
	}
	static int time = 0;
	if (known != nullptr && ++time % 600 == 0) {
		auto* kept = new HashMap<Integer, Entity*>();
		for (auto* entry : *known->entrySet()) {
			if (isInWorld(entry->getValue())) kept->put(entry->getKey(), entry->getValue());
		}
		known = kept;
	}
}

} // namespace minicraft
