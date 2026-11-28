// Copyright (C) 2026 Engineering Software Lab (ESL)
// SPDX-License-Identifier: GPL-3.0-only

#ifndef COFFEE_MACHINE_HPP
#define COFFEE_MACHINE_HPP

#include <array>
#include <cstddef>
#include <cstdint>
#include <string_view>

namespace coffee {

inline constexpr std::size_t kDrinkCount = 4U;

inline constexpr std::int32_t kMinCoffeeMl = 0;
inline constexpr std::int32_t kMaxCoffeeMl = 100;
inline constexpr std::int32_t kMinMilkMl = 0;
inline constexpr std::int32_t kMaxMilkMl = 60;
inline constexpr std::int32_t kMinFoamMl = 0;
inline constexpr std::int32_t kMaxFoamMl = 60;
inline constexpr std::int32_t kMinSugarSteps = 0;
inline constexpr std::int32_t kMaxSugarSteps = 4; // 0..4 steps => 0.00..1.00 (step 0.25)

inline constexpr std::int32_t kReadyDurationMs = 3000;
inline constexpr std::int32_t kProgressMaxPermille = 1000;

enum class Screen : std::uint8_t {
    Home = 0U,
    CoffeeSelection = 1U,
    Settings = 2U,
    Insert = 3U,
    Progress = 4U,
    Ready = 5U
};

enum class DrinkId : std::uint8_t {
    Cappuccino = 0U,
    Latte = 1U,
    Espresso = 2U,
    Macchiato = 3U
};

enum class ThemeMode : std::uint8_t {
    Dark = 0U,
    Light = 1U
};

struct RecipeSpec {
    DrinkId id;
    std::string_view name;
    std::string_view ingredients;
    std::int32_t display_minutes;
    std::int32_t initial_cups;
    std::int32_t default_coffee_ml;
    std::int32_t default_milk_ml;
    std::int32_t default_foam_ml;
    std::int32_t default_sugar_steps;
    std::int32_t brew_time_ms;
};

struct DrinkCustomization {
    std::int32_t coffee_ml{0};
    std::int32_t milk_ml{0};
    std::int32_t foam_ml{0};
    std::int32_t sugar_steps{0};
    std::int32_t brew_time_ms{0};
};

[[nodiscard]] std::size_t drink_index(DrinkId drink) noexcept;
[[nodiscard]] const RecipeSpec& recipe_for(DrinkId drink) noexcept;
[[nodiscard]] const std::array<RecipeSpec, kDrinkCount>& all_recipes() noexcept;

class CoffeeMachine {
public:
    CoffeeMachine() noexcept;

    // Navigation & actions (return true when state changed)
    bool start_flow() noexcept;
    bool select_drink(DrinkId drink) noexcept;
    bool confirm_settings() noexcept;
    bool go_back() noexcept;
    bool cancel_insert() noexcept;
    bool continue_to_brew() noexcept;
    bool toggle_theme() noexcept;

    // Customization setters (valid in Settings screen; values clamped to bounds)
    bool set_coffee_ml(std::int32_t coffee_ml) noexcept;
    bool set_milk_ml(std::int32_t milk_ml) noexcept;
    bool set_foam_ml(std::int32_t foam_ml) noexcept;
    bool set_sugar_steps(std::int32_t sugar_steps) noexcept;

    // Deterministic timer tick for Progress (brew_time_ms) and Ready (3000 ms)
    bool advance_timer_ms(std::int32_t delta_ms) noexcept;

    // Observable state accessors
    [[nodiscard]] Screen screen() const noexcept;
    [[nodiscard]] ThemeMode theme() const noexcept;
    [[nodiscard]] DrinkId selected_drink() const noexcept;
    [[nodiscard]] DrinkCustomization customization() const noexcept;
    [[nodiscard]] std::int32_t cups_left(DrinkId drink) const noexcept;
    [[nodiscard]] bool is_drink_available(DrinkId drink) const noexcept;
    [[nodiscard]] std::int32_t brew_elapsed_ms() const noexcept;
    [[nodiscard]] std::int32_t brew_progress_permille() const noexcept;
    [[nodiscard]] std::int32_t ready_elapsed_ms() const noexcept;

    // Animated cup fill values during Progress (scaled smoothly 0..target),
    // target values during Settings/Ready, 0 otherwise
    [[nodiscard]] std::int32_t displayed_coffee_ml() const noexcept;
    [[nodiscard]] std::int32_t displayed_milk_ml() const noexcept;
    [[nodiscard]] std::int32_t displayed_foam_ml() const noexcept;
    [[nodiscard]] std::int32_t displayed_sugar_steps() const noexcept;

    // Toolbar visibility / header parity with Qt ApplicationFlow.qml
    [[nodiscard]] bool can_go_back() const noexcept;
    [[nodiscard]] bool can_toggle_theme() const noexcept;
    [[nodiscard]] bool show_header_title() const noexcept;
    [[nodiscard]] std::string_view header_title() const noexcept;

private:
    static std::int32_t clamp_i32(std::int32_t value, std::int32_t min_val, std::int32_t max_val) noexcept;
    static std::int32_t scale_by_progress(std::int32_t target, std::int32_t permille) noexcept;

    Screen screen_{Screen::Home};
    ThemeMode theme_{ThemeMode::Dark};
    DrinkId selected_drink_{DrinkId::Cappuccino};
    DrinkCustomization customization_{};
    std::array<std::int32_t, kDrinkCount> cups_left_{};
    std::int32_t brew_elapsed_ms_{0};
    std::int32_t ready_elapsed_ms_{0};
};

// Bridges a monotonic clock (milliseconds) to CoffeeMachine timed states so
// event-loop stalls catch up by real elapsed time rather than callback count,
// idle time on non-timed screens is never charged to a brew, and Ready always
// retains its full kReadyDurationMs display period.
class MonotonicTimerBridge {
public:
    MonotonicTimerBridge() noexcept = default;

    // Anchors or clears tracking to match `machine.screen()` at `now_ms`.
    void sync_state(const CoffeeMachine& machine, std::int64_t now_ms) noexcept;

    // Advances `machine` using actual monotonic elapsed time since the last
    // sample in the same timed state. Returns true if `machine` changed.
    bool poll(CoffeeMachine& machine, std::int64_t now_ms) noexcept;

private:
    static bool is_timed_screen(Screen screen) noexcept;
    static std::int32_t saturate_positive_delta_ms(std::int64_t delta_ms) noexcept;

    Screen tracked_screen_{Screen::Home};
    bool tracking_active_{false};
    std::int64_t last_sample_ms_{0};
};

} // namespace coffee

#endif // COFFEE_MACHINE_HPP
