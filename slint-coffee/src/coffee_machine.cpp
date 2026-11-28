// Copyright (C) 2026 Engineering Software Lab (ESL)
// SPDX-License-Identifier: GPL-3.0-only

#include "coffee_machine.hpp"

#include <limits>

namespace coffee {

namespace {

inline constexpr std::array<RecipeSpec, kDrinkCount> kRecipes{{
    RecipeSpec{
        DrinkId::Cappuccino,
        "Cappuccino",
        "Milk, Espresso, Foam",
        2,
        4,
        60,
        60,
        60,
        0,
        5000
    },
    RecipeSpec{
        DrinkId::Latte,
        "Latte",
        "Coffee, Foam",
        3,
        5,
        40,
        20,
        60,
        0,
        6000
    },
    RecipeSpec{
        DrinkId::Espresso,
        "Espresso",
        "Milk, Espresso",
        2,
        6,
        80,
        0,
        0,
        0,
        4000
    },
    RecipeSpec{
        DrinkId::Macchiato,
        "Macchiato",
        "Milk foam, Espresso",
        4,
        4,
        100,
        5,
        10,
        0,
        8000
    }
}};

} // namespace

std::size_t drink_index(const DrinkId drink) noexcept {
    switch (drink) {
        case DrinkId::Cappuccino:
            return 0U;
        case DrinkId::Latte:
            return 1U;
        case DrinkId::Espresso:
            return 2U;
        case DrinkId::Macchiato:
            return 3U;
        default:
            return 0U;
    }
}

const RecipeSpec& recipe_for(const DrinkId drink) noexcept {
    return kRecipes.at(drink_index(drink));
}

const std::array<RecipeSpec, kDrinkCount>& all_recipes() noexcept {
    return kRecipes;
}

CoffeeMachine::CoffeeMachine() noexcept
    : screen_{Screen::Home},
      theme_{ThemeMode::Dark},
      selected_drink_{DrinkId::Cappuccino},
      customization_{},
      cups_left_{
          kRecipes.at(0U).initial_cups,
          kRecipes.at(1U).initial_cups,
          kRecipes.at(2U).initial_cups,
          kRecipes.at(3U).initial_cups
      },
      brew_elapsed_ms_{0},
      ready_elapsed_ms_{0} {
}

std::int32_t CoffeeMachine::clamp_i32(
    const std::int32_t value,
    const std::int32_t min_val,
    const std::int32_t max_val) noexcept {
    std::int32_t result = value;
    if (result < min_val) {
        result = min_val;
    } else if (result > max_val) {
        result = max_val;
    } else {
        // value within [min_val, max_val]
    }
    return result;
}

std::int32_t CoffeeMachine::scale_by_progress(
    const std::int32_t target,
    const std::int32_t permille) noexcept {
    const std::int64_t scaled =
        (static_cast<std::int64_t>(target) * static_cast<std::int64_t>(permille))
        / static_cast<std::int64_t>(kProgressMaxPermille);
    return static_cast<std::int32_t>(scaled);
}

bool CoffeeMachine::start_flow() noexcept {
    bool changed = false;
    if (screen_ == Screen::Home) {
        screen_ = Screen::CoffeeSelection;
        changed = true;
    }
    return changed;
}

bool CoffeeMachine::select_drink(const DrinkId drink) noexcept {
    bool changed = false;
    if ((screen_ == Screen::CoffeeSelection) && is_drink_available(drink)) {
        const RecipeSpec& spec = recipe_for(drink);
        selected_drink_ = drink;
        customization_.coffee_ml = spec.default_coffee_ml;
        customization_.milk_ml = spec.default_milk_ml;
        customization_.foam_ml = spec.default_foam_ml;
        customization_.sugar_steps = spec.default_sugar_steps;
        customization_.brew_time_ms = spec.brew_time_ms;
        brew_elapsed_ms_ = 0;
        ready_elapsed_ms_ = 0;
        screen_ = Screen::Settings;
        changed = true;
    }
    return changed;
}

bool CoffeeMachine::confirm_settings() noexcept {
    bool changed = false;
    if (screen_ == Screen::Settings) {
        screen_ = Screen::Insert;
        changed = true;
    }
    return changed;
}

bool CoffeeMachine::go_back() noexcept {
    bool changed = false;
    if (screen_ == Screen::Settings) {
        screen_ = Screen::CoffeeSelection;
        changed = true;
    } else if (screen_ == Screen::Insert) {
        screen_ = Screen::Settings;
        changed = true;
    } else {
        // Back is disabled on Home, CoffeeSelection, Progress, and Ready
    }
    return changed;
}

bool CoffeeMachine::cancel_insert() noexcept {
    bool changed = false;
    if (screen_ == Screen::Insert) {
        screen_ = Screen::CoffeeSelection;
        changed = true;
    }
    return changed;
}

bool CoffeeMachine::continue_to_brew() noexcept {
    bool changed = false;
    if ((screen_ == Screen::Insert) && is_drink_available(selected_drink_)) {
        const std::size_t idx = drink_index(selected_drink_);
        cups_left_.at(idx) = cups_left_.at(idx) - 1;
        brew_elapsed_ms_ = 0;
        ready_elapsed_ms_ = 0;
        screen_ = Screen::Progress;
        changed = true;
    }
    return changed;
}

bool CoffeeMachine::toggle_theme() noexcept {
    bool changed = false;
    if (can_toggle_theme()) {
        if (theme_ == ThemeMode::Dark) {
            theme_ = ThemeMode::Light;
        } else {
            theme_ = ThemeMode::Dark;
        }
        changed = true;
    }
    return changed;
}

bool CoffeeMachine::set_coffee_ml(const std::int32_t coffee_ml) noexcept {
    bool changed = false;
    if (screen_ == Screen::Settings) {
        const std::int32_t clamped = clamp_i32(coffee_ml, kMinCoffeeMl, kMaxCoffeeMl);
        if (clamped != customization_.coffee_ml) {
            customization_.coffee_ml = clamped;
            changed = true;
        }
    }
    return changed;
}

bool CoffeeMachine::set_milk_ml(const std::int32_t milk_ml) noexcept {
    bool changed = false;
    if (screen_ == Screen::Settings) {
        const std::int32_t clamped = clamp_i32(milk_ml, kMinMilkMl, kMaxMilkMl);
        if (clamped != customization_.milk_ml) {
            customization_.milk_ml = clamped;
            changed = true;
        }
    }
    return changed;
}

bool CoffeeMachine::set_foam_ml(const std::int32_t foam_ml) noexcept {
    bool changed = false;
    if (screen_ == Screen::Settings) {
        const std::int32_t clamped = clamp_i32(foam_ml, kMinFoamMl, kMaxFoamMl);
        if (clamped != customization_.foam_ml) {
            customization_.foam_ml = clamped;
            changed = true;
        }
    }
    return changed;
}

bool CoffeeMachine::set_sugar_steps(const std::int32_t sugar_steps) noexcept {
    bool changed = false;
    if (screen_ == Screen::Settings) {
        const std::int32_t clamped = clamp_i32(sugar_steps, kMinSugarSteps, kMaxSugarSteps);
        if (clamped != customization_.sugar_steps) {
            customization_.sugar_steps = clamped;
            changed = true;
        }
    }
    return changed;
}

bool CoffeeMachine::advance_timer_ms(const std::int32_t delta_ms) noexcept {
    bool changed = false;
    if (delta_ms > 0) {
        if (screen_ == Screen::Progress) {
            const std::int32_t target_ms = customization_.brew_time_ms;
            if (target_ms > 0) {
                const std::int64_t next_elapsed =
                    static_cast<std::int64_t>(brew_elapsed_ms_) + static_cast<std::int64_t>(delta_ms);
                if (next_elapsed >= static_cast<std::int64_t>(target_ms)) {
                    brew_elapsed_ms_ = target_ms;
                    ready_elapsed_ms_ = 0;
                    screen_ = Screen::Ready;
                } else {
                    brew_elapsed_ms_ = static_cast<std::int32_t>(next_elapsed);
                }
                changed = true;
            }
        } else if (screen_ == Screen::Ready) {
            const std::int64_t next_ready =
                static_cast<std::int64_t>(ready_elapsed_ms_) + static_cast<std::int64_t>(delta_ms);
            if (next_ready >= static_cast<std::int64_t>(kReadyDurationMs)) {
                brew_elapsed_ms_ = 0;
                ready_elapsed_ms_ = 0;
                screen_ = Screen::Home;
            } else {
                ready_elapsed_ms_ = static_cast<std::int32_t>(next_ready);
            }
            changed = true;
        } else {
            // Timers inactive outside Progress and Ready
        }
    }
    return changed;
}

Screen CoffeeMachine::screen() const noexcept {
    return screen_;
}

ThemeMode CoffeeMachine::theme() const noexcept {
    return theme_;
}

DrinkId CoffeeMachine::selected_drink() const noexcept {
    return selected_drink_;
}

DrinkCustomization CoffeeMachine::customization() const noexcept {
    return customization_;
}

std::int32_t CoffeeMachine::cups_left(const DrinkId drink) const noexcept {
    return cups_left_.at(drink_index(drink));
}

bool CoffeeMachine::is_drink_available(const DrinkId drink) const noexcept {
    return cups_left(drink) > 0;
}

std::int32_t CoffeeMachine::brew_elapsed_ms() const noexcept {
    return brew_elapsed_ms_;
}

std::int32_t CoffeeMachine::brew_progress_permille() const noexcept {
    std::int32_t permille = 0;
    if (screen_ == Screen::Ready) {
        permille = kProgressMaxPermille;
    } else if ((screen_ == Screen::Progress) && (customization_.brew_time_ms > 0)) {
        const std::int64_t raw =
            (static_cast<std::int64_t>(brew_elapsed_ms_) * static_cast<std::int64_t>(kProgressMaxPermille))
            / static_cast<std::int64_t>(customization_.brew_time_ms);
        permille = clamp_i32(static_cast<std::int32_t>(raw), 0, kProgressMaxPermille);
    } else {
        // Non-brewing screens remain at 0 permille.
    }
    return permille;
}

std::int32_t CoffeeMachine::ready_elapsed_ms() const noexcept {
    return ready_elapsed_ms_;
}

std::int32_t CoffeeMachine::displayed_coffee_ml() const noexcept {
    std::int32_t value = 0;
    if ((screen_ == Screen::Settings) || (screen_ == Screen::Ready)) {
        value = customization_.coffee_ml;
    } else if (screen_ == Screen::Progress) {
        value = scale_by_progress(customization_.coffee_ml, brew_progress_permille());
    } else {
        // Other screens display an empty cup (0 ml).
    }
    return value;
}

std::int32_t CoffeeMachine::displayed_milk_ml() const noexcept {
    std::int32_t value = 0;
    if ((screen_ == Screen::Settings) || (screen_ == Screen::Ready)) {
        value = customization_.milk_ml;
    } else if (screen_ == Screen::Progress) {
        value = scale_by_progress(customization_.milk_ml, brew_progress_permille());
    } else {
        // Other screens display 0 ml milk.
    }
    return value;
}

std::int32_t CoffeeMachine::displayed_foam_ml() const noexcept {
    std::int32_t value = 0;
    if ((screen_ == Screen::Settings) || (screen_ == Screen::Ready)) {
        value = customization_.foam_ml;
    } else if (screen_ == Screen::Progress) {
        value = scale_by_progress(customization_.foam_ml, brew_progress_permille());
    } else {
        // Other screens display 0 ml foam.
    }
    return value;
}

std::int32_t CoffeeMachine::displayed_sugar_steps() const noexcept {
    std::int32_t value = 0;
    if ((screen_ == Screen::Settings) || (screen_ == Screen::Ready)) {
        value = customization_.sugar_steps;
    } else if (screen_ == Screen::Progress) {
        value = scale_by_progress(customization_.sugar_steps, brew_progress_permille());
    } else {
        // Other screens display 0 sugar cubes.
    }
    return value;
}

bool CoffeeMachine::can_go_back() const noexcept {
    return (screen_ == Screen::Settings) || (screen_ == Screen::Insert);
}

bool CoffeeMachine::can_toggle_theme() const noexcept {
    return screen_ != Screen::Home;
}

bool CoffeeMachine::show_header_title() const noexcept {
    return screen_ != Screen::Home;
}

std::string_view CoffeeMachine::header_title() const noexcept {
    std::string_view title{};
    if (screen_ == Screen::Home) {
        title = "";
    } else if (screen_ == Screen::CoffeeSelection) {
        title = "Coffee Selection";
    } else {
        title = recipe_for(selected_drink_).name;
    }
    return title;
}

bool MonotonicTimerBridge::is_timed_screen(const Screen screen) noexcept {
    return (screen == Screen::Progress) || (screen == Screen::Ready);
}

std::int32_t MonotonicTimerBridge::saturate_positive_delta_ms(const std::int64_t delta_ms) noexcept {
    std::int32_t result = 0;
    if (delta_ms > 0) {
        const std::int64_t max_i32 =
            static_cast<std::int64_t>(std::numeric_limits<std::int32_t>::max());
        if (delta_ms >= max_i32) {
            result = std::numeric_limits<std::int32_t>::max();
        } else {
            result = static_cast<std::int32_t>(delta_ms);
        }
    }
    return result;
}

void MonotonicTimerBridge::sync_state(const CoffeeMachine& machine, const std::int64_t now_ms) noexcept {
    const Screen current = machine.screen();
    tracked_screen_ = current;
    if (is_timed_screen(current)) {
        tracking_active_ = true;
        last_sample_ms_ = now_ms;
    } else {
        tracking_active_ = false;
        last_sample_ms_ = 0;
    }
}

bool MonotonicTimerBridge::poll(CoffeeMachine& machine, const std::int64_t now_ms) noexcept {
    bool changed = false;
    const Screen current = machine.screen();
    if (!is_timed_screen(current)) {
        tracking_active_ = false;
        tracked_screen_ = current;
        last_sample_ms_ = 0;
    } else if ((!tracking_active_) || (tracked_screen_ != current)) {
        tracking_active_ = true;
        tracked_screen_ = current;
        last_sample_ms_ = now_ms;
    } else {
        const std::int64_t raw_delta = now_ms - last_sample_ms_;
        if (raw_delta > 0) {
            const std::int32_t delta_ms = saturate_positive_delta_ms(raw_delta);
            changed = machine.advance_timer_ms(delta_ms);
            last_sample_ms_ = now_ms;
            const Screen after = machine.screen();
            tracked_screen_ = after;
            if (!is_timed_screen(after)) {
                tracking_active_ = false;
                last_sample_ms_ = 0;
            }
        } else if (raw_delta < 0) {
            // Re-anchor defensively if a caller ever provides a non-monotonic sample.
            last_sample_ms_ = now_ms;
        } else {
            // Zero elapsed milliseconds; nothing to advance.
        }
    }
    return changed;
}

} // namespace coffee
