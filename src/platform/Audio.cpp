#include "platform/Audio.h"

#include <SDL3/SDL.h>

namespace platform {

static SDL_AudioStream* output = nullptr;

void AudioOutput::open(int sampleRate, int channels) {
	SDL_AudioSpec format { SDL_AUDIO_S16, channels, sampleRate };
	if (SDL_InitSubSystem(SDL_INIT_AUDIO)) output = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &format, nullptr, nullptr);
	if (output) SDL_ResumeAudioStreamDevice(output);
	else Logger::tag(u"Resource Handler/Sound"_s)->warn(box(u"No audio device is available: "_s + String::fromUtf8(std::string(SDL_GetError()))));
}

int AudioOutput::queuedBytes() { return output ? SDL_GetAudioStreamQueued(output) : 0; }

void AudioOutput::write(Array<int16_t> samples) {
	if (output) SDL_PutAudioStreamData(output, samples.data(), samples.length * 2);
}

WavFile::WavFile(ByteStream* stream) {
	Array<uint8_t> bytes = stream->bytes;
	auto readShort = [&](int position) { return bytes[position] | bytes[position + 1] << 8; };
	auto readInt = [&](int position) { return static_cast<int>(static_cast<unsigned>(readShort(position)) | static_cast<unsigned>(readShort(position + 2)) << 16); };
	auto readName = [&](int position) { return String::fromUtf8(reinterpret_cast<const char*>(&bytes[position]), 4); };
	if (bytes.length < 12 || !readName(0).equals(u"RIFF"_s) || !readName(8).equals(u"WAVE"_s)) throw new IOException(u"Not a WAV file"_s);
	for (int position = 12; position + 8 <= bytes.length;) {
		int size = readInt(position + 4);
		int start = position + 8;
		if (size < 0 || size > bytes.length - start) size = bytes.length - start;
		if (readName(position).equals(u"fmt "_s) && size >= 16) {
			pcm = readShort(start) == 1;
			channels = readShort(start + 2);
			sampleRate = readInt(start + 4);
			bitsPerSample = readShort(start + 14);
		} else if (readName(position).equals(u"data"_s)) {
			samples = Array<int16_t>(size / 2);
			for (int i = 0; i < samples.length; i++) samples[i] = static_cast<int16_t>(readShort(start + i * 2));
		}
		position = start + size + (size & 1);
	}
	if (samples == nullptr) throw new IOException(u"The WAV file has no samples"_s);
}

} // namespace platform
