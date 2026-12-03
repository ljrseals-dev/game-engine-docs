#include "engine/sprites/sprite.hpp"

#include <algorithm>
#include <cmath>
#include <limits>
#include <utility>

namespace engine::sprites {
namespace {
[[nodiscard]] std::uint8_t clamp_byte(int value) noexcept {
    return static_cast<std::uint8_t>(std::clamp(value, 0, 255));
}
[[nodiscard]] Color modulate(Color source, Color tint, float opacity,
                             bool premultiplied) noexcept {
    const float alpha = std::clamp(opacity, 0.0F, 1.0F) *
                        static_cast<float>(tint.a) / 255.0F;
    const float rgb_scale = premultiplied ? alpha : 1.0F;
    return {
        clamp_byte(static_cast<int>(std::lround(static_cast<float>(source.r) * tint.r / 255.0F * rgb_scale))),
        clamp_byte(static_cast<int>(std::lround(static_cast<float>(source.g) * tint.g / 255.0F * rgb_scale))),
        clamp_byte(static_cast<int>(std::lround(static_cast<float>(source.b) * tint.b / 255.0F * rgb_scale))),
        clamp_byte(static_cast<int>(std::lround(static_cast<float>(source.a) * alpha)))
    };
}
[[nodiscard]] Color blend(Color dst, Color src, BlendMode mode) noexcept {
    const int a = src.a;
    if (mode == BlendMode::Opaque) return {src.r, src.g, src.b, 255};
    if (mode == BlendMode::ColorKey) return {src.r, src.g, src.b, 255};
    if (mode == BlendMode::Additive) {
        return {clamp_byte(dst.r + (src.r * a + 127) / 255),
                clamp_byte(dst.g + (src.g * a + 127) / 255),
                clamp_byte(dst.b + (src.b * a + 127) / 255),
                clamp_byte(dst.a + a)};
    }
    if (mode == BlendMode::Multiply) {
        return {clamp_byte((dst.r * ((255 - a) + (src.r * a + 127) / 255) + 127) / 255),
                clamp_byte((dst.g * ((255 - a) + (src.g * a + 127) / 255) + 127) / 255),
                clamp_byte((dst.b * ((255 - a) + (src.b * a + 127) / 255) + 127) / 255), dst.a};
    }
    if (mode == BlendMode::Screen) {
        const int r = 255 - ((255 - dst.r) * (255 - (src.r * a + 127) / 255) + 127) / 255;
        const int g = 255 - ((255 - dst.g) * (255 - (src.g * a + 127) / 255) + 127) / 255;
        const int b = 255 - ((255 - dst.b) * (255 - (src.b * a + 127) / 255) + 127) / 255;
        return {clamp_byte(r), clamp_byte(g), clamp_byte(b), clamp_byte(dst.a + a)};
    }
    if (mode == BlendMode::PremultipliedAlpha) {
        const int inv = 255 - a;
        return {clamp_byte(src.r + (dst.r * inv + 127) / 255),
                clamp_byte(src.g + (dst.g * inv + 127) / 255),
                clamp_byte(src.b + (dst.b * inv + 127) / 255),
                clamp_byte(a + (dst.a * inv + 127) / 255)};
    }
    const int inv = 255 - a;
    return {clamp_byte((src.r * a + dst.r * inv + 127) / 255),
            clamp_byte((src.g * a + dst.g * inv + 127) / 255),
            clamp_byte((src.b * a + dst.b * inv + 127) / 255),
            clamp_byte(a + (dst.a * inv + 127) / 255)};
}
[[nodiscard]] bool rect_valid(RectU rect, std::uint32_t width, std::uint32_t height) noexcept {
    return rect.width != 0 && rect.height != 0 && rect.x <= width && rect.y <= height &&
           rect.width <= width - rect.x && rect.height <= height - rect.y;
}
} // namespace

Color Palette::lookup(std::uint8_t index) const noexcept {
    return colors[index & 0x0FU];
}

bool PaletteCycle::configure(std::uint8_t first, std::uint8_t last,
                             std::uint32_t interval_ms) noexcept {
    if (first == 0 || first >= last || last >= 16 || interval_ms == 0) return false;
    first_ = first;
    last_ = last;
    interval_ms_ = interval_ms;
    elapsed_ms_ = 0;
    return true;
}

std::uint64_t PaletteCycle::advance(Palette& palette, std::uint32_t delta_ms) noexcept {
    if (interval_ms_ == 0 || first_ >= last_) return 0;
    elapsed_ms_ += delta_ms;
    const std::uint64_t steps = elapsed_ms_ / interval_ms_;
    elapsed_ms_ %= interval_ms_;
    const std::uint64_t count = static_cast<std::uint64_t>(last_ - first_) + 1U;
    const auto shift = static_cast<std::size_t>(steps % count);
    if (shift != 0) {
        auto first = palette.colors.begin() + first_;
        auto last = palette.colors.begin() + static_cast<std::ptrdiff_t>(last_) + 1;
        std::rotate(first, last - static_cast<std::ptrdiff_t>(shift), last);
    }
    return steps;
}

SpriteTexture SpriteTexture::rgba(std::uint32_t width, std::uint32_t height,
                                  std::span<const Color> pixels) {
    SpriteTexture result;
    if (width == 0 || height == 0 ||
        static_cast<std::uint64_t>(width) * height != pixels.size() ||
        pixels.size() > std::numeric_limits<std::size_t>::max() / 4U) return result;
    result.width_ = width;
    result.height_ = height;
    result.format_ = PixelFormat::RGBA8;
    result.data_.resize(pixels.size() * 4U);
    for (std::size_t i = 0; i < pixels.size(); ++i) {
        result.data_[i * 4U] = pixels[i].r;
        result.data_[i * 4U + 1U] = pixels[i].g;
        result.data_[i * 4U + 2U] = pixels[i].b;
        result.data_[i * 4U + 3U] = pixels[i].a;
    }
    return result;
}

SpriteTexture SpriteTexture::indexed4(std::uint32_t width, std::uint32_t height,
                                      std::span<const std::uint8_t> packed_pixels) {
    SpriteTexture result;
    if (width == 0 || height == 0) return result;
    const std::uint64_t required = (static_cast<std::uint64_t>(width) * height + 1U) / 2U;
    if (required != packed_pixels.size()) return result;
    result.width_ = width;
    result.height_ = height;
    result.format_ = PixelFormat::Indexed4;
    result.data_.assign(packed_pixels.begin(), packed_pixels.end());
    return result;
}

bool SpriteTexture::valid() const noexcept {
    if (width_ == 0 || height_ == 0) return false;
    const std::uint64_t count = static_cast<std::uint64_t>(width_) * height_;
    if (format_ == PixelFormat::RGBA8 && count > std::numeric_limits<std::uint64_t>::max() / 4U) return false;
    const std::uint64_t expected = format_ == PixelFormat::RGBA8 ? count * 4U : (count + 1U) / 2U;
    return expected == data_.size();
}

Color SpriteTexture::sample(std::uint32_t x, std::uint32_t y, const Palette* palette) const noexcept {
    if (!valid() || x >= width_ || y >= height_) return {0, 0, 0, 0};
    const std::size_t index = static_cast<std::size_t>(y) * width_ + x;
    if (format_ == PixelFormat::RGBA8) {
        const std::size_t offset = index * 4U;
        return {data_[offset], data_[offset + 1U], data_[offset + 2U], data_[offset + 3U]};
    }
    if (palette == nullptr) return {0, 0, 0, 0};
    const std::uint8_t packed = data_[index / 2U];
    const std::uint8_t color_index = (index & 1U) == 0U ?
        static_cast<std::uint8_t>(packed & 0x0FU) : static_cast<std::uint8_t>(packed >> 4U);
    if (color_index == 0) return {0, 0, 0, 0};
    return palette->lookup(color_index);
}

bool SpriteAtlas::add(AtlasRegion region) {
    if (region.name.empty() || region.source.width == 0 || region.source.height == 0 ||
        find(region.name) != nullptr) return false;
    regions_.push_back(std::move(region));
    return true;
}

const AtlasRegion* SpriteAtlas::find(std::string_view name) const noexcept {
    const auto it = std::find_if(regions_.begin(), regions_.end(),
        [name](const AtlasRegion& region) { return region.name == name; });
    return it == regions_.end() ? nullptr : &*it;
}

bool SpriteAnimation::set_frames(std::vector<AnimationFrame> frames, bool loop) {
    if (frames.empty() || std::any_of(frames.begin(), frames.end(), [](const AnimationFrame& f) {
            return f.duration_ms == 0 || f.source.width == 0 || f.source.height == 0;
        })) return false;
    frames_ = std::move(frames);
    loop_ = loop;
    reset();
    return true;
}

void SpriteAnimation::reset() noexcept {
    frame_index_ = 0;
    elapsed_ms_ = 0;
    finished_ = frames_.empty();
}

std::uint32_t SpriteAnimation::update(std::uint32_t delta_ms) noexcept {
    if (finished_ || frames_.empty()) return 0;
    std::uint32_t event = 0;
    std::uint64_t remaining = delta_ms;
    while (remaining > 0 && !finished_) {
        const std::uint32_t duration = frames_[frame_index_].duration_ms;
        const std::uint32_t available = duration - elapsed_ms_;
        if (remaining < available) {
            elapsed_ms_ += static_cast<std::uint32_t>(remaining);
            break;
        }
        remaining -= available;
        elapsed_ms_ = 0;
        if (frame_index_ + 1U < frames_.size()) {
            ++frame_index_;
            if (frames_[frame_index_].event_id != 0) event = frames_[frame_index_].event_id;
        } else if (loop_) {
            frame_index_ = 0;
            if (frames_[frame_index_].event_id != 0) event = frames_[frame_index_].event_id;
        } else {
            finished_ = true;
            break;
        }
    }
    return event;
}

RectU SpriteAnimation::current_frame() const noexcept {
    return frames_.empty() ? RectU{} : frames_[frame_index_].source;
}

SpriteSurface::SpriteSurface(std::uint32_t width, std::uint32_t height) {
    (void)resize(width, height);
}

bool SpriteSurface::resize(std::uint32_t width, std::uint32_t height) {
    if (width == 0 || height == 0 ||
        static_cast<std::uint64_t>(width) * height >
            static_cast<std::uint64_t>(std::numeric_limits<std::size_t>::max() / sizeof(Color))) return false;
    std::vector<Color> replacement(static_cast<std::size_t>(width) * height);
    width_ = width;
    height_ = height;
    pixels_.swap(replacement);
    return true;
}

void SpriteSurface::clear(Color color) noexcept {
    std::fill(pixels_.begin(), pixels_.end(), color);
}

Color SpriteSurface::pixel(std::uint32_t x, std::uint32_t y) const noexcept {
    if (x >= width_ || y >= height_) return {0, 0, 0, 0};
    return pixels_[static_cast<std::size_t>(y) * width_ + x];
}

void SpriteRenderer::begin_frame() noexcept {
    queue_.clear();
    telemetry_ = {};
    next_sequence_ = 0;
}

bool SpriteRenderer::submit(const Sprite& sprite) {
    ++telemetry_.submitted;
    if (!sprite.visible || sprite.texture == nullptr || !sprite.texture->valid() ||
        !std::isfinite(sprite.x) || !std::isfinite(sprite.y) ||
        !std::isfinite(sprite.scale_x) || !std::isfinite(sprite.scale_y) ||
        !std::isfinite(sprite.opacity) || sprite.scale_x <= 0.0F || sprite.scale_y <= 0.0F ||
        sprite.opacity <= 0.0F || sprite.opacity > 1.0F) return false;
    const RectU source = sprite.source.width == 0 || sprite.source.height == 0 ?
        RectU{0, 0, sprite.texture->width(), sprite.texture->height()} : sprite.source;
    if (!rect_valid(source, sprite.texture->width(), sprite.texture->height())) return false;
    if (sprite.texture->format() == PixelFormat::Indexed4 && sprite.palette == nullptr) return false;
    Sprite copy = sprite;
    copy.source = source;
    queue_.push_back({copy, next_sequence_++});
    return true;
}

bool SpriteRenderer::flush() {
    std::stable_sort(queue_.begin(), queue_.end(), [](const QueuedSprite& a, const QueuedSprite& b) {
        if (a.sprite.layer != b.sprite.layer) return a.sprite.layer < b.sprite.layer;
        if (a.sprite.order != b.sprite.order) return a.sprite.order < b.sprite.order;
        return a.sequence < b.sequence;
    });
    telemetry_.visible = queue_.size();
    const SpriteTexture* previous_texture = nullptr;
    const Palette* previous_palette = nullptr;
    BlendMode previous_blend = BlendMode::Opaque;
    std::int32_t previous_layer = 0;
    bool have_batch = false;
    for (const QueuedSprite& queued : queue_) {
        const Sprite& sprite = queued.sprite;
        if (!have_batch || sprite.texture != previous_texture || sprite.palette != previous_palette ||
            sprite.blend != previous_blend || sprite.layer != previous_layer) {
            ++telemetry_.draw_calls;
            previous_texture = sprite.texture;
            previous_palette = sprite.palette;
            previous_blend = sprite.blend;
            previous_layer = sprite.layer;
            have_batch = true;
        }
        if (!draw_one(sprite)) return false;
    }
    queue_.clear();
    return true;
}

bool SpriteRenderer::draw_one(const Sprite& sprite) noexcept {
    const double scale_x = static_cast<double>(sprite.scale_x);
    const double scale_y = static_cast<double>(sprite.scale_y);
    const double scaled_width = std::ceil(static_cast<double>(sprite.source.width) * scale_x);
    const double scaled_height = std::ceil(static_cast<double>(sprite.source.height) * scale_y);
    if (scaled_width <= 0.0 || scaled_height <= 0.0 ||
        scaled_width > static_cast<double>(std::numeric_limits<std::int32_t>::max()) ||
        scaled_height > static_cast<double>(std::numeric_limits<std::int32_t>::max())) return false;
    const auto output_width = static_cast<std::int32_t>(scaled_width);
    const auto output_height = static_cast<std::int32_t>(scaled_height);
    const double left = std::floor(sprite.x);
    const double top = std::floor(sprite.y);
    const double right = left + output_width;
    const double bottom = top + output_height;
    const double visible_left = std::max(0.0, left);
    const double visible_top = std::max(0.0, top);
    const double visible_right = std::min(static_cast<double>(target_.width_), right);
    const double visible_bottom = std::min(static_cast<double>(target_.height_), bottom);
    const std::uint64_t total_pixels = static_cast<std::uint64_t>(output_width) *
                                       static_cast<std::uint64_t>(output_height);
    if (visible_left >= visible_right || visible_top >= visible_bottom) {
        telemetry_.clipped_pixels += total_pixels;
        return true;
    }
    const auto x_begin = static_cast<std::int32_t>(visible_left);
    const auto y_begin = static_cast<std::int32_t>(visible_top);
    const auto x_end = static_cast<std::int32_t>(visible_right);
    const auto y_end = static_cast<std::int32_t>(visible_bottom);
    const std::uint64_t visible_pixels = static_cast<std::uint64_t>(x_end - x_begin) *
                                         static_cast<std::uint64_t>(y_end - y_begin);
    telemetry_.clipped_pixels += total_pixels - visible_pixels;
    for (std::int32_t py = y_begin; py < y_end; ++py) {
        for (std::int32_t px = x_begin; px < x_end; ++px) {
            ++telemetry_.pixels_tested;
            const std::uint32_t dx = static_cast<std::uint32_t>(static_cast<double>(px) - left);
            const std::uint32_t dy = static_cast<std::uint32_t>(static_cast<double>(py) - top);
            std::uint32_t sx = static_cast<std::uint32_t>(static_cast<double>(dx) / scale_x);
            std::uint32_t sy = static_cast<std::uint32_t>(static_cast<double>(dy) / scale_y);
            sx = std::min(sx, sprite.source.width - 1U);
            sy = std::min(sy, sprite.source.height - 1U);
            if (sprite.flip_x) sx = sprite.source.width - 1U - sx;
            if (sprite.flip_y) sy = sprite.source.height - 1U - sy;
            Color source = sprite.texture->sample(sprite.source.x + sx, sprite.source.y + sy, sprite.palette);
            if (sprite.texture->format() == PixelFormat::Indexed4) ++telemetry_.palette_lookups;
            source = modulate(source, sprite.tint, sprite.opacity,
                              sprite.blend == BlendMode::PremultipliedAlpha);
            if (source.a == 0) {
                ++telemetry_.transparent_skips;
                continue;
            }
            const std::size_t destination = static_cast<std::size_t>(py) * target_.width_ +
                                            static_cast<std::size_t>(px);
            target_.pixels_[destination] = blend(target_.pixels_[destination], source, sprite.blend);
            ++telemetry_.pixels_written;
        }
    }
    return true;
}
} // namespace engine::sprites
