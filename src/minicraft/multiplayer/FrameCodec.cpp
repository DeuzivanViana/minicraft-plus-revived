#include "minicraft/multiplayer/FrameCodec.h"

#include <zstd.h>

#include <algorithm>

namespace minicraft {

constexpr int WINDOW = 20; // Two of the largest pictures fit into 2^20 bytes.

void FrameEncoder::Free::operator()(ZSTD_CCtx* context) const { ZSTD_freeCCtx(context); }
void FrameDecoder::Free::operator()(ZSTD_DCtx* context) const { ZSTD_freeDCtx(context); }

FrameEncoder::FrameEncoder() : context(ZSTD_createCCtx()) {
	ZSTD_CCtx_setParameter(context.get(), ZSTD_c_compressionLevel, 1);
	ZSTD_CCtx_setParameter(context.get(), ZSTD_c_enableLongDistanceMatching, 1); // Finds what only moved since the picture before
	ZSTD_CCtx_setParameter(context.get(), ZSTD_c_windowLog, WINDOW);
}

std::vector<uint8_t> FrameEncoder::encode(const int32_t* pixels, size_t count) {
	const size_t size = count * sizeof(int32_t);
	std::vector<uint8_t> data(ZSTD_compressBound(size));
	if (previous.size() == count) ZSTD_CCtx_refPrefix(context.get(), previous.data(), size);
	const size_t length = ZSTD_compress2(context.get(), data.data(), data.size(), pixels, size);
	if (ZSTD_isError(length)) return {};
	data.resize(length);
	previous.assign(pixels, pixels + count);
	return data;
}

FrameDecoder::FrameDecoder() : context(ZSTD_createDCtx()) { ZSTD_DCtx_setParameter(context.get(), ZSTD_d_windowLogMax, WINDOW); }

bool FrameDecoder::decode(const std::vector<uint8_t>& data, int32_t* pixels, size_t count) {
	const size_t size = count * sizeof(int32_t);
	std::vector<int32_t> picture(count);
	if (previous.size() == count) ZSTD_DCtx_refPrefix(context.get(), previous.data(), size);
	const size_t length = ZSTD_decompressDCtx(context.get(), picture.data(), size, data.data(), data.size());
	if (ZSTD_isError(length) || length != size) {
		ZSTD_DCtx_reset(context.get(), ZSTD_reset_session_only);
		return false;
	}
	std::copy(picture.begin(), picture.end(), pixels);
	previous = std::move(picture);
	return true;
}

} // namespace minicraft
