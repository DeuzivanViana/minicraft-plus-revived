#include "minicraft/mod/ui/ModInterface.h"

#include "minicraft/core/Game.h"
#include "minicraft/core/Renderer.h"
#include "minicraft/core/io/InputHandler.h"
#include "minicraft/gfx/Screen.h"
#include "minicraft/mod/ContentMod.h"
#include "minicraft/mod/ContentMods.h"
#include "minicraft/mod/ModReload.h"
#include "minicraft/mod/script/ModScripts.h"
#include "minicraft/mod/ui/HudPart.h"
#include "minicraft/mod/ui/ModScreen.h"
#include "minicraft/mod/ui/PlayerInterface.h"
#include "minicraft/screen/AchievementsDisplay.h"
#include "minicraft/screen/ContainerDisplay.h"
#include "minicraft/screen/CraftingDisplay.h"
#include "minicraft/screen/PlayerInvDisplay.h"
#include "minicraft/screen/QuestsDisplay.h"

namespace minicraft {

PlayerInterface* PlayerInterface::current = new PlayerInterface();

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

String ModInterface::describeConflicts(ContentMod* mod) {
	if (mod->interfaceScript == nullptr || !mod->isLoaded() || mod->getScripts()->isStopped()) return u""_s;
	String text = u""_s;
	String lastName = nullptr;
	for (const char* name : {"inventory", "crafting", "chest", "quests", "achievements", "hud"}) {
		String function = String::fromUtf8(name);
		if (!mod->getScripts()->has(mod->interfaceScript, name)) continue;
		ContentMod* first = find(function);
		if (first == nullptr || first == mod) continue;
		if (first->name.equals(lastName)) {
			text = text + u", "_s + function;
		} else {
			text = text + (text.isEmpty() ? u""_s : u"; "_s) + first->name + u": "_s + function;
		}
		lastName = first->name;
	}
	return text;
}

TouchArrangement* ModInterface::getTouchArrangement() {
	for (ContentMod* mod : *ContentMods::getAll()) {
		if (mod->isLoaded() && mod->getTouchArrangement() != nullptr) return mod->getTouchArrangement();
	}
	return nullptr;
}

ArrayList<ContentMod::Key*>* ModInterface::getKeys() {
	auto* keys = new ArrayList<ContentMod::Key*>();
	for (ContentMod* mod : *ContentMods::getAll()) {
		if (mod->isLoaded()) keys->addAll(mod->keys);
	}
	return keys;
}

static int keysVersion = 0;

int ModInterface::getKeysVersion() { return keysVersion; }

void ModInterface::updateKeys() {
	keysVersion++;
	if (Game::input == nullptr) return;
	auto* keys = new HashMap<String, String>();
	for (ContentMod::Key* key : *getKeys()) keys->put(key->action, key->key);
	Game::input->setModKeys(keys);
}

void ModInterface::tick() {
	PlayerInterface* state = PlayerInterface::current;
	if (!ModReload::isWorldOpen()) {
		state->hud = nullptr;
		return;
	}
	if (Game::getDisplay() == nullptr) {
		for (ContentMod* mod : *ContentMods::getAll()) {
			if (mod->interfaceScript == nullptr || !mod->isLoaded() || mod->getScripts()->isStopped()) continue;
			for (ContentMod::Key* key : *mod->keys) {
				if (Game::getDisplay() != nullptr || !Game::input->getMappedKey(key->action)->isClicked()) continue;
				auto* ui = new ModUi(new UiMemory(), UiInput(), Screen::w, Screen::h);
				mod->getScripts()->runUi(mod->interfaceScript, u"key"_s, ui, nullptr, key->name);
			}
		}
	}
	ContentMod* mod = find(u"hud"_s);
	state->hud = nullptr;
	if (mod == nullptr) return;
	UiInput input;
	input.isTouch = Game::input->getLastInputType() == 2;
	input.isHud = true;
	input.tapped = state->hudTapped;
	input.tapX = state->hudTapX;
	input.tapY = state->hudTapY;
	state->hudTapped = false;
	auto* hud = new ModUi(state->hudMemory, input, state->hudWidth, Screen::h);
	mod->getScripts()->runUi(mod->interfaceScript, u"hud"_s, hud, nullptr, u""_s);
	if (mod->getScripts()->isStopped()) return;
	hud->finish();
	state->hud = hud;
}

bool ModInterface::tapHud(int x, int y) {
	PlayerInterface* state = PlayerInterface::current;
	if (state->hud == nullptr || Game::getDisplay() != nullptr) return false;
	x += (state->hudWidth - Renderer::WIDTH) / 2; // A display is always as wide as on a PC.
	UiMemory::Place* place = state->hudMemory->findPlace(x, y);
	if (place == nullptr) return false;
	state->hudTapped = true;
	state->hudTapX = x;
	state->hudTapY = y;
	return true;
}

HudPart::HudPart(const char* name) {
	ModUi* hud = PlayerInterface::current->hud;
	if (hud == nullptr) return;
	String part = String::fromUtf8(name);
	visible = !hud->isHidden(part);
	Array<int> move = hud->getMove(part);
	if (move != nullptr) Renderer::screen->setOffset(-move[0], -move[1]);
}

HudPart::~HudPart() {
	if (PlayerInterface::current->hud != nullptr) Renderer::screen->setOffset(0, 0);
}

} // namespace minicraft
