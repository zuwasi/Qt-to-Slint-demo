// Copyright (C) 2026 Engineering Software Lab (ESL)
// SPDX-License-Identifier: GPL-3.0-only
//
// Real Slint event-loop + slint::Timer integration test:
// Exercises the exact production AppWindow + bind_app_window() wiring on
// Slint's live event loop, deliberately stalling the event-loop thread for
// 1500 ms during Espresso brewing to prove monotonic catch-up, Ready
// full-duration retention, Back customization retention, and consecutive brew
// wall-clock timing.

#include "app_controller.hpp"

#include <chrono>
#include <cstdint>
#include <cstdlib>
#include <exception>
#include <iostream>
#include <thread>

namespace {

enum class Phase : std::uint8_t {
    Brew1WaitingStall = 0U,
    Brew1WaitingReady = 1U,
    Ready1WaitingHome = 2U,
    IdleBetweenBrews = 3U,
    Brew2WaitingReady = 4U,
    Ready2WaitingHome = 5U,
    Done = 6U
};

struct GuiTestState {
    std::int32_t failures{0};
    Phase phase{Phase::Brew1WaitingStall};
    std::int64_t t_brew1_start{0};
    std::int64_t t_ready1_start{0};
    std::int64_t t_home1_reached{0};
    std::int64_t t_brew2_start{0};
    std::int64_t t_ready2_start{0};
    std::int64_t t_home2_reached{0};
    bool stall_executed{false};
};

void expect_true(GuiTestState& state, const bool cond, const char* msg) {
    if (!cond) {
        std::cerr << "[FAIL] " << msg << "\n";
        ++state.failures;
    }
}

void expect_range(
    GuiTestState& state,
    const std::int64_t val,
    const std::int64_t lo,
    const std::int64_t hi,
    const char* label) {
    std::cout << "[METRIC] " << label << " = " << val << " ms (expected "
              << lo << ".." << hi << " ms)\n";
    if ((val < lo) || (val > hi)) {
        std::cerr << "[FAIL] " << label << " out of expected range\n";
        ++state.failures;
    }
}

} // namespace

int main() {
    try {
        GuiTestState state{};
        auto ui = AppWindow::create();
        const coffee::BoundController controller = coffee::bind_app_window(ui);
        static_cast<void>(controller);

        // 1. Verify UI callback flow, slider customization, Back retention, Cancel preservation
        expect_true(state, ui->get_screen_index() == 0, "starts on Home (screen 0)");
        ui->invoke_start_flow();
        expect_true(state, ui->get_screen_index() == 1, "Home -> Selection (screen 1)");
        ui->invoke_select_drink(0); // Cappuccino
        expect_true(state, ui->get_screen_index() == 2, "Selection -> Settings (screen 2)");
        ui->invoke_set_coffee_ml(92);
        ui->invoke_set_milk_ml(18);
        ui->invoke_set_sugar_steps(3);
        ui->invoke_confirm_settings();
        expect_true(state, ui->get_screen_index() == 3, "Settings -> Insert (screen 3)");
        ui->invoke_go_back();
        expect_true(state, ui->get_screen_index() == 2, "Insert -> Back -> Settings");
        expect_true(state, ui->get_coffee_ml() == 92, "Back retained customized coffee_ml=92");
        expect_true(state, ui->get_milk_ml() == 18, "Back retained customized milk_ml=18");
        expect_true(state, ui->get_sugar_steps() == 3, "Back retained customized sugar_steps=3");
        ui->invoke_confirm_settings();
        ui->invoke_cancel_insert();
        expect_true(state, ui->get_screen_index() == 1, "Insert -> Cancel -> Selection");
        expect_true(state, ui->get_cappuccino_cups() == 4, "Cancel kept Cappuccino count at 4");

        // 2. Start Brew #1: Espresso (4000 ms brew + 3000 ms Ready) on real Slint event loop
        ui->invoke_select_drink(2); // Espresso (4000 ms)
        expect_true(state, ui->get_screen_index() == 2, "Espresso Settings");
        ui->invoke_confirm_settings();
        expect_true(state, ui->get_screen_index() == 3, "Espresso Insert");

        ui->invoke_continue_to_brew();
        state.t_brew1_start = coffee::monotonic_now_ms();
        expect_true(state, ui->get_screen_index() == 4, "Brew #1 entered Progress (screen 4)");
        expect_true(state, ui->get_espresso_cups() == 5, "Espresso decremented 6 -> 5 on Continue");

        // Deliberately freeze the Slint event-loop thread for 1500 ms at +250 ms into Brew #1.
        // Without monotonic catch-up, Brew #1 would take >= 5450 ms instead of ~4000 ms.
        slint::Timer::single_shot(
            std::chrono::milliseconds(250),
            [&state]() {
                std::cout << "[EVENT] Stalling Slint event-loop thread for 1500 ms...\n";
                std::this_thread::sleep_for(std::chrono::milliseconds(1500));
                state.stall_executed = true;
                state.phase = Phase::Brew1WaitingReady;
                std::cout << "[EVENT] Slint event-loop stall finished.\n";
            });

        // Observer timer checking actual AppWindow screen transitions driven by production tick_timer
        const slint::ComponentWeakHandle<AppWindow> ui_weak(ui);
        slint::Timer observer(
            std::chrono::milliseconds(25),
            [&state, ui_weak]() {
                const auto ui_lock = ui_weak.lock();
                if (!ui_lock) {
                    return;
                }
                const std::int64_t now = coffee::monotonic_now_ms();
                const std::int32_t scr = static_cast<std::int32_t>((*ui_lock)->get_screen_index());

                if ((state.phase == Phase::Brew1WaitingReady) && (scr == 5)) {
                    state.t_ready1_start = now;
                    expect_range(
                        state,
                        state.t_ready1_start - state.t_brew1_start,
                        std::int64_t{3850},
                        std::int64_t{4700},
                        "brew1_stalled_espresso_duration");
                    state.phase = Phase::Ready1WaitingHome;
                } else if ((state.phase == Phase::Ready1WaitingHome) && (scr == 0)) {
                    state.t_home1_reached = now;
                    expect_range(
                        state,
                        state.t_home1_reached - state.t_ready1_start,
                        std::int64_t{2850},
                        std::int64_t{3500},
                        "ready1_display_duration");
                    state.phase = Phase::IdleBetweenBrews;
                    // Idle on Home for 450 ms, then start consecutive Brew #2 (Cappuccino, 5000 ms)
                    slint::Timer::single_shot(
                        std::chrono::milliseconds(450),
                        [&state, ui_weak]() {
                            if (const auto ui_inner = ui_weak.lock()) {
                                (*ui_inner)->invoke_start_flow();
                                (*ui_inner)->invoke_select_drink(0); // Cappuccino (5000 ms)
                                (*ui_inner)->invoke_confirm_settings();
                                (*ui_inner)->invoke_continue_to_brew();
                                state.t_brew2_start = coffee::monotonic_now_ms();
                                expect_true(state, (*ui_inner)->get_screen_index() == 4, "Brew #2 entered Progress");
                                expect_true(state, (*ui_inner)->get_cappuccino_cups() == 3, "Cappuccino decremented 4 -> 3");
                                state.phase = Phase::Brew2WaitingReady;
                            }
                        });
                } else if ((state.phase == Phase::Brew2WaitingReady) && (scr == 5)) {
                    state.t_ready2_start = now;
                    expect_range(
                        state,
                        state.t_ready2_start - state.t_brew2_start,
                        std::int64_t{4850},
                        std::int64_t{5600},
                        "brew2_consecutive_cappuccino_duration");
                    state.phase = Phase::Ready2WaitingHome;
                } else if ((state.phase == Phase::Ready2WaitingHome) && (scr == 0)) {
                    state.t_home2_reached = now;
                    expect_range(
                        state,
                        state.t_home2_reached - state.t_ready2_start,
                        std::int64_t{2850},
                        std::int64_t{3500},
                        "ready2_display_duration");
                    state.phase = Phase::Done;
                    slint::quit_event_loop();
                } else if ((now - state.t_brew1_start) > std::int64_t{25000}) {
                    std::cerr << "[FAIL] Integration test watchdog timeout at screen=" << scr << "\n";
                    ++state.failures;
                    slint::quit_event_loop();
                } else {
                    // Waiting for next timed state transition.
                }
            });

        slint::run_event_loop();

        expect_true(state, state.stall_executed, "real Slint event-loop 1500 ms stall executed");
        expect_true(
            state,
            state.phase == Phase::Done,
            "completed stalled Brew #1 + Ready #1 + consecutive Brew #2 + Ready #2");

        if (state.failures == 0) {
            std::cout << "ALL slint_gui_timer_integration_tests PASSED\n";
            return EXIT_SUCCESS;
        }
        std::cerr << "FAILED assertions: " << state.failures << "\n";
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
            std::cerr << "[FAIL] Unknown exception in test_slint_gui_timer\n";
        } catch (...) {
            // Best-effort diagnostic logging only.
        }
        return EXIT_FAILURE;
    }
}
