// What scripts can do with the chat, and what commands need to change the world and the players. See docs/modding.md.

#include "minicraft/core/Game.h"
#include "minicraft/core/Updater.h"
#include "minicraft/core/World.h"
#include "minicraft/core/io/Settings.h"
#include "minicraft/entity/EntityRegistry.h"
#include "minicraft/entity/mob/Player.h"
#include "minicraft/item/Item.h"
#include "minicraft/item/Items.h"
#include "minicraft/level/Level.h"
#include "minicraft/mod/ModCreature.h"
#include "minicraft/mod/chat/Chat.h"
#include "minicraft/mod/script/ApiValues.h"
#include "minicraft/mod/script/ModScripts.h"
#include "minicraft/mod/ui/PlayerInterface.h"
#include "minicraft/multiplayer/Guest.h"
#include "minicraft/multiplayer/Host.h"

namespace minicraft {

using script::Arguments;
using script::Error;
using script::Value;

static constexpr int MAX_POSITION = 100'000'000, MAX_SUMMONED = 100;

/** Does something in the place of a player, who is not always the current one. */
static void as(Player* player, const std::function<void()>& action) {
	Host::forEachPlayer([&] {
		if (Game::player == player) action();
	});
}

void ModScripts::addChatMethods(script::ObjectType& type) {
	auto add = [&](const char* name, std::function<Value(Player*, const Arguments&)> function) {
		type.methods.emplace_back(name, guarded([this, function = std::move(function)](const Arguments& arguments) {
			Mob* self = mob(arguments, 0);
			if (!instanceOf<Player>(self)) throw Error("this only works with players");
			return function(cast<Player>(self), arguments);
		}));
	};
	auto readText = [](const Arguments& arguments) { return String::fromUtf8(arguments.text(1, 4000)); };

	add("submit", [=, this](Player* self, const Arguments& arguments) -> Value {
		String text = readText(arguments);
		if (mayAct()) as(self, [&] { Chat::submit(text); });
		return {};
	});
	add("tell", [=, this](Player* self, const Arguments& arguments) -> Value {
		String text = readText(arguments);
		if (mayAct()) as(self, [&] { Chat::tell(text); });
		return {};
	});
	auto readOther = [this](const Arguments& arguments) {
		Mob* other = mob(arguments, 1);
		if (!instanceOf<Player>(other)) throw Error("this only works with players");
		return cast<Player>(other);
	};
	add("mute", [=](Player* self, const Arguments& arguments) -> Value {
		Player* other = readOther(arguments);
		bool done = false;
		as(self, [&] { done = Chat::mute(other); });
		return done;
	});
	add("unmute", [](Player* self, const Arguments& arguments) -> Value {
		String name = String::fromUtf8(arguments.text(1, api::MAX_NAME));
		bool done = false;
		as(self, [&] { done = Chat::unmute(name); });
		return done;
	});
	add("hasMuted", [=](Player* self, const Arguments& arguments) -> Value {
		Player* other = readOther(arguments);
		bool found = false;
		as(self, [&] { found = Chat::hasMuted(other); });
		return found;
	});
	add("messages", [](Player* self, const Arguments& arguments) -> Value {
		const int count = arguments.integer(1, 1, Chat::MAX_MESSAGES, Chat::MAX_MESSAGES);
		std::vector<Value> found;
		as(self, [&] {
			ArrayList<ChatMessage*>* messages = PlayerInterface::current->messages;
			const int64_t now = System::currentTimeMillis();
			for (int i = Math::max(0, messages->size() - count); i < messages->size(); i++) {
				ChatMessage* message = messages->get(i);
				Value value = Value::tableOf({{"text", message->text.toUtf8()}, {"color", message->color}, {"age", static_cast<double>(now - message->time) / 1000}});
				if (message->name != nullptr) value.fields.emplace_back("name", message->name.toUtf8());
				found.push_back(std::move(value));
			}
		});
		return Value::listOf(std::move(found));
	});
	add("notifications", [](Player* self, const Arguments&) -> Value {
		std::vector<Value> found;
		as(self, [&] {
			for (String text : *Game::notifications) found.push_back(text.toUtf8());
		});
		return Value::listOf(std::move(found));
	});
	add("commands", [](Player* self, const Arguments&) -> Value {
		std::vector<Value> found;
		as(self, [&] {
			for (ChatCommand* command : *Chat::getCommands()) {
				if (!Chat::isAllowed(command)) continue;
				found.push_back(Value::tableOf({{"name", command->name.toUtf8()}, {"usage", command->getUsage().toUtf8()}, {"help", command->getHelp().toUtf8()}, {"cheat", command->isCheat}}));
			}
		});
		return Value::listOf(std::move(found));
	});
	add("feed", [](Player* self, const Arguments& arguments) -> Value {
		self->hunger = Math::min(Player::maxHunger, self->hunger + arguments.integer(1, 0, Player::maxHunger));
		return {};
	});
}

void ModScripts::addCommandWorld() {
	auto add = [&](const char* name, script::Function function) { environment->addFunction("world", name, guarded(std::move(function))); };
	auto requireHost = [] {
		if (!Chat::isHostCommand()) throw Error("this is only possible in a command that the host uses");
	};
	add("players", [](const Arguments&) -> Value {
		std::vector<Value> players;
		Host::forEachPlayer([&] { players.push_back(toValue(Game::player)); });
		return Value::listOf(std::move(players));
	});
	add("mode", [](const Arguments&) -> Value {
		String mode = unbox<String>(Settings::get(u"mode"_s));
		return mode.substring(mode.lastIndexOf(u"."_s) + 1).toUtf8();
	});
	add("setMode", [](const Arguments& arguments) -> Value {
		const std::string mode = arguments.text(0, 20);
		if (mode != "creative" && mode != "survival") throw Error("the mode can only change to \"creative\" or \"survival\"");
		if (Game::isMode(u"minicraft.settings.mode.score"_s)) return false;
		Settings::set(u"mode"_s, box(u"minicraft.settings.mode."_s + String::fromUtf8(mode)));
		return true;
	});
	add("seed", [](const Arguments&) -> Value { return std::to_string(World::getWorldSeed()); });
	add("findItem", [](const Arguments& arguments) -> Value {
		String name = String::fromUtf8(arguments.text(0, api::MAX_NAME)).trim();
		for (Item* item : *Items::getAll()) {
			if (item->getName().equalsIgnoreCase(name) || String::fromUtf8(api::titleOf(item)).equalsIgnoreCase(name)) return item->getName().toUtf8();
		}
		return {};
	});
	add("clock", [](const Arguments&) -> Value { return Updater::tickCount * 24.0 / Updater::dayLength; });
	add("setTime", [](const Arguments& arguments) -> Value {
		const std::string name = arguments.text(0, 20);
		for (Updater::Time* time : Updater::Time::values()) {
			if (time->name().toLowerCase().toUtf8() != name) continue;
			Updater::changeTimeOfDay(time);
			return true;
		}
		return false;
	});
	add("summon", [this](const Arguments& arguments) -> Value {
		String name = String::fromUtf8(arguments.text(0, api::MAX_NAME));
		Level* level = Game::levels[World::lvlIdx(arguments.integer(1, -4, 1))];
		const int x = arguments.integer(2, -MAX_POSITION, MAX_POSITION), y = arguments.integer(3, -MAX_POSITION, MAX_POSITION);
		if (level == nullptr || !level->isGenerated(x >> 4, y >> 4) || !mayAct()) return {};
		for (String key : *EntityRegistry::getNames()) {
			if (!key.equalsIgnoreCase(name)) continue;
			int near = 0;
			for (Entity* entity : level->getEntitiesToSave()) near += instanceOf<Mob>(entity) && Math::abs(entity->x - x) + Math::abs(entity->y - y) < 500;
			if (near >= MAX_SUMMONED) return {};
			// These bosses keep their state outside of the creature.
			if (key.equals(u"AirWizard"_s) || key.equals(u"ObsidianKnight"_s) || key.equals(u"Player"_s)) return {};
			Entity* entity = EntityRegistry::create(key, 1);
			if (!instanceOf<Mob>(entity) || instanceOf<Player>(entity)) return {};
			if (instanceOf<ModCreature>(entity) && cast<ModCreature>(entity)->getKind()->boss && ModCreature::find(level, cast<ModCreature>(entity)->getKind()) != nullptr) return {};
			level->add(entity, x, y);
			return toValue(entity);
		}
		return {};
	});
	add("setOperator", [=, this](const Arguments& arguments) -> Value {
		requireHost();
		auto* player = dynamic_cast<Player*>(mob(arguments, 0));
		if (player == nullptr || Host::getName(player) == nullptr) return false; // The host always may do everything.
		as(player, [&] { PlayerInterface::current->isOperator = arguments.get(1).isTrue(); });
		return true;
	});
	add("kick", [=, this](const Arguments& arguments) -> Value {
		requireHost();
		return Host::kick(dynamic_cast<Player*>(mob(arguments, 0)));
	});
}

} // namespace minicraft
