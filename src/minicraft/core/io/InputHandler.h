#pragma once

#include "runtime/Runtime.h"

namespace minicraft {

class ControllerButton;

class InputHandler : public Object {
public:
	class Key;
	class PhysicalKey;
	class CompoundedKey;
	class ORKey;
	class LastInputActivityListener;
	class CustomKey;

	/**
	 * This class handles key presses; this also implements MouseListener... but I have no idea why.
	 * It's not used in any way. Ever. As far as I know. Anyway, here are a few tips about this class:
	 * <p>
	 * -This class must instantiated to be used; and it's pretty much always called "input" in the code.
	 * <p>
	 * -The keys are stored in two arrays, one for physical keyboard keys(called "keyboard"), and one for "keys" you make-up (called "keymap") to represent different actions ("virtual keys", you could say).
	 * <p>
	 * -All the Keys in the keyboard array are generated automatically as you ask for them in the code (if they don't already exist), so there's no need to define anything in the keyboard array here.
	 * --Note: this shouldn't matter, but keys that are not asked for or defined as values here in keymap will be ignored when it comes to key presses.
	 * <p>
	 * -All the "virtual keys" in keymap "map" to a Key object in the keyboard array; that is to say,
	 * keymap contains a HashMap of string keys, to string values. The keys are the names of the actions,
	 * and the values are the names of the keyboard keys you physically press to do them.
	 * <p>
	 * -To get whether a key is pressed or not, use input.getKey("key"), where "key" is the name of the key, either physical or virtual. If virtual, all it does is then fetch the corrosponding key from keyboard anyway; but it allows one to change the controls while still making the same key requests in the code.
	 * <p>
	 * -If you want to have multiple possibilities at once when it comes to which key to press to do something, you can! just put a "|" between the mappings. For example, say you wanted both "wasd" and arrow key controls to work, at the same time. How you do this is in the construstor below, where it says "keymap.put(" UP, DOWN, LEFT, and RIGHT.
	 * <p>
	 * -This class supports modifier keys as inputs. To specify a "compound" key (one using modifiders), write "MOD1-MOD2-KEY", that is, "SHIFT-ALT-D" or "ALT-F", with a "-" between the keys. ALWAYS put the actual trigger key last, after all modifiers (the modifiers are: shift, ctrl, and alt).
	 * <p>
	 * --All the magic happens in the getKey() method: If the String keyname input has hyphens("-"), then it's a compound key, and it splits it up between the hyphens. Then, it compares which modifiers are currently being pressed, and which are being requested. Then, a Key object is created, which if the modifiers match, reflects the non-modifier key's "down" and "clicked" values; otherwise they're both false.
	 * --If a key with no hyph is requested, it skips most of that and just gives you the Key, generating it if needed.
	 */
	String keyToChange = nullptr; // This is used when listening to change key bindings.

private:
	String keyChanged = nullptr; // This is used when listening to change key bindings.
	bool overwrite = false;
	bool controllersSupported = false;
	HashMap<ControllerButton*, Boolean>* controllerButtonBooleanMapJust = nullptr;
	HashMap<ControllerButton*, Boolean>* controllerButtonBooleanMap = nullptr;

public:
	String getChangedKey();

private:
	HashMap<String, String>* keymap = nullptr;                       // The symbolic map of actions to physical key names.
	HashMap<String, InputHandler::PhysicalKey*>* keyboard = nullptr; // The actual map of key names to Key objects.
	HashMap<String, InputHandler::PhysicalKey*>* actions = nullptr;  // What is pressed without the keyboard, by `setAction`.
	String lastKeyTyped = u""_s;                                     // Used for things like typing world names.
	String keyTypedBuffer = u""_s; // Used to store the last key typed before putting it into the main var during tick().
	InputHandler::LastInputActivityListener* lastInputActivityListener = nullptr;

	HashMap<String, String>* labels = nullptr; // Of the keys of a guest, or null when this is the input of this device
	bool labelsAreTouch = false;

	explicit InputHandler(bool hasDevices);

public:
	InputHandler();
	/**
	 * Creates the input of a guest. Nothing presses its keys, except `setAction`.
	 * @param labels How the guest calls the key of each action
	 */
	static InputHandler* createForGuest(HashMap<String, String>* labels, bool isTouch);

private:
	void initKeyMap();

	// The button mapping should not be modifiable.
	HashMap<String, ControllerButton*>* buttonMap = nullptr;
	void initButtonMap();

public:
	void resetKeyBindings();

private:
	HashMap<String, String>* modKeys = new HashMap<String, String>();   // The actions of mods with their first keys
	HashMap<String, String>* unusedKeys = new HashMap<String, String>(); // What players chose for mods that are not there now

public:
	/** Replaces the actions that mods add. The keys that players chose stay, also while a mod is off. */
	void setModKeys(HashMap<String, String>* keys);
	/** Whether there is a key for an action. */
	bool hasAction(String action) { return keymap->containsKey(action); }
	/** Also has the keys of mods that are off, unlike `getKeyPrefs`. */
	Array<String> getSavedKeys();

	/**
	 * Processes each key one by one, in keyboard.
	 */
	void tick();

	// The Key class.
	class Key : public Object {
	public:
		virtual bool isDown() = 0;
		virtual bool isClicked() = 0;
		String toString() override;
	};

	class PhysicalKey : public InputHandler::Key {
		// presses = how many times the Key has been pressed.
		// absorbs = how many key presses have been processed.
		int presses = 0;
		// presses = how many times the Key has been pressed.
		// absorbs = how many key presses have been processed.
		int absorbs = 0;

	public:
		// down = if the key is currently physically being held down.
		// clicked = if the key is still being processed at the current tick.
		bool down = false;

	protected:
		// down = if the key is currently physically being held down.
		// clicked = if the key is still being processed at the current tick.
		bool clicked = false;

	private:
		// sticky = true if presses reaches 3, and the key continues to be held down.
		bool sticky = false;

	protected:
		bool stayDown = false;

	public:
		PhysicalKey();
		explicit PhysicalKey(bool stayDown);
		bool isDown() override;
		bool isClicked() override;

		/**
		 * toggles the key down or not down.
		 */
		void toggle(bool pressed);
		/** Like `toggle`, but clicks that arrive together do not start the repetition of a held key. */
		void set(bool down, bool clicked);

		/**
		 * Processes the key presses.
		 */
		void tick();
		void release();

		// Custom toString() method, I used it for debugging.
		String toString() override;
	};

	class CompoundedKey : public InputHandler::Key {
		HashSet<InputHandler::Key*>* keys = nullptr;

	public:
		explicit CompoundedKey(Collection<InputHandler::Key*>* keys);
		bool isDown() override;
		bool isClicked() override;
	};

	class ORKey : public InputHandler::Key {
		HashSet<InputHandler::Key*>* keys = nullptr;

	public:
		explicit ORKey(Collection<InputHandler::Key*>* keys);
		bool isDown() override;
		bool isClicked() override;
	};

private:
	static Predicate<String>* maskAll;
	static InputHandler::Key* keyMask;
	Predicate<String>* inputMask = nullptr;

public:
	void maskInput(Predicate<String>* filter);

	/**
	 * Presses or releases something that `getMappedKey` can be asked for, without a key of the keyboard.
	 * @param action An action, a key or a combination of keys, exactly as it is asked for
	 */
	void setAction(String action, bool pressed);
	/** Sets the state of an action that another device already evaluated. */
	void setAction(String action, bool down, bool clicked);

	/**
	 * This is used to stop all of the actions when the game is out of focus.
	 */
	void releaseAll();

	/// This is meant for changing the default keys. Call it from the options menu, or something.
	void setKey(String keymapKey, String keyboardKey);

	/**
	 * Simply returns the mapped value of key in keymap.
	 */
	String getMapping(String actionKey);

	/**
	 * Returning the corresponding mapping depends on the device last acted.
	 * @param keyMap The keyboard mapping.
	 * @param buttonMap The controller mapping
	 * @return The selected mapping.
	 */
	String selectMapping(String keyMap, String buttonMap);

	/**
	 * Getting the last input device type.
	 * @return The input device type: 0 for keyboard, 1 for controller, 2 for touch screen.
	 */
	int getLastInputType();

	/// THIS is pretty much the only way you want to be interfacing with this class; it has all the auto-create and protection functions and such built-in.
	// For mapped keys
	InputHandler::Key* getMappedKey(String keyText);

private:
	// Physical keys only
	InputHandler::Key* getKey(String keytext);

public:
	/// This method provides a way to press physical keys without actually generating a key event.
	/*public void pressKey(String keyname, boolean pressed) {
	Key key = getPhysKey(keyname);
	key.toggle(pressed);
	//System.out.println("Key " + keyname + " is clicked: " + getPhysKey(keyname).clicked);
	}*/
	ArrayList<String>* getAllPressedKeys();

private:
	/// This gets a key from key text, w/o adding to the key list.
	InputHandler::PhysicalKey* getPhysKey(String keytext);

	// Called by KeyListener Event methods, below. Only accesses keyboard Keys.
	void toggle(int keycode, bool pressed);

	// This provides a way to inspect values during running with an external display.
	/*static JFrame frame = new JFrame();
	static JTextArea textField = new JTextArea();
	static Thread liveTracking;
	static {
	frame.add(textField);
	textField.setText("INVALID");
	frame.setUndecorated(true);
	frame.pack();
	frame.setVisible(true);
	liveTracking = new Thread(new Runnable() {
	long lastTick = 0;
	@Override
	public void run() {
	while (true) {
	long tick = System.currentTimeMillis();
	if (tick - lastTick > 50) {
	synchronized ("lock") {
	if (Game.input == null) continue;
	textField.setText("F3: " + Game.input.getPhysKey("F3")
	+ "\nE: " + Game.input.getPhysKey("E"));
	}
	frame.pack();
	lastTick = tick;
	}
	}
	}
	}, "Live Debugging Value Tracker");
	liveTracking.start();
	}*/
	static bool isMod(String keyname);
	String getCurModifiers();

public:
	/**
	 * Used by Save.java, to save user key preferences.
	 */
	Array<String> getKeyPrefs();
	void changeKeyBinding(String actionKey);
	void addKeyBinding(String actionKey);

	/// Event methods, many to satisfy interface requirements...
	void keyPressed(int keyCode);
	void keyReleased(int keyCode);
	void keyTyped(char16_t letter);

private:
	static constexpr String control = u"[\\p{Print}\n]+"_s; // Should match only printable characters.

public:
	String addKeyTyped(String typing, String pattern);

	/** This returns a raw format of the keys typed, i.e. `\b` are not handled here. */
	String getKeysTyped(String pattern);
	String getKeysTyped(String typing, String pattern);
	String getKeysTyped(String typing, String pattern, bool multiline);
	/** All that was typed, also letters with accents. `\b` and other invisible characters are not handled. */
	String takeTyped();
	static String handleBackspaceChars(String typing);
	/**
	 * This handles and erases backspace control characters `\b` from the given string.
	 * Evaluation to backspace characters stops if no more characters are in front of them.
	 * @param keepUnevaluated `true` if intending to keep the unhandled backspace characters in the returned string;
	 *                        otherwise, those characters are removed even that they are not evaluated.
	 */
	static String handleBackspaceChars(String typing, bool keepUnevaluated);
	bool anyControllerConnected();
	bool buttonPressed(ControllerButton* button);
	bool buttonDown(ControllerButton* button);
	ArrayList<ControllerButton*>* getAllPressedButtons();
	bool inputPressed(String mapping);
	bool inputDown(String mapping);

	/**
	 * Vibrate the controller using the new rumble API
	 * This will return false if the controller doesn't support vibration or if SDL was unable to start
	 * vibration (maybe the controller doesn't support left/right vibration, maybe it was unplugged in the
	 * middle of trying, etc...)
	 * @param leftMagnitude The speed for the left motor to vibrate (this should be between 0 and 1)
	 * @param rightMagnitude The speed for the right motor to vibrate (this should be between 0 and 1)
	 * @return Whether or not the controller was able to be vibrated (i.e. if haptics are supported) or controller not connected.
	 */
	bool controllerVibration(float leftMagnitude, float rightMagnitude, int duration_ms);

private:
	int leftTriggerCooldown = 0;
	int rightTriggerCooldown = 0;

public:
	bool leftTriggerPressed();
	bool rightTriggerPressed();
	class LastInputActivityListener : public Object {
		InputHandler* outer;

	public:
		LastInputActivityListener(InputHandler* outer);
		int64_t lastKeyActivityTimestamp = 0;
		int64_t lastButtonActivityTimestamp = 0;
		void tick();
	};

	/** Runs the static initializers of this class once. */
	static void initClass();

	class CustomKey : public InputHandler::Key {
	public:
		CustomKey();
		bool isDown() override;
		bool isClicked() override;
	};
};

} // namespace minicraft
