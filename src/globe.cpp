#include "globe.h"

#include <algorithm>
#include <cmath>

namespace {

constexpr float kPi = 3.14159265358979323846f;

ImU32 withAlpha(ImU32 color, float alpha) {
    alpha = std::clamp(alpha, 0.0f, 1.0f);
    const ImU32 a = static_cast<ImU32>(alpha * 255.0f + 0.5f);
    return (color & ~IM_COL32_A_MASK) | (a << IM_COL32_A_SHIFT);
}

struct Projected {
    ImVec2 point;
    float depth = 0.0f;
};

} // namespace

void drawGlobe(ImDrawList* draw_list, ImVec2 center, float radius, float time_seconds,
               const GlobeConfig& config, float alpha) {
    if (!draw_list || radius < 8.0f) {
        return;
    }

    const ImU32 base = ImGui::ColorConvertFloat4ToU32(ImVec4(config.color.x, config.color.y,
                                                             config.color.z, config.color.w));
    const float rotation = time_seconds * config.speed;
    const float tilt = 0.20f;
    const float sin_tilt = std::sin(tilt);
    const float cos_tilt = std::cos(tilt);

    const float width = config.thickness * std::clamp(radius / 300.0f, 0.72f, 1.85f);
    const float halo_width = width + std::max(2.0f, radius * 0.008f);
    const float halo_alpha = std::clamp(0.10f + config.glow * 0.55f, 0.0f, 0.5f) * alpha;
    const ImU32 front = withAlpha(base, 0.92f * alpha);
    const ImU32 back = withAlpha(base, 0.15f * alpha);
    const ImU32 halo = withAlpha(base, halo_alpha);

    auto project = [&](float latitude, float longitude) {
        const float cos_lat = std::cos(latitude);
        const float x = cos_lat * std::sin(longitude + rotation);
        const float y0 = std::sin(latitude);
        const float z0 = cos_lat * std::cos(longitude + rotation);
        const float y = y0 * cos_tilt - z0 * sin_tilt;
        const float z = y0 * sin_tilt + z0 * cos_tilt;
        Projected result;
        result.point = ImVec2(center.x + x * radius, center.y - y * radius);
        result.depth = z;
        return result;
    };

    const int meridians = std::max(4, config.meridians);
    const int parallels = std::max(2, config.parallels);
    const int segments = std::max(12, config.segments);

    // Meridians (longitude lines).
    const int meridian_steps = std::max(8, segments / 2);
    for (int m = 0; m < meridians; ++m) {
        const float longitude = (static_cast<float>(m) / static_cast<float>(meridians)) * 2.0f * kPi;
        Projected previous = project(-kPi * 0.5f, longitude);
        for (int i = 1; i <= meridian_steps; ++i) {
            const float latitude = -kPi * 0.5f + (static_cast<float>(i) / static_cast<float>(meridian_steps)) * kPi;
            const Projected current = project(latitude, longitude);
            const float depth = (previous.depth + current.depth) * 0.5f;
            if (depth >= 0.0f) {
                draw_list->AddLine(previous.point, current.point, halo, halo_width);
                draw_list->AddLine(previous.point, current.point, front, width);
            } else {
                draw_list->AddLine(previous.point, current.point, back, width * 0.85f);
            }
            previous = current;
        }
    }

    // Parallels (latitude lines).
    for (int p = 1; p <= parallels; ++p) {
        const float latitude = -kPi * 0.5f + (static_cast<float>(p) / static_cast<float>(parallels + 1)) * kPi;
        Projected previous = project(latitude, 0.0f);
        for (int i = 1; i <= segments; ++i) {
            const float longitude = (static_cast<float>(i) / static_cast<float>(segments)) * 2.0f * kPi;
            const Projected current = project(latitude, longitude);
            const float depth = (previous.depth + current.depth) * 0.5f;
            if (depth >= 0.0f) {
                draw_list->AddLine(previous.point, current.point, halo, halo_width);
                draw_list->AddLine(previous.point, current.point, front, width);
            } else {
                draw_list->AddLine(previous.point, current.point, back, width * 0.85f);
            }
            previous = current;
        }
    }

    // A soft rim keeps the sphere readable against pure black.
    draw_list->AddCircle(center, radius + width * 0.5f, withAlpha(base, 0.16f * alpha), 0, width * 4.0f);
    draw_list->AddCircle(center, radius, withAlpha(base, 0.55f * alpha), 0, width);
}
