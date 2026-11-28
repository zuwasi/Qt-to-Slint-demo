# Parasoft C/C++test 2026.1.3 MISRA C++:2023 Verification Summary

- **Toolset:** Parasoft C/C++test 2026.1.3 Professional (Windows x64) and Standard (WSL2 Ubuntu 24.04 x86_64), sharing one floating network seat sequentially.
- **Configuration:** `builtin://MISRA C++ 2023` (279 active rules, 0 custom suppressions, 0 deviations, 0 disabled rules).

## 1. Final Executable-Scoped Results

| Platform & Edition | Compiler Config | Target Context | Analyzed Scope (Report XML) | Analyzed Lines | Suppressed | Violations |
| --- | --- | --- | --- | ---: | ---: | ---: |
| Windows x64 (C/C++test Pro 2026.1.3) | `vc_14_4-64` (MSVC `/std:c++20`) | Production (`slint-coffee.exe`) | 5 / 5 files (`coffee_machine.hpp/.cpp`, `app_controller.hpp/.cpp`, `main.cpp`) | 875 | 0 | **0** |
| Windows x64 (C/C++test Pro 2026.1.3) | `vc_14_4-64` | Core unit test (`test_coffee_machine.exe`) | 3 / 3 files (`coffee_machine.hpp/.cpp`, `test_coffee_machine.cpp`) | 906 | 0 | **0** |
| Windows x64 (C/C++test Pro 2026.1.3) | `vc_14_4-64` | GUI/timer test (`test_slint_gui_timer.exe`) | 5 / 5 files (`coffee_machine.hpp/.cpp`, `app_controller.hpp/.cpp`, `test_slint_gui_timer.cpp`) | 1,063 | 0 | **0** |
| WSL2 Ubuntu 24.04 (C/C++test Std 2026.1.3) | `gcc_13-64` (GCC 13.3 `-std=c++20`) | Production (`slint-coffee`) | 3 / 3 compiled TUs (`coffee_machine.cpp`, `app_controller.cpp`, `main.cpp`) | 685 | 0 | **0** |
| WSL2 Ubuntu 24.04 (C/C++test Std 2026.1.3) | `gcc_13-64` | Core unit test (`test_coffee_machine`) | 2 / 2 compiled TUs (`coffee_machine.cpp`, `test_coffee_machine.cpp`) | 747 | 0 | **0** |
| WSL2 Ubuntu 24.04 (C/C++test Std 2026.1.3) | `gcc_13-64` | GUI/timer test (`test_slint_gui_timer`) | 3 / 3 compiled TUs (`coffee_machine.cpp`, `app_controller.cpp`, `test_slint_gui_timer.cpp`) | 873 | 0 | **0** |

## 2. Baseline Remediation (31 Baseline Findings -> 0 Final)

Initial analysis on the first-party codebase reported **31 MISRA C++:2023 violations**. Engineering remediation resolved all 31 with zero suppressions:

1. Refactored the header-only Slint controller into `app_controller.hpp` + compiled `app_controller.cpp` inside `coffee_ui`.
2. Replaced C stdio (`<cstdio>` / `fputs`) with `std::cerr` (`MISRA C++:2023 30.0.1`).
3. Returned `DrinkCustomization` by value rather than reference to member state (`6.8.4`).
4. Wrapped `std::cerr` output inside `main()` catch blocks in nested `try { ... } catch (...) {}` handlers (`18.3.1`).
5. Fixed remaining implicit narrowing conversions, qualifier consistency, and bracing diagnostics.
6. Rebuilt and verified CTest **2/2 PASS** on both Windows and WSL2 after remediation (Parasoft runs static/flow analysis only; functional tests are verified separately by CTest).

## 3. Explicit Scope Boundaries & Exclusions

- **First-party C++20 only:** Zero violations applies strictly to first-party C++20 sources under `slint-coffee/src/` and `tests/`. It is **not** whole-product MISRA conformance (the upstream Rust Slint runtime and `.slint`/SVG assets are outside MISRA C++:2023).
- **Generated Slint C++ files excluded:** Auto-generated `app_window.h` and `slint_generated_app_window_1.cpp` are excluded from the first-party zero-violation claim. An unfiltered Windows baseline run recorded 5,170 violations inside generated Slint code (hitting Parasoft's 1,000-per-rule cap on 3 rules) and 0 violations in first-party files.
- **Header-reporting boundary (Windows Pro vs WSL2 Standard):** Windows Pro (`.vcxproj`) itemizes first-party `.hpp` headers explicitly in `report.xml` (`+190 / +159 / +190` lines vs WSL2). WSL2 Standard (`-input <bdf>`) lists only compiled `.cpp` translation units in `report.xml`, both with default settings and when explicit `cpptest.scope.adjuster.cu.enabled=true` + `add.header=true` settings are passed; standalone `.hpp` itemization is therefore evidenced by Windows Pro `report.xml`.
