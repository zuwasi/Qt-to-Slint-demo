# Qt-to-Slint Coffee Machine Migration Showcase

An end-to-end engineering proof of concept by **Engineering Software Lab (ESL)** migrating the upstream Qt Quick Coffee Machine demo into a **Qt-free C++20 + Slint v1.19.1** application, verified across **three OS/architecture targets**, **Parasoft C/C++test 2026.1.3 MISRA C++:2023**, **SBOMator v1.4.14**, and **Claude Mythos CVE/security workflows**.

- **License:** `GPL-3.0-only` (see [`LICENSE`](LICENSE) and [`THIRD_PARTY_NOTICES.md`](THIRD_PARTY_NOTICES.md))
- **Narrated Demo Video (YouTube, 4m 38s):** [Qt 6.10.3 to Slint 1.19.1 C++20 Migration: 3.76x Smaller, 0 MISRA C++:2023, SBOM & VEX](https://www.youtube.com/watch?v=aYaFVF-IWnw)
- **Interactive Technical Deck (12 slides):** https://zuwasi.github.io/Public-html-pages/qt-to-slint-demo/technical/
- **Upstream Qt reference (linked by URL only; 0 Qt libraries linked, 0 Qt source files or artwork copied):** [Qt 6.10.3 Coffee Machine Example (`qt/qtdoc` tag `v6.10.3`)](https://github.com/qt/qtdoc/tree/v6.10.3/examples/demos/coffee)
- **Pinned Slint framework:** `slint-ui/slint` `v1.19.1` (commit `5d235f5fbf237c74d18c1c6af4dd1821fe46acd0`)

## Architecture

The project separates deterministic domain logic from UI bindings so the core C++20 state machine can be unit-tested headlessly and checked under MISRA C++:2023 independently of UI code generation:

- `slint-coffee/src/coffee_machine.hpp` & `.cpp` (`coffee_core`): Pure C++20 state machine (recipes, stock depletion, slider bounds, light/dark theme state, and `MonotonicTimerBridge` using `std::chrono::steady_clock` for event-loop stall catch-up).
- `slint-coffee/src/app_controller.hpp` & `.cpp` (`coffee_ui`): Bridges `coffee_core` to the compiled Slint window via `slint::ComponentWeakHandle<AppWindow>` and `slint::Timer`.
- `slint-coffee/ui/app_window.slint`: Declarative Slint UI (Home, Drink Selection, Settings, Insert Cup, Brewing Progress, Ready; landscape and narrow portrait responsive layouts; light and dark themes).
- `slint-coffee/assets/*.svg`: Eight original clean-room GPLv3 SVG assets embedded directly into compiled binaries via `SLINT_EMBED_RESOURCES embed-files`.
- `tests/`: Automated headless core tests (`test_coffee_machine`) and live GUI timer regression tests (`test_slint_gui_timer`).
- `docs/`: Sanitized benchmark, Parasoft MISRA C++:2023, and SBOM/security summaries (`docs/BENCHMARKS.md`, `docs/PARASOFT_MISRA_CPP2023.md`, `docs/SBOM_AND_SECURITY.md`).
- `benchmarks/`: Raw per-trial paired CSV datasets (`benchmarks/windows_paired_trials_v4.csv`, `benchmarks/wsl_paired_trials_v4.csv`).
- `analysis/`: Sanitized machine-readable CVE VEX, security findings, and scanner coverage ledgers (`analysis/vex-triage.json`, `analysis/findings.json`, `analysis/coverage-ledger.json`).

## Multi-Target Verification Summary

| Target | Build & Test Status | Scope Label |
| --- | --- | --- |
| **Host-native Windows x64** (MSVC 19.51 + Rust 1.97.1, FemtoVG default) | Release build + CTest **2/2 PASS**; full interactive workflow (landscape, portrait, light/dark, Back retention, Cancel, 4-brew stock depletion) | Host-native desktop benchmark & functional parity |
| **WSL2 Ubuntu 24.04 + WSLg** (`x86_64`, GCC 13.3 + Rust 1.97.1, `winit-x11` FemtoVG OpenGL) | Release build + CTest **2/2 PASS**; full 12-screen workflow; 0 Qt libraries in `ldd` | Virtualized Linux desktop (WSL2/WSLg; never bare-metal Linux) |
| **QEMU `aarch64` Emulated Linux** (Debian 12 Bookworm, `Linux 6.1`, `virtio-gpu-pci 1024x768`, `SLINT_BACKEND=linuxkms-software`) | Cross-built shared `libslint_cpp.so` + hardened ELF bundle (`v4`); native guest `test_coffee_machine` PASS + 9-stage interactive walkthrough PASS | **Emulation portability only** (no physical-board or hardware-performance claims) |

## Key Measured Results (Same-OS Paired Benchmarks Only)

Full methodology, disclosures, and per-trial metrics are documented in [`docs/BENCHMARKS.md`](docs/BENCHMARKS.md).

### Host-Native Windows x64 (`N = 5` Warm Interleaved Pairs, Qt 6.10.3 MinGW vs Slint 1.19.1 MSVC)

| Metric | Qt 6.10.3 Warm Median | Slint 1.19.1 Warm Median | Comparison |
| --- | ---: | ---: | --- |
| Deployed directory size | 81.31 MiB (152 files) | **21.62 MiB (5 files)** | Slint **3.76x smaller**, **30.4x fewer files** |
| First visible window | 1,015.12 ms | **365.18 ms** | Slint **2.78x faster** |
| First rendered Home frame | 1,216.80 ms | **440.83 ms** | Slint **2.76x faster** |
| Idle PrivateBytes / WorkingSetPrivate | 117.00 / 81.68 MiB | **63.47 / 34.12 MiB** | Slint **45.8% / 58.2% lower** |
| Active Brewing PrivateBytes / WorkingSetPrivate | 209.23 / 172.93 MiB | **144.72 / 89.36 MiB** | Slint **30.8% / 48.3% lower** |

### WSL2 Ubuntu 24.04 + WSLg Virtualized Linux (`N = 5` Warm Interleaved Pairs)

| Metric | Qt 6.10.3 Warm Median | Slint 1.19.1 Warm Median | Comparison |
| --- | ---: | ---: | --- |
| First visible window (`IsViewable`) | **165.94 ms** | 178.09 ms | Comparable (Qt 12 ms lower median) |
| First rendered Home frame | 332.85 ms | **270.20 ms** | Slint **18.8% faster** |
| Idle `VmRSS` / `RssAnon` | 169.77 / 62.33 MiB | **136.11 / 50.81 MiB** | Slint **19.8% / 18.5% lower** |
| Active Brewing `VmRSS` / `RssAnon` | 193.44 / 84.50 MiB | **145.34 / 59.81 MiB** | Slint **24.9% / 29.2% lower** |

QEMU `aarch64` informational memory observation (not a comparative benchmark): `15.58 MiB` `VmRSS` on Home launch and `17.74 MiB` after a full brew cycle.

## Static Analysis, SBOM & Security Verification

- **Parasoft C/C++test 2026.1.3 (`builtin://MISRA C++ 2023`, 279 rules):** Remediated from **31 baseline findings** to **0 violations** across all 3 executable contexts (`slint-coffee`, `test_coffee_machine`, `test_slint_gui_timer`) on both Windows Pro (`vc_14_4-64`) and WSL2 Linux Standard (`gcc_13-64`), with **0 suppressions and 0 deviations**. Generated Slint C++ files and third-party SDK/OS headers are explicitly excluded and documented separately in [`docs/PARASOFT_MISRA_CPP2023.md`](docs/PARASOFT_MISRA_CPP2023.md).
- **SBOMator v1.4.14 + Native-Host Companion Provenance:** Recognized all 978 upstream Slint workspace `Cargo.lock` components (0 secrets, 0 HalluSquat hits, 11 OSV advisories, 11 VEX statements) and reconciled **458 unique package-level dependency candidates** across all 5 native-host `cargo tree --locked` contexts plus all 3 OS runtime inventories. Full details and honest scanner limitations appear in [`docs/SBOM_AND_SECURITY.md`](docs/SBOM_AND_SECURITY.md).
- **Claude Mythos CVE VEX & Security Assessment (never claimed "CVE-free"):**
  - Found and fixed High-severity packaging finding `F-01` (pre-fix ARM64 `/tmp` `DT_RUNPATH` and `/tmp/fc-cache`), verified with Full RELRO + `BIND_NOW` + PIE + stack protector + `$ORIGIN/lib` RPATH and a 4-negative + 1-positive fail-fast QEMU adversarial re-attack gate.
  - Reconciled all Cargo, Grype, orphaned NVD, Debian 12, and Ubuntu 24.04 advisories transparently: `RUSTSEC-2026-0592` (`url@2.5.8`) triaged `not_affected` based on textual reachability search and zero external URL input; 34 bundled Debian 12 OSV entries, 7 in-graph Rust `unmaintained` notices, and 8 WSL2 host-OS entries retained conservatively `under_investigation`.

## Build & Run From a Clean Clone

### Prerequisites

- CMake 3.24+
- C++20 compiler (MSVC 2022/2026 on Windows; GCC 13+ or Clang 17+ on Linux)
- Rust toolchain (`cargo` / `rustc` **1.95 or newer**, required by pinned Slint v1.19.1 `Cargo.toml` and `api/cpp/CMakeLists.txt`; verified in this project with `rustc 1.97.1` on Windows/WSL2/ARM64 and `rustc 1.100.1` on clean-clone WSL2 rebuild; the exact 1.95 lower bound itself was not separately tested)

### Windows (Visual Studio Generator)

```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release --parallel
ctest --test-dir build -C Release --output-on-failure
.\build\Release\slint-coffee.exe
```

(On Visual Studio 2026 Preview/18, omit `-G` or pass `-G "Visual Studio 18 2026" -A x64`.)

### Linux / WSL2

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
ctest --test-dir build --output-on-failure
./build/slint-coffee
```

## Contact

Built by **Engineering Software Lab (ESL)** (`https://www.eswlab.com`, `sales@eswlab.com`).
