#include "display_size.h"
#include <rex/settings_registry.h>
#include <iostream>
#include <stdexcept>

class WindowProbe final : public rex::SettingOwner {
 public:
  WindowProbe() : SettingOwner("window_probe") {}

  REX_SETTING(rex::i32, width, 0, "Window width probe");
  REX_SETTING(rex::i32, height, 0, "Window height probe");
};

void Require(bool ok, const char* error) { if (!ok) throw std::runtime_error(error); }

int main() {
  try {
    WindowProbe window;
    Require(REX_SETTINGS().Register(window).has_value(), "Could not register window probe");
    // A window size the launcher saved in the player's config file.
    Require(window.width.SetText(rex::SettingLayer::kFile, "1280").has_value() &&
                window.height.SetText(rex::SettingLayer::kFile, "720").has_value(),
            "Could not store the saved window size");

    // Before launch Set writes at the title layer, which the saved size outranks. This is the
    // path that left a 1080p display selection at the saved 1280x720 window.
    Require(!n3::display::WriteWindowSize(window.width, window.height, 1920, 1080, std::nullopt),
            "A title-layer write unexpectedly replaced the saved window size");
    Require(window.width.Get() == 1280 && window.height.Get() == 720,
            "A refused title-layer write changed the saved window size");

    // A display selection made on the command line outranks the saved size.
    Require(n3::display::WriteWindowSize(window.width, window.height, 1920, 1080,
                                         rex::SettingLayer::kCommandLine)
                .has_value(),
            "A command-line display size did not replace the saved window size");
    Require(window.width.Get() == 1920 && window.height.Get() == 1080,
            "The command-line display size was not applied");

    // A lower layer still cannot replace the command-line size.
    Require(!n3::display::WriteWindowSize(window.width, window.height, 2560, 1440,
                                          rex::SettingLayer::kFile),
            "A file-layer write replaced a command-line window size");
    Require(window.width.Get() == 1920 && window.height.Get() == 1080,
            "A refused file-layer write changed the window size");
    std::cout << "Display size layer precedence passed\n";
  } catch (const std::exception& error) {
    std::cerr << error.what() << '\n';
    return 1;
  }
}
