#include "minicraft/core/io/InputHandler.h"

#include "minicraft/core/io/ControllerButton.h"
#include "minicraft/touch/TouchControls.h"
#include "minicraft/util/Logging.h"
#include "platform/Platform.h"

namespace minicraft {

Predicate<String>* InputHandler::maskAll = nullptr;
InputHandler::Key* InputHandler::keyMask = nullptr;

void InputHandler::initClass() {
	static bool initialized = false;
	if (initialized)
		return;
	initialized = true;

	maskAll = lambda<Predicate<String>>([=](String k) -> bool { return true; });
	keyMask = new CustomKey();
}

String InputHandler::getChangedKey() {
	String key = keyChanged + u";"_s + keymap->get(keyChanged);
	keyChanged = nullptr;
	return key;
}

InputHandler::InputHandler() : InputHandler(true) {}

InputHandler* InputHandler::createForGuest(HashMap<String, String>* labels, bool isTouch) {
	InputHandler* input = new InputHandler(false);
	input->labels = labels;
	input->labelsAreTouch = isTouch;
	return input;
}

InputHandler::InputHandler(bool hasDevices) {
	controllerButtonBooleanMapJust = new HashMap<ControllerButton*, Boolean>();
	controllerButtonBooleanMap = new HashMap<ControllerButton*, Boolean>();
	lastInputActivityListener = new InputHandler::LastInputActivityListener(this);
	buttonMap = new HashMap<String, ControllerButton*>();
	keymap = new LinkedHashMap<String, String>();                 // Stores custom key name with physical key name in keyboard.
	keyboard = new HashMap<String, InputHandler::PhysicalKey*>(); // Stores physical keyboard keys; auto-generated :D

	actions = new HashMap<String, InputHandler::PhysicalKey*>();

	initKeyMap(); // This is seperate so I can make a "restore defaults" option.
	initButtonMap();
	for (ControllerButton* btn : ControllerButton::values()) {
		controllerButtonBooleanMap->put(btn, Boolean(false));
		controllerButtonBooleanMapJust->put(btn, Boolean(false));
	}

	// I'm not entirely sure if this is necessary... but it doesn't hurt.
	keyboard->put(u"SHIFT"_s, new InputHandler::PhysicalKey(true));
	keyboard->put(u"CTRL"_s, new InputHandler::PhysicalKey(true));
	keyboard->put(u"ALT"_s, new InputHandler::PhysicalKey(true));

	if (!hasDevices) {
		return;
	}
	controllersSupported = platform::Gamepad::init();
	if (!controllersSupported) {
		Logging::CONTROLLER->error(box(u"Controllers are not support, being disabled."_s));
	} else if (platform::Gamepad::getCount() > 0) {
		Logging::CONTROLLER->debug(box(u"Controller Detected: "_s + platform::Gamepad::getName()));
	} else {
		Logging::CONTROLLER->debug(box(u"No Controllers Detected, moving on."_s));
	}
}

void InputHandler::initKeyMap() {
	keymap->put(u"MOVE-UP"_s, u"UP|W"_s);
	keymap->put(u"MOVE-DOWN"_s, u"DOWN|S"_s);
	keymap->put(u"MOVE-LEFT"_s, u"LEFT|A"_s);
	keymap->put(u"MOVE-RIGHT"_s, u"RIGHT|D"_s);

	keymap->put(u"CURSOR-UP"_s, u"UP"_s);
	keymap->put(u"CURSOR-DOWN"_s, u"DOWN"_s);
	keymap->put(u"CURSOR-LEFT"_s, u"LEFT"_s);
	keymap->put(u"CURSOR-RIGHT"_s, u"RIGHT"_s);

	keymap->put(u"SELECT"_s, u"ENTER"_s);
	keymap->put(u"EXIT"_s, u"ESCAPE"_s);

	keymap->put(u"QUICKSAVE"_s, u"R"_s); // Saves the game while still playing

	keymap->put(u"ATTACK"_s, u"C|SPACE|ENTER"_s); // Attack action references "C" key
	keymap->put(u"MENU"_s, u"X|E"_s);             // And so on... menu does various things.
	keymap->put(u"CRAFT"_s, u"Z|SHIFT-E"_s);      // Open/close personal crafting window.
	keymap->put(u"PICKUP"_s, u"V|P"_s);           // Pickup torches / furniture; this replaces the power glove.
	keymap->put(
		u"DROP-ONE"_s, u"Q"_s); // Drops the item in your hand, or selected in your inventory, by ones; it won't drop an entire stack
	keymap->put(
		u"DROP-STACK"_s, u"SHIFT-Q"_s); // Drops the item in your hand, or selected in your inventory, entirely; even if it's a stack.

	// Toggle inventory searcher bar
	keymap->put(u"SEARCHER-BAR"_s, u"SHIFT-F"_s);

	// Seek for next/previous match in inventory searcher bar
	keymap->put(u"PAGE-UP"_s, u"PAGE_UP"_s);
	keymap->put(u"PAGE-DOWN"_s, u"PAGE_DOWN"_s);

	keymap->put(u"PAUSE"_s, u"ESCAPE"_s); // Pause the Game.

	keymap->put(u"POTIONEFFECTS"_s, u"P"_s);      // Toggle potion effect display
	keymap->put(u"SIMPPOTIONEFFECTS"_s, u"O"_s);  // Whether to simplify the potion effect display
	keymap->put(u"EXPANDQUESTDISPLAY"_s, u"L"_s); // Expands the quest display
	keymap->put(u"TOGGLEHUD"_s, u"F1"_s);         // Toggle HUD
	keymap->put(u"SCREENSHOT"_s, u"F2"_s);        // To make screenshot
	keymap->put(u"INFO"_s, u"SHIFT-I"_s);         // Toggle player stats display

	keymap->put(u"FULLSCREEN"_s, u"F11"_s);
}

void InputHandler::initButtonMap() {
	buttonMap->put(u"MOVE-UP"_s, ControllerButton::DPAD_UP);
	buttonMap->put(u"MOVE-DOWN"_s, ControllerButton::DPAD_DOWN);
	buttonMap->put(u"MOVE-LEFT"_s, ControllerButton::DPAD_LEFT);
	buttonMap->put(u"MOVE-RIGHT"_s, ControllerButton::DPAD_RIGHT);

	buttonMap->put(u"CURSOR-UP"_s, ControllerButton::DPAD_UP);
	buttonMap->put(u"CURSOR-DOWN"_s, ControllerButton::DPAD_DOWN);
	buttonMap->put(u"CURSOR-LEFT"_s, ControllerButton::DPAD_LEFT);
	buttonMap->put(u"CURSOR-RIGHT"_s, ControllerButton::DPAD_RIGHT);

	buttonMap->put(u"SELECT"_s, ControllerButton::A);
	buttonMap->put(u"EXIT"_s, ControllerButton::B);

	buttonMap->put(u"ATTACK"_s, ControllerButton::A);
	buttonMap->put(u"MENU"_s, ControllerButton::X);
	buttonMap->put(u"CRAFT"_s, ControllerButton::Y);
	buttonMap->put(u"PICKUP"_s, ControllerButton::LEFTBUMPER);

	buttonMap->put(u"SEARCHER-BAR"_s, ControllerButton::START);

	buttonMap->put(u"PAUSE"_s, ControllerButton::START);

	buttonMap->put(u"DROP-ONE"_s, ControllerButton::RIGHTBUMPER);
	buttonMap->put(u"DROP-STACK"_s, ControllerButton::RIGHTSTICK);
}

void InputHandler::resetKeyBindings() {
	keymap->clear();
	initKeyMap();
	unusedKeys->clear();
	for (auto* key : *modKeys->entrySet()) {
		keymap->put(key->getKey(), key->getValue());
	}
}

void InputHandler::setModKeys(HashMap<String, String>* keys) {
	for (auto* key : *modKeys->entrySet()) {
		if (!keymap->get(key->getKey()).equals(key->getValue())) {
			unusedKeys->put(key->getKey(), keymap->get(key->getKey()));
		}
		keymap->remove(key->getKey());
	}
	modKeys = keys;
	for (auto* key : *modKeys->entrySet()) {
		keymap->put(key->getKey(), unusedKeys->getOrDefault(key->getKey(), key->getValue()));
		unusedKeys->remove(key->getKey());
	}
}

Array<String> InputHandler::getSavedKeys() {
	auto* saved = new ArrayList<String>(Arrays::asList<String>(getKeyPrefs()));
	for (auto* key : *unusedKeys->entrySet()) {
		saved->add(key->getKey() + u";"_s + key->getValue());
	}
	return saved->toArray(newArray<String>(0));
}

void InputHandler::tick() {
	lastKeyTyped = keyTypedBuffer;
	keyTypedBuffer = u""_s;
	inputMask = nullptr;
	{
		SynchronizedLock lock;

		for (InputHandler::PhysicalKey* key : *keyboard->values()) {
			key->tick();
		} // Call tick() for each key.
		for (InputHandler::PhysicalKey* key : *actions->values()) {
			key->tick();
		}
	}

	if (labels == nullptr) {
		lastInputActivityListener->tick();
	}

	// Also update the controller button state.
	if (controllersSupported) {
		platform::Gamepad::update();
		for (ControllerButton* btn : ControllerButton::values()) {
			bool pressed = platform::Gamepad::isButtonPressed(btn->ordinal());
			controllerButtonBooleanMapJust->put(btn, Boolean(pressed && !controllerButtonBooleanMap->get(btn)));
			controllerButtonBooleanMap->put(btn, Boolean(pressed));
		}
	}

	if (leftTriggerCooldown > 0) {
		leftTriggerCooldown--;
	}
	if (rightTriggerCooldown > 0) {
		rightTriggerCooldown--;
	}
}

void InputHandler::maskInput(Predicate<String>* filter) {
	if (filter == nullptr) {
		filter = maskAll;
	}
	inputMask = inputMask == nullptr ? filter : inputMask->and_(filter);
}

void InputHandler::setAction(String action, bool pressed) {
	action = action.toUpperCase(Locale::ENGLISH);
	if (!actions->containsKey(action)) {
		actions->put(action, new InputHandler::PhysicalKey());
	}
	actions->get(action)->toggle(pressed);
}

void InputHandler::setAction(String action, bool down, bool clicked) {
	action = action.toUpperCase(Locale::ENGLISH);
	if (!actions->containsKey(action)) {
		actions->put(action, new InputHandler::PhysicalKey());
	}
	actions->get(action)->set(down, clicked);
}

void InputHandler::releaseAll() {
	if (labels == nullptr) {
		TouchControls::releaseAll();
	}
	for (InputHandler::PhysicalKey* key : *actions->values()) {
		key->release();
	}
	for (InputHandler::PhysicalKey* key : *keyboard->values()) {
		key->release();
	}
}

void InputHandler::setKey(String keymapKey, String keyboardKey) {
	if (keymapKey != nullptr && keymap->containsKey(keymapKey)) {
		// The keyboardKey can be null, I suppose, if you want to disable a key...
		keymap->put(keymapKey, keyboardKey);
	} else if (keymapKey != nullptr && keymapKey.contains(u"/"_s)) { // Of a mod
		unusedKeys->put(keymapKey, keyboardKey);
	}
}

String InputHandler::getMapping(String actionKey) {
	actionKey = actionKey.toUpperCase();
	if (labels != nullptr) {
		return labels->getOrDefault(actionKey, u"NO_KEY"_s);
	}
	if (String button = TouchControls::getMapping(actionKey); button != nullptr) {
		return button;
	}
	if (lastInputActivityListener->lastButtonActivityTimestamp > lastInputActivityListener->lastKeyActivityTimestamp) {
		if (buttonMap->containsKey(actionKey)) {
			return buttonMap->get(actionKey)->toString().replace(u"_"_s, u"-"_s);
		}
	}

	if (keymap->containsKey(actionKey)) {
		return keymap->get(actionKey).replace(u"|"_s, u"/"_s);
	}

	return u"NO_KEY"_s;
}

String InputHandler::selectMapping(String keyMap, String buttonMap) {
	if (lastInputActivityListener->lastButtonActivityTimestamp > lastInputActivityListener->lastKeyActivityTimestamp) {
		return buttonMap;
	} else {
		return keyMap;
	}
}

int InputHandler::getLastInputType() {
	if (labels != nullptr) {
		return labelsAreTouch ? 2 : 0;
	}
	if (TouchControls::isInUse()) {
		return 2;
	}
	if (lastInputActivityListener->lastButtonActivityTimestamp > lastInputActivityListener->lastKeyActivityTimestamp) {
		return 1;
	} else {
		return 0;
	}
}

InputHandler::Key* InputHandler::getMappedKey(String keyText) {
	keyText = keyText.toUpperCase(Locale::ENGLISH); // Prevent errors due to improper "casing"
	InputHandler::PhysicalKey* action = actions->get(keyText);
	if (action != nullptr && (action->isDown() || action->isClicked())) {
		// While a guest types a text, only the enter key does something, like with a keyboard on this device.
		if (labels != nullptr && inputMask != nullptr && inputMask->test(u"A"_s)) {
			InputHandler::PhysicalKey* enter = actions->get(u"ENTER"_s);
			return enter != nullptr && (enter->isDown() || enter->isClicked()) ? (InputHandler::Key*)action : keyMask;
		}
		return action;
	}
	{
		SynchronizedLock lock;

		// If the passed-in key equals one in keymap, then replace it with its match, a key in keyboard.
		if (keymap->containsKey(keyText)) {
			// If false, we assume that keytext is a physical key.
			keyText = keymap->get(keyText);
		} // Converts action name to physical key name
	}

	if (keyText.contains(u"|"_s)) {
		/// Multiple key possibilities exist for this action; so, combine the results of each one!
		ArrayList<InputHandler::Key*>* keys = new ArrayList<InputHandler::Key*>();
		for (String keyposs :
			keyText.split(
				u"\\|"_s)) { // String.split() uses regex, and "|" is a special character, so it must be escaped; but the backslash must be passed in, so it needs escaping.
			// It really does combine using "or":
			keys->add(getMappedKey(keyposs));
		}
		return new InputHandler::ORKey(keys);
	}

	// Complex compound key binding support.
	HashSet<InputHandler::Key*>* keys = new HashSet<InputHandler::Key*>();
	{
		SynchronizedLock lock;

		Array<String> split = keyText.split(u"\\+"_s);
		for (String s : split) {
			keys->add(getKey(keymap->getOrDefault(s, s)));
		}
	}

	//if(key.clicked && Game.debug) System.out.println("Processed key: " + keytext + " is clicked; tickNum=" + ticks);
	return new InputHandler::CompoundedKey(keys); // Return the Key object.
}

InputHandler::Key* InputHandler::getKey(String keytext) {
	// If the passed-in key is blank, or null, then return null.
	if (keytext == nullptr || keytext.isEmpty()) {
		return keyMask;
	}

	keytext = keytext.toUpperCase(Locale::ENGLISH); // Prevent errors due to improper "casing"

	if (keytext.contains(u"|"_s)) {
		/// Multiple key possibilities exist for this action; so, combine the results of each one!
		ArrayList<InputHandler::Key*>* keys = new ArrayList<InputHandler::Key*>();
		for (String keyposs :
			keytext.split(
				u"\\|"_s)) { // String.split() uses regex, and "|" is a special character, so it must be escaped; but the backslash must be passed in, so it needs escaping.
			// It really does combine using "or":
			keys->add(getKey(keyposs));
		}
		return new InputHandler::ORKey(keys);
	}

	// Complex compound key binding support.
	HashSet<InputHandler::Key*>* keys = new HashSet<InputHandler::Key*>();
	{
		SynchronizedLock lock;

		Array<String> split = keytext.split(u"-"_s);
		for (String s : split) {
			if (keyboard->containsKey(s)) {
				// Gets the key object from keyboard, if it exists.
				keys->add(inputMask == nullptr || !inputMask->test(s) ? (InputHandler::Key*)keyboard->get(s) : keyMask);
			} else {
				// If the specified key does not yet exist in keyboard, then create a new Key, and put it there.
				InputHandler::PhysicalKey* key = new InputHandler::PhysicalKey(); // Make new key
				keyboard->put(s, key);                                            // Add it to keyboard
				keys->add(key);

				//if(Game.debug) System.out.println("Added new key: \'" + keytext + "\'"); //log to console that a new key was added to the keyboard
			}
		}
	}

	// Returns the key itself if there is only one key.
	if (keys->size() == 1) {
		return keys->iterator()->next();
	}

	//if(key.clicked && Game.debug) System.out.println("Processed key: " + keytext + " is clicked; tickNum=" + ticks);
	return new InputHandler::CompoundedKey(keys); // Return the Key object.
}

ArrayList<String>* InputHandler::getAllPressedKeys() {
	ArrayList<String>* keyList = new ArrayList<String>(keyboard->size());

	{
		SynchronizedLock lock;

		for (MapEntry<String, InputHandler::PhysicalKey*>* entry : *keyboard->entrySet()) {
			if (entry->getValue()->down) {
				keyList->add(entry->getKey());
			}
		}
	}

	return keyList;
}

InputHandler::PhysicalKey* InputHandler::getPhysKey(String keytext) {
	keytext = keytext.toUpperCase();

	if (keyboard->containsKey(keytext)) {
		return keyboard->get(keytext);
	} else {
		//System.out.println("UNKNOWN KEYBOARD KEY: " + keytext); // it's okay really; was just checking
		return new InputHandler::PhysicalKey(); // Won't matter where I'm calling it.
	}
}

void InputHandler::toggle(int keycode, bool pressed) {
	String keytext;

	if (platform::KeyNames::get(keycode) != nullptr) {
		keytext = platform::KeyNames::get(keycode);
	} else {
		Logger::tag(u"INPUT"_s)->error(box(u"Could not find keyname for keycode \""_s + keycode + u"\""_s));
		return;
	}

	keytext = keytext.toUpperCase();

	//System.out.println("Interpreted key press: " + keytext);

	//System.out.println("Toggling " + keytext + " key (keycode " + keycode + ") to "+pressed+".");
	if (pressed && keyToChange != nullptr && !isMod(keytext)) {
		keymap->put(keyToChange, (overwrite ? u""_s : keymap->get(keyToChange) + u"|"_s) + getCurModifiers() + keytext);
		keyChanged = keyToChange;
		keyToChange = nullptr;
		return;
	}

	getPhysKey(keytext)->toggle(pressed);
	// System.out.println(keytext+";"+getPhysKey(keytext).hashCode()+";"+pressed);
}

bool InputHandler::isMod(String keyname) {
	keyname = keyname.toUpperCase();
	return keyname.equals(u"SHIFT"_s) || keyname.equals(u"CTRL"_s) || keyname.equals(u"ALT"_s);
}

String InputHandler::getCurModifiers() {
	return (getKey(u"ctrl"_s)->isDown() ? u"CTRL-"_s : u""_s) + (getKey(u"alt"_s)->isDown() ? u"ALT-"_s : u""_s)
		   + (getKey(u"shift"_s)->isDown() ? u"SHIFT-"_s : u""_s);
}

Array<String> InputHandler::getKeyPrefs() {
	ArrayList<String>* keystore = new ArrayList<String>(); // Make a list for keys

	for (String keyname : *keymap->keySet()) {
		// Go though each mapping
		keystore->add(keyname + u";"_s + keymap->get(keyname));
	} // Add the mapping values as one string, seperated by a semicolon.

	return keystore->toArray(newArray<String>(0)); // Return the array of encoded key preferences.
}

void InputHandler::changeKeyBinding(String actionKey) {
	keyToChange = actionKey.toUpperCase();
	overwrite = true;
}

void InputHandler::addKeyBinding(String actionKey) {
	keyToChange = actionKey.toUpperCase();
	overwrite = false;
}

void InputHandler::keyPressed(int keyCode) {
	toggle(keyCode, true);
}

void InputHandler::keyReleased(int keyCode) {
	toggle(keyCode, false);
}

void InputHandler::keyTyped(char16_t letter) {
	// Stores the characters typed since the last tick
	keyTypedBuffer = keyTypedBuffer + letter;
}

String InputHandler::addKeyTyped(String typing, String pattern) {
	return handleBackspaceChars(getKeysTyped(typing, pattern));
}

String InputHandler::getKeysTyped(String pattern) {
	return getKeysTyped((String) nullptr, pattern, true);
}

String InputHandler::getKeysTyped(String typing, String pattern) {
	return getKeysTyped(typing, pattern, false);
}

String InputHandler::getKeysTyped(String typing, String pattern, bool multiline) {
	StringBuilder* typed = typing == nullptr ? new StringBuilder() : new StringBuilder(typing);
	if (lastKeyTyped.length() > 0) {
		for (char16_t letter : lastKeyTyped.toCharArray()) {
			String letterString = String::valueOf(letter);
			if (letter == u'\b'
				|| (letterString.matches(control) && (letter != u'\n' || multiline)
					&& (pattern == nullptr || letterString.matches(pattern)))) {
				typed->append(letter);
			}
		}
		lastKeyTyped = u""_s;
	}

	return typed->toString();
}

String InputHandler::takeTyped() {
	String typed = lastKeyTyped;
	lastKeyTyped = u""_s;
	return typed;
}

String InputHandler::handleBackspaceChars(String typing) {
	return handleBackspaceChars(typing, false);
}

String InputHandler::handleBackspaceChars(String typing, bool keepUnevaluated) {
	// Erasing characters by \b. Reference: https://stackoverflow.com/a/30174028
	Stack<Character>* stack = new Stack<Character>();

	// for-each character in the string
	for (int i = 0; i < typing.length(); i++) {
		char16_t c = typing.charAt(i);
		if (c == u'\b' && !stack->empty() && stack->peek() != u'\b') { // pop if the last char exists and is not \b
			stack->pop();
		} else if (c != u'\b' || keepUnevaluated) {
			stack->push(Character(c));
		}
	}

	// convert stack to string
	StringBuilder* builder = new StringBuilder(stack->size());
	for (Character c : *stack) {
		builder->append(box(c));
	}

	return builder->toString();
}

bool InputHandler::anyControllerConnected() {
	return controllersSupported && platform::Gamepad::getCount() > 0;
}

bool InputHandler::buttonPressed(ControllerButton* button) {
	return controllerButtonBooleanMapJust->get(button);
}

bool InputHandler::buttonDown(ControllerButton* button) {
	return controllerButtonBooleanMap->get(button);
}

ArrayList<ControllerButton*>* InputHandler::getAllPressedButtons() {
	ArrayList<ControllerButton*>* btnList = new ArrayList<ControllerButton*>();
	for (ControllerButton* btn : ControllerButton::values()) {
		if (controllerButtonBooleanMap->get(btn)) {
			btnList->add(btn);
		}
	}

	return btnList;
}

bool InputHandler::inputPressed(String mapping) {
	mapping = mapping.toUpperCase(Locale::ENGLISH);
	return getMappedKey(mapping)->isClicked() || (buttonMap->containsKey(mapping) && buttonPressed(buttonMap->get(mapping)));
}

bool InputHandler::inputDown(String mapping) {
	mapping = mapping.toUpperCase(Locale::ENGLISH);
	return getMappedKey(mapping)->isDown() || (buttonMap->containsKey(mapping) && buttonDown(buttonMap->get(mapping)));
}

bool InputHandler::controllerVibration(float leftMagnitude, float rightMagnitude, int duration_ms) {
	if (controllersSupported) {
		return platform::Gamepad::rumble(leftMagnitude, rightMagnitude, duration_ms);
	} else {
		return false;
	}
}

bool InputHandler::leftTriggerPressed() {
	if (controllersSupported) {
		if (leftTriggerCooldown == 0 && platform::Gamepad::getTrigger(false) > 0.5) {
			leftTriggerCooldown = 8;
			return true;
		} else {
			return false;
		}
	} else {
		return false;
	}
}

bool InputHandler::rightTriggerPressed() {
	if (controllersSupported) {
		if (rightTriggerCooldown == 0 && platform::Gamepad::getTrigger(true) > 0.5) {
			rightTriggerCooldown = 8;
			return true;
		} else {
			return false;
		}
	} else {
		return false;
	}
}

String InputHandler::Key::toString() {
	// For debugging
	return u"down:"_s + isDown() + u"; clicked:"_s + isClicked();
}

InputHandler::PhysicalKey::PhysicalKey() : PhysicalKey(false) {}

InputHandler::PhysicalKey::PhysicalKey(bool stayDown) {
	this->stayDown = stayDown;
}

bool InputHandler::PhysicalKey::isDown() {
	return down;
}

bool InputHandler::PhysicalKey::isClicked() {
	return clicked;
}

void InputHandler::PhysicalKey::toggle(bool pressed) {
	down = pressed; // Set down to the passed in value; the if statement is probably unnecessary...
	if (pressed && !sticky) {
		presses++;
	} // Add to the number of total presses.
}

void InputHandler::PhysicalKey::set(bool down, bool clicked) {
	this->down = down;
	if (clicked && presses - absorbs < 2) {
		presses++;
	}
}

void InputHandler::PhysicalKey::tick() {
	if (absorbs < presses) { // If there are more key presses to process...
		absorbs++;           // Process them!
		if (presses - absorbs > 3) {
			absorbs = presses - 3;
		}
		clicked = true; // Make clicked true, since key presses are still being processed.
	} else {            // All key presses so far for this key have been processed.
		if (!sticky) {
			sticky = presses > 3;
		} else {
			sticky = down;
		}
		clicked =
			sticky; // Set clicked to false, since we're done processing; UNLESS the key has been held down for a bit, and hasn't yet been released.

		// Reset the presses and absorbs, to ensure they don't get too high, or something:
		presses = 0;
		absorbs = 0;
	}
}

void InputHandler::PhysicalKey::release() {
	down = false;
	clicked = false;
	presses = 0;
	absorbs = 0;
	sticky = false;
}

String InputHandler::PhysicalKey::toString() {
	return u"down:"_s + down + u"; clicked:"_s + clicked + u"; presses="_s + presses + u"; absorbs="_s + absorbs;
}

InputHandler::CompoundedKey::CompoundedKey(Collection<InputHandler::Key*>* keys) {
	this->keys = new HashSet<InputHandler::Key*>(keys);
}

bool InputHandler::CompoundedKey::isDown() {
	// All keys down.
	return keys->stream()->allMatch(
		lambda<Predicate<InputHandler::Key*>>([=, this](InputHandler::Key* arg) -> bool { return arg->isDown(); }));
}

bool InputHandler::CompoundedKey::isClicked() {
	// If the whole key binding is clicked, then the all keys must be down and at least one of these is/are just clicked.
	return isDown()
		   && keys->stream()->anyMatch(
			   lambda<Predicate<InputHandler::Key*>>([=, this](InputHandler::Key* arg) -> bool { return arg->isClicked(); }));
}

InputHandler::ORKey::ORKey(Collection<InputHandler::Key*>* keys) {
	this->keys = new HashSet<InputHandler::Key*>(keys);
}

bool InputHandler::ORKey::isDown() {
	return keys->stream()->anyMatch(
		lambda<Predicate<InputHandler::Key*>>([=, this](InputHandler::Key* arg) -> bool { return arg->isDown(); }));
}

bool InputHandler::ORKey::isClicked() {
	return keys->stream()->anyMatch(
		lambda<Predicate<InputHandler::Key*>>([=, this](InputHandler::Key* arg) -> bool { return arg->isClicked(); }));
}

InputHandler::LastInputActivityListener::LastInputActivityListener(InputHandler* outer) : outer(outer) {}

void InputHandler::LastInputActivityListener::tick() {
	if (outer->getAllPressedKeys()->size() > 0) {
		lastKeyActivityTimestamp = System::currentTimeMillis();
	}
	if (outer->getAllPressedButtons()->size() > 0) {
		lastButtonActivityTimestamp = System::currentTimeMillis();
		TouchControls::controllerUsed();
	}
}

InputHandler::CustomKey::CustomKey() {}

bool InputHandler::CustomKey::isDown() {
	return false;
}

bool InputHandler::CustomKey::isClicked() {
	return false;
}

} // namespace minicraft
