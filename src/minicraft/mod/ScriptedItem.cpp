#include "minicraft/mod/ScriptedItem.h"

#include "minicraft/entity/mob/Player.h"
#include "minicraft/mod/script/ModScripts.h"

namespace minicraft {

bool ItemScript::use(Item* item, Player* player) const {
	return scripts->call(name, "use", {ModScripts::toValue(player), item->getName().toUtf8()}).isTrue();
}

void ItemScript::hit(Item* item, Player* player, Mob* target, int damage) const {
	scripts->call(name, "hit", {ModScripts::toValue(player), ModScripts::toValue(target), damage, item->getName().toUtf8()});
}

bool ScriptedItem::interactOn(Tile* tile, Level* level, int xt, int yt, Player* player, Direction* attackDir) {
	return StackableItem::interactOn(script.use(this, player));
}

void ScriptedTool::onSwing(Player* player) {
	if (script.use(this, player)) {
		payDurability();
	}
}

void ScriptedTool::onHit(Player* player, Mob* target, int damage) {
	script.hit(this, player, target, damage);
}

ScriptedTool* ScriptedTool::copy() {
	auto* tool = new ScriptedTool(getName(), sprite, type, level, maxDur, getExtraAttack(), script);
	tool->dur = dur;
	return tool;
}

} // namespace minicraft
