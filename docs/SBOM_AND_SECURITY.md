# SBOMator, Provenance & Claude Mythos Security Summary

**Claim hygiene:** This project is **not** claimed to be "CVE-free" or "zero-vulnerability". First-party C++20/Slint/SVG sources have 0 confirmed code vulnerabilities and 0 secrets, while upstream Rust and OS shared-library advisories are triaged transparently below.

## 1. SBOMator v1.4.14 & Native-Host Companion Provenance

- **SBOMator v1.4.14 on upstream Slint `Cargo.toml` + `Cargo.lock`:** Recognized all **978 / 978** workspace Cargo components, **0 secrets** (Gitleaks), **0 HalluSquat suspicious crates**, **11 OSV advisories**, and **11 CycloneDX VEX statements**. Disclosed scanner limits: workspace-wide lockfile scope, manifest-only hashes, 618 unresolved license strings in SBOMator output, and SBOMator's CMake/PE scans failed to enumerate Cargo crates or PE-only binaries (documented transparently rather than hidden).
- **Native-host 5-context package-level Cargo candidate provenance (`cargo tree --locked`):** Executed Windows contexts on Windows and all 3 Linux contexts natively on WSL2 Linux:
  - `windows_x64_runtime`: 246 runtime / 41 proc-macro / 17 build-script = **304**
  - `wsl2_linux_x64_runtime`: 331 runtime / 49 proc-macro / 20 build-script = **400**
  - `arm64_linuxkms_runtime`: 227 runtime / 38 proc-macro / 15 build-script = **280**
  - `build_tool_slint_compiler_windows`: 206 / 37 / 5 = **248**
  - `build_tool_slint_compiler_linux`: 199 / 35 / 6 = **240**
  - **Union:** **458 unique package candidates** (0 missing `Cargo.lock` archive checksums). These are Cargo package-level dependency candidates, not linker-map symbol proofs.
- **Delivered runtime closures:** Windows x64 (5 files, 21.62 MiB / 22.67 MB, 0 Qt DLLs), WSL2 Ubuntu 24.04 (13/13 host system libs resolved via live `ldd`/`dpkg-query`, 0 Qt libs), and QEMU Debian 12 `aarch64` (29 files, 21/21 Debian `arm64` `.so`s + `fonts-dejavu-core 2.37-6` resolved with disk SHA-256 verification).

## 2. Security Assessment Findings

| ID | Severity | CWE | Status | Summary |
| --- | --- | --- | --- | --- |
| **F-01** | **High** | CWE-426, CWE-427, CWE-377 | **Fixed** | Pre-fix ARM64 cross-compiled bundle (`v3`) embedded `/tmp/build-arm64/_deps/slint-build` in `DT_RUNPATH` and `/tmp/fc-cache` in `fonts.conf`. Remediated in `v4` with `DT_RUNPATH=$ORIGIN/lib`, Full RELRO, `BIND_NOW`, PIE, `-fstack-protector-strong`, `-D_FORTIFY_SOURCE=2`, and root-only `/var/cache/slint-coffee/fontconfig` (`0700`). Verified by ELF audit, full unfiltered `LD_DEBUG=libs` capture, 4/4 independent fail-fast predicate negative controls (all exit `1`), and positive 9-stage QEMU walkthrough (exit `0`). |
| **F-02** | **Medium** | CWE-250 | **Accepted POC design** | Minimal Debian 12 nocloud QEMU guest disables `libseat` and runs LinuxKMS as `root` with `Ctrl+Alt+Backspace` exit. Production embedded Linux deployments must enable `SLINT_FEATURE_BACKEND_LINUXKMS_LIBSEAT=ON` with `seatd`/`logind` and an unprivileged kiosk UID. |
| **F-03** | **Low** | CWE-345, CWE-200 | **TODO (Production)** | Local Windows POC binaries are unsigned (no Authenticode cert configured), omit MSVC `/guard:cf`, and `slint_cpp.dll` retains build-host Rust paths. Add Authenticode signing, `/guard:cf`, `/Qspectre`, and `--remap-path-prefix` in release CI. |
| **F-04** | **Low** | CWE-1104, CWE-829 | **TODO (Production)** | Upstream Slint CMake fetches `corrosion` by mutable tag `v0.6.1`; bundled Debian 12 ARM64 OS libraries carry 34 retained `under_investigation` OSV entries; `url@2.5.8` carries unreachable `RUSTSEC-2026-0592`. Production embedded builds should target Debian 13 Trixie / Yocto LTS and track upstream Slint updates. |
| **F-05** | **Info** | CWE-190, CWE-416, CWE-798 | **Mitigated** | First-party C++20 memory/integer/FFI/WeakHandle/SVG/secret hypotheses reviewed via manual audit, Parasoft MISRA C++:2023 (0 violations), CTest 2/2 PASS, Gitleaks 0 secrets, and Trivy v2 (`--scanners vuln,secret`, 978 Cargo packages, 0 vulnerabilities, 0 secrets; misconfiguration scanner omitted and marked non-coverage). |

## 3. CVE & Advisory VEX Summary

| Cohort | Count | VEX Status | Notes |
| --- | ---: | --- | --- |
| Cargo OSV: `RUSTSEC-2026-0592` (`url@2.5.8`) | 1 | `not_affected` (`vulnerable_code_not_in_execute_path`) | Stack overflow in `Url::origin()` on nested `blob:` URLs (fixed in `2.5.9`). Textual `rg` search over fetched Slint checkout + `webbrowser-1.2.7` found 0 `Url::origin()`/`quirks::origin()` calls (narrow textual search, not a full call-graph proof), and this offline kiosk accepts zero external URLs. |
| Cargo OSV: absent `unmaintained` notices (`bincode`, `rustybuzz`, `unsafe-libyaml`) | 3 | `not_affected` (`component_not_present`) | Absent from all 5 native-host `cargo tree --locked` candidate graphs. |
| Cargo OSV: in-graph `unmaintained` notices (`chrono`, `paste`, `pin-utils`, `ttf-parser`, `zbus_names`, `zvariant`, `zvariant_derive`) | 7 | `under_investigation` | Informational maintenance notices only (no CVE/CVSS/exploit). |
| SBOMator orphaned Local NVD `tiff@0.11.3` | 50 | `not_affected` (`component_not_present`) | Wrong-component false positives matching C `libtiff` CVEs to pure-Rust `image-tiff`; C `libtiff` is absent from all 3 OS runtime closures. |
| Grype on full upstream `slint-src` checkout | 11 unique GHSAs | `not_affected` (`component_not_present`) | Upstream tests, pnpm docs site, and GitHub Actions workflows never built or shipped. |
| ARM64 Debian 12 OSV v2: absent CLI / X11-GLX subcomponents | 7 | `not_affected` (`component_not_present`) | 3 `libpng1.6` CLI utility CVEs (`pngimage`, `pnm2png`) + 4 `mesa` X11/GLX CVEs absent from `libgbm.so.1`-only ARM64 bundle. |
| ARM64 Debian 12 OSV v2: remaining tracker entries (incl. `DEBIAN-CVE-2025-28164`) | 34 | `under_investigation` | Normalized 20/20 Debian 12 source-package query (`libdrm@2.4.114-1+b1`: 0 hits); 0 fixed-version events recorded in OSV `Debian:12` for queried versions as of 2026-11-28 (not a claim that no newer Debian repository candidate exists). |
| WSL2 host Ubuntu 24.04 OS libs (`expat`, `glibc`) | 8 | `under_investigation` | Host OS patching responsibility (not bundled by app). |
