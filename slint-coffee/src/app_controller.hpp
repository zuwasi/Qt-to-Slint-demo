// Copyright (C) 2026 Engineering Software Lab (ESL)
// SPDX-License-Identifier: GPL-3.0-only

#ifndef APP_CONTROLLER_HPP
#define APP_CONTROLLER_HPP

#include "app_window.h"
#include "coffee_machine.hpp"

#include <cstdint>
#include <memory>

namespace coffee {

inline constexpr std::int32_t kUiTickIntervalMs = 50;

[[nodiscard]] std::int64_t monotonic_now_ms() noexcept;
[[nodiscard]] DrinkId drink_from_index(std::int32_t index) noexcept;
void sync_ui(const AppWindow& ui, const CoffeeMachine& machine);

struct BoundController {
    std::shared_ptr<CoffeeMachine> machine;
    std::shared_ptr<MonotonicTimerBridge> timer_bridge;
    std::unique_ptr<slint::Timer> tick_timer;
};

[[nodiscard]] BoundController bind_app_window(const slint::ComponentHandle<AppWindow>& ui);

} // namespace coffee

#endif // APP_CONTROLLER_HPP
