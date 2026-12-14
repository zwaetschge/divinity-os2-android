# Divinity: Original Sin 2 — Definitive Edition für Android (`arm64-v8a`)

> **100 % Clean-Room-Kompatibilitäts-Runtime** · **Dual-Mode (Lazy JIT + Self-Build AOT)** · **Direct3D 11 -> DXVK Native (Vulkan)**

Ein unabhängiger, 100 % Clean-Room Android-Port (`arm64-v8a`) für **Divinity: Original Sin 2 — Definitive Edition** (Larian Studios, Divinity Engine 3.0, Win64 x86-64 / Direct3D 11).

**Weder dieses Repository noch die vorgefertigte Lazy-JIT-APK enthalten urheberrechtlich geschützte Spieldaten, Shader oder Assets.** Du benötigst deine eigene legal erworbene PC-Kopie (den Ordner `DefEd/` aus Steam oder GOG).

English: see [README.md](README.md).

---

## Funktionen
- **Dual-Mode-Ausführung (`arm64-v8a`, 16-KiB-Page-Alignment)**:
  - **Clean-Room Lazy-JIT-APK (Standard-GitHub-Release, ~15 MB)**: Kompiliert `EoCApp.exe` samt aller 13 Win64-Begleit-DLLs (`PhysX3_x64`, `osiris_x64`, `iggy_w64`, `bink2w64`, `SDL2`, `d3dcompiler_47` usw.) direkt auf dem Gerät über einen Clean-Room-Rust-Cranelift-ARM64-JIT (`jit/` -> `libdos2jit.a`) mit persistentem, ASLR-sicherem Disk-Cache (`user/jit_cache/`) und vollständiger Win64-C++-EH3/EH4-Unterstützung.
  - **Self-Build AOT-APK (`./build.sh --aot`)**: Kompiliert `EoCApp.exe` deiner eigenen PC-Kopie am PC in ein relokierbares ARM64-AOT-Bundle (`jit/src/bin/aot_compile.rs`) mit automatischem Lazy-JIT-Fallback.
- **Direct3D 11 -> Vulkan über DXVK Native 1.9.2b**:
  - Mobile-GPU-Optimierungen (`d3d11.floatControls = False`, `DXVK_STATE_CACHE_PATH`, Low-RAM-VRAM-Budget, `WINDOW_FORMAT_RGBA_8888`, `preTransform = IDENTITY`).
  - **On-Demand `Droid-Deck/Drivers` (`DD-Turnip-Emu`) 1-Tap-Downloader**: Kein veraltetes oder GPL-3.0-gebundeltes Turnip in `jniLibs/`. Auf Adreno 6xx/7xx/8xx (`Auto` oder `DD-Turnip`) lädt der Launcher per 1-Tap das aktuellste `DD-Turnip-Emu` inkl. SHA-256-Prüfung, oder importiert eigene Adrenotools-`.zip`/`.so`-Treiber via SAF — abgesichert durch `minApi`- & ELF-`PT_LOAD`-Prüfung sowie `.vk_boot_pending`-Crash-Guard-Fallback auf System-Vulkan. Mali / Immortalis / Xclipse nutzen im `Auto`-Modus automatisch System-Vulkan.
- **Controller- & Touch-Steuerung**:
  - Volle native Xbox-/XInput-Controller-Unterstützung (aktiviert automatisch die Controller-UI von DOS2) plus automatisch ausblendbarem Touch-Overlay, das Fingertipps für Menüs und isometrische Punkt-und-Klick-Steuerung sauber durchreicht.
- **3-Wege-Import & Spielstand-Sicherung**:
  - Importiere deinen `DefEd/`-Ordner per Android-SAF-Ordnerauswahl, ZIP/ZIP64-Datenpaket oder kopiere ihn direkt per USB/microSD nach `Android/data/ch.plum.divinityos2/files/game` (interner Speicher oder SD-Karte über `getExternalFilesDirs`).
  - **Spielstände exportieren (.zip)** und **Spielstände importieren (.zip)** via SAF mit automatischem Backup.
- **Zweisprachiger Launcher (DE / EN) & Diagnose**:
  - Folgt automatisch der Android-Systemsprache (Deutsch & Englisch).
  - **Log kopieren (100 Zeilen)** und **Log für GitHub exportieren** via SAF inklusive 6-zeiligem Diagnose-Header (Gerät, Android-SDK, Auflösung/Preset/FPS, exakter aktiver Vulkan-Treiber & Mesa-Version) und Teardown-Spam-Filter.

---

## Verifizierte Hardware-Ergebnisse
Getestet auf **AYN Odin 3** (Snapdragon 8 Elite / Adreno 830, 24 GB RAM, Android 15) mit der Clean-Room Lazy-JIT-APK `v0.1.0-lazy` in **720p / Mittel**:
- **Vulkan-Treiber**: `DD-Turnip-Emu v1.6.0` (`Mesa 27.0.0-devel git-dbfb907dbf`, Vulkan `1.4.370`) über den 1-Tap-Downloader im Launcher
- **3D-Hauptmenü & Kathedrale**: **45–52 FPS**, ca. 1,30 GB RSS
- **3D-Charaktererstellung (Der Rote Prinz)**: **48–52 FPS**, ca. 1,70 GB RSS
- **Live-3D-Gameplay (Frachtraum der Merryweather)**: **50–52 FPS**, ca. 1,95–2,00 GB RSS, Touch-Bewegung, vertonte Dialoge, Live-Autosave
- **Audio**: 48,0 kHz Stereo XAudio2 -> SDL3/AAudio, **0 Underruns**
- **Lifecycle**: Home -> Resume (Vulkan-Swapchain-Abbau & -Neuaufbau) sauber ohne Absturz oder Schwarzbild verifiziert

---

## Systemvoraussetzungen
- **Android 10+ (API 29+)**, `arm64-v8a`-Gerät mit Vulkan 1.1+
- **RAM**: mindestens 8 GB (540p / Niedrig), empfohlen 12–24 GB (720p–900p)
- **Speicherplatz**: ca. 27 GB frei für den `DefEd/`-Ordner (interner Speicher oder microSD-Karte)
- **Eigene PC-Kopie** von *Divinity: Original Sin 2 — Definitive Edition* (nur der Ordner `DefEd/` mit `bin/EoCApp.exe` und `Data/*.pak` wird benötigt; der 32 GB große Classic-`Data/`-Ordner wird nicht gebraucht)

---

## Schnellstart (Vorgefertigte Clean-Room Lazy-JIT-APK)
1. Lade `DivinityOS2-Android-Lazy-0.1.0-lazy.apk` aus den [GitHub Releases](https://github.com/zwaetschge/divinity-os2-android/releases) herunter und installiere sie.
2. Öffne den Launcher:
   - *(Adreno 6xx/7xx/8xx)* Tippe auf **DD-Turnip laden**, um den aktuellsten geprüften `DD-Turnip-Emu`-Treiber herunterzuladen (optional; System-Vulkan funktioniert ebenfalls).
   - Tippe auf **Ordner wählen** (oder **Datenpaket wählen (ZIP)**) und wähle deinen `Divinity Original Sin 2`- bzw. `DefEd`-Ordner — oder kopiere `DefEd/` per USB/microSD direkt nach `Android/data/ch.plum.divinityos2/files/game/`.
3. Tippe auf **Spielen**! Beim ersten Start werden heiße Win64-Funktionen in `user/jit_cache/` und DXVK-Shader in `user/` gecacht; weitere Starts nutzen den Disk-Cache und starten deutlich schneller.

---

## Selbst kompilieren (Docker)

### Clean-Room Lazy-JIT-APK (ohne PC-Spieldaten)
```bash
./build.sh --lazy
```
Erzeugt `out/DivinityOS2-Android-Lazy-0.1.0-lazy.apk` + `out/SHA256SUMS.txt` (16-KiB-aligned, v2+v3-signiert, 0 geliftete Symbole per `llvm-nm` geprüft).

### Self-Build ARM64 AOT-APK (mit Lazy-JIT-Fallback)
Kompiliert `EoCApp.exe` aus deiner eigenen PC-Kopie in ein relokierbares ARM64-AOT-Bundle innerhalb der APK:
```bash
./build.sh --aot "/pfad/zu/Divinity Original Sin 2/DefEd"
```
Optionale Flags: `--caps 7` (LSE/FP16/DotProd auf modernen Snapdragons), `--caps 0` (portables ARMv8.0-A-Baseline), `--tso 3` (Smart TSO).

### Pre-Release Clean-Tree-Audit
```bash
python3 scripts/audit-clean-tree.py
```

---

## Lizenz & Rechtliches
Der Quellcode in diesem Repository steht unter der [MIT-Lizenz](LICENSE). Open-Source-Hinweise zu Drittbibliotheken finden sich in [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).

*Divinity: Original Sin 2* ist ein Warenzeichen von Larian Studios. Dieses Projekt ist eine unabhängige Fan-Kompatibilitäts-Runtime und enthält keine urheberrechtlich geschützten Spieldateien.
