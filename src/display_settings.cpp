#include "display_settings.h"
#include "display_size.h"
#include "n3_settings.h"
#include <rex/ui/ui_system.h>
#include <rex/logging.h>
#include <algorithm>
#include <optional>

namespace {
std::optional<rex::ScopeGuard> display_height_watch;

bool IsSupportedDisplayHeight(uint32_t height) {
  return height == 720 || height == 1080 || height == 1440 || height == 2160;
}

// A selection from the Graphics menu writes through Set; the startup application passes the
// display setting's own layer (see WriteWindowSize).
void ApplyDisplayHeight(rex::ui::IUISystem& ui, uint32_t height, bool selected,
                        std::optional<rex::SettingLayer> layer = std::nullopt) {
  if (!IsSupportedDisplayHeight(height)) {
    REXLOG_WARN("Ignoring unsupported display height: {}", height);
    return;
  }
  const uint32_t width = height * 16 / 9;
  auto& settings = ui.GetSettings();
  if (selected && settings.fullscreen.Get()) {
    (void)settings.fullscreen.Set(false);
  }
  const auto result = n3::display::WriteWindowSize(settings.window_width, settings.window_height,
                                                   width, height, layer);
  if (!result) {
    REXLOG_WARN("Could not request display size {}x{}: {}", width, height,
                result.error().GetDescription());
    return;
  }
  REXLOG_INFO("Display size requested: {}x{} pixels", width, height);
}
}  // namespace

uint32_t ConfiguredDisplayHeight() { return N3_SETTINGS().display_resolution.Get(); }
bool SetDisplayHeight(uint32_t height) {
  if (!IsSupportedDisplayHeight(height)) return false;
  return N3_SETTINGS().display_resolution.Set(height).has_value();
}

void InstallDisplaySettings(rex::ui::IUISystem& ui) {
  display_height_watch.emplace(N3_SETTINGS().display_resolution.OnChange(
      [&ui](const rex::u32& height) {
        ui.PostTask([&ui, height] { ApplyDisplayHeight(ui, height, true); });
      }));
  auto& settings = ui.GetSettings();
  const auto source = N3_SETTINGS().display_resolution.GetLayer();
  if (source >= settings.window_width.GetLayer() &&
      source >= settings.window_height.GetLayer() &&
      source >= settings.resolution.GetLayer()) {
    ApplyDisplayHeight(ui, ConfiguredDisplayHeight(), false,
                       std::max(source, rex::SettingLayer::kTitle));
  }
}

void ShutdownDisplaySettings() { display_height_watch.reset(); }

void RecordDisplayOutputSize(uint32_t width, uint32_t height) {
  if (width && height) REXLOG_INFO("Display output size: {}x{} pixels", width, height);
}
