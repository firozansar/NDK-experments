#include "ndk_core.h"

#include <algorithm>
#include <cmath>

namespace ndk_guide {

namespace {

inline uint8_t clampToAlpha(int32_t value, uint8_t alpha) {
    const int32_t maxVal = static_cast<int32_t>(alpha);
    if (value < 0) return 0;
    if (value > maxVal) return alpha;
    return static_cast<uint8_t>(value);
}

}  // namespace

void applyRgba8888Filter(uint8_t* pixels,
                         uint32_t width,
                         uint32_t height,
                         uint32_t strideBytes,
                         BitmapFilter filter) {
    if (pixels == nullptr || width == 0 || height == 0) {
        throw std::invalid_argument("Invalid bitmap pixel buffer dimensions");
    }
    if (strideBytes < width * 4U) {
        throw std::invalid_argument("strideBytes must be at least width * 4");
    }

    for (uint32_t y = 0; y < height; ++y) {
        uint8_t* row = pixels + static_cast<std::size_t>(y) * strideBytes;
        for (uint32_t x = 0; x < width; ++x) {
            uint8_t* px = row + static_cast<std::size_t>(x) * 4U;
            const uint8_t r = px[0];
            const uint8_t g = px[1];
            const uint8_t b = px[2];
            const uint8_t a = px[3];

            switch (filter) {
                case BitmapFilter::Grayscale: {
                    // ITU-R BT.601 luminance integer approximation: (77*R + 150*G + 29*B) >> 8
                    const uint8_t luma = static_cast<uint8_t>(
                        (77U * r + 150U * g + 29U * b) >> 8U
                    );
                    px[0] = luma;
                    px[1] = luma;
                    px[2] = luma;
                    break;
                }
                case BitmapFilter::Sepia: {
                    const int32_t outR = static_cast<int32_t>(0.393 * r + 0.769 * g + 0.189 * b);
                    const int32_t outG = static_cast<int32_t>(0.349 * r + 0.686 * g + 0.168 * b);
                    const int32_t outB = static_cast<int32_t>(0.272 * r + 0.534 * g + 0.131 * b);
                    px[0] = clampToAlpha(outR, a);
                    px[1] = clampToAlpha(outG, a);
                    px[2] = clampToAlpha(outB, a);
                    break;
                }
                case BitmapFilter::Invert: {
                    // Preserve premultiplied alpha invariant: channel <= alpha
                    px[0] = static_cast<uint8_t>(a >= r ? (a - r) : 0);
                    px[1] = static_cast<uint8_t>(a >= g ? (a - g) : 0);
                    px[2] = static_cast<uint8_t>(a >= b ? (a - b) : 0);
                    break;
                }
            }
        }
    }
}

}  // namespace ndk_guide
