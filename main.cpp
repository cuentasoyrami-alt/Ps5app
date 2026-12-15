#include <array>
#include <cstddef>
#include <cstdint>

extern "C" {
int sceKernelAllocateMainDirectMemory(std::size_t size, std::size_t align, int type, std::intptr_t *out_offset);
int sceKernelMapDirectMemory(void **addr, std::size_t len, int prot, int flags, std::intptr_t offset, std::size_t align);
int sceKernelReleaseDirectMemory(std::intptr_t offset, std::size_t size);
int sceVideoOutOpen(int user_id, int type, int index, const void *param);
int sceVideoOutSetFlipRate(int handle, int rate);
int sceVideoOutSubmitFlip(int handle, int index, unsigned int flip_mode, std::int64_t flip_arg);
int sceVideoOutRegisterBuffers(int handle, int start_index, void *const *addresses, int buffer_num, const void *attribute);
void sceVideoOutSetBufferAttribute(void *attribute, unsigned int pixel_format, unsigned int tiling_mode, unsigned int aspect_ratio, unsigned int width, unsigned int height, unsigned int pitch_in_pixel);
}

namespace {

struct Pixel {
    std::uint8_t r;
    std::uint8_t g;
    std::uint8_t b;
    std::uint8_t a;
};

using Glyph = std::array<std::uint8_t, 5>;

constexpr std::array<Glyph, 5> kGlyphs1000 = {{
    { 0b00100, 0b01100, 0b00100, 0b00100, 0b01110 }, // 1
    { 0b01110, 0b10001, 0b10001, 0b10001, 0b01110 }, // 0
    { 0b00000, 0b00100, 0b00000, 0b00100, 0b00000 }, // :
    { 0b01110, 0b10001, 0b10001, 0b10001, 0b01110 }, // 0
    { 0b01110, 0b10001, 0b10001, 0b10001, 0b01110 }, // 0
}};

void draw_glyph(Pixel *fb, int fb_w, int start_x, int start_y, int scale, const Glyph &glyph, Pixel color) {
    for (int row = 0; row < 5; ++row) {
        for (int col = 0; col < 5; ++col) {
            if ((glyph[row] & (1u << (4 - col))) != 0u) {
                for (int dy = 0; dy < scale; ++dy) {
                    for (int dx = 0; dx < scale; ++dx) {
                        const int x = start_x + col * scale + dx;
                        const int y = start_y + row * scale + dy;
                        fb[y * fb_w + x] = color;
                    }
                }
            }
        }
    }
}

} // namespace

int main() {
    constexpr int kWidth = 1920;
    constexpr int kHeight = 1080;
    constexpr std::size_t kFbSize = static_cast<std::size_t>(kWidth) * static_cast<std::size_t>(kHeight) * sizeof(Pixel);
    constexpr std::size_t kAlign = 0x200000;
    constexpr std::size_t kAllocSize = (kFbSize + kAlign - 1) & ~(kAlign - 1);

    std::intptr_t dmem = 0;
    void *fb_mem = nullptr;
    if (sceKernelAllocateMainDirectMemory(kAllocSize, kAlign, 0, &dmem) != 0) {
        return 1;
    }
    if (sceKernelMapDirectMemory(&fb_mem, kAllocSize, 0x33, 0, dmem, kAlign) != 0) {
        sceKernelReleaseDirectMemory(dmem, kAllocSize);
        return 1;
    }

    auto *fb = static_cast<Pixel *>(fb_mem);
    constexpr Pixel kBg{ 16, 28, 64, 255 };
    constexpr Pixel kFg{ 255, 255, 255, 255 };

    for (int i = 0; i < kWidth * kHeight; ++i) {
        fb[i] = kBg;
    }

    constexpr int kScale = 24;
    constexpr int kOriginX = 612;
    constexpr int kOriginY = 480;
    for (std::size_t i = 0; i < kGlyphs1000.size(); ++i) {
        draw_glyph(fb, kWidth, kOriginX + static_cast<int>(i) * (6 * kScale), kOriginY, kScale, kGlyphs1000[i], kFg);
    }

    const int video = sceVideoOutOpen(0xFF, 0, 0, nullptr);
    if (video >= 0) {
        std::array<std::uint8_t, 80> attr{};
        void *buffers[1] = { fb_mem };
        sceVideoOutSetBufferAttribute(attr.data(), 0x80000000u, 0, 0, kWidth, kHeight, kWidth);
        sceVideoOutRegisterBuffers(video, 0, buffers, 1, attr.data());
        sceVideoOutSetFlipRate(video, 0);
        sceVideoOutSubmitFlip(video, 0, 1, 0);
    }

    return 0;
}
