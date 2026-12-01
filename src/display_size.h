#pragma once
#include <rex/setting.h>
#include <cstdint>
#include <optional>
#include <string>

namespace n3::display {

// Writes a window size through Set (runtime layer once the title runs) or, when a layer is
// given, at that layer. Before launch Set stores at the title layer, below a size saved in the
// config file, so a startup application must name the layer its own source setting came from.
inline rex::Result<void> WriteWindowSize(rex::Setting<rex::i32>& width_setting,
                                         rex::Setting<rex::i32>& height_setting,
                                         uint32_t width, uint32_t height,
                                         std::optional<rex::SettingLayer> layer) {
  const auto write = [&layer](rex::Setting<rex::i32>& setting, uint32_t value) {
    return layer ? setting.SetText(*layer, std::to_string(value))
                 : setting.Set(static_cast<rex::i32>(value));
  };
  if (auto result = write(width_setting, width); !result) return result;
  return write(height_setting, height);
}

}  // namespace n3::display
