#include "minicraft/mod/ui/ModInterface.h"

#include "minicraft/mod/ContentMod.h"
#include "minicraft/mod/ContentMods.h"
#include "minicraft/mod/ModReload.h"
#include "minicraft/mod/script/ModScripts.h"
#include "minicraft/mod/ui/ModScreen.h"
#include "minicraft/screen/AchievementsDisplay.h"
#include "minicraft/screen/ContainerDisplay.h"
#include "minicraft/screen/CraftingDisplay.h"
#include "minicraft/screen/PlayerInvDisplay.h"
#include "minicraft/screen/QuestsDisplay.h"

namespace minicraft {

String ModInterface::nameOf(Display* display) {
	if (instanceOf<PlayerInvDisplay>(display)) return u"inventory"_s;
	if (instanceOf<CraftingDisplay>(display)) return u"crafting"_s;
	if (instanceOf<ContainerDisplay>(display)) return u"chest"_s;
	if (instanceOf<QuestsDisplay>(display)) return u"quests"_s;
	if (instanceOf<AchievementsDisplay>(display)) return u"achievements"_s;
	return nullptr;
}

ContentMod* ModInterface::find(String function) {
	for (ContentMod* mod : *ContentMods::getAll()) {
		if (mod->interfaceScript == nullptr || !mod->isLoaded()) continue;
		ModScripts* scripts = mod->getScripts();
		if (!scripts->isStopped() && scripts->has(mod->interfaceScript, function.toUtf8().c_str())) return mod;
	}
	return nullptr;
}

Display* ModInterface::replace(Display* display) {
	String name = nameOf(display);
	if (name == nullptr || !ModReload::isWorldOpen()) return display;
	ContentMod* mod = find(name);
	return mod == nullptr ? display : new ModScreen(mod->getScripts(), mod->interfaceScript, name, display, u""_s);
}

} // namespace minicraft
