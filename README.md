# Divinity: Original Sin 2 — Definitive Edition for Android (`arm64-v8a`)

> **100% Clean-Room Compatibility Runtime** · **Dual-Mode (Lazy JIT + Self-Build AOT)** · **Direct3D 11 -> DXVK Native (Vulkan)**

An independent, clean-room Android (`arm64-v8a`) compatibility port for **Divinity: Original Sin 2 — Definitive Edition** (Larian Studios, Divinity Engine 3.0, Win64 x86-64 / Direct3D 11).

**Zero copyrighted game code, shaders, or assets are included in this repository or in the prebuilt Lazy-JIT APK.** You must supply your own legally purchased PC copy (`DefEd/` folder from Steam or GOG).

Deutsch: siehe [README.de.md](README.de.md).

---

## Features
- **Dual-Mode Execution (`arm64-v8a`, 16-KiB page aligned)**:
  - **Clean-Room Lazy JIT APK (default GitHub Release, ~15 MB)**: Compiles `EoCApp.exe` and its 13 companion Win64 DLLs (`PhysX3_x64`, `osiris_x64`, `iggy_w64`, `bink2w64`, `SDL2`, `d3dcompiler_47`, etc.) on-device using a clean-room Rust Cranelift ARM64 JIT (`jit/` -> `libdos2jit.a`) with persistent ASLR-safe disk caching (`user/jit_cache/`) and full Win64 C++ EH3/EH4 support.
  - **Self-Build AOT APK (`./build.sh --aot`)**: Cross-compile `EoCApp.exe` on your PC into an ASLR-safe relocatable ARM64 AOT bundle (`jit/src/bin/aot_compile.rs`) with automatic Lazy-JIT fallback.
- **Direct3D 11 -> Vulkan via DXVK Native 1.9.2b**:
  - Mobile GPU fixes (`d3d11.floatControls = False`, `DXVK_STATE_CACHE_PATH`, low-RAM VRAM budgets, `WINDOW_FORMAT_RGBA_8888`, `preTransform = IDENTITY`).
  - **On-Demand `Droid-Deck/Drivers` (`DD-Turnip-Emu`) 1-Tap Downloader**: No stale Mesa binaries or GPL-3.0 Turnip bundled in `jniLibs/`. On Adreno 6xx/7xx/8xx (`Auto` or `DD-Turnip` mode), download the latest verified `DD-Turnip-Emu` (`.sha256` checked) directly in the launcher, or import any custom Adrenotools `.zip`/`.so` via SAF, protected by `minApi` + ELF `PT_LOAD` page-size checks and a `.vk_boot_pending` crash-guard fallback to System Vulkan. Mali / Immortalis / Xclipse default cleanly to System Vulkan.
- **Full Native Controller & Touch Support**:
  - Native Xbox/XInput gamepad support (triggers DOS2's full controller UI automatically) plus an auto-hiding touch overlay that passes taps through for isometric point-and-click menus and movement.
- **3-Way Game Import & Save Management**:
  - Import your `DefEd/` PC folder via Android SAF folder picker, ZIP/ZIP64 data pack, or copy directly via USB/microSD to `Android/data/ch.plum.divinityos2/files/game` (internal or external SD card via `getExternalFilesDirs`).
  - 1-Tap **Export Saves (.zip)** and **Import Saves (.zip)** via SAF for Larian player profiles & save games.
- **Bilingual Launcher (EN / DE) & Diagnostics**:
  - Automatically follows the Android system language (English & German).
  - **1-Tap Copy Log (100 Lines)** and **Export Log (GitHub)** via SAF with a diagnostic header (device, Android SDK, resolution/preset/FPS, exact active Vulkan driver & Mesa version) and teardown-spam filtering.

---

## Verified Hardware Results
Tested on **AYN Odin 3** (Snapdragon 8 Elite / Adreno 830, 24 GB RAM, Android 15) with Clean-Room Lazy-JIT APK `v0.1.0-lazy` at **720p / Medium**:
- **Vulkan Driver**: `DD-Turnip-Emu v1.6.0` (`Mesa 27.0.0-devel git-dbfb907dbf`, Vulkan `1.4.370`) via 1-tap launcher downloader
- **3D Main Menu & Cathedral**: **45–52 FPS**, ~1.30 GB RSS
- **3D Character Creation (The Red Prince)**: **48–52 FPS**, ~1.70 GB RSS
- **Live 3D In-Game Gameplay (Hold of the Merryweather)**: **50–52 FPS**, ~1.95–2.00 GB RSS, touch point-and-click walking, voiced dialogue, live autosave
- **Audio**: 48.0 kHz stereo XAudio2 -> SDL3/AAudio, **0 underruns**
- **Lifecycle**: Home -> Resume swapchain teardown/recreation verified clean without crash or black screen

---

## Requirements
- **Android 10+ (API 29+)**, `arm64-v8a` device with Vulkan 1.1+
- **RAM**: 8 GB minimum (540p / Low), 12–24 GB recommended (720p–900p)
- **Storage**: ~27 GB free for the `DefEd/` folder (internal storage or microSD card)
- **Your own PC copy** of *Divinity: Original Sin 2 — Definitive Edition* (only the `DefEd/` folder containing `bin/EoCApp.exe` and `Data/*.pak` is needed; the 32 GB Classic `Data/` folder is not required)

---

## Quick Start (Prebuilt Clean-Room Lazy-JIT APK)
1. Download `DivinityOS2-Android-Lazy-0.1.0-lazy.apk` from [GitHub Releases](https://github.com/zwaetschge/divinity-os2-android/releases) and install it.
2. Open the launcher:
   - *(Adreno 6xx/7xx/8xx)* Tap **Download DD-Turnip** to fetch the latest verified `DD-Turnip-Emu` driver (optional; System Vulkan also works).
   - Tap **Choose Folder** (or **Choose Data Pack (ZIP)**) and select your `Divinity Original Sin 2` or `DefEd` folder — or copy `DefEd/` via USB/SD card directly into `Android/data/ch.plum.divinityos2/files/game/`.
3. Tap **Play**! The first boot compiles hot Win64 functions into `user/jit_cache/` and DXVK shaders into `user/`; subsequent launches reuse the disk caches and start much faster.

---

## Building From Source (Docker)

### Clean-Room Lazy-JIT APK (zero PC game files required)
```bash
./build.sh --lazy
```
Outputs `out/DivinityOS2-Android-Lazy-0.1.0-lazy.apk` + `out/SHA256SUMS.txt` (16-KiB aligned, v2+v3 signed, 0 lifted symbols verified via `llvm-nm`).

### Self-Build ARM64 AOT APK (with Lazy-JIT fallback)
Pre-compiles `EoCApp.exe` from your own PC copy into a relocatable ARM64 AOT bundle inside the APK:
```bash
./build.sh --aot "/path/to/Divinity Original Sin 2/DefEd"
```
Optional tuning flags: `--caps 7` (LSE/FP16/DotProd on modern Snapdragon), `--caps 0` (portable ARMv8.0-A baseline), `--tso 3` (smart TSO).

### Pre-Release Clean-Tree Audit
```bash
python3 scripts/audit-clean-tree.py
```

---

## License & Legal
Source code in this repository is licensed under the [MIT License](LICENSE). Third-party open-source attributions are listed in [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).

*Divinity: Original Sin 2* is a trademark of Larian Studios. This project is an independent fan compatibility runtime and contains no copyrighted game files.
