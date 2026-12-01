#include "frame_rate.h"
#include "frame_rate_policy.h"
#include "graphics_settings.h"
#include "guest_frame_clock.h"
#include "n3_settings.h"
#include <rex/ppc.h>
#include <rex/chrono/clock.h>
#include <rex/gpu/graphics_system.h>
#include <rex/memory/utils.h>
#include <array>
#include <cmath>
#include <iostream>
#include <stdexcept>
#include "sparse_game_fixture.h"
#include <algorithm>

thread_local bool n3_frame_rate_native_used = false;

extern "C" void sub_82248D38(PPCContext&, uint8_t*);
extern "C" void __imp__sub_82248D38(PPCContext&, uint8_t*);
extern "C" void sub_823AA3B0(PPCContext&, uint8_t*);
extern "C" void sub_823AA520(PPCContext&, uint8_t*);
extern "C" void sub_8223FE70(PPCContext&, uint8_t*);
extern const PPCFuncMapping kPPCFuncMappings[];

bool SetDisplayHeight(uint32_t) { return true; }

void Require(bool value, const char* text) { if (!value) throw std::runtime_error(text); }

void CheckPhysicalClocks() {
  using namespace n3::test;
  using Platform = rex::ppc::FPSCRPlatform;
  constexpr auto controls = PPCFPSCRRegister::kGuestMask | Platform::kExceptionMask;
  const auto saved = Platform::GetCSR();
  SparseGameFixture seed, expected, actual;
  seed.Fill();
  uint32_t comparisons = 0, native_count = 0, safe_changes = 0;
  try {
    for (uint32_t rounding = 0; rounding < 4; ++rounding) for (bool flush : {false, true})
      for (uint32_t sample = 0; sample < 24; ++sample)
        for (uint32_t fps : {30u, 40u, 60u, 24u})
          for (uint64_t frequency : std::array<uint64_t, 6>{0, 1, 1000, 50000000, 0xffffffff, 0x100000011ull}) {
            expected.Copy(seed);
            uint32_t object = 0xe1004000u + sample % 4, stack = 0xf000;
            bool eligible = fps != 24;
            if (sample >= 4 && sample < 8) object = 0x4000 + sample % 4;
            if (sample >= 8) stack = 0x18000;
            if (sample == 12) object = 0xffffffd0;
            if (sample == 13) object = 0xffffffd1;
            if (sample == 14) object = 0xfffffff0;
            if (sample == 15) object = 0xdfffffe0;
            if (sample == 16) object = 0xdfffffd0;
            if (sample == 17) object = 0xe0000000;
            if (sample == 18) stack = 0x18000;
            if (sample == 19) stack = 128;
            // These clocks occupy unused frame bytes: time samples never replace
            // restored LR/GPR slots or either saved frame pointer.
            if (sample == 20) object = stack - 96;
            if (sample == 21) object = stack - 192;
            if (sample == 22) object = 0xfffff801;
            if (sample == 23) { object = 0xe1004001; stack = 0x18001; }
            if (sample == 13 || sample == 14 ||
                (sample == 15 && n3::test::kPhysicalOffsetInCode) ||
                (sample >= 19 && sample <= 21)) eligible = false;
            expected.Store<uint32_t>(object + 4, fps);
            expected.Store<uint32_t>(object + 8, 0x3c123456);
            actual.Copy(expected);
            std::array<uint8_t, 208> scratch{};
            if (eligible) std::copy_n(actual.base + PhysicalOffset(stack - 208), 208, scratch.begin());
            std::array<uint8_t, 48> unbiased{};
            const bool check_unbiased =
                n3::test::kPhysicalOffsetInCode && object >= 0xe0000000u;
            if (check_unbiased)
              std::copy_n(actual.base + uint64_t(object), 48,
                          unbiased.begin());
            Require(N3_SETTINGS().frame_rate.Set(0).has_value(),
                    "Cannot select physical clock policy");
            InitializeFrameRate();
            rex::Clock::SetGuestTickFrequency(frequency);
            PPCContext translated{};
            SeedPreserved(translated, sample);
            translated.lr |= 0x1234567800000000ull;
            translated.r1.u32 = stack; translated.r3.u32 = object;
            translated.fpscr.InitHost(); translated.fpscr.StoreToHost(rounding);
            if (flush) translated.fpscr.EnableFlushModeUnconditional(); else translated.fpscr.DisableFlushModeUnconditional();
            const auto initial = translated.fpscr.csr;
            auto replacement = translated;
            Platform::SetCSR(initial); __imp__sub_82248D38(translated, expected.base);
            const auto host_expected = Platform::GetCSR() & controls;
            const auto before = rex::Clock::QueryGuestTickCount();
            Platform::SetCSR(initial); n3_frame_rate_native_used = false;
            sub_82248D38(replacement, actual.base);
            const auto after = rex::Clock::QueryGuestTickCount();
            Require(n3_frame_rate_native_used == eligible, "Physical clock native/fallback route differs");
            const auto timestamp = actual.Load<uint64_t>(object + 24);
            Require(timestamp >= before && timestamp <= after, "Physical clock uses a different time source");
            expected.Store<uint64_t>(object + 24, timestamp);
            if (eligible) {
              expected.Store<uint32_t>(object + 4, n3::frames::kGameFramesPerSecond);
              expected.Store<uint32_t>(
                  object + 8,
                  n3::frames::StepSecondsBits(n3::frames::kGameFramesPerSecond));
              expected.Store<uint64_t>(
                  object + 40,
                  expected.Load<uint64_t>(object + 16) /
                      n3::frames::kGameFramesPerSecond);
              Require(std::equal(scratch.begin(), scratch.end(), actual.base + PhysicalOffset(stack - 208)),
                      "Native physical clock changed dead scratch");
              std::copy(scratch.begin(), scratch.end(), expected.base + PhysicalOffset(stack - 208));
              ++native_count;
            }
            Require(actual.Same(expected), "Physical clock complete fixture differs");
            Require(SamePreserved(translated, replacement) && translated.r3.u64 == replacement.r3.u64,
                    "Physical clock calling convention differs");
            Require((translated.fpscr.csr & controls) == (replacement.fpscr.csr & controls) &&
                    (Platform::GetCSR() & controls) == host_expected, "Physical clock FP controls differ");
            if (eligible && check_unbiased)
              Require(std::equal(unbiased.begin(), unbiased.end(), actual.base + uint64_t(object)),
                      "Physical clock changed unbiased memory");
            ++comparisons;
            // A selected subset additionally exercises the cached physical view.
            if (eligible && frequency == 50000000 && fps == 30 && rounding == 0 && !flush) {
              for (auto target : {60u, 40u, 30u}) {
                *(actual.base + PhysicalOffset(object + 1)) = 0;
                Require(SetFrameRate(target), "Cannot select physical presentation rate");
                ApplyFrameRateAtBoundary(actual.base);
                Require(actual.Load<uint32_t>(object + 4) ==
                            n3::frames::kGameFramesPerSecond &&
                        actual.Load<uint32_t>(object + 8) ==
                            n3::frames::StepSecondsBits(
                                n3::frames::kGameFramesPerSecond) &&
                        actual.Load<uint64_t>(object + 40) ==
                            frequency / n3::frames::kGameFramesPerSecond &&
                        *(actual.base + PhysicalOffset(object + 1)) == 0,
                        "Presentation target changed the cached physical game clock");
                if (check_unbiased)
                  Require(std::equal(unbiased.begin(), unbiased.end(), actual.base + uint64_t(object)),
                          "Presentation selection changed unbiased memory");
                ++safe_changes;
              }
            }
          }
    Platform::SetCSR(saved);
    std::cout << comparisons << " physical clock cases (" << native_count << " native), "
              << safe_changes << " presentation changes preserved native clocks\n";
  } catch (...) { Platform::SetCSR(saved); throw; }
}

int main() {
  try {
    Require(REX_SETTINGS().Register(N3_SETTINGS()).has_value(),
            "Cannot register N3 settings");
    rex::gpu::GraphicsSettings graphics;
    InstallGraphicsSettings(graphics);
    Require(ConfiguredFrameRate() == 60 && graphics.frame_limit.Get() == 60.0,
            "Default display presentation target is not 60 FPS");
    Require(SetFrameRate(40) && graphics.frame_limit.Get() == 40.0,
            "Display presentation target did not reach the graphics system");
    // Retain the translated initializer as an oracle for the native replacement.
    std::array<uint8_t, 65536> bytes{};
    constexpr uint32_t object = 256;
    constexpr uint64_t frequency = 50000000;
    // Differential check against the retained translated initializer. Compare
    // the complete 48-byte object (including padding/flags), normalizing only
    // its nondeterministic timebase sample. Stack scratch is caller-owned.
    for (uint32_t fps : {30u, 40u, 60u}) {
      for (uint64_t hz : std::array<uint64_t, 6>{0, 1, 1000, 50000000, 0xffffffff, 0x100000011ull}) {
        std::array<uint8_t, 65536> original{}, replacement{};
        for (uint32_t i = 0; i < 48; ++i) original[object + i] = uint8_t(i * 37 + 19);
        rex::memory::store_and_swap<uint32_t>(original.data() + object + 4, fps);
        rex::memory::store_and_swap<uint32_t>(original.data() + object + 8, 0x3c123456u);
        replacement = original;
        rex::Clock::SetGuestTickFrequency(hz);
        PPCContext translated{};
        translated.r1.u32 = 61440; translated.r3.u32 = object;
        translated.r30.u64 = 0x123456789abcdef0; translated.r31.u64 = 0xfedcba9876543210;
        translated.lr = 0x82248d00;
        __imp__sub_82248D38(translated, original.data());
        Require(N3_SETTINGS().frame_rate.Set(0).has_value(),
                "Cannot select original clock policy");
        InitializeFrameRate();
        PPCContext native{};
        native.r1.u32 = 61440; native.r3.u32 = object;
        native.r30.u64 = translated.r30.u64; native.r31.u64 = translated.r31.u64;
        native.lr = translated.lr;
        const auto before = rex::Clock::QueryGuestTickCount();
        sub_82248D38(native, replacement.data());
        const auto after = rex::Clock::QueryGuestTickCount();
        const n3::guest::FrameClockView original_view(original.data(), object);
        const n3::guest::FrameClockView native_view(replacement.data(), object);
        const auto actual = native_view.Read();
        Require(actual.frame_started_at >= before && actual.frame_started_at <= after,
                "Native initializer used a different clock source");
        auto expected = original_view.Read();
        expected.frame_started_at = actual.frame_started_at;
        expected.frames_per_second = n3::frames::kGameFramesPerSecond;
        expected.step_seconds_bits =
            n3::frames::StepSecondsBits(n3::frames::kGameFramesPerSecond);
        expected.ticks_per_frame =
            expected.ticks_per_second / n3::frames::kGameFramesPerSecond;
        original_view.Write(expected);
        const auto mismatch =
            std::mismatch(original.begin() + object,
                          original.begin() + object + 48,
                          replacement.begin() + object);
        if (mismatch.first != original.begin() + object + 48) {
          const auto offset = mismatch.first - (original.begin() + object);
          throw std::runtime_error(
              "Native and translated clock objects differ at byte " +
              std::to_string(offset) + ": expected " +
              std::to_string(*mismatch.first) + ", actual " +
              std::to_string(*mismatch.second));
        }
        Require(native.r3.u64 == translated.r3.u64 && native.r1.u64 == translated.r1.u64 &&
                native.r30.u64 == translated.r30.u64 && native.r31.u64 == translated.r31.u64 &&
                native.lr == translated.lr, "Native initializer broke its guest calling convention");
      }
    }
    CheckPhysicalClocks();
    Require(N3_SETTINGS().frame_rate.Set(40).has_value() &&
               ConfiguredFrameRate() == 40,
            "A menu rate change must be visible before a gameplay clock exists");
    rex::Clock::SetGuestTickFrequency(frequency);
    const auto scalar = rex::Clock::GetGuestTimeScalar();
    auto read = [&](uint32_t at) { return rex::memory::load_and_swap<uint32_t>(bytes.data() + at); };
    auto write = [&](uint32_t at, uint32_t value) { rex::memory::store_and_swap<uint32_t>(bytes.data() + at, value); };
    auto run = [&](uint32_t target_fps, uint32_t fps, bool configure = true) {
      if (configure) {
        Require(N3_SETTINGS().frame_rate.Set(target_fps).has_value(),
                "Cannot set FPS mode");
        InitializeFrameRate();
      }
      write(object + 4, fps);
      write(object + 8, std::bit_cast<uint32_t>(1.0f / fps));
      PPCContext ctx{};
      ctx.r1.u32 = 61440;
      ctx.r3.u32 = object;
      ctx.r31.u64 = 0x12345678;
      sub_82248D38(ctx, bytes.data());
      Require(ctx.r1.u32 == 61440 && ctx.r31.u64 == 0x12345678, "Guest stack or nonvolatile register changed");
      const auto target = read(object + 4);
      const auto ticks = rex::memory::load_and_swap<uint64_t>(bytes.data() + object + 40);
      Require(ticks == frequency / target && bytes[object + 1] == 1, "Translated clock period was not initialized correctly");
      return target;
    };
    Require(run(0, 40) == n3::frames::kGameFramesPerSecond &&
                read(object + 8) ==
                    n3::frames::StepSecondsBits(n3::frames::kGameFramesPerSecond),
            "Uncapped presentation changed the established game clock");
    for (const auto target : {30u, 40u, 60u}) {
      for (const auto native : {30u, 40u, 60u}) {
        Require(run(target, native) == n3::frames::kGameFramesPerSecond &&
                    read(object + 8) ==
                        n3::frames::StepSecondsBits(n3::frames::kGameFramesPerSecond),
                "Display target changed the established 30 FPS game clock");
      }
    }
    Require(run(60, 24) == 24, "Unexpected clock was overwritten");
    Require(run(30, 40) == n3::frames::kGameFramesPerSecond,
            "Cannot initialize presentation-switch test");
    for (const auto target : {60u, 40u, 30u, 40u, 60u, 30u}) {
      Require(SetFrameRate(target), "Cannot request live presentation change");
      const auto old_fps = read(object + 4);
      const auto old_step = read(object + 8);
      const auto old_ticks =
          rex::memory::load_and_swap<uint64_t>(bytes.data() + object + 40);
      const auto enabled = bytes[object + 1];
      ApplyFrameRateAtBoundary(bytes.data());
      Require(read(object + 4) == old_fps && read(object + 8) == old_step &&
                  rex::memory::load_and_swap<uint64_t>(
                      bytes.data() + object + 40) == old_ticks,
              "Live presentation change rewrote the game clock");
      Require(bytes[object + 1] == enabled,
              "Live presentation change changed clock enable state");
      Require(graphics.frame_limit.Get() == static_cast<double>(target),
              "Live presentation change did not update the graphics limit");
    }
    bytes[object + 1] = 0;
    Require(SetFrameRate(60), "Cannot change presentation while the clock is suspended");
    ApplyFrameRateAtBoundary(bytes.data());
    Require(bytes[object + 1] == 0,
            "Presentation change enabled a suspended game clock");
    Require(!SetFrameRate(24) && SetFrameRate(0) &&
                ConfiguredFrameRate() == 0 && graphics.frame_limit.Get() == 0.0,
            "Presentation target validation is incorrect");
    Require(REX_SETTINGS().SetText("n3.frame_rate", "40").has_value(),
            "Cannot set FPS through the shared registry");
    ApplyFrameRateAtBoundary(bytes.data());
    Require(read(object + 4) == n3::frames::kGameFramesPerSecond &&
                ConfiguredFrameRate() == 40 &&
                graphics.frame_limit.Get() == 40.0,
            "SDK overlay and native presentation settings diverged");
    Require(rex::Clock::GetGuestTickFrequency() == frequency &&
            rex::Clock::GetGuestTimeScalar() == scalar,
            "Global guest/audio clock was changed");
    for (const auto interval : {0u, 1u, 2u, 3u, 4u, 0x80000000u}) {
      Require(n3::frames::PresentInterval(interval, 30) == interval, "Original presentation interval changed");
      Require(n3::frames::PresentInterval(interval, 60) == interval,
              "60 FPS display target changed the title's presentation interval");
    }
    bool registered = false, presentation_registered = false, trace_registered = false, boundary_registered = false;
    for (auto* mapping = kPPCFuncMappings; mapping->address; ++mapping) {
      if (mapping->address == 0x82248D38) registered = mapping->host == sub_82248D38 && mapping->host != __imp__sub_82248D38;
      if (mapping->address == 0x823AA3B0) presentation_registered = mapping->host == sub_823AA3B0;
      if (mapping->address == 0x823AA520) trace_registered = mapping->host == sub_823AA520;
      if (mapping->address == 0x8223FE70) boundary_registered = mapping->host == sub_8223FE70;
    }
    Require(registered && presentation_registered && trace_registered && boundary_registered, "Indirect calls do not resolve to the frame-rate hooks");
    const auto& setting = N3_SETTINGS().frame_rate;
    Require(setting.GetConstraints().mode == rex::SettingMode::kNormal &&
               !setting.GetConstraints().debug_only &&
               setting.GetDefaultText() == "60",
            "FPS mode is not available as a live player setting");
    ShutdownGraphicsSettings();
    std::cout << "30 FPS game-clock policy, decoupled 30/40/60 presentation, global clocks, interval policy, and hook registration passed\n";
  } catch (const std::exception& error) { std::cerr << error.what() << '\n'; return 1; }
}
