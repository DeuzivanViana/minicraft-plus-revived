#include "minicraft/core/io/Sound.h"

#include "minicraft/core/CrashHandler.h"
#include "minicraft/core/io/Settings.h"
#include "minicraft/multiplayer/Host.h"
#include "minicraft/util/Logging.h"
#include "platform/Platform.h"

namespace minicraft {

HashMap<String, Sound*>* Sound::sounds = nullptr;
LinkedList<Sound::AudioPointer*>* Sound::pointers = nullptr;

void Sound::initClass() {
	static bool initialized = false;
	if (initialized)
		return;
	initialized = true;

	sounds = new HashMap<String, Sound*>();
	pointers = new LinkedList<Sound::AudioPointer*>();

	platform::AudioOutput::open(SAMPLE_RATE, CHANNELS);
}

Sound::Sound(Array<int16_t> raw) {
	this->raw = raw;
}

void Sound::resetSounds() {
	sounds->clear();
}

Sound* Sound::convert(platform::WavFile* file) {
	if (!file->pcm || file->channels < 1 || file->channels > CHANNELS || file->sampleRate != SAMPLE_RATE || file->bitsPerSample != 16) {
		return nullptr;
	}
	if (file->channels == 2) {
		return new Sound(file->samples);
	}
	Array<int16_t> raw = newArray<int16_t>(file->samples.length * 2);
	for (int i = 0; i < file->samples.length; ++i) {
		raw[i * 2] = file->samples[i];
		raw[i * 2 + 1] = file->samples[i];
	}
	return new Sound(raw);
}

Sound* Sound::read(platform::ByteStream* in) {
	Sound* sound = convert(new platform::WavFile(in));
	if (sound == nullptr) {
		throw new IOException(u"Sounds have to be 16 bit PCM with 44100 Hz, mono or stereo"_s);
	}
	return sound;
}

void Sound::add(String key, Sound* sound) {
	sounds->put(key, sound);
}

void Sound::removeMods() {
	for (String key : sounds->keySet()->toArray(newArray<String>(0))) {
		if (key.contains(u"/"_s)) {
			sounds->remove(key);
		}
	}
}

void Sound::loadSound(String key, platform::ByteStream* in, String pack) {
	try {
		platform::WavFile* file = new platform::WavFile(in);
		Sound* sound = convert(file);
		if (sound == nullptr) {
			Logging::RESOURCEHANDLER_SOUND->error(u"Unsupported audio format of file \"{}\" in pack \"{}\": {} channel(s), {} Hz, {} bit"_s,
				Array<Object*> {box(key), box(pack), box(file->channels), box(file->sampleRate), box(file->bitsPerSample)});
			return;
		}
		sounds->put(key, sound);
	} catch (IOException* e) {
		(void)e;
		CrashHandler::errorHandle(e, new CrashHandler::ErrorInfo(u"Audio Could not Load"_s, CrashHandler::ErrorInfo::ErrorType::REPORT,
										 String::format(u"Could not load audio: %s in pack: %s"_s, Array<Object*> {box(key), box(pack)})));
	}
}

Sound* Sound::getSound(String key) {
	return sounds->get(key);
}

void Sound::play(String key) {
	if (!Host::routeSound(key)) {
		return; // Only for guests
	}
	Sound* sound = sounds->get(key);
	if (sound != nullptr) {
		sound->play();
	}
}

void Sound::loop(String key, int count) {
	Sound* sound = sounds->get(key);
	if (sound != nullptr) {
		sound->loop(count);
	}
}

void Sound::tick() {
	// For 2/16/44100, 2940 bytes would be proceeded per tick.
	if (platform::AudioOutput::queuedBytes() > MAX_BUFFER_SIZE) {
		return;
	} // Skips tick if buffer is large causing latency
	int available = MAX_BUFFER_SIZE / 2; // in 16bit (short)
	Array<int16_t> bufShort = newArray<int16_t>(available);
	while (available > 0) {
		/* Audio Mixing Algorithm
		 * Reference Article: https://stackoverflow.com/a/25102339
		 * It is pointed out that, non-linear mixing algorithms are not the correct ways to perform mixing,
		 * but it should be instead handled by (dynamic range) compression.
		 * For now, C = sum{U_i} / n is not enough, but compression should be applied.
		 *
		 * It is noticed that for the quiet sounds, the sounds become quieter when mixed, even overall.
		 * So, an upward compression is required. We now define a quiet sound to be a signal smaller than
		 * a one-fourth of the maximum value.
		 * For each quiet signal, we gain an upward compression factor and finally multiplied altogether to the
		 * resultant value. And we can get the factor by a non-linear equation:
		 *   F = log2((D-U)/D+1)+1, where F is the factor, D is the one-fourth value, U is the signal value.
		 * Note that U ∈ [0, D), (D-U)/D ∈ (0, 1], F ∈ (1, 2].
		 * But we cannot have this too big, so we make this into F^(1/3), where 2^(1/3) is approximately 1.26.
		 * This can make sure that the factor would not go great.
		 * Then, make sure that the factor cannot overflow the value,
		 *   G = sqrt(product{F_i}),
		 * as a final factor, would then be used.
		 *
		 * Finally, if the value really goes close to the maximum value even overflow, like 0.9 of the maximum value,
		 * we can then apply an ultimate equation:
		 *   H = (J) / (J + 1) * E,
		 * where H is the value to add with the cut value (0.9 of the maximum), J is the exceeded value and
		 * E is the certain amount smaller than 0.1 of the maximum, say 0.05 of it here.
		 * We can get a compressed sound and also limited from the maximum, with 0.95x of the maximum.
		 */

		int n = 0;
		int sum = 0;
		double factor = 1;
		for (Iterator<Sound::AudioPointer*>* iterator = pointers->iterator(); iterator->hasNext();) {
			Sound::AudioPointer* pointer = iterator->next();
			if (!pointer->hasData()) {
				iterator->remove();
			} else {
				int val = pointer->getData(); // Signed
				int net = Math::abs(val);     // Bounds are halved for absolute of signed value
				if (net < 8192) {
					factor *= Math::pow(Math::log1p((8192 - net) / 8192.0) / Math::log(2) + 1, 1.0 / 3);
				}
				sum += val + 32768; // Turning to unsigned
				n++;
			}
		}

		if (n == 0) {
			break;
		} // No more data to be written at the moment
		double val = (double)sum / n - 32768; // To signed
		val *= Math::sqrt(factor);
		double net = Math::abs(val); // Bounds are halved for absolute of signed value
		if (net > 32768 * 0.9) {
			val = (32768 * 0.9 + ((net - 32768 * 0.9) / (net - 32768 * 0.9 + 1) * 32768 / 10.0)) * Math::signum(val);
		}

		// val should be between -32768 and 32767 exclusively
		bufShort[bufShort.length - available] = (int16_t)toInt(val);
		available--;
	}

	platform::AudioOutput::write(bufShort);
}

void Sound::play() {
	if (!unbox<bool>(Settings::get(u"sound"_s))) {
		return;
	}
	pointers->add(new Sound::AudioPointer(this));
}

void Sound::loop(int count) {}

Sound::AudioPointer::AudioPointer(Sound* outer) : outer(outer) {}

bool Sound::AudioPointer::hasData() {
	return offset < outer->raw.length;
}

int16_t Sound::AudioPointer::getData() {
	return outer->raw[offset++];
}

} // namespace minicraft
