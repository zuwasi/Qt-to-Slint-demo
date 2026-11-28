# Paired Benchmarks & Multi-Target Verification Summary

All comparative metrics below are **strictly same-OS paired interleaved measurements** (Trials 2 to 6 warm medians after Trial 1 uncontrolled cache). Windows and WSL2 are never compared against each other, and QEMU `aarch64` is strictly emulation portability with zero comparative performance claims.

## 1. Host-Native Windows x64 (`N = 5` Warm Interleaved Pairs)

- **Environment:** Host-native Windows 11 x64 (150% DPI display).
- **Compiler & renderer delta:** Qt 6.10.3 uses MinGW GCC 13.1.0 (Qt Quick RHI/D3D11); Slint v1.19.1 uses MSVC 19.51 + `rustc 1.97.1` (FemtoVG OpenGL default).
- **Measurement scope:** Atomic PID-bound `NtQuerySystemInformation(SystemProcessInformation)` counters (`PrivateBytes`, `WorkingSet`, `WorkingSetPrivate`; query duration 20.95 to 32.95 ms), independently cross-checked within 0.21 to 0.22% under live PID collision. Excludes GPU VRAM, D3D/OpenGL driver allocations, and Windows DWM compositor memory. `first_rendered_frame_ms` measures calibrated Home frame readiness via `PrintWindow(PW_RENDERFULLCONTENT)` (25 ms polling cadence; not compositor presentation timestamp). Negative missed-click control verified fail-fast exit `1`.

| Metric (Windows x64 Native) | Qt 6.10.3 T1 | Slint 1.19.1 T1 | Qt 6.10.3 Warm Median [min, max] | Slint 1.19.1 Warm Median [min, max] | Warm Comparison |
| --- | ---: | ---: | ---: | ---: | --- |
| Deployed directory | 81.31 MiB (152 files) | 21.62 MiB (5 files) | 85,255,596 bytes | **22,669,200 bytes** | Slint **3.76x smaller**, **30.4x fewer files** |
| `first_visible_window_ms` | 974.48 | 287.34 | 1,015.12 [847.83, 1,091.01] | **365.18** [319.85, 394.76] | Slint **2.78x faster** |
| `first_rendered_frame_ms` | 1,164.02 | 359.06 | 1,216.80 [1,022.91, 1,298.11] | **440.83** [433.55, 508.03] | Slint **2.76x faster** |
| `idle_PrivateBytes_MiB` | 116.930 | 63.410 | 117.004 [116.355, 117.789] | **63.465** [63.094, 63.766] | Slint **45.8% lower** |
| `idle_WorkingSet_MiB` | 186.195 | 99.035 | 185.684 [183.965, 186.781] | **98.934** [98.754, 99.223] | Slint **46.7% lower** |
| `idle_WorkingSetPrivate_MiB` | 81.613 | 34.199 | 81.676 [81.062, 82.508] | **34.121** [33.934, 34.387] | Slint **58.2% lower** |
| `brew_PrivateBytes_MiB` | 217.355 | 143.137 | 209.227 [207.133, 217.945] | **144.723** [143.125, 146.789] | Slint **30.8% lower** |
| `brew_WorkingSet_MiB` | 287.711 | 156.344 | 279.000 [277.039, 286.250] | **156.395** [156.254, 156.895] | Slint **43.9% lower** |
| `brew_WorkingSetPrivate_MiB` | 181.344 | 89.293 | 172.930 [170.938, 181.395] | **89.359** [89.227, 89.844] | Slint **48.3% lower** |

## 2. WSL2 Ubuntu 24.04 + WSLg Virtualized Linux (`N = 5` Warm Interleaved Pairs)

- **Environment:** Virtualized WSL2 Ubuntu 24.04 + WSLg X11/XWayland (never bare-metal Linux).
- **Backend & renderer:** Qt 6.10.3 uses `QT_QPA_PLATFORM=xcb` (Qt Quick OpenGL/Mesa); Slint v1.19.1 uses `SLINT_BACKEND=winit-x11` (FemtoVG OpenGL fallback).
- **Measurement scope:** `/proc/<pid>/status` (`VmRSS`, `RssAnon`, `RssFile`; read duration 0.182 to 0.356 ms), excluding WSLg Weston compositor, XWayland, and host GPU driver allocations. `first_visible_window_ms` requires both `xdotool --onlyvisible` and `xwininfo` `Map State: IsViewable` (validated via unmapped-window self-test). Negative missed-click control verified fail-fast exit `1`.

| Metric (WSL2/WSLg Virtualized Linux) | Qt 6.10.3 T1 | Slint 1.19.1 T1 | Qt 6.10.3 Warm Median [min, max] | Slint 1.19.1 Warm Median [min, max] | Warm Comparison |
| --- | ---: | ---: | ---: | ---: | --- |
| `first_visible_window_ms` (`IsViewable`) | 365.36 | 157.58 | **165.94** [154.99, 179.92] | 178.09 [121.02, 185.95] | Comparable (Qt 12 ms lower median) |
| `first_rendered_frame_ms` | 512.35 | 217.71 | 332.85 [296.57, 349.53] | **270.20** [181.47, 283.07] | Slint **18.8% faster** |
| `idle_VmRSS_MiB` | 169.395 | 136.059 | 169.770 [169.609, 170.477] | **136.113** [135.887, 136.570] | Slint **19.8% lower** |
| `idle_RssAnon_MiB` | 62.332 | 50.812 | 62.332 [61.984, 62.664] | **50.812** [50.625, 51.000] | Slint **18.5% lower** |
| `idle_RssFile_MiB` | 106.125 | 84.496 | 106.500 [106.500, 106.688] | **84.633** [84.324, 84.965] | Slint **20.5% lower** |
| `brew_VmRSS_MiB` | 191.520 | 145.434 | 193.441 [191.977, 193.973] | **145.340** [144.730, 145.488] | Slint **24.9% lower** |
| `brew_RssAnon_MiB` | 83.520 | 60.000 | 84.504 [83.227, 84.812] | **59.812** [59.250, 60.188] | Slint **29.2% lower** |
| `brew_RssFile_MiB` | 107.062 | 84.684 | 107.812 [107.812, 108.188] | **84.633** [84.324, 84.965] | Slint **21.5% lower** |

## 3. QEMU `aarch64` Emulated Linux (Portability Proof Only)

- **Guest:** `qemu-system-aarch64` (`cortex-a53` TCG), Debian 12 Bookworm, `Linux 6.1`, `virtio-gpu-pci 1024x768`, `SLINT_BACKEND=linuxkms-software`.
- **Verified workflow:** Native guest `test_coffee_machine` PASS + full 9-stage interactive GUI walkthrough (Home, Drink Selection, Light/Dark theme switch, Settings slider edit, Insert Cup, Brewing Progress, Ready, auto-return to Home, Selection confirming Cappuccino decremented to 3 left).
- **Informational memory observation (not a benchmark):** `VmRSS` 15.58 MiB (`15,956 kB`, `RssAnon 1,516 kB`) on Home launch; 17.74 MiB (`18,164 kB`, `RssAnon 3,724 kB`) after a full brew cycle.
- **Disclosed minimal-guest limitation:** Minimal Debian 12 nocloud omits `/usr/share/libinput` device quirks and logs occasional TCG debounce warnings (`-25 ms` to `-65 ms`); production embedded Linux images should ship `/usr/share/libinput`.
