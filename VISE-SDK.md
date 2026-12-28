# VISE SDK — fonte exata usada pelo build (verificado 2026-12-27)

## Release usada (fixada no workflow)

- **Repositório:** https://github.com/letilav0/VISE
- **Release:** `v1.1.0` — "VISE v1.1.0", publicada em 2026-12-27
  (a mais recente no momento da preparação; o clone local em
  `../vise/` está no tag `v1.1.0`).
- **Asset baixado:** `VISE-Developer-SDK-1.1.0-windows-x64.zip`
  (2.595.138 bytes)
- **URL direta:**
  https://github.com/letilav0/VISE/releases/download/v1.1.0/VISE-Developer-SDK-1.1.0-windows-x64.zip
- **SHA-256** (conferido contra `SHA256SUMS.txt` da release v1.1.0,
  e contra o zip baixado para inspeção):
  `70cd5b9882dea4186d2f1278f593a558fa66fa2959fbf0e4589264623944a508`

## Pegadinha do nome (importante)

O nome do **asset mudou** nas releases novas. A documentação antiga
(`README-BUILD.md`, `docs/sdk-quickstart.md`) fala em
`VISE-Offline-Luau-*-windows-x64.zip`, mas o asset da v1.1.0 se chama
`VISE-Developer-SDK-1.1.0-windows-x64.zip`. **A pasta dentro do zip
continua se chamando `VISE-Offline-Luau-0.1.0-windows-x64`** — o
workflow procura por `VISE-Offline-Luau-*-windows-x64` depois de
extrair, em vez de assumir o nome do zip.

## Conteúdo verificado dentro do zip (listagem, não execução)

```
VISE-Offline-Luau-0.1.0-windows-x64/
  bin/vise-sdk-host.exe        <- teste offline (recebe o caminho absoluto do .asi)
  bin/vise-luau.asi, vise-mod-test.exe, vise-offline-demo.exe
  include/vise.h               <- ABI 1.10 (VISE_ABI_MAJOR 1, VISE_ABI_MINOR 10)
  include/vise.hpp             <- wrapper C++20 (Host: check, log,
                                  register_tick, subscribe_event,
                                  unsubscribe_event, emit_event, fill_info)
  include/vise_natives.hpp, vise_game.hpp, vise_story.hpp, ...
  lib/cmake/VISE/VISEConfig.cmake
  lib/cmake/VISE/VISEConfigVersion.cmake
  lib/cmake/VISE/VISETargets.cmake   <- exporta vise::sdk, vise::sdk_cpp,
                                        vise::luau_host_api, vise::compat_sdk
  examples/sdk-consumer/       <- CMakeLists de exemplo
  profiles/natives.1.0.2.1.json
```

## Como o CMake encontra o SDK

O `CMakeLists.txt` deste projeto usa:

```cmake
find_package(VISE CONFIG REQUIRED)   # sem número de versão, de propósito
target_link_libraries(... vise::sdk_cpp ...)
```

- `CMAKE_PREFIX_PATH` tem que apontar para a pasta **interna**
  (`.../VISE-Offline-Luau-0.1.0-windows-x64`), que é a que contém
  `lib/cmake/VISE/VISEConfig.cmake`. Apontar para a pasta do zip
  extraído (um nível acima) **não** funciona.
- Sem versão no `find_package`: o `VISEConfigVersion.cmake` do pacote
  segue a linha 0.1 (`find_package(VISE 0.1 CONFIG REQUIRED)` nos
  exemplos), enquanto a ABI do `vise.h` é 1.10 e a release é 1.1.0 —
  os três números não batem entre si. Exigir uma versão aqui quebraria
  o configure; o `vise::Host::check()` em runtime é quem valida a ABI.
- O `vise-sdk-host.exe` recebe **um caminho absoluto** para o `.asi`
  e roda init → ticks → shutdown, com exit 0 se tudo correu bem
  (conforme o README do SDK).

## Fallback manual

Se o download direto falhar no Actions (release removida, asset
renomeado de novo):

1. Baixe manualmente o SDK em
   https://github.com/letilav0/VISE/releases/latest — procure o asset
   `VISE-Developer-SDK-*-windows-x64.zip` (ou o nome novo equivalente).
2. Extraia e anote a pasta interna (deve conter `lib/cmake/VISE/`).
3. Atualize no `.github/workflows/build-windows.yml`: `VISE_SDK_VERSION`,
   `VISE_SDK_ZIP`, `VISE_SDK_URL` e `VISE_SDK_SHA256` (o SHA está em
   `SHA256SUMS.txt` na mesma release).
4. Em último caso, dá para compilar localmente no Windows seguindo
   `README-BUILD.md` §2–3, sem o Actions.
