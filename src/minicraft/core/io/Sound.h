#pragma once

#include "platform/Platform.h"
#include "runtime/Runtime.h"

namespace minicraft {

class Sound : public Object {
public:
	class AudioPointer;

private:
	// Creates sounds from their respective files
	static HashMap<String, Sound*>* sounds;
	static LinkedList<Sound::AudioPointer*>* pointers;
	static constexpr int SAMPLE_RATE = 44100;
	static constexpr int CHANNELS = 2;
	static constexpr int MAX_BUFFER_SIZE = 4096;
	Array<int16_t> raw;

public:
	class AudioPointer : public Object {
		Sound* outer;

	public:
		AudioPointer(Sound* outer);

	private:
		int offset = 0;

	public:
		bool hasData();
		int16_t getData();
	};

private:
	explicit Sound(Array<int16_t> raw);
	/** Returns null if this is not a format that the game plays. */
	static Sound* convert(platform::WavFile* file);

public:
	static void resetSounds();
	static void loadSound(String key, platform::ByteStream* in, String pack);
	/** Reads a sound, or throws an `IOException` if it cannot be used. */
	static Sound* read(platform::ByteStream* in);
	/** Adds the sound of a mod, whose key has a slash. */
	static void add(String key, Sound* sound);
	/** Takes the sounds of all mods away. */
	static void removeMods();

	/**
	 * Recommend `#play(String)` and `#loop(String, int)`.
	 */
	static Sound* getSound(String key);

	/**
	 * This method does safe check for `#play()`.
	 */
	static void play(String key);

	/**
	 * This method does safe check for `#loop(int)`.
	 */
	static void loop(String key, int count);
	static void tick();
	void play();

	/** @deprecated no longer supported, but reserved for future implementation. */
	void loop(int count);

	/** Runs the static initializers of this class once. */
	static void initClass();
};

} // namespace minicraft
