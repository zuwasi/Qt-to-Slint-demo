// Copyright (C) 2026 Engineering Software Lab (ESL)
// SPDX-License-Identifier: GPL-3.0-only

#include "app_controller.hpp"

#include <chrono>
#include <utility>

namespace coffee {

std::int64_t monotonic_now_ms() noexcept {
    const auto now = std::chrono::steady_clock::now().time_since_epoch();
    return std::chrono::duration_cast<std::chrono::milliseconds>(now).count();
}

DrinkId drink_from_index(const std::int32_t index) noexcept {
    switch (index) {
        case 0:
            return DrinkId::Cappuccino;
        case 1:
            return DrinkId::Latte;
        case 2:
            return DrinkId::Espresso;
        case 3:
            return DrinkId::Macchiato;
        default:
            return DrinkId::Cappuccino;
    }
}

void sync_ui(const AppWindow& ui, const CoffeeMachine& machine) {
    ui.set_screen_index(static_cast<std::int32_t>(machine.screen()));
    ui.set_dark_mode(machine.theme() == ThemeMode::Dark);
    ui.set_can_go_back(machine.can_go_back());
    ui.set_can_toggle_theme(machine.can_toggle_theme());
    ui.set_show_header_title(machine.show_header_title());
    ui.set_header_title(slint::SharedString(machine.header_title()));

    ui.set_cappuccino_cups(machine.cups_left(DrinkId::Cappuccino));
    ui.set_latte_cups(machine.cups_left(DrinkId::Latte));
    ui.set_espresso_cups(machine.cups_left(DrinkId::Espresso));
    ui.set_macchiato_cups(machine.cups_left(DrinkId::Macchiato));

    const DrinkCustomization custom = machine.customization();
    ui.set_coffee_ml(custom.coffee_ml);
    ui.set_milk_ml(custom.milk_ml);
    ui.set_foam_ml(custom.foam_ml);
    ui.set_sugar_steps(custom.sugar_steps);

    ui.set_displayed_coffee_ml(machine.displayed_coffee_ml());
    ui.set_displayed_milk_ml(machine.displayed_milk_ml());
    ui.set_displayed_foam_ml(machine.displayed_foam_ml());
    ui.set_displayed_sugar_steps(machine.displayed_sugar_steps());
    ui.set_brew_progress_permille(machine.brew_progress_permille());
}

BoundController bind_app_window(const slint::ComponentHandle<AppWindow>& ui) {
    const slint::ComponentWeakHandle<AppWindow> ui_weak(ui);
    auto machine = std::make_shared<CoffeeMachine>();
    auto timer_bridge = std::make_shared<MonotonicTimerBridge>();

    sync_ui(*ui, *machine);
    timer_bridge->sync_state(*machine, monotonic_now_ms());

    ui->on_start_flow([ui_weak, machine, timer_bridge]() {
        if (machine->start_flow()) {
            timer_bridge->sync_state(*machine, monotonic_now_ms());
            if (const auto ui_lock = ui_weak.lock()) {
                sync_ui(**ui_lock, *machine);
            }
        }
    });

    ui->on_select_drink([ui_weak, machine, timer_bridge](const std::int32_t idx) {
        if (machine->select_drink(drink_from_index(idx))) {
            timer_bridge->sync_state(*machine, monotonic_now_ms());
            if (const auto ui_lock = ui_weak.lock()) {
                sync_ui(**ui_lock, *machine);
            }
        }
    });

    ui->on_set_coffee_ml([ui_weak, machine](const std::int32_t value) {
        if (machine->set_coffee_ml(value)) {
            if (const auto ui_lock = ui_weak.lock()) {
                sync_ui(**ui_lock, *machine);
            }
        }
    });

    ui->on_set_milk_ml([ui_weak, machine](const std::int32_t value) {
        if (machine->set_milk_ml(value)) {
            if (const auto ui_lock = ui_weak.lock()) {
                sync_ui(**ui_lock, *machine);
            }
        }
    });

    ui->on_set_foam_ml([ui_weak, machine](const std::int32_t value) {
        if (machine->set_foam_ml(value)) {
            if (const auto ui_lock = ui_weak.lock()) {
                sync_ui(**ui_lock, *machine);
            }
        }
    });

    ui->on_set_sugar_steps([ui_weak, machine](const std::int32_t steps) {
        if (machine->set_sugar_steps(steps)) {
            if (const auto ui_lock = ui_weak.lock()) {
                sync_ui(**ui_lock, *machine);
            }
        }
    });

    ui->on_confirm_settings([ui_weak, machine, timer_bridge]() {
        if (machine->confirm_settings()) {
            timer_bridge->sync_state(*machine, monotonic_now_ms());
            if (const auto ui_lock = ui_weak.lock()) {
                sync_ui(**ui_lock, *machine);
            }
        }
    });

    ui->on_go_back([ui_weak, machine, timer_bridge]() {
        if (machine->go_back()) {
            timer_bridge->sync_state(*machine, monotonic_now_ms());
            if (const auto ui_lock = ui_weak.lock()) {
                sync_ui(**ui_lock, *machine);
            }
        }
    });

    ui->on_cancel_insert([ui_weak, machine, timer_bridge]() {
        if (machine->cancel_insert()) {
            timer_bridge->sync_state(*machine, monotonic_now_ms());
            if (const auto ui_lock = ui_weak.lock()) {
                sync_ui(**ui_lock, *machine);
            }
        }
    });

    ui->on_continue_to_brew([ui_weak, machine, timer_bridge]() {
        if (machine->continue_to_brew()) {
            timer_bridge->sync_state(*machine, monotonic_now_ms());
            if (const auto ui_lock = ui_weak.lock()) {
                sync_ui(**ui_lock, *machine);
            }
        }
    });

    ui->on_toggle_theme([ui_weak, machine]() {
        if (machine->toggle_theme()) {
            if (const auto ui_lock = ui_weak.lock()) {
                sync_ui(**ui_lock, *machine);
            }
        }
    });

    auto tick_timer = std::make_unique<slint::Timer>(
        std::chrono::milliseconds(kUiTickIntervalMs),
        [ui_weak, machine, timer_bridge]() {
            if (timer_bridge->poll(*machine, monotonic_now_ms())) {
                if (const auto ui_lock = ui_weak.lock()) {
                    sync_ui(**ui_lock, *machine);
                }
            }
        });

    return BoundController{
        std::move(machine),
        std::move(timer_bridge),
        std::move(tick_timer)
    };
}

} // namespace coffee
