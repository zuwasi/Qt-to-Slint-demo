# Third-Party Notices & Redistribution Disclosures

This repository (`Qt-to-Slint-demo`) is licensed under **`GPL-3.0-only`** (see [`LICENSE`](LICENSE)).

No Qt libraries are linked and no Qt source code, QML files, or Qt graphic assets are included in this repository. All eight SVG graphics in `slint-coffee/assets/` are original clean-room assets authored for this project under `GPL-3.0-only`.

## 1. Upstream Slint Framework

- **Project:** Slint (`https://github.com/slint-ui/slint`)
- **Pinned Version:** `v1.19.1` (Git commit `5d235f5fbf237c74d18c1c6af4dd1821fe46acd0`)
- **License Selected for This Repository:** `GPL-3.0-only` (Slint is tri-licensed under `GPL-3.0-only OR LicenseRef-Slint-Royalty-free-2.0 OR LicenseRef-Slint-Software-3.0`).
- **Workspace Cargo Dependency Summary (Native-Host Package Candidates):**
  - Upstream Slint's `Cargo.lock` contains 978 workspace packages (Windows CRLF checkout: 265,775 bytes, SHA-256 `FAFBB45CFACC8BE07E88D45E93D0BD3DC371BD8C6F5EFE846E7F6ED09E8CFB34`; Linux LF checkout: 255,126 bytes, SHA-256 `356A8C056142F927837A4D6CED1F9CA7D695E7358D85C39A7D9CDAD457335A56`).
  - Native-host feature-selected `cargo tree --locked` across our 5 build contexts (Windows runtime: 304, WSL2 runtime: 400, ARM64 LinuxKMS runtime: 280, host `slint-compiler` Windows: 248, host `slint-compiler` Linux: 240) yields **458 unique package-level dependency candidates**.
  - Normalized SPDX license distribution across those 458 package candidates consists primarily of permissive licenses (`MIT OR Apache-2.0`, `MIT`, `Apache-2.0`, `BSD-2-Clause`, `BSD-3-Clause`, `Unicode-3.0`, `Zlib`, `ISC`, `BSL-1.0`, `0BSD`, `CC0-1.0`, `Unlicense`), `MPL-2.0` (1 crate), and `GPL-3.0-only` for the 13 Slint workspace crates. All permissive licenses and `MPL-2.0` are compatible with `GPL-3.0-only` distribution when corresponding source and notices are preserved.
  - Upstream Slint's CMake build fetches `corrosion` (`v0.6.1`, MIT license) at configure time.

## 2. Binary Bundle Redistribution Notes (Not Committed to This Source Repository)

This Git repository contains source code and clean-room SVG assets only (no prebuilt binaries are committed). When distributing standalone binary bundles built from this repository, observe the following platform-specific obligations:

### Windows x64 Standalone Bundle
- **Microsoft Visual C++ Redistributable DLLs** (`msvcp140.dll`, `vcruntime140.dll`, `vcruntime140_1.dll`): Subject to the Microsoft Visual Studio License Terms for Redistributable Code. Production installers should ship Microsoft's official `vc_redist.x64.exe` (or app-local redistributable files strictly in accordance with the Visual Studio license terms) and sign all first-party PEs with an organization Authenticode certificate.
- **Clean-environment disclosure:** The POC Windows bundle closure was tested on a Windows 11 development host under stripped `PATH=C:\Windows\System32;C:\Windows`, not on an SDK-free clean Windows VM.

### WSL2 / Linux x86_64 Build
- Dynamically links against host Ubuntu 24.04 LTS system libraries (`libc6`, `libgcc-s1`, `libstdc++6`, `libgl1`, `libx11-6`, `libxkbcommon0`, `libfontconfig1`, `libfreetype6`, `libexpat1`, etc.) provided by the host OS rather than redistributed by this project.

### QEMU `aarch64` Debian 12 Emulation Bundle
- The local QEMU emulation test bundle packages 21 Debian 12 Bookworm `arm64` shared libraries (including `libdrm2`, `libgbm1`, `libinput10`, `libudev1`, `libxkbcommon0`, `libfontconfig1`, `libfreetype6`, `libpng16-16`, `libexpat1`, `zlib1g`, `libbrotli1`, `libmtdev1`, `libevdev2`, `libwacom9`, `libgudev-1.0-0`, `libglib2.0-0`, `libpcre2-8-0`, `libffi8`, `libwayland-server0`, `libwayland-client0`, `libuuid1`) plus 4 font files from Debian package `fonts-dejavu-core` (`2.37-6`, Bitstream Vera / Arev / Public Domain font license).
- Any public binary redistribution containing Debian packages must accompany those binaries with the corresponding Debian copyright files (`/usr/share/doc/<pkg>/copyright`), GPL/LGPL corresponding source offers where applicable (e.g., LGPLv2.1 libraries such as `libglib2.0-0`, `libudev1`, `libgudev-1.0-0`, `libwayland-*`), and the DejaVu Fonts license notice.
- Production embedded Linux devices should build from a maintained Debian 13 Trixie or Yocto LTS BSP with `SLINT_FEATURE_BACKEND_LINUXKMS_LIBSEAT=ON`, an unprivileged kiosk user, and `/usr/share/libinput` quirks installed.

## 3. Showcase Presentation & Media Assets

- The public source repository (`Qt-to-Slint-demo`) contains source code, clean-room GPLv3 SVGs, and sanitized documentation/data only (zero compiled binaries, zero Microsoft redistributable DLLs, zero Debian shared libraries, and zero DejaVu font binaries are committed to Git).
- The accompanying ESL HTML deck and narrated video reuse Engineering Software Lab's own published house logo (`esl-logo.png`), CTO portrait (`daniel-liezrowice.jpg`, Daniel Liezrowice, repository owner), and Parasoft partner logo (`parasoft-logo.png`) already published in `zuwasi/Public-html-pages`. Voice narration uses Microsoft Edge neural TTS (`en-GB-RyanNeural`).
