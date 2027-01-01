// Custom overview symbol: retain the native AIS Class-A nominal triangle and
// size formula, but keep the ownship state and its original navigation data.
#ifndef CUSTOM_NAVPILOT_OWNSHIP_OVERVIEW_H
#define CUSTOM_NAVPILOT_OWNSHIP_OVERVIEW_H

#include <algorithm>
#include <array>
#include <cmath>

namespace navpilot_ownship {

// Match the Windows scale readout rounded to the nearest thousand. The
// normal ship remains visible for the complete displayed 1:253,000 step.
inline bool Overview(double chart_scale) {
  return std::isfinite(chart_scale) &&
         std::round(chart_scale / 1000.0) > 253.0;
}

// Same physical-size and user-scale formula as AISSetMetrics() in ais.cpp.
// Ownship is never attenuated as an unimportant AIS target.
inline float AisScale(double dip_ratio, double dpmm, double ship_scale) {
  if (!std::isfinite(dip_ratio) || dip_ratio <= 0 ||
      !std::isfinite(dpmm) || dpmm <= 0 ||
      !std::isfinite(ship_scale) || ship_scale <= 0)
    return 1.0f;
  float nominal_mm = 30.0 / dpmm;
  nominal_mm = std::min(nominal_mm, 10.0f);
  nominal_mm = std::max(nominal_mm, 5.0f);
  float nominal_pixels = std::max(4.0, dpmm * nominal_mm);
  float scale = dip_ratio;
  scale *= nominal_pixels / 30.0f;
  float user_scale = ship_scale;
  if (ship_scale > 1.0)
    user_scale = (std::log(ship_scale) + 1.0) * 1.2;
  return scale * user_scale;
}

struct PixelPoint {
  int x;
  int y;
};

inline std::array<PixelPoint, 3> Triangle(double icon_rad, float scale) {
  // ShipDraw's icon_rad points aft. AIS target theta points forwards.
  const double sn = -std::sin(icon_rad);
  const double cs = -std::cos(icon_rad);
  const std::array<PixelPoint, 3> native = {{{-8, -6}, {0, 24}, {8, -6}}};
  std::array<PixelPoint, 3> points{};
  for (size_t i = 0; i < native.size(); ++i) {
    points[i] = {static_cast<int>(std::lround(
                     (native[i].x * sn + native[i].y * cs) * scale)),
                 static_cast<int>(std::lround(
                     (native[i].y * sn - native[i].x * cs) * scale))};
  }
  return points;
}

}  // namespace navpilot_ownship
#endif
