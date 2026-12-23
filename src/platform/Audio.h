#pragma once

#include "platform/Resources.h"

namespace platform {

/** Plays a continuous stream of 16 bit samples. It stays silent if the computer has no audio device. */
class AudioOutput {
public:
	static void open(int sampleRate, int channels);
	/** The number of bytes that were written but not played yet. */
	static int queuedBytes();
	static void write(Array<int16_t> samples);
};

/** The content of a WAV file. */
class WavFile : public Object {
public:
	int channels = 0, sampleRate = 0, bitsPerSample = 0;
	/** Whether the samples are stored without compression. */
	bool pcm = false;
	Array<int16_t> samples;

	explicit WavFile(ByteStream* stream);
};

} // namespace platform
