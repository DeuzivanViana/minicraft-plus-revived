#include "minicraft/mod/ModRules.h"

#include "minicraft/mod/JsonReader.h"

namespace minicraft {

static ModRules current;

static constexpr struct { const char* name; int ModRules::*value; int min, max; } PERCENTAGES[] = {
	{"day length", &ModRules::dayLength, 25, 1000},
	{"hunger", &ModRules::hunger, 0, 500},
	{"damage to players", &ModRules::damageToPlayers, 0, 1000},
	{"damage by players", &ModRules::damageByPlayers, 10, 1000},
	{"creature limit", &ModRules::creatureLimit, 0, 300},
};

ModRules* ModRules::read(JsonReader* reader) {
	auto* rules = new ModRules();
	for (const auto& [name, value, min, max] : PERCENTAGES) {
		rules->*value = reader->getInt(String::fromUtf8(name), min, max, 100);
	}
	rules->explosionsBreakTiles = reader->getBoolean(u"explosions break tiles"_s, true);
	rules->keepItems = reader->getBoolean(u"keep items"_s, false);
	reader->finish();
	return rules;
}

const ModRules& ModRules::get() {
	return current;
}

void ModRules::add(const ModRules& rules) {
	for (const auto& [name, value, min, max] : PERCENTAGES) {
		current.*value = Math::max(min, Math::min(max, current.*value * rules.*value / 100));
	}
	current.explosionsBreakTiles &= rules.explosionsBreakTiles;
	current.keepItems |= rules.keepItems;
}

void ModRules::removeMods() {
	current = ModRules();
}

int ModRules::scale(int damage, int percent) {
	if (percent == 100 || damage <= 0) {
		return damage;
	}
	const int64_t scaled = (static_cast<int64_t>(damage) * percent + 50) / 100;
	return percent == 0 ? 0 : static_cast<int>(Math::max(int64_t(1), Math::min(scaled, int64_t(INT32_MAX))));
}

} // namespace minicraft
