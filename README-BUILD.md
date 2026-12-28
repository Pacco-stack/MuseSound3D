## 0. Nota — build no GitHub Actions (2026-12-27)

Este repositório também compila sozinho no GitHub Actions — ver
`.github/workflows/build-windows.yml` e `GITHUB-SETUP.md`. Duas
correções em relação ao `README-BUILD.md` original:

- O asset do SDK nas releases novas se chama
  `VISE-Developer-SDK-<versão>-windows-x64.zip` (a pasta dentro do zip
  continua `VISE-Offline-Luau-0.1.0-windows-x64`). Detalhes em
  `VISE-SDK.md`. O workflow usa a **v1.1.0 fixada, com SHA-256 conferido**.
- O `CMakeLists.txt` deste repo adiciona a lib **`mmdevapi`**
  (`ActivateAudioInterfaceAsync`, em `capture.cpp`) — o CMakeLists
  original não tinha essa lib e o link provavelmente falharia com
  "unresolved external symbol __imp_ActivateAudioInterfaceAsync".

# MuseSound3DBox — README-BUILD.md

Build the v0.1 plugin on **Windows x64** and test it offline before it ever
goes near the game. Nothing in this folder was built or run on the Linux
research VM (no MSVC / Windows SDK there) — see BUILD-STATUS.md.

## 1. Prerequisites (Windows 10/11 x64)

- Visual Studio 2022 — *Desktop development with C++* (MSVC C++20).
- Windows SDK (comes with the VS workload above; WASAPI + WinMM).
- CMake ≥ 3.24 (`cmake --version`).
- Git.
- VISE SDK: download `VISE-Offline-Luau-*-windows-x64.zip` and extract it,
  e.g. to `C:\SDK\VISE-Offline-Luau-0.1.0-windows-x64`. It ships
  `include/vise.h`, `vise.hpp`, `lib/cmake/VISE/` (targets `vise::sdk` /
  `vise::sdk_cpp`) and `bin/vise-sdk-host.exe` for the offline test.
  (Source checkout of the VISE repo also works: point `CMAKE_PREFIX_PATH`
  at the folder containing its `lib/cmake/VISE/`.)

## 2. Build

In **x64 Native Tools Command Prompt for VS 2022** (or a PowerShell with
the VS environment loaded), from this folder:

```powershell
cmake -S . -B build -A x64 -DCMAKE_PREFIX_PATH=C:\SDK\VISE-Offline-Luau-0.1.0-windows-x64
cmake --build build --config Release
```

Expected output: `build\Release\MuseSound3DBox.asi` plus
`MuseSound3DBox.ini` copied next to it. Fix **every** compiler
warning/error before testing — in particular:

- `C4267` / sign-conversion warnings in the DSP/beat code are real bugs
  if they appear; do not silence them with a cast without checking.
- If `find_package(VISE)` fails, `CMAKE_PREFIX_PATH` is wrong: it must
  point at the folder that contains `lib\cmake\VISE\VISEConfig.cmake`.

Check the exports (only the two VISE entry points may be exported):

```powershell
dumpbin /exports .\build\Release\MuseSound3DBox.asi
# expected: vise_plugin_init, vise_plugin_shutdown (and nothing else)
```

## 3. Offline test (no game)

```powershell
& "C:\SDK\VISE-Offline-Luau-0.1.0-windows-x64\bin\vise-sdk-host.exe" .\build\Release\MuseSound3DBox.asi
# expected: init -> ticks -> shutdown, exit code 0
```

The host runs the plugin without GTA VI: `vise_plugin_init` should log
`MuseSound3DBox v0.3.1 start`, subscribe `ms3d:car` / `ms3d:cmd` /
`ms3d:spotify_cmd`, start the audio thread, and shut down cleanly. The capture thread will
log `Spotify is not running; waiting` if Spotify is closed — that is
normal offline. If the host reports an ABI mismatch, the VISE SDK version
does not match the header this code was written against (ABI 1.10 in
`vise/sdk/include/vise.h`); use the matching SDK release.

## 4. Validate the .luau v5.3 (before copying it to the game)

From the VISE repo checkout (or wherever `validate-luau-scripts.py` lives):

```powershell
python .\vise\scripts\validate-luau-scripts.py .\MuseSound3D.luau --check
```

Expected: the same 3 pre-existing model-hash errors as the v4 file
(`0x96E180FBD7265F71` van hash, `0x81BDC927EE9C8D03`) and **no new errors**.
The validator checks native names/hashes only — it does **not** check
Luau syntax. If you have `luau-analyze` on Windows, run it too; otherwise
the first load in VISE is the syntax check (watch `vise.log`).

## 5. Test package for Juan's PC (game closed)

```
plugins\
  MuseSound3DBox.asi
  MuseSound3DBox.ini
  (remover GraveLivreMusic.asi, se estiver lá — o motor MP3 é interno)
scripts\
  MuseSound3D.luau          <- v5.3
MuseSound3D-Musicas\        <- criar ao lado da pasta do jogo, com MP3s (pastas = álbuns)
```

Then follow the test plan in `BUILD-STATUS.md` (seção v0.3.1):
backup first, Spotify desktop playing, box in the truck bed, menu F4 >
fonte Pasta ou Spotify, tests inside / outside at 2–3 m / 10 m / 35 m.
Send back `plugins\MuseSound3DBox.log` and `vise.log`.

## 6. Licences / credits

This plugin is a derivative work and must be distributed under
**GPL-3.0-or-later**, keeping the credits in the source headers:

- vi_radio (c4k3ss, MIT) — capture logic ported from `asi/src/beat.rs`.
- GTA-6-Custom-Radio-Station (kunaiss, GPL-3.0) — `spotify_capture.cpp`,
  `spotify_parked_output.hpp`, `spatial_dsp.hpp`.
- TheBigRadVIo-Mod (SixEyedVixen, GPL-3.0) — `SpatialMix.h`,
  `SpatialProcessor.h`.
- VISE SDK — plugin skeleton / event bus.
- minimp3 (lieff, CC0 / public domain) — streaming MP3 decoder
  (`src/mp3/minimp3.h`, vendored, unmodified).
- GraveLivre / Livre Auto (JuninOverdrive) — **not** modified; the
  `.luau` v5.3 no longer uses `GraveLivreMusic.asi` (own MP3 engine) and
  the plugin no longer speaks the `glmusic:*` protocol. The only
  remaining dependency on the old mod is `GraveLivreRadio.asi` + `.dat`,
  used by the `.luau` alone for the radio bass pulse.
