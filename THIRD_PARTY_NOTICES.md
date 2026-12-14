# Third-Party Notices

This project is an independent, clean-room Android compatibility runtime for **Divinity: Original Sin 2 — Definitive Edition**. It contains **zero** copyrighted game code, shaders, or assets; players must supply their own legally purchased PC installation (`DefEd/`).

## Open-Source Dependencies

- **Cranelift (`cranelift-codegen`, `cranelift-frontend`)** — Apache-2.0 WITH LLVM-exception
  - Used for clean-room on-device x86-64 -> ARM64/x86-64 JIT compilation (`jit/`).
- **iced-x86** — MIT
  - Fast x86-64 instruction decoder (`jit/`).
- **DXVK Native (1.9.2b)** — zlib License
  - Direct3D 11 / DXGI over Vulkan translation (`gfx/dxvk/`).
- **SDL3 (3.2.12)** — zlib License
  - Android Activity, NativeWindow lifecycle, input, gamepad, and audio host (`third_party/SDL3-3.2.12`).
- **libadrenotools** — BSD-2-Clause
  - Optional dynamic Vulkan driver loader for on-demand Qualcomm Turnip & user-supplied drivers (`third_party/libadrenotools`).
- **stb** — MIT / Public Domain
  - Single-header utilities (`third_party/stb`).
- **On-Demand `Droid-Deck/Drivers` (`DD-Turnip-Emu`, optional user download)**
  - Not bundled in this repository or APK. Downloaded on demand by the user in the launcher from `https://github.com/Droid-Deck/Drivers` with SHA-256 verification into app storage (`files/drivers/`), preserving its upstream `NOTICE` and `LICENSES/`.

## Trademarks
Divinity: Original Sin 2 and Larian Studios are trademarks of Larian Studios. This project is not affiliated with or endorsed by Larian Studios.
