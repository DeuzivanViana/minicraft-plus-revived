#pragma once

#include <cstddef>
#include <cstdint>
#include <memory>
#include <vector>

struct ZSTD_CCtx_s;
struct ZSTD_DCtx_s;

namespace minicraft {

/** Compresses the pictures of a guest. Most of each one is already in the one before, often at another place. */
class FrameEncoder {
	struct Free { void operator()(ZSTD_CCtx_s* context) const; };
	std::unique_ptr<ZSTD_CCtx_s, Free> context;
	std::vector<int32_t> previous;

public:
	FrameEncoder();
	/** The result is empty if something failed. */
	std::vector<uint8_t> encode(const int32_t* pixels, size_t count);
};

class FrameDecoder {
	struct Free { void operator()(ZSTD_DCtx_s* context) const; };
	std::unique_ptr<ZSTD_DCtx_s, Free> context;
	std::vector<int32_t> previous;

public:
	FrameDecoder();
	/** Decodes exactly this number of pixels. Returns false if the data is not such a picture. */
	bool decode(const std::vector<uint8_t>& data, int32_t* pixels, size_t count);
};

} // namespace minicraft
