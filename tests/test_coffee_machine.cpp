// Copyright (C) 2026 Engineering Software Lab (ESL)
// SPDX-License-Identifier: GPL-3.0-only

#include "coffee_machine.hpp"

#include <chrono>
#include <cstdint>
#include <cstdlib>
#include <exception>
#include <iostream>
#include <thread>

namespace {

struct TestContext {
    std::int32_t failures{0};
};

void expect_true(TestContext& ctx, const bool cond, const char* msg) {
    if (!cond) {
        std::cerr << "[FAIL] " << msg << "\n";
        ++ctx.failures;
    }
}

void test_initial_state_and_toolbar(TestContext& ctx) {
    coffee::CoffeeMachine m;
    expect_true(ctx, m.screen() == coffee::Screen::Home, "starts on Home");
    expect_true(ctx, m.theme() == coffee::ThemeMode::Dark, "defaults to Dark theme");
    expect_true(ctx, !m.can_go_back(), "back hidden on Home");
    expect_true(ctx, !m.can_toggle_theme(), "theme toggle hidden on Home");
    expect_true(ctx, !m.show_header_title(), "header hidden on Home");
    expect_true(ctx, !m.toggle_theme(), "toggle_theme rejected on Home");
    expect_true(ctx, m.cups_left(coffee::DrinkId::Cappuccino) == 4, "Cappuccino starts at 4");
    expect_true(ctx, m.cups_left(coffee::DrinkId::Latte) == 5, "Latte starts at 5");
    expect_true(ctx, m.cups_left(coffee::DrinkId::Espresso) == 6, "Espresso starts at 6");
    expect_true(ctx, m.cups_left(coffee::DrinkId::Macchiato) == 4, "Macchiato starts at 4");
}

void test_invalid_transitions_rejected(TestContext& ctx) {
    coffee::CoffeeMachine m;
    expect_true(ctx, !m.select_drink(coffee::DrinkId::Cappuccino), "cannot select drink from Home");
    expect_true(ctx, !m.confirm_settings(), "cannot confirm from Home");
    expect_true(ctx, !m.continue_to_brew(), "cannot brew from Home");
    expect_true(ctx, !m.go_back(), "cannot go back from Home");
    expect_true(ctx, !m.cancel_insert(), "cannot cancel from Home");
    expect_true(ctx, !m.advance_timer_ms(1000), "timer inactive on Home");
    expect_true(ctx, !m.set_coffee_ml(50), "cannot edit coffee on Home");

    expect_true(ctx, m.start_flow(), "Home -> CoffeeSelection");
    expect_true(ctx, !m.start_flow(), "start_flow no-op on CoffeeSelection");
    expect_true(ctx, m.header_title() == "Coffee Selection", "selection header title");
    expect_true(ctx, !m.can_go_back(), "back hidden on CoffeeSelection");
    expect_true(ctx, m.can_toggle_theme(), "theme enabled on CoffeeSelection");
    expect_true(ctx, m.toggle_theme(), "Dark -> Light");
    expect_true(ctx, m.theme() == coffee::ThemeMode::Light, "theme is Light");
    expect_true(ctx, m.toggle_theme(), "Light -> Dark");
    expect_true(ctx, m.theme() == coffee::ThemeMode::Dark, "theme is Dark");
}

void test_recipe_defaults_and_slider_clamping(TestContext& ctx) {
    coffee::CoffeeMachine m;
    expect_true(ctx, m.start_flow(), "enter selection");
    expect_true(ctx, m.select_drink(coffee::DrinkId::Latte), "select Latte");
    expect_true(ctx, m.screen() == coffee::Screen::Settings, "on Settings");
    expect_true(ctx, m.header_title() == "Latte", "header shows Latte");
    expect_true(ctx, m.can_go_back(), "back visible on Settings");
    expect_true(ctx, m.customization().coffee_ml == 40, "Latte default coffee=40");
    expect_true(ctx, m.customization().milk_ml == 20, "Latte default milk=20");
    expect_true(ctx, m.customization().foam_ml == 60, "Latte default foam=60");
    expect_true(ctx, m.customization().sugar_steps == 0, "Latte default sugar=0");
    expect_true(ctx, m.customization().brew_time_ms == 6000, "Latte brewTime=6000");

    // Bounds clamping
    expect_true(ctx, m.set_coffee_ml(150), "clamp coffee above max");
    expect_true(ctx, m.customization().coffee_ml == 100, "coffee clamped to 100");
    expect_true(ctx, m.set_coffee_ml(-10), "clamp coffee below min");
    expect_true(ctx, m.customization().coffee_ml == 0, "coffee clamped to 0");
    expect_true(ctx, m.set_milk_ml(99), "clamp milk above max");
    expect_true(ctx, m.customization().milk_ml == 60, "milk clamped to 60");
    expect_true(ctx, m.set_foam_ml(-5), "clamp foam below min");
    expect_true(ctx, m.customization().foam_ml == 0, "foam clamped to 0");
    expect_true(ctx, m.set_sugar_steps(9), "clamp sugar above max");
    expect_true(ctx, m.customization().sugar_steps == 4, "sugar clamped to 4");

    // Confirm -> Insert -> Back preserves customized settings
    expect_true(ctx, m.confirm_settings(), "Settings -> Insert");
    expect_true(ctx, m.screen() == coffee::Screen::Insert, "on Insert");
    expect_true(ctx, m.can_go_back(), "back visible on Insert");
    expect_true(ctx, m.go_back(), "Insert -> Settings via Back");
    expect_true(ctx, m.screen() == coffee::Screen::Settings, "back on Settings");
    expect_true(ctx, m.customization().milk_ml == 60, "milk customization preserved");
    expect_true(ctx, m.customization().sugar_steps == 4, "sugar customization preserved");
    expect_true(ctx, m.cups_left(coffee::DrinkId::Latte) == 5, "no decrement on Back");

    // Insert -> Cancel returns to CoffeeSelection without decrement
    expect_true(ctx, m.confirm_settings(), "Settings -> Insert again");
    expect_true(ctx, m.cancel_insert(), "Insert -> CoffeeSelection via Cancel");
    expect_true(ctx, m.screen() == coffee::Screen::CoffeeSelection, "returned to CoffeeSelection");
    expect_true(ctx, m.cups_left(coffee::DrinkId::Latte) == 5, "no decrement on Cancel");
}

void test_brew_progress_ready_and_depletion(TestContext& ctx) {
    coffee::CoffeeMachine m;
    for (std::int32_t i = 0; i < 4; ++i) {
        expect_true(ctx, m.start_flow(), "Home -> CoffeeSelection");
        expect_true(ctx, m.select_drink(coffee::DrinkId::Cappuccino), "select Cappuccino");
        expect_true(ctx, m.customization().coffee_ml == 60, "Cappuccino defaults restored");
        expect_true(ctx, m.confirm_settings(), "Settings -> Insert");
        expect_true(ctx, m.continue_to_brew(), "Insert -> Progress");
        expect_true(ctx, m.screen() == coffee::Screen::Progress, "on Progress");
        expect_true(ctx, !m.can_go_back(), "back hidden during Progress");
        expect_true(ctx, !m.go_back(), "go_back rejected during Progress");
        expect_true(ctx, m.cups_left(coffee::DrinkId::Cappuccino) == (3 - i), "Cappuccino decremented on Continue");

        // Mid-brew at 2500 ms (50% of 5000 ms)
        expect_true(ctx, m.advance_timer_ms(2500), "advance 2500ms");
        expect_true(ctx, m.screen() == coffee::Screen::Progress, "still brewing at 2500ms");
        expect_true(ctx, m.brew_progress_permille() == 500, "progress is 500 permille");
        expect_true(ctx, m.displayed_coffee_ml() == 30, "cup coffee half full at 50%");

        // Negative/zero tick ignored
        expect_true(ctx, !m.advance_timer_ms(0), "zero delta ignored");
        expect_true(ctx, !m.advance_timer_ms(-100), "negative delta ignored");

        // Complete brew at 5000 ms
        expect_true(ctx, m.advance_timer_ms(2500), "advance to 5000ms -> Ready");
        expect_true(ctx, m.screen() == coffee::Screen::Ready, "on Ready");
        expect_true(ctx, !m.can_go_back(), "back hidden during Ready");
        expect_true(ctx, m.displayed_coffee_ml() == 60, "cup full on Ready");

        // Ready auto-returns to Home after 3000 ms
        expect_true(ctx, m.advance_timer_ms(1500), "Ready at 1500ms");
        expect_true(ctx, m.screen() == coffee::Screen::Ready, "still Ready at 1500ms");
        expect_true(ctx, m.advance_timer_ms(1500), "Ready finishes at 3000ms -> Home");
        expect_true(ctx, m.screen() == coffee::Screen::Home, "returned to Home");
        expect_true(ctx, m.brew_progress_permille() == 0, "progress reset to 0 on Home");
    }

    // 5th attempt on depleted Cappuccino must be rejected
    expect_true(ctx, m.start_flow(), "Home -> CoffeeSelection after depletion");
    expect_true(ctx, m.cups_left(coffee::DrinkId::Cappuccino) == 0, "Cappuccino depleted to 0");
    expect_true(ctx, !m.is_drink_available(coffee::DrinkId::Cappuccino), "Cappuccino unavailable");
    expect_true(ctx, !m.select_drink(coffee::DrinkId::Cappuccino), "5th Cappuccino selection rejected");
    expect_true(ctx, m.screen() == coffee::Screen::CoffeeSelection, "stayed on CoffeeSelection");

    // Other drinks remain available
    expect_true(ctx, m.is_drink_available(coffee::DrinkId::Espresso), "Espresso still available");
    expect_true(ctx, m.select_drink(coffee::DrinkId::Espresso), "Espresso selectable");
    expect_true(ctx, m.customization().brew_time_ms == 4000, "Espresso brew time 4000ms");
}

void test_monotonic_timer_bridge_stalls_and_consecutive_brews(TestContext& ctx) {
    coffee::CoffeeMachine m;
    coffee::MonotonicTimerBridge bridge;

    // Long idle time across Home, Selection, Settings, Insert must never bleed into brew.
    bridge.sync_state(m, 1000);
    expect_true(ctx, !bridge.poll(m, 61000), "idle on Home does not change machine");
    expect_true(ctx, m.start_flow(), "Home -> Selection");
    bridge.sync_state(m, 62000);
    expect_true(ctx, !bridge.poll(m, 120000), "idle on Selection does not change machine");
    expect_true(ctx, m.select_drink(coffee::DrinkId::Cappuccino), "select Cappuccino");
    bridge.sync_state(m, 125000);
    expect_true(ctx, m.confirm_settings(), "Settings -> Insert");
    bridge.sync_state(m, 130000);
    expect_true(ctx, !bridge.poll(m, 200000), "idle on Insert does not change machine");

    // Enter Progress at t = 200000 ms (5000 ms brew).
    expect_true(ctx, m.continue_to_brew(), "Insert -> Progress");
    bridge.sync_state(m, 200000);
    expect_true(ctx, m.brew_elapsed_ms() == 0, "fresh brew starts at 0 ms despite prior idle");

    // Simulate severe event-loop stalls (only 3 callbacks instead of 100 nominal 50 ms ticks).
    expect_true(ctx, bridge.poll(m, 201200), "stalled callback +1200ms advances brew");
    expect_true(ctx, m.screen() == coffee::Screen::Progress, "still brewing at 1200ms");
    expect_true(ctx, m.brew_elapsed_ms() == 1200, "brew elapsed matches monotonic 1200ms");

    expect_true(ctx, bridge.poll(m, 204000), "stalled callback +2800ms advances to 4000ms");
    expect_true(ctx, m.screen() == coffee::Screen::Progress, "still brewing at 4000ms");
    expect_true(ctx, m.brew_elapsed_ms() == 4000, "brew elapsed matches monotonic 4000ms");

    // Overshoot brew deadline by 1500 ms (t = 206500): must enter Ready with full 3000 ms remaining.
    expect_true(ctx, bridge.poll(m, 206500), "stalled callback crossing brew deadline enters Ready");
    expect_true(ctx, m.screen() == coffee::Screen::Ready, "entered Ready after stall");
    expect_true(ctx, m.ready_elapsed_ms() == 0, "overshoot not bled into Ready");

    // Ready must stay visible for full 3000 ms from t = 206500.
    expect_true(ctx, bridge.poll(m, 209000), "Ready at +2500ms");
    expect_true(ctx, m.screen() == coffee::Screen::Ready, "still Ready at 2500ms");
    expect_true(ctx, m.ready_elapsed_ms() == 2500, "ready elapsed matches monotonic 2500ms");

    expect_true(ctx, bridge.poll(m, 209600), "Ready completes at +3100ms -> Home");
    expect_true(ctx, m.screen() == coffee::Screen::Home, "returned to Home after Ready");

    // Second consecutive brew after 30 s idle: Espresso (4000 ms) must take full 4000 ms.
    expect_true(ctx, !bridge.poll(m, 240000), "idle between brews is no-op");
    expect_true(ctx, m.start_flow(), "2nd brew Home -> Selection");
    expect_true(ctx, m.select_drink(coffee::DrinkId::Espresso), "select Espresso");
    expect_true(ctx, m.confirm_settings(), "Settings -> Insert");
    expect_true(ctx, m.continue_to_brew(), "Insert -> Progress (2nd brew)");
    bridge.sync_state(m, 241000);
    expect_true(ctx, bridge.poll(m, 243000), "2nd brew +2000ms");
    expect_true(ctx, m.screen() == coffee::Screen::Progress, "2nd brew at 50%");
    expect_true(ctx, m.brew_elapsed_ms() == 2000, "2nd brew elapsed is 2000ms");
    expect_true(ctx, bridge.poll(m, 245000), "2nd brew completes at 4000ms");
    expect_true(ctx, m.screen() == coffee::Screen::Ready, "2nd brew entered Ready");
    expect_true(ctx, bridge.poll(m, 248000), "2nd brew Ready completes at 3000ms");
    expect_true(ctx, m.screen() == coffee::Screen::Home, "2nd brew returned to Home");
}

void test_real_steady_clock_delayed_callback_catchup(TestContext& ctx) {
    coffee::CoffeeMachine m;
    coffee::MonotonicTimerBridge bridge;

    const auto now_ms = []() noexcept -> std::int64_t {
        const auto d = std::chrono::steady_clock::now().time_since_epoch();
        return std::chrono::duration_cast<std::chrono::milliseconds>(d).count();
    };

    expect_true(ctx, m.start_flow(), "real-clock Home -> Selection");
    expect_true(ctx, m.select_drink(coffee::DrinkId::Espresso), "real-clock select Espresso");
    expect_true(ctx, m.confirm_settings(), "real-clock Settings -> Insert");
    expect_true(ctx, m.continue_to_brew(), "real-clock Insert -> Progress");
    bridge.sync_state(m, now_ms());

    // Deliberately stall event-loop servicing for 220 ms (>4x nominal 50 ms tick).
    std::this_thread::sleep_for(std::chrono::milliseconds(220));
    expect_true(ctx, bridge.poll(m, now_ms()), "single delayed poll advances brew");
    expect_true(
        ctx,
        m.brew_elapsed_ms() >= 180,
        "single delayed steady_clock poll caught up (>=180ms, not fixed 50ms)");
    expect_true(ctx, m.screen() == coffee::Screen::Progress, "still in Progress during 4000ms brew");
}

} // namespace

int main() {
    try {
        TestContext ctx{};
        test_initial_state_and_toolbar(ctx);
        test_invalid_transitions_rejected(ctx);
        test_recipe_defaults_and_slider_clamping(ctx);
        test_brew_progress_ready_and_depletion(ctx);
        test_monotonic_timer_bridge_stalls_and_consecutive_brews(ctx);
        test_real_steady_clock_delayed_callback_catchup(ctx);

        if (ctx.failures == 0) {
            std::cout << "ALL coffee_core FUNCTIONAL TESTS PASSED\n";
            return EXIT_SUCCESS;
        }
        std::cerr << "FAILED assertions: " << ctx.failures << "\n";
        return EXIT_FAILURE;
    } catch (const std::exception& ex) {
        try {
            std::cerr << "[FAIL] Exception: " << ex.what() << '\n';
        } catch (...) {
            // Best-effort diagnostic logging only.
        }
        return EXIT_FAILURE;
    } catch (...) {
        try {
            std::cerr << "[FAIL] Unknown exception in test_coffee_machine\n";
        } catch (...) {
            // Best-effort diagnostic logging only.
        }
        return EXIT_FAILURE;
    }
}
