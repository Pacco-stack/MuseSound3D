# MuseSound3DBox — BUILD-STATUS.md

**Renomeado 2026-12-28 (Juan): o plugin agora se chama MuseSound3DBox**
(antes GraveLivreSpotifyBox). Arquivos renomeados: `MuseSound3DBox.asi`,
`.ini`, `.log`, `.mixer`, `.diag`. O nome do repositório no GitHub
(Pacco-stack/MuseSound3D) NÃO mudou — só o plugin. O protocolo com o
`.luau` era `glmusic:car`, `glspotify:cmd`, `glmusic:beat` até a v0.2.3;
**a v0.3.0 mudou o protocolo para `ms3d:*`** (ver seção v0.3.0 abaixo)
— `.asi` v0.3.0 só funciona com o `.luau` v5, e vice-versa.

**Status: v0.3.9 source complete, NOT built, NOT tested in-game. Do not
install this on Juan's PC yet — the Windows build + offline test
(README-BUILD.md §2–3) must pass first. A v0.3.9 supersede a v0.3.8
(bind F4→F6 dentro do mod, sem AutoHotkey — pedido do Juan): subir o zip
v0.3.9, não o v0.3.8.**
**v0.1.1 was built via GitHub Actions and tested in-game by Juan
(2026-12-27): Spotify plays from the box in the truck bed, no stutter,
good quality ("ficou otimo"). The v0.2–v0.2.3 changes below are untested.**

## v0.3.9 (2026-12-28) — Fase 3.9: bind F4→F6 dentro do mod (sem AutoHotkey)

**Motivo:** o Juan não queria instalar o AutoHotkey só para o mouse no
menu ("não consigo fazer essa bind com o proprio mod sem ter esse
programa ai?"). O F6 do VISE libera o cursor sozinho no jogo: aperta F4
(menu abre), o F6 fica ativo, apertando F6 o jogo solta o cursor. Plugin
**0.3.9** + `.luau` **v5.8** (3.736 linhas). Protocolo `ms3d:*` ganha o
evento novo `ms3d:menu` (o resto inalterado). Log: `MuseSound3DBox v0.3.9
start`. Artefato: `MuseSound3DBox-v0.3.9-windows-x64`. Verificado nesta
VM: `.luau` `luau-compile 0.751 --only-parse` OK; validador VISE RODOU
(os MESMOS 3 erros pré-existentes de model-hash, 0 warnings); C++ 10/10
(com os headers REAIS do SDK); smoke test MP3/DSP **117/117** (103 da
v0.3.8 + 14 da tabela `decide_menu_f6`) + validador JSON com `json.loads`
de verdade (5 payloads de status/notice + 2 de menu) e controle negativo
+ check estrutural `check_menu_039.py` **27/27**.

- **O que mudou (só isto):** `.luau` v5.8 emite `ms3d:menu` {"open":1/0}
  SÓ na transição (detector no tick com `S.menu_open_sent`, cobre o
  toggle do F4 e o `go_back()` de Backspace/Insert/B); o plugin 0.3.9
  assina `ms3d:menu` e manda o F6 via `SendInput` (VK_F6 0x75, down+up)
  ao abrir ("F6 enviada (menu abriu)") e ao fechar ("F6 enviada (menu
  fechou)"). Decisão pura em `src/menu_f6.h` (`decide_menu_f6`). O
  `windows.h` do `win-stubs/` ganhou `#define VK_F6 0x75` (só para o
  check Linux; o `winuser.h` real já define).
- **Preservado da 0.3.8:** WM_APPCOMMAND, `decide_play_retry` +
  `ms3d:notice`, flag AUTORITÁRIO + frescor 0,25 s, botão único
  Tocar/Pausar, JSON de status válido, carência de 5 s, guarda
  `spotify_running()`, debounce de 1 s, cancelamento da espera. **A
  trava fica EXATAMENTE como na 0.3.8** (121 controles, grupos {0,2}, só
  `DISABLE_CONTROL_ACTION`) — tópico 2 fora de escopo por decisão do
  Juan. ZERO `SET_INPUT_EXCLUSIVE`, ZERO `blockGameKey`, ZERO ViceHook,
  ZERO diagnóstico.
- **NÃO feito:** SMTC; painel (v6.x); nada de Spotify/DSP/MP3/gate. O
  script `MuseSound3D-Mouse.ahk` NÃO foi apagado — fica guardado como
  fallback se o teste no jogo falhar.
- **Notas de verificação (honesto):** (1) o validador VISE rodou e deu
  os mesmos 3 erros pré-existentes (0x96E180FBD7265F71 x2,
  0x81BDC927EE9C8D03 x1), 0 warnings. (2) o check de sintaxe de
  `src/plugin.cpp` usou os headers REAIS do SDK — o build MSVC no
  GitHub continua sendo o check real. (3) o envio de F6 via SendInput
  NÃO pode ser testado nesta VM — mesmo mecanismo do AutoHotkey, só que
  de dentro do plugin; só o jogo prova; o log diz o que aconteceu.

### How to test v0.3.9 (on Juan's PC, after a green Actions build)

Install `.asi` + `.ini` in `plugins/`, `.luau` v5.8 in `scripts/`
(replace BOTH). Log must start `MuseSound3DBox v0.3.9 start` and show
`MuseSound3D v5.8 carregado`. SEM AutoHotkey rodando. Testar: (1) F4 abre
o menu E o cursor fica livre — o mouse clica em abas/botões/sliders; log
mostra "F6 enviada (menu abriu)"; (2) F4 fecha o menu e o cursor volta
para o jogo (log: "F6 enviada (menu fechou)"); (3) setas continuam
navegando, Enter abre, Backspace volta; (4) sem regressão: Tocar/Pausar
no primeiro aperto, LED, tampa, passo em cm, volume, faixas, pulso do
grave. Se o cursor NÃO soltar, o fallback é o script AHK guardado
(`MuseSound3D-Mouse.ahk`).

Base canônica: `work-0.3.9/` (= `github-repo/` = `build/`).

## v0.3.8 (2026-12-28) — Fase 3.8: tecla de mídia só no Spotify (WM_APPCOMMAND, portado da v0.3.5, base 0.3.7)

**Motivo:** teste em jogo da v0.3.7 (log `vise-b8920477.log`, 974 linhas):
o gate da v0.3.7 FUNCIONOU (ZERO "media key play nao enviada"), mas a
música nunca começou — o Tocar mandou a tecla global 4x (retries 1/3,
2/3, 3/3) e audio=nao em todas as linhas de status. O Juan confirmou: o
YouTube estava aberto JUNTO com o Spotify. Plugin **0.3.8** + `.luau`
**v5.7** (3.708 linhas). Protocolo `ms3d:*` inalterado (+ `ms3d:notice`).
Log: `MuseSound3DBox v0.3.8 start`. Artefato:
`MuseSound3DBox-v0.3.8-windows-x64`. Verificado nesta VM: `.luau`
`luau-compile 0.751 --only-parse` OK; natives (41) e literais hex
idênticos aos da v5.6 (mesmos 3 hashes de modelo pré-existentes — o
validador VISE não pôde ser rodado aqui, ver nota abaixo); C++ 10/10
(plugin.cpp com stub mínimo de vise.hpp — ver nota abaixo); smoke test
MP3/DSP **103/103** (92 da v0.3.7 + 10 decide_play_retry + 1 notice) +
validador JSON com `json.loads` de verdade (5 payloads: 4 status + 1
notice) e controle negativo (o payload da v0.3.4 é rejeitado).

- **Portado da v0.3.5:** `WM_APPCOMMAND` direto na janela do Spotify
  (`app_command_for_vk`, `FindSpotifyWindowCtx`/`find_spotify_window_cb`,
  `spotify_pid()` em `src/capture.h/.cpp`) para TODOS os envios de tecla;
  sem janela, fallback global logado. `decide_play_retry` +
  `play_cold_start_` (retry só no cold-start; caso quente desiste e
  avisa via `ms3d:notice`); `build_notice_payload` de volta; handler
  `ms3d:notice` no `.luau` (say(), sem tocar em track_text/box_sounding).
- **Preservado da 0.3.7:** flag AUTORITÁRIO + frescor 0,25 s, botão único
  Tocar/Pausar, JSON de status válido, carência de 5 s, guarda
  `spotify_running()`, debounce de 1 s, cancelamento da espera. **A trava
  fica EXATAMENTE como na 0.3.7** (121 controles, grupos {0,2}, só
  `DISABLE_CONTROL_ACTION`) — tópico 2 fora de escopo por decisão do Juan.
- **Correção menor:** a linha de log do tick do `.luau` dizia
  "MuseSound3D v5.3 — Fase 3.3" — agora "MuseSound3D v5.7 — Fase 3.8".
- **NÃO feito:** SMTC (avaliado 2x, não implementado); painel (v6.x);
  `ms3d:menu`.
- **Notas de verificação (honesto):** (1) o validador VISE NÃO pôde ser
  rodado — o checkout `vise/` falhou num check de risco de execução
  (hooks `.git`), então nenhum arquivo dele foi usado; substituto: os
  nomes de natives e os literais hex do `.luau` são IDÊNTICOS entre v5.6
  e v5.7, então o resultado seria o mesmo por construção. (2) o check de
  sintaxe de `src/plugin.cpp` usou um stub mínimo de `vise.hpp` escrito
  à mão (`/tmp/stubs/vise.hpp`, nunca enviado no zip) — prova parse +
  consistência interna, não as assinaturas reais do SDK; o build MSVC no
  GitHub continua sendo o check real. (3) a entrega do WM_APPCOMMAND
  numa janela real do Spotify NÃO pode ser testada nesta VM — se a janela
  não for achada ou o Spotify ignorar a mensagem, cai no fallback global
  e o log diz qual caminho tomou.

### How to test v0.3.8 (on Juan's PC, after a green Actions build)

Install `.asi` + `.ini` in `plugins/`, `.luau` v5.7 in `scripts/`
(replace BOTH). Log must start `MuseSound3DBox v0.3.8 start` and show
`MuseSound3D v5.7 carregado`. Testar: (1) YouTube aberto no navegador +
Spotify pausado: Tocar liga o Spotify SEM mexer no YouTube; log mostra
"media key play enviada para o Spotify (janela)"; (2) se o Spotify não
responder, o menu avisa e NÃO martela a tecla; (3) Spotify fechado:
Tocar abre o app e a música começa (cold-start); (4) MP3 (Pendrive) sem
mudança; (5) sem regressão: Tocar/Pausar no primeiro aperto, LED, tampa,
passo em cm, volume, faixas, pulso do grave.

Base canônica: `work-0.3.8/` (= `github-repo/` = `build/`).

## v0.3.7 (2026-12-28) — Fase 3.7: Tocar/Pausar no primeiro aperto, estado real (tópico 1, base 0.3.3)

**Motivo:** Juan voltou para a 0.3.3 ("vamos continuar daqui com o 0.3.3")
e pediu para corrigir só o tópico 1 (dificuldade de iniciar a música) e
ESQUECER o tópico 2 (trava de input). Plugin **0.3.7** + `.luau` **v5.6**
(3.687 linhas). Protocolo `ms3d:*` inalterado. Log:
`MuseSound3DBox v0.3.7 start`. Artefato:
`MuseSound3DBox-v0.3.7-windows-x64`. Verificado nesta VM: `.luau`
`luau-compile 0.751 --only-parse` OK, validador VISE com os mesmos 3
erros pré-existentes de model-hash e 0 warnings, C++ 10/10, smoke test
MP3/DSP **92/92** (72 baseline + 14 da tabela do gate + 6 do JSON do
status) + validador JSON com `json.loads` de verdade e controle negativo
(o payload da v0.3.4 é rejeitado).

- **Portado da v0.3.4 (o conserto):** flag `spotify_paused_` AUTORITÁRIO
  (vira antes de qualquer gate/debounce); tecla só quando o estado real
  difere do desejado (`src/spotify_cmd.h`, novo, `decide_spotify_key`,
  discriminador de frescor 0,25 s); `ms3d:status` com `sounding`/`audio`
  (tick, quando muda); menu com UM botão Tocar/Pausar de rótulo dinâmico
  (`S.box_sounding`, estado real).
- **Portado da v0.3.5 (a correção do JSON, obrigatória junto):** o
  payload de `ms3d:status` é montado em `src/status_payload.h` (novo) —
  a v0.3.4 usava escape duplo (JSON inválido, host descartava tudo, o
  botão Pausar sumiu).
- **NÃO portado:** trava com grupo 1 + `SET_INPUT_EXCLUSIVE` e o
  diagnóstico (v0.3.4); `WM_APPCOMMAND` + `ms3d:notice` +
  `decide_play_retry` (v0.3.5 — a tecla continua global; o retry do tick
  é o da v0.3.3, até 3x); ViceHook/`ms3d:menu` (0.3.6); painel (v6.x);
  SMTC. **A trava fica EXATAMENTE como na v5.3** (121 controles, grupos
  {0,2}, só `DISABLE_CONTROL_ACTION`) — tópico 2 fora de escopo por
  decisão do Juan (2026-12-28).
- **Preservado da 0.3.3:** carência de 5 s + retry, guarda
  `spotify_running()` (abre o app se não estiver rodando), debounce de
  1 s (só a tecla), cancelamento da espera no pause/stop/troca de fonte.

### How to test v0.3.7 (on Juan's PC, after a green Actions build)

Install `.asi` + `.ini` in `plugins/`, `.luau` v5.6 in `scripts/`
(replace BOTH). Log must start `MuseSound3DBox v0.3.7 start` and show
`MuseSound3D v5.6 carregado`. Testar: (1) Spotify tocando → Pausar: o
botão vira "Tocar", a caixa emudece; (2) Tocar: retoma NO PRIMEIRO
aperto, o botão vira "Pausar"; (3) martelar o Tocar não produz recusas
("media key play nao enviada"); (4) sem regressão (LED, tampa, passo em
cm, volume, faixas, pulso do grave). O vazamento das setas/Enter/
Backspace continua igual (tópico 2 fora de escopo — não é regressão).

## v0.3.3 (2026-12-28) — Fase 3.3

**Motivo:** o Juan testou o plugin v0.3.2 + `.luau` v5.2 no jogo (log
`vise-9d3a32b8.log` + 2 vídeos) e achou 5 problemas novos → plugin
**0.3.3** + `.luau` **v5.3** (3.650 linhas). Protocolo `ms3d:*`
inalterado. Log: `MuseSound3DBox v0.3.3 start`. Artefato:
`MuseSound3DBox-v0.3.3-windows-x64`. Verificado nesta VM: `.luau`
`luau-compile 0.751 --only-parse` OK, validador VISE com os mesmos 3
erros pré-existentes de model-hash e 0 warnings, C++ 10/10, smoke test
MP3/DSP **72/72** (2 checks novos do lid dentro/fora).

- **(a) LED não acompanha a caixa — RETRY (só .luau):** a v0.3.2 somava
  a velocidade da CAIXA × dt, mas uma entidade ANEXADA não tem
  velocidade própria (a física não a simula) — a leitura devolvia ~0 e
  a compensação era zero. Agora a velocidade vem do VEÍCULO (`o.car`),
  com fallback para a caixa.
- **(b) Abafamento da tampa dentro vs fora (plugin):** o DSP ignorava o
  `lid` quando `inside == 1` (cutoff 20000, dry 1.0, point 0.0). Agora o
  lid interpola dentro também: fechado 1500 Hz / dry 0.5 / point 0.3,
  aberto 20000 Hz / 1.0 / 0.0. Fora não muda.
- **(c) Passo de movimento (só .luau):** "Passo de movimento" na página
  Posicionar (1/2/5/10 cm, padrão 5 cm), aplicado aos sliders pos_x/y/z.
- **(d) Fonte dos graves (só .luau):** "Rádio do carro" removida;
  "Pendrive" e "Spotify" renomeadas. A detecção automática saiu junto
  (só detectava a rádio); save antigo com fonte "radio" migra para
  "spotify". GraveLivreRadio.asi/.dat fica sem uso (nada apagado).
- **(e) Trava de input (só .luau):** 16 → **121 controles** (117
  nomeados + 4 hashes do D-pad sem nome): lista do trainer do VISE +
  ações das setas/Enter/Backspace. WASD, F e câmera continuam livres.
  Custo: Shift não corre com o menu aberto. Insert não mexido.
- **Menor:** init do plugin agora diz "use o .luau v5.3".

### How to test v0.3.3 (on Juan's PC, after a green Actions build)

Install `.asi` + `.ini` in `plugins/`, `.luau` v5.3 in `scripts/`
(replace BOTH). Log must start `MuseSound3DBox v0.3.3 start`. Testar:
(1) LED ligado, som tocando, dirigir — o LED acompanha a caixa;
(2) tampa abrir/fechar — o abafamento muda DENTRO e FORA do carro;
(3) Posicionar > "Passo de movimento" (1/2/5/10 cm) — cada aperto de
seta move o passo escolhido; (4) Fonte dos graves: só "Pendrive" e
"Spotify", sem rádio e sem detecção automática; (5) menu aberto (F4):
setas não ligam pisca nem rádio da cabine, Enter não interage,
Backspace não chuta; WASD anda normal; F entra/sai do veículo.

## v0.3.2 (2026-12-28) — Fase 3.2

**Motivo:** o Juan testou o plugin v0.3.1 + `.luau` v5.1 no jogo (log
`vise-ad78c93c.log`) e aprovou os 6 itens da v0.3.1 (sem reclamação),
mas achou 4 problemas novos → plugin **0.3.2** + `.luau` **v5.2** (3.589
linhas). Protocolo `ms3d:*` inalterado. Log:
`MuseSound3DBox v0.3.2 start`. Artefato:
`MuseSound3DBox-v0.3.2-windows-x64`.

- **(1) Insert e Enter no menu (só .luau):** Insert volta no menu como
  o Backspace; Enter só seleciona opções. A trava ganhou
  `INPUT_FRONTEND_ACCEPT` + `INPUT_GAME_MENU_ACCEPT` (14 → 16
  controles); `INPUT_ENTER` (tecla F) continua fora. Limite: o Insert
  também alterna o overlay do núcleo, que não desenha nada sem o
  `vise-menu.asi` — não dá para suprimir pelo `.luau`.
- **(2) Porta-malas ao vivo (só .luau):** no modo Auto, o ramo
  `bedOpen` lia o ângulo da tampa nunca (ratio forçado a 1) — agora lê
  o ângulo AO VIVO da porta 5; sem leitura, mantém 1.
- **(3) LED acompanha a caixa (só .luau):** `renderLED` soma a
  velocidade da caixa × dt (1 quadro) a cada ponto de luz — a posição
  lida no tick é de 1 quadro atrás.
- **(4) Play do Spotify não iniciava (plugin):** carência de 5 s após
  mandar o play (novos "play" não mandam outra tecla) + retry
  automático no tick até 3 vezes + não manda a tecla se o Spotify nem
  está rodando (abre o app e espera). Pausar/parar/troca de fonte
  cancelam a espera.

### How to test v0.3.2 (on Juan's PC, after a green Actions build)

Install `.asi` + `.ini` in `plugins/`, `.luau` v5.2 in `scripts/`
(replace BOTH). Log must start `MuseSound3DBox v0.3.2 start`. Testar:
(1) Insert volta / Enter seleciona, nada chega no jogo, WASD livre;
(2) tampa fecha sozinha ao dirigir → som abafa, abre → volta;
(3) LED acompanha a caixa andando; (4) Spotify fechado → Tocar uma
vez só → música começa sozinha em poucos segundos (log: "aguardando
Spotify iniciar" / "tentando de novo (N/3)" / "audio detectado");
Pausar no meio da espera não deixa o som voltar sozinho.

## v0.3.1 (2026-12-28) — correções do teste em jogo, Fase 3.1

**Motivo:** o Juan testou o `.luau` v4 + plugin v0.2.3 no jogo (log
`vise-1caf3280.log`) e achou 6 problemas; as correções vão sobre o
código atual (v0.3.0/v5) → plugin **0.3.1** + `.luau` **v5.1** (3.553
linhas). Protocolo `ms3d:*` inalterado (estendido: `ms3d:spotify_cmd`
aceita `play`/`pause` absolutos). Log: `MuseSound3DBox v0.3.1 start`.
Artefato: `MuseSound3DBox-v0.3.1-windows-x64`.

- **(1) Primeiro início mudo:** `duck()` agora roda assim que o PID do
  Spotify é achado, antes do `open_loopback()` (antes só depois da
  ativação — o Spotify tocava no desktop e a caixa ficava muda). Status
  `audio=` e underruns agora usam `seconds_since_audio() < 2 s` (antes
  o flag pegajoso `has_audio()` — os underruns=251 do log eram o
  Spotify pausado contando ~50/s).
- **(2) Tocar/Pausar com estado:** menu Áudio tem **Tocar** e **Pausar**
  separados (não mais o toggle "Tocar ou pausar"); o plugin só envia a
  tecla de mídia quando o estado real difere do desejado (RMS da
  captura), debounce 1 s; MP3 ganhou `pause()` absoluto; pausado, o
  plugin descarta o ring e escreve silêncio.
- **(3) Som voltava sozinho:** o timeout do `ms3d:car` não limpa mais o
  pause (`deactivate(..., false)`); só `play` explícito ou `stop` limpa.
- **(4) Veículo deletado/explodido:** o tick do `.luau` valida `musicCar`
  todo frame (`DOES_ENTITY_EXIST` + `IS_ENTITY_DEAD`): carro sumiu ou
  morreu → `ms3d:cmd stop`, pausa o Spotify, limpa `musicCar`, `say()`.
- **(5) Som baixo:** `target_rms` 0.09 → **0.20** (o leveller prendia no
  clamp 0.55 p/ música masterizada) e `current_gain()` agora é
  `sqrt(gl²+gr²)` (o `ganho=` do status era a média das orelhas e lia
  baixo com pan ≠ 0). Lei de ganho e pan inalteradas.
- **(6) Dica "F4 abre o menu":** some após ~10 s (600 quadros do on_hud).
- **(7–8) Motor MP3 (achados do smoke test):** o decoder perdia ~2-3
  frames por refill — frame parcial entregue ao minimp3 zera o estado
  dele (perde o bit reservoir); fix: guard `avail < 2048` em
  `src/mp3/decoder.cpp`. E o `fill()` nunca notificava a thread de
  decode — a caixa tocava ~2 s e ficava muda; fix: `cv_.notify_all()`
  em `src/mp3/player.cpp`.
- **Verificação (VM, sem Windows):** C++ `g++ -fsyntax-only` 10/10;
  `.luau` v5.1 `luau-compile --only-parse` OK, validador VISE só os 3
  erros pré-existentes; smoke test MP3/DSP recriado
  (`musesound3d/phase3/smoke/`): **70 pass, 0 fail**. Build MSVC e
  teste em jogo: NÃO verificados (Juan).

### How to test v0.3.1 (on Juan's PC, after a green Actions build)

Instalar como a v0.3.0 (`.asi` + `.ini` em `plugins/`, `.luau` v5.1 em
`scripts/` — trocar os DOIS; remover `GraveLivreMusic.asi`; pasta
`MuseSound3D-Musicas/` com MP3s). No log, confirmar `MuseSound3DBox
v0.3.1 start`. Testar, além do 3.4: som já sai da caixa na primeira
ativação; Tocar/Pausar separados funcionam (despausa de verdade);
depois de Pausar o som não volta sozinho; deletar/explodir o veículo
para o som; volume percebido mais alto; dica some em ~10 s; faixa
longa de MP3 toca inteira, sem cortar o fim nem ficar muda após 2 s.

## v0.3.0 (2026-12-28) — motor MP3 próprio, Fase 3 (remove GraveLivreMusic.asi)

**Motivo:** Juan não quer mais usar nada do GraveLivre. O `.luau` v5
migra a fonte Pasta para um motor MP3 interno do plugin (minimp3,
streaming, pastas = álbuns), e o protocolo vira `ms3d:*`. O
`GraveLivreMusic.asi` sai de `plugins/` — se ficar, toca por cima do
motor novo. A única dependência restante do mod antigo é o
`GraveLivreRadio.asi` + `.dat` (só o `.luau` usa, para o pulso do grave
no modo Rádio).

### What changed

- **`src/mp3/` (novo):** `minimp3.h` (vendored, oficial, CC0),
  `decoder.h/.cpp` (IDecoder + Mp3Decoder, streaming 16 KB, ID3v2 skip,
  pula quadros corrompidos), `library.h/.cpp` (scan de
  `MuseSound3D-Musicas/`, pastas = álbuns, ordem alfabética, rescan),
  `player.h/.cpp` (play/pause/next/prev/stop/volume, thread de decode
  com decode-ahead de 2 s, resampler linear 44.1→48 kHz, gapless,
  pula faixa ilegível sozinho).
- **`src/plugin.cpp` (reescrito):** uma fonte ativa por vez (Spotify XOR
  MP3), mesmo ring/DSP/beat/audio thread para as duas; eventos novos
  `ms3d:car` (só espacial + campo `source`), `ms3d:cmd` (ações nomeadas
  play/pause/next/prev/stop/vol+/vol-/album_next/album_prev/rescan/track),
  `ms3d:beat`, `ms3d:status` (troca de faixa), `ms3d:spotify_cmd` (teclas
  de mídia, ex-`glspotify:cmd`). MP3 não auto-toca no `ms3d:car` —
  espera o `ms3d:cmd` "play" (igual ao player antigo). Troca de fonte
  drena o ring. Volume compartilhado 0–1.5.
- **`src/common.h`:** `cmd` removido de CarParams/CarState; comentários
  `glmusic` → `ms3d`. **`src/dsp.h`:** inclui `<cmath>` (usava `std::exp`
  sem incluir — compilava no MSVC só por include transitivo).
- **`src/log.cpp`, `CMakeLists.txt`, workflow:** versão 0.3.0
  (cabeçalho do log `MuseSound3DBox v0.3.0 start`, artefato
  `MuseSound3DBox-v0.3.0-windows-x64`, `.luau` v5).
- **`MuseSound3D.luau` v5 (3.503 linhas):** gerado por
  `musesound3d/phase3/build-v5.py` a partir de `phase3/parts/`; fonte
  Pasta fala `ms3d:*`; "Atualizar lista" manda rescan de verdade (era
  stub); linhas de álbum anterior/próximo; sem dependência de
  `GraveLivreMusic.asi`.
- **Correção de build carregada (v0.2.3, aplicada 2026-12-28):**
  `src/output.cpp:30` fazia `device_name_ = caps.szPname;` — com
  UNICODE, `szPname` é `WCHAR[32]` e não compila em `std::string`
  (foi o erro que quebrou o build do usuário no GitHub). Corrigido
  com `WideCharToMultiByte(CP_UTF8, ...)` + `device_name_ = narrow;`.
  Reproduzido no stub de sintaxe Linux: o código antigo falha com
  `no match for 'operator=' (std::string, WCHAR[32])` e o corrigido
  passa.

### Verificação feita nesta VM (sem toolchain Windows)

- **Smoke test C++ do motor MP3: 37/37 checks OK** (`g++ -std=c++20`,
  MP3s gerados com ffmpeg: 44.1 kHz estéreo, 48 kHz estéreo, 44.1 kHz
  mono, arquivo corrompido, arquivo na raiz): decode real com RMS > 0,
  resample 44.1→48 kHz, mono com L==R, avanço gapless, pulo automático
  da faixa corrompida, pause/resume, next/prev, rescan, stop.
- **Sintaxe C++ (Linux, stubs Win32/WinMM + `vise.hpp` real): 10/10
  arquivos OK** (`plugin.cpp`, `log.cpp`, `config.cpp`, `output.cpp`,
  `dsp.cpp`, `beat.cpp`, `ring.cpp`, `mp3/*`). `capture.cpp` NÃO foi
  verificado (precisa dos stubs COM/WASAPI; não foi alterado na Fase 3
  e estava verde na v0.2.3).
- **`.luau` v5:** `luau-compile --only-parse` OK; validador VISE:
  **3 errors, 0 warnings** — os mesmos 3 erros pré-existentes de hash
  de modelo da v4.
- **NÃO verificado:** o build real no MSVC/GitHub Actions e o teste
  em jogo (Fase 3.4, trabalho do Juan no PC dele).

### How to test v0.3.0 (on Juan's PC, after a green Actions build)

Jogo **fechado**: copiar `MuseSound3DBox.asi` + `.ini` para `plugins/`,
`MuseSound3D.luau` v5 para `scripts/`, **remover `GraveLivreMusic.asi`
de `plugins/`**, criar `MuseSound3D-Musicas/` com MP3s (pastas =
álbuns). No log, confirmar `MuseSound3DBox v0.3.0 start`. Testar:
fonte Pasta toca da caixa; next/prev; troca de álbum; "Atualizar
lista" depois de adicionar MP3; volume -/+; fonte Spotify continua
funcionando como antes; rádio continua com o pulso do grave.

## v0.2.3 (2026-12-27) — volume zerado do Spotify + dispositivo de saída no log

**Causa:** Juan achou o Spotify mudo no fone — YouTube e o resto tocavam
no fone, só o Spotify não; nas caixas de som funcionava. O volume do
Spotify estava **zerado** no mixer do Windows. No mod isso é perigoso
por dois motivos: (1) o plugin abaixa o Spotify para 0.0001 e salva o
volume "original" num arquivo `.mixer` para restaurar depois — se o
Spotify **já** estava abaixado/zerado quando o plugin leu, ele salvava
0.0001 como "original" e restaurava silêncio para sempre; (2) a saída
do som da caixa (`waveOut`, `WAVE_MAPPER`) abre no dispositivo padrão
da hora em que o jogo abre e não acompanha uma troca depois — sem nada
no log dizendo para onde o som foi, um "não sai no fone" não dá para
diagnosticar.

**O que mudou:**
- `src/capture.cpp` `duck()`: se o volume atual do Spotify já está no
  nível do duck (<= 0.0002), NÃO salva como original — tenta recuperar
  o valor persistido no `.mixer` (se for são) e, se não houver, assume
  1.0 (volume cheio). Escreve no log:
  `capture: AVISO Spotify ja estava abaixado (X.XXXX); original assumido
  Y.YY — verifique o volume do Spotify no mixer do Windows`.
- `src/capture.cpp` `restore_mixer()`: valor persistido no nível do
  duck também é tratado como 1.0 em vez de restaurado.
- `src/output.h` / `src/output.cpp`: `WaveOut` agora guarda o nome do
  dispositivo aberto (`waveOutGetDevCaps`) em `device_name()`.
- `src/plugin.cpp`: ao ativar, loga `spotifybox: saida de audio:
  <nome do dispositivo>` — o log mostra para onde o som da caixa vai.
- Versão 0.2.3 em `src/log.cpp` (cabeçalho `v0.2.3 start`),
  `src/plugin.cpp` (`kVersion`, mensagem de init) e `CMakeLists.txt`.
  (A v0.2.2 tinha deixado `kVersion` em 0.2.1 — corrigido aqui.)
- **Não muda o `.luau`**: v0.2.3 anda junto com a v0.2.2 (que o Juan
  ainda não subiu) — um único upload com as duas.

**Para o MuseSound3D (não nesta versão):** a saída de som tem que
acompanhar o dispositivo padrão ou deixar o usuário escolher
fone/caixas no menu — anotado no plano. O `waveOut` atual não troca de
dispositivo com o jogo aberto; trocar exige reabrir o jogo.

**Teste (depois do build verde):** subir `.asi` + `.luau` v0.2.2 com o
jogo fechado; confirmar no log `v0.2.3 start` e a linha
`spotifybox: saida de audio: ...` com o nome do fone; zerar o volume
do Spotify no mixer, entrar no jogo, sair — o Spotify tem que voltar
com volume (não ficar mudo).

## v0.2.1 (2026-12-27) — volume -/+ (89/90) no modo Spotify

**Causa:** 89 "Volume -" e 90 "Volume +" mandam cmd 5/6 ao player de MP3
(`GraveLivreMusic.asi`). No modo Spotify o plugin ignorava cmd 5/6 (só
mantinha o estado) e o `.luau` v0.2 nem emitia nada no modo Spotify (só
`spatial(0)`). Juan testou a v0.2 e confirmou: play/pause funciona, volume
não muda.

### What changed — C++ (`src/`, version bumped 0.2.0 → 0.2.1)
- **`src/dsp.h/.cpp`**: novo multiplicador de volume do usuário no
  `SpatialDsp` — `user_volume_` (`std::atomic<float>`, default 1.0) com
  `user_volume()` / `adjust_user_volume(delta)` (passos de 0.1, clamp
  0.0..1.5). `compute_targets()` agora recebe `user_volume` e multiplica
  `radio_volume * user_volume` nos dois ramos (dentro e fora do carro).
  Atômico porque o handler do evento roda na tick thread e o `process()`
  na audio thread. `reset()` NÃO toca nele: o volume persiste enquanto o
  plugin estiver carregado (só volta a 1.0 num init novo do plugin).
- **`src/plugin.cpp`**: `on_car()` agora trata cmd 5/6 **só com o Spotify
  ativo**: `dsp.adjust_user_volume(∓0.1)` e loga
  `spotifybox: volume Spotify 70%`. Com o Spotify inativo, cmd 5/6
  continua ignorado (não muda o modo pasta). **Não faz `car.store(p)` no
  5/6**: o payload traz só `cmd` (sem inside/distance/lid/pan/rear) e
  guardar os defaults zerados corromperia o estado espacial até o próximo
  cmd 9. cmd 7/8 continuam como antes (mantêm o estado). A linha de
  status de 10 s agora inclui `vol=%d%%`.
- **`src/log.cpp` / `CMakeLists.txt`**: versão 0.2.1 (cabeçalho do log e
  mensagem de init passam a dizer v0.2.1 — é assim que se confirma no log
  que o build novo está instalado).

### What changed — `.luau` v3 (`GraveLivre-v3-draft.luau`, v0.2.1 patch)
- **Nova variável `spotifyVol`** (começa 100, passos de 10, 0..150), só
  exibição — a verdade do áudio é o multiplicador do plugin; os dois
  andam juntos porque ambos usam passos de 10%. Não é zerada ao trocar
  de fonte (o plugin também mantém o volume).
- **89/90 no modo Spotify**: 89 emite `glmusic:car {cmd=5}` (volume −),
  90 emite `{cmd=6}` (volume +), e mostram `say("Volume Spotify X%")`.
  91/92 no modo Spotify continuam chamando `spatial(0)` como antes. No
  modo pasta, os quatro continuam indo para o player de MP3 (cmd 5-8),
  sem mudança.
- **Nenhum número de menu novo; ciclo do 114 e itens 85-88 intactos.**

### Testar (depois do build verde nas Actions)
1. Subir `src/plugin.cpp`, `src/dsp.h`, `src/dsp.cpp`, `src/log.cpp`,
   `CMakeLists.txt` e `GraveLivre-v3-draft.luau` ao repo e rodar o workflow.
2. Com o jogo fechado, copiar o `.asi` novo para `plugins/` e o `.luau`
   novo para `scripts/` (renomear para `GraveLivre.luau`). Confirmar no
   log que o cabeçalho diz `v0.2.1 start`.
3. No modo Spotify, apertar 90 várias vezes: o menu mostra
   "Volume Spotify 110% / 120% ...", o som fica mais alto, e o log mostra
   `spotifybox: volume Spotify 110%` etc. Apertar 89 até 0%: silêncio.
   Apertar 90 até 150%: teto (não passa de 150%).
4. Desligar (88) e ligar de novo: o volume continua onde estava
   (não volta a 100%).
5. **Regressão:** no modo pasta, 89/90 continuam controlando o volume do
   MP3 como antes; 85/86/87 no Spotify continuam pausando/trocando faixa.
- Validator result (re-run 2026-12-27, `vise/scripts/validate-luau-scripts.py
  --check`, natives from the local VISE clone): **v0.2.1 = 3 errors,
  0 warnings — exactly the same 3 pre-existing model-hash errors as v2/v3**
  (`0x96E180FBD7265F71` ×2, `0x81BDC927EE9C8D03` ×1), 88 native names.
  Validator não confere sintaxe Luau — sem binário `luau` nesta VM.

## v0.2 (2026-12-27) — media controls + Spotify auto-start + direct source shortcuts

### What changed — C++ (`src/`, version bumped 0.1.0 → 0.2.0)
- **`src/plugin.cpp`**: subscribes a new VISE event **`glspotify:cmd`**
  (handler `on_spotify_cmd`, `spotify_handle`, subscribed in init next to
  `glmusic:car`, unsubscribed in shutdown). Payload `{"cmd":"pause"|
  "next"|"prev"}` → sends the matching Windows media key with `SendInput`
  (`VK_MEDIA_PLAY_PAUSE` / `VK_MEDIA_NEXT_TRACK` / `VK_MEDIA_PREV_TRACK`,
  key-down + key-up with `KEYEVENTF_EXTENDEDKEY`); the Spotify desktop app
  obeys it. `"pause"` toggles play/pause. Gated on `car.active` so a stray
  event cannot toggle the user's Spotify while the box source is off. Every
  command is logged (`spotifybox: media key ... enviada (2/2)`). New
  `json_str()` helper (string fields; `json_int()` only did integers).
  `activate()` now calls `capture.ensure_spotify_running()` before starting
  the capture (see below). Version strings bumped to 0.2.0.
- **`src/capture.h/.cpp`**: new `SpotifyCapture::ensure_spotify_running()` —
  if no Spotify.exe root process exists, tries to open Spotify via its
  `"spotify:"` URI with `ShellExecuteW(..., SW_SHOWNOACTIVATE)` (no focus
  steal from the game) and logs the result (`spotifybox: abrir Spotify ok`
  / `FALHOU`). Never fatal: the capture thread keeps retrying every 2 s
  (`thread_main`) if Spotify is not running yet.
- **`src/log.cpp`**: log header now says `v0.2 start`.
- **`CMakeLists.txt`**: project version 0.2.0; links **`shell32`** (for
  `ShellExecuteW`).

### What changed — `.luau` v3 (`GraveLivre-v3-draft.luau`, v0.2 patch)
- **Media controls on 85/86/87 — labels already match:** with `spotifyBox`
  active, 85 "Tocar ou pausar" → `glspotify:cmd {cmd="pause"}`,
  86 "Faixa anterior" → `{cmd="prev"}`, 87 "Próxima faixa" → `{cmd="next"}`,
  each with a `say()` confirmation; the handler returns early so the folder
  player is not triggered. In folder mode 85–87 behave exactly as before.
- **What 85–87 used to do in Spotify mode changed (deliberate, see note):**
  in v3 they turned Spotify mode off. That job now belongs to **88 "Parar"**
  (`musicStop()`), which already cleared `spotifyBox` — nothing is lost.
  The change was forced: there is **no free menu number** (verified against
  `LivreAuto.asi` labels + `.luau` routing — every number 0–205 is taken,
  including 159, which duplicates 149's depth+), and menu labels/numbers
  live in compiled `LivreAuto.asi`, so the `.luau` cannot create new items.
- **Direct source shortcuts (addendum):** "Tocar MP3 da pasta" already
  exists as item **113** ("Músicas da pasta" — direct, clears Spotify/radio).
  "Tocar Spotify na caixa" has **no separate item**: the only path is the
  **114 cycle** (max 2 presses from Pasta: Pasta → Rádio → Spotify). A true
  separate item needs a `LivreAuto.asi` menu change (no source available).
  Unverified candidate for a future direct item: **159** (currently a
  duplicate of 149's depth+ — see `CLEANUP-PROPOSAL.md` P1).
- **114 cycle unchanged** (Rádio → Spotify → Pasta). 113/115 unchanged.
- Validator result (re-run 2026-12-27, `vise/scripts/validate-luau-scripts.py
  --check`, natives from the local VISE clone — `/tmp/natives.json` and
  `~/workspace/vodka/tools/` no longer exist on this VM): **v0.2 = 3 errors,
  0 warnings — exactly the same 3 pre-existing model-hash errors as v2/v3**
  (`0x96E180FBD7265F71` ×2, `0x81BDC927EE9C8D03` ×1). No new errors, no new
  native names (88, same as v3). The validator checks native names/hashes
  only, **not Luau syntax** — no `luau` binary exists on this Linux VM, so
  syntax must be checked on Windows (or by VISE at first load, via
  `vise.log`).

### Menu cleanup analysis (no deletions made)
- `CLEANUP-PROPOSAL.md`: full inventory of every menu item (n, label from
  `LivreAuto.asi` UTF-16 strings, what it does) + **9 proposals, 7 items
  actually removable** (P1: 159 duplicate of 149; P2: 12 no-op; P3: 89–92
  folder-only, dead in Spotify mode; P4: the "Rádio do carro" leg of the
  114 cycle) and 5 simplify/merge/rename groups (P5–P9). Nothing was
  removed — every line needs Juan's approval first. Key constraint
  documented there: deleting a `.luau` handler does **not** remove the
  button from the screen (that needs a `LivreAuto.asi` rebuild).

### How to test v0.2 (on Juan's PC, after a green Actions build)
1. Build via GitHub Actions as before; download the artifact; copy the new
   `.asi` (+ unchanged `.ini`) to `plugins/` and the v3 `.luau` to `scripts/`
   with the game closed.
2. **Auto-start:** close Spotify completely, enter the game, put the box in,
   select "Spotify na caixa" (114 cycle) — Spotify should open by itself
   within a few seconds and start capturing (log: `abrir Spotify ok`).
   If it does not open, start Spotify manually — capture retries every 2 s.
3. **Media controls:** with Spotify playing in the box, press 85 "Tocar ou
   pausar" (music pauses/resumes), 87 "Próxima faixa" (next song),
   86 "Faixa anterior" (previous song). Check the log for
   `spotifybox: media key ... enviada (2/2)` and that the bass/sound follows.
4. **Off switch:** 88 "Parar" must turn Spotify mode off (as before);
   113 must jump straight back to folder MP3s.
5. **Regression:** folder MP3s (85–87) and the 114 cycle must behave exactly
   as in v0.1.1 when the source is not Spotify.
- **Not yet tested in-game:** everything in this section (media keys,
  auto-start, 85–87 repurposing, 114/113 shortcuts). Nothing here was
  compiled — no Windows/VS on this VM; the build is via GitHub Actions.


## What was implemented (this folder, 2026-12-26/27)

Complete C++20 VISE plugin source in `src/` (~1,800 lines):

| File | What it does |
|---|---|
| `src/plugin.cpp` | `vise_plugin_init` / `vise_plugin_shutdown` (ABI 1.10, `vise.hpp` Host wrapper), subscribes `glmusic:car`, registers the tick watchdog, owns the audio thread, emits `glmusic:beat` (from the tick thread) and `glmusic:status`. |
| `src/capture.h/.cpp` | WASAPI process-loopback capture of Spotify desktop: root-PID search (Toolhelp32), `ActivateAudioInterfaceAsync` with `PROCESS_LOOPBACK_MODE_INCLUDE_TARGET_PROCESS_TREE`, 7.1 float first (front pair only) with stereo fallback, event-driven `GetBuffer`, Spotify mixer lowered to 0.0001 with gain x10000, original volume saved to `MuseSound3DBox.mixer` and restored on stop / next start (vi_radio pattern). |
| `src/dsp.h/.cpp` | Spatial DSP from `glmusic:car`: distance gain `(1-d/35)²`, lid low-pass (600 Hz closed → 2300 Hz open), rear muffling, constant-power pan, point-source mono fold, interaural delay ≤ 0.65 ms, ~40 ms glide, RMS levelling (0.55–1.45), limiter 0.94. |
| `src/beat.h/.cpp` | Bass envelope: 120 Hz low-pass on the pre-DSP mono, decaying peak → `{"bass":0..10000,"wave":0..20000}`, throttled to one emission per 45 ms. |
| `src/output.h/.cpp` | WinMM `waveOut`, 48 kHz stereo 16-bit, 4 × 480-frame (10 ms) blocks, cold ramp 160 ms / warm ramp 40 ms, silence on underrun, `waveOutReset` on stop. |
| `src/common.h`, `src/ring.cpp` | `CarParams`/`CarState`, `Config`, lock-protected ring buffer (drops oldest on overflow so audio stays live). |
| `src/log.h/.cpp`, `src/config.h/.cpp` | `MuseSound3DBox.log` next to the DLL; `MuseSound3DBox.ini` via `GetPrivateProfile*` with clamped defaults. |
| `CMakeLists.txt` | Windows x64 only (refuses to configure elsewhere), `find_package(VISE)`, links `vise::sdk_cpp winmm ole32 uuid`, output `MuseSound3DBox.asi`, copies the sample `.ini` next to it. |
| `MuseSound3DBox.ini` | Sample config (Range, cutoffs, volumes, MixerLevel, Log, RingMs, PrerollMs). |
| `GraveLivre-v3-draft.luau` | Draft patch v3 on top of the v2 file in `~/workspace/your_files/GraveLivre.luau` (that file was **not** modified). See below. |

## Luau v3 draft — what changed vs v2 (diff verified)

- New flag `spotifyBox` (nil by default); source uses `musicCar`, so
  `spatial()` / `folderBeat()` / link (93) / sensor keep working unchanged.
- Menu **114 becomes a 3-state cycle**: Rádio do carro → Spotify na caixa →
  Somente pasta. (No free menu number exists: 85–96 and 113–115 are all in
  use, 116–143 are doors/fit. This is a deliberate UX change — tell Juan
  the 2nd press on 114 is the new source.)
- **cmd 9 marker (design correction vs PLAN.md §2.4):** the PLAN assumed
  the plugin could reuse `glmusic:car` as-is, but that event is also how
  the folder-MP3 player is driven (cmd 0 every 45 ms). Without a marker
  the Spotify plugin could not tell folder frames from Spotify frames and
  would play over the MP3s. The v3 draft therefore makes `spatial()` emit
  `cmd=9` instead of `cmd=0` while `spotifyBox` is active; the plugin
  activates only on cmd 9, ignores cmd 0, keeps state on cmd 5–8, and
  stops on cmd 4. Folder commands 85–87 and 89–92 are guarded while
  `spotifyBox` is active; `musicStop()` / 113 clear the flag; 115
  (Diagnóstico) reports the Spotify source.
- Validator result (run 2026-12-27, `vise/scripts/validate-luau-scripts.py
  --check`): **v3 = 3 errors, 0 warnings — exactly the same 3 pre-existing
  model-hash errors as v2** (`0x96E180FBD7265F71`, `0x81BDC927EE9C8D03`).
  No new errors, no new native names (native-name count 87 → 88 is one
  extra reference to the already-used `ENTITY::GET_ENTITY_MODEL`).
  The validator checks native names/hashes only, **not Luau syntax** —
  no `luau`/`luau-analyze` binary exists on this Linux VM, so syntax must
  be checked on Windows (or by VISE at first load, via `vise.log`).

## What is still unimplemented / stubbed

- **No build was attempted here** (Linux VM: no MSVC, no Windows SDK, no
  MinGW; cloned repos were not built or executed, per the task). The code
  is written to compile against VISE ABI 1.10, but that is unverified —
  expect first-build errors (header paths, WRL/COM details, `vise.hpp`
  API drift) and fix them on Windows.
- **No in-game test.** Latency, actual Spotify capture level, DSP
  tuning (cutoffs, RMS target), and the cmd-9 handshake are all
  unproven until Juan's test (§4 of PLAN.md).
- **GSMTC play/pause — DONE in v0.2** (PLAN §2.1): menu 85/86/87 send
  media keys via the new `glspotify:cmd` event; see the v0.2 section above.
  Untested in-game.
- **No vi_radio detection:** the plugin only logs the instruction to
  disable `vi_radio.asi` during the test; it cannot detect whether it is
  loaded. Double audio (cabin + box) is still possible if Juan forgets.
- **No XAudio2 output** (v0.1 uses WinMM `waveOut`, like GraveLivreMusic).
- **COM refcounting in `capture.cpp` (`Activation` handler):** written
  from the Custom Radio pattern but not exercised — verify with the
  offline host + a real Spotify session; a leak there would keep the
  loopback client alive after stop.
- `IAudioClient::Initialize` can only be called once per client: if the
  7.1 layout fails, `open_loopback()` returns false and the thread
  retries from a fresh activation (documented in the code). On a stereo-
  only device this adds a ~2 s retry on every start — acceptable for v0.1,
  worth smoothing in v0.2.

## Known risks carried over from PLAN.md §3

Latency ~100–300 ms (WASAPI + ring + waveOut); beat is taken from the
same PCM as the box output so pulse and sound share the delay. Spotify
stays at 0.0001 in the mixer if the game crashes mid-test — the mixer
file restores it on the next start. No game-memory hooks, so a plugin
fault should not crash the game, but the audio thread must never block
the VISE tick (it does not call any VISE function except via the queued
beat payload).

## Exact next step (on Windows)

1. Follow `README-BUILD.md` §2–3: build Release x64, `dumpbin /exports`
   (only `vise_plugin_init` / `vise_plugin_shutdown`), offline host test.
2. Fix compile errors, re-run the validator on the v3 draft
   (README-BUILD.md §4).
3. Only then assemble the test package (README-BUILD.md §5) and run
   PLAN.md §4 with Juan, collecting `MuseSound3DBox.log` + `vise.log`.

## v0.2.2 — volume dentro/fora do carro equilibrado (2026-12-27)
- Pedido do Juan: o volume dentro do carro ficava muito mais alto que fora; ao entrar/sair, o som pulava.
- Causa: `compute_targets()` em `src/dsp.cpp` usava ganho fixo 1.0 dentro do carro e `(1-d/35)^2` fora (ex.: 0.30 a 12 m fora -> 1.00 dentro).
- Correção: uma só lei de ganho para dentro e fora — falloff por distância + pan de potência constante. Dentro só mantém sem abafamento (cutoff 20000, dry 1.0, point 0.0). `InteriorVolume`/`ExteriorVolume` do .ini continuam escalando cada lado.
- Inclui tudo da v0.2.1 (volume 89/90 no modo Spotify). Versão 0.2.2 (`log.cpp`, `CMakeLists.txt`); o log começa com `v0.2.2 start`.
- Não testado em jogo aqui. Teste: ficar a 2 m da caixa fora do carro, entrar no carro — o volume deve ficar parecido, sem pulo.
