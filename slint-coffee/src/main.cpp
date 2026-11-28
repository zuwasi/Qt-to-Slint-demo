// Copyright (C) 2026 Engineering Software Lab (ESL)
// SPDX-License-Identifier: GPL-3.0-only

#include "app_controller.hpp"

#include <cstdlib>
#include <exception>
#include <iostream>

int main() {
    try {
        auto ui = AppWindow::create();
        const coffee::BoundController controller = coffee::bind_app_window(ui);
        static_cast<void>(controller);
        ui->run();
        return EXIT_SUCCESS;
    } catch (const std::exception& ex) {
        try {
            std::cerr << "Fatal application error: " << ex.what() << '\n';
        } catch (...) {
            // Best-effort diagnostic logging only.
        }
        return EXIT_FAILURE;
    } catch (...) {
        try {
            std::cerr << "Fatal unknown application error.\n";
        } catch (...) {
            // Best-effort diagnostic logging only.
        }
        return EXIT_FAILURE;
    }
}
