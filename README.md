# MuseSound3D — som espacial na caixa de som

> **Status: código-fonte v0.3.5, NÃO testado em jogo.** O GitHub Actions
> aqui só compila o `.asi` e roda o teste offline do SDK da VISE.
> Antes de usar no jogo, leia `BUILD-STATUS.md` e `README-BUILD.md`.

## O que é

O **MuseSound3D** é um mod de som do zero: caixas de som no veículo
(menu em lista no canto superior esquerdo, tecla **F4**) e o som do
**Spotify tocando na caixa**. Este plugin é o componente que toca o
áudio na caixa: ele captura o áudio do Spotify desktop (igual ao
`vi_radio` faz) **e** toca os MP3s da pasta `MuseSound3D-Musicas/`
com motor próprio (minimp3, decode por streaming), aplica o som
espacial com os dados que o próprio `MuseSound3D.luau` calcula
(distância até a caixa, abertura da caçamba/porta-malas, pan) e toca
pelo `waveOut` do Windows. Não toca no áudio do jogo, não clona
estação de rádio e não faz hook no wave player — por isso é mais
resistente a updates do jogo.

- Fonte **Spotify** no menu do MuseSound3D (junto com Pasta/MP3 e Rádio).
- Fonte **Pasta/MP3**: o motor próprio substitui o `GraveLivreMusic.asi`
  — pastas dentro de `MuseSound3D-Musicas/` são os álbuns, com troca de
  álbum, rescan ("Atualizar lista") e avanço gapless entre faixas.
- O `.luau` v5.3 fala o protocolo `ms3d:*` (`ms3d:car` só espacial,
  `ms3d:cmd` ações nomeadas, `ms3d:beat`, `ms3d:status`) — o protocolo
  antigo `glmusic:*` não existe mais.
- O plugin emite `ms3d:beat` para a caixa pulsar junto com o grave.

## Arquivos

| Arquivo | O quê |
|---|---|
| `src/` | Código C++20 do plugin VISE (captura WASAPI, DSP espacial, `waveOut`, beat, motor MP3 em `src/mp3/`) |
| `CMakeLists.txt` | Build Windows x64 (VS2022 + VISE SDK) |
| `MuseSound3DBox.ini` | Config de exemplo (alcance 35 m, cortes, volumes) |
| `MuseSound3D.luau` | Script do mod (menu F4, caixas, fontes Spotify/Pasta/Rádio) |
| `.github/workflows/build-windows.yml` | Build automático no GitHub Actions |
| `README-BUILD.md` | Como compilar no Windows e testar offline |
| `BUILD-STATUS.md` | O que está pronto, o que falta, riscos |
| `GITHUB-SETUP.md` | Passo a passo para subir no GitHub e baixar o `.asi` |

## Build (automático)

A cada push na `main` (ou manualmente em **Actions > Build MuseSound3DBox >
Run workflow**), o GitHub Actions:

1. Baixa o SDK da VISE **v1.1.0** (URL fixada, SHA-256 conferido).
2. Compila em Release x64.
3. Confere os exports com `dumpbin` (só `vise_plugin_init` /
   `vise_plugin_shutdown`).
4. Roda o teste offline `vise-sdk-host.exe` (sem jogo).
5. Publica o artefato **MuseSound3DBox-v0.3.1-windows-x64**
   (`.asi` + `.ini` + `.luau` v5.3).

## Teste no jogo (resumo — detalhes em `README-BUILD.md` §5 e `PLAN.md` §4)

Jogo **fechado**: copiar o `.asi` + `.ini` para `plugins\` e o
`MuseSound3D.luau` v5.3 para `scripts\`. **Remover o `GraveLivreMusic.asi`
de `plugins\`** (o motor MP3 agora é interno — os dois juntos tocam por
cima um do outro). Colocar MP3s em `MuseSound3D-Musicas\` (pastas =
álbuns) ao lado da pasta do jogo. Spotify desktop tocando,
caixa na caçamba, fonte Spotify no menu (F4). Testar dentro do
carro, fora a 2–3 m da caçamba, e afastando até 35 m. Mandar de volta
`plugins\MuseSound3DBox.log` e `vise.log`.

## Avisos

- O `.asi` gerado **não é assinado** — o Windows Defender / SmartScreen
  pode sinalizar o download. Só instale se você confiou no código-fonte
  deste repositório.
- O Spotify precisa ser o **app desktop** aberto e tocando (não o web
  player). O plugin abaixa o Spotify no mixer para 0.0001 enquanto
  captura e restaura o volume ao parar — se o jogo crashar, o volume é
  restaurado no próximo start.
- Latência estimada de 100–300 ms (captura + ring + `waveOut`).

## Licença e créditos

**GPL-3.0-or-later** (ver `LICENSE`). Trabalho derivado — manter os
créditos:

- `vi_radio` (c4k3ss, MIT) — lógica de captura portada de `asi/src/beat.rs`.
- GTA-6-Custom-Radio-Station (kunaiss, GPL-3.0) — `spotify_capture.cpp`,
  `spotify_parked_output.hpp`, `spatial_dsp.hpp`.
- TheBigRadVIo-Mod (SixEyedVixen, GPL-3.0) — `SpatialMix.h`,
  `SpatialProcessor.h`.
- VISE SDK (letilav0) — esqueleto do plugin / barramento de eventos.
- minimp3 (lieff, CC0 / domínio público) — decoder MP3 por streaming
  (`src/mp3/minimp3.h`, vendored, sem modificações).
- GraveLivre / Livre Auto (JuninOverdrive) — **não modificado**; o
  `.luau` v5.3 não usa mais o `GraveLivreMusic.asi` (motor MP3 próprio) e
  o plugin não fala mais o protocolo `glmusic:*`. A única dependência
  restante do mod antigo é o `GraveLivreRadio.asi` + `.dat`, usado só
  pelo `.luau` para o pulso do grave no modo Rádio.
