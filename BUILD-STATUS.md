# MuseSound3DBox — BUILD-STATUS.md

**Renomeado 2026-12-28 (Juan): o plugin agora se chama MuseSound3DBox**
(antes GraveLivreSpotifyBox). Arquivos renomeados: `MuseSound3DBox.asi`,
`.ini`, `.log`, `.mixer`, `.diag`. O nome do repositório no GitHub
(Pacco-stack/MuseSound3D) NÃO mudou — só o plugin. O protocolo com o
`.luau` era `glmusic:car`, `glspotify:cmd`, `glmusic:beat` até a v0.2.3;
**a v0.3.0 mudou o protocolo para `ms3d:*`** (ver seção v0.3.0 abaixo)
— `.asi` v0.3.0 só funciona com o `.luau` v5, e vice-versa.

**Status: v0.3.5 source complete, NOT built, NOT tested in-game. Do not
install this on Juan's PC yet — the Windows build + offline test
(README-BUILD.md §2–3) must pass first. A v0.3.5 supersede a v0.3.4:
subir o zip v0.3.5, não o v0.3.4.**
**v0.1.1 was built via GitHub Actions and tested in-game by Juan
(2026-12-27): Spotify plays from the box in the truck bed, no stutter,
good quality ("ficou otimo"). The v0.2–v0.2.3 changes below are untested.**

## v0.3.5 (2026-12-28) — Fase 3.5

**Motivo:** o Juan testou o plugin v0.3.4 + `.luau` v5.4 no jogo (log
`vise-383cd261.log`, 1053 linhas) e achou 4 problemas (3 regressões da
v0.3.4 + a tecla indo para o YouTube) → plugin **0.3.5** + `.luau`
**v5.5** (3.789 linhas). Protocolo `ms3d:*` estendido: evento novo
`ms3d:notice` (aviso de uma linha para o menu, via `say()`). Log:
`MuseSound3DBox v0.3.5 start`. Artefato:
`MuseSound3DBox-v0.3.5-windows-x64`. Verificado nesta VM: `.luau`
`luau-compile 0.751 --only-parse` OK, validador VISE com os mesmos 3
erros pré-existentes de model-hash e 0 warnings, C++ 10/10, smoke test
MP3/DSP **103/103** (10 checks novos da decisão do retry do play + 7 do
payload JSON de status, validados com `python json.loads` — incluindo o
controle negativo: o payload da v0.3.4 é rejeitado pelo parser).

- **(1) "a opção pausar sumiu" — CAUSA RAIZ (plugin):** o `ms3d:status`
  da v0.3.4 era montado com UM NÍVEL A MAIS de escape
  (`"{\\\"text\\\":\\\""` → valor `{\"text\":\"...\"}` — JSON INVÁLIDO) e
  o host descartou TODOS os status (48x "ms3d:status dropped" no log);
  `S.box_sounding` nunca atualizou e o botão único nunca virou
  "Pausar". Fix: o payload agora é montado em `src/status_payload.h`
  (mesma forma da v0.3.3, mais `sounding`/`audio`), testado pelo smoke
  test com `json.loads` de verdade. O `ms3d:beat` nunca teve o problema
  (0 drops no log — o formato dele estava certo).
- **(2) "o w e s desativaram com o menu aberto" — REGRESSÃO da v0.3.4
  (só .luau):** o `SET_INPUT_EXCLUSIVE` (novo na v5.4) travou o W/S ao
  dirigir — o exclusivo deixa passar UM controle por grupo (a última
  chamada vence); chamar para 121 controles × 3 grupos travou tudo o
  mais. A hipótese "se for frame-scoped é inofensivo" está REFUTADA. O
  trainer do VISE nem usa `SET_INPUT_EXCLUSIVE` — só
  `DISABLE_CONTROL_ACTION` (grupo 0). Fix: a trava VOLTA à forma da
  v5.3 — grupos `{0,2}`, só `DISABLE_CONTROL_ACTION`, mesmos 121
  controles (verificado: `INPUT_MOVE_*`, `INPUT_VEH_ACCELERATE`,
  `INPUT_VEH_BRAKE`, `INPUT_ENTER` e `INPUT_VEH_EXIT` NÃO estão na
  lista). O diagnóstico das 11 sondas continua (0x com o menu aberto,
  28x com o menu fechado no teste v0.3.4 — prova que o disable segura os
  11 controles probados). O vazamento original (setas/Enter/Backspace
  ainda agindo) NÃO foi resolvido aqui — a próxima tentativa é a trava
  no lado do plugin (host tick), no lote seguinte.
- **(3) "aonde seleciona o spotify controlou o youtube do navegador e
  nao iniciou o spotify" — CAUSA RAIZ (plugin):** a tecla global
  `VK_MEDIA_PLAY_PAUSE` vai para a sessão de mídia ATIVA do Windows (o
  YouTube), não para o Spotify — e a guarda da v0.3.2 só verifica se o
  Spotify está RODANDO (estava, pausado em segundo plano). Log: play
  enviado 4x, retries 1/3, 2/3, 3/3, "sem resposta apos 3 tentativas",
  nenhum áudio; cada retry alternava o YouTube. Fix: a tecla agora vai
  DIRETO na janela do Spotify (`WM_APPCOMMAND` — Win32 puro, sem WinRT)
  e só cai para a tecla global se não houver janela do Spotify; o retry
  do tick só existe no COLD-START (Spotify iniciando) — no caso quente,
  sem áudio após 5 s, desiste e AVISA no menu (`ms3d:notice`: "Spotify
  nao respondeu - pause a midia do navegador e aperte Tocar de novo").
  SMTC reavaliado e NÃO implementado (ver `spotify_cmd.h`: ~250 linhas
  de ABI WinRT impossíveis de compilar/testar nesta VM; não implementar
  pela metade) — fica para uma fase futura (Play/Pause absoluto + nome
  da faixa), com ambiente Windows.
- **(4) "os graves pararam tmb" — CONSEQUÊNCIA de (3):** sem áudio do
  Spotify não há beat, sem beat não há pulso de grave. Não é bug
  separado — resolve quando (3) for corrigido e o botão voltar a
  funcionar (fix 1). O MP3 também depende do botão Tocar ("MP3 na caixa
  ATIVO (use Tocar para iniciar)" no log) — depois do fix 1 o Tocar do
  MP3 inicia a faixa e o rótulo reflete o estado real.
- **Mantido da v0.3.4 (sem regressão):** flag autoritativo, discriminador
  de frescor 0,25 s, botão único com rótulo dinâmico, carência 5 s +
  retry no cold-start, debounce 1 s só na tecla, diagnóstico das 11
  sondas, não-mandar-tecla-para-outra-sessão quando o Spotify não está
  rodando. O gate v0.3.4 funciona quando o áudio flui (log v0.3.4:
  "play nao enviada (Spotify ja esta tocando, audio ha 0.0 s — caixa
  desmutada, sem tecla)").
- **Menor:** init do plugin agora diz "use o .luau v5.5".

### How to test v0.3.5 (on Juan's PC, after a green Actions build)

Install `.asi` + `.ini` in `plugins/`, `.luau` v5.5 in `scripts/`
(replace BOTH). Log must start `MuseSound3DBox v0.3.5 start`. Testar:
(1) com o menu ABERTO (F4) e dirigindo: W/S aceleram/freiam normal;
setas/Enter/Backspace não podem interferir no jogo (vazamento original
ainda em aberto — se agir, anotar o que agiu); WASD anda normal com o
menu aberto; (2) Spotify tocando → Pausar: o botão vira "Tocar" e a
caixa fica muda; Tocar: volta a tocar e o botão vira "Pausar" (o rótulo
agora reflete o estado real); (3) com o YouTube aberto no navegador
(pausado ou tocando) e o Spotify pausado: apertar Tocar no menu — a
música do Spotify tem que começar SEM mexer no YouTube; se o Spotify
não responder, o menu avisa "Spotify nao respondeu - pause a midia do
navegador e aperte Tocar de novo" e NÃO martela a tecla; (4) Spotify
fechado: apertar Tocar abre o app e a música começa sozinha (cold-start
com retry); (5) MP3 (Pendrive): Tocar inicia a faixa e o botão vira
"Pausar"; (6) sem regressão: LED, passo de movimento, tampa, volume,
faixas, graves pulsando com o beat.

## v0.3.4 (2026-12-28) — Fase 3.4

**Motivo:** o Juan testou o plugin v0.3.3 + `.luau` v5.3 no jogo (log
`vise-1ade4ef3.log`, 2085 linhas) e aprovou LED e passo de movimento,
mas 2 problemas persistiram → plugin **0.3.4** + `.luau` **v5.4** (3.770
linhas). Protocolo `ms3d:*` estendido: `ms3d:status` agora manda
`sounding` (1 = a caixa soa de verdade) e `audio` (1 = áudio fluindo)
além de `text`. Log: `MuseSound3DBox v0.3.4 start`. Artefato:
`MuseSound3DBox-v0.3.4-windows-x64`. Verificado nesta VM: `.luau`
`luau-compile 0.751 --only-parse` OK, validador VISE com os mesmos 3
erros pré-existentes de model-hash e 0 warnings, C++ 10/10, smoke test
MP3/DSP **86/86** (14 checks novos da decisão do gate Spotify).

- **(1) Tocar/Pausar não funcionava no primeiro aperto — CAUSA RAIZ
  (plugin + .luau):** o log v0.3.3 mostra o Juan apertando "Tocar" 10x
  seguidas (linhas 1314–1336), TODAS recusadas — "media key play nao
  enviada (Spotify ja esta tocando, audio ha 0.0 s)". O gate antigo
  recusava o "play" quando o áudio fluía (`seconds_since_audio() < 2 s`),
  MAS o flag `spotify_paused_` (que deixa a caixa muda) só virava quando
  a tecla era de fato enviada. Quando o toggle cego VK_MEDIA_PLAY_PAUSE
  dessincronizava (o "Pausar" do menu RESUMIU o Spotify em vez de pausar,
  ou a tecla foi para outra sessão), ficava: Spotify tocando (áudio
  fluindo) + caixa muda pelo flag — e todo "play" era recusado para
  sempre. Deadlock. E mesmo no caso normal os primeiros apertos depois de
  uma pausa eram comidos pelo gate (áudio há 1.5 s/1.7 s < 2 s). Correção:
  (a) o flag da caixa virou AUTORITÁRIO — vira ANTES de qualquer
  gate/debounce em `on_spotify_cmd` (`src/plugin.cpp`): "play" desmuta na
  hora, "pause" emudece na hora; a tecla só alinha o Spotify real.
  (b) A tecla só é enviada quando o estado real DIFERE do desejado —
  decisão pura em `src/spotify_cmd.h` (novo, `ms3d::decide_spotify_key`,
  coberta por 14 checks no smoke test), com o discriminador de frescor
  (0,25 s) no caso ambíguo do "play" após "pause": áudio fresco (chegando
  agora) = Spotify tocando de verdade → NÃO manda a tecla (só desmuta);
  áudio parado há ≥ 0,25 s = pausa real → manda a tecla. No log v0.3.3 o
  deadlock é sempre "audio ha 0.0 s" e as pausas reais são 0.3/0.6/1.5/1.7
  s — o limiar 0,25 s separa os dois. (c) O menu virou UM botão só
  ("Tocar"/"Pausar", rótulo dinâmico) que lê o estado REAL
  (`S.box_sounding`, vindo do plugin em `ms3d:status` "sounding") — não
  mais a crença local `S.playing`; o "Tocando/Pausado" do rodapé também.
  O `say()` do status só dispara quando o texto MUDA (antes, cada status
  repetia a linha). O grace de 5 s + retry (v0.3.2), o "não mandar tecla
  para outra sessão", o cancelamento da espera e o debounce de 1 s (só na
  tecla, nunca no flag) foram preservados. SMTC (Play/Pause ABSOLUTO via
  Windows) foi avaliado e NÃO implementado — exige WinRT/C++/WinRT +
  windowsapp.lib e sessão assíncrona por AppUserModelId, nada disso
  compilável nem testável nesta VM; um erro ali trava a thread do jogo. O
  sensor de áudio da captura (process-loopback só do Spotify) já dá o
  estado real com a precisão que o gate precisa. SMTC fica para uma fase
  futura (junto com o nome da faixa do Spotify).
- **(2) Trava de input continua vazando — CAUSA RAIZ EM ABERTO (só
  .luau):** a teoria D-pad/A-B da v0.3.3 NÃO se confirmou — 121 controles
  e as setas/Enter/Backspace continuam chegando no jogo (log v0.3.3:
  "trava de input disponivel: 121 controles", "trava de input ligada"
  repetido). Investigação com o SDK em mãos: a assinatura
  `"i32,u32,b->"` está certa (u32 é tipo documentado); o tick roda todo
  frame (~22–26 Hz, "script ticks: 221 in the last 10 s"); o trainer do
  VISE usa a mesma técnica; o GTA VI NÃO tem `IS_CONTROL_ENABLED`,
  `IS_DISABLED_CONTROL_JUST_PRESSED`, `DISABLE_ALL_CONTROL_ACTIONS` nem
  `DISABLE_ALL_CONTROL_ACTIONS_EXCEPT` (conferido em
  `vise_natives.hpp` — 6.829 natives, build 1.0.2.1); os 4 hashes extras
  do D-pad são inverificáveis daqui. Hipóteses restantes: (a) o disable
  não pega (nome/hash errado, grupo errado, ou o tick do .luau — script
  thread — roda DEPOIS do consumo de input do jogo no frame, então o
  disable frame-scoped chega atrasado); (b) a ação não passa pelo PAD
  (o jogo lê a tecla crua). Mudanças: LOCK_GROUPS {0,2} → {0,1,2} e
  `PAD::SET_INPUT_EXCLUSIVE` junto com `DISABLE_CONTROL_ACTION` (mesmos
  grupos/hashes, todo tick) — o exclusivo é o mecanismo RAGE para reservar
  um controle; se persistir entre frames, resolve (a); se for
  frame-scoped, é inofensivo. E um DIAGNÓSTICO que decide entre (a) e (b)
  no próximo teste: 11 sondas (`PAD::IS_CONTROL_JUST_PRESSED`, grupos 0 e
  2 — pisca/rádio/contexto/chute/celular/accept + 4 hashes do D-pad)
  rodam todo tick; com o menu fechado só contam (prova que os nomes estão
  certos); com o menu aberto cada disparo LOGA na hora ("trava diag:
  <nome> DISPAROU com a trava ligada") e a abertura do menu resume os
  contadores. Leitura: sonda disparou com o menu aberto = o disable NÃO
  pegou; nenhuma sonda disparou E o jogo agiu = a ação não passa pelo PAD
  — aí nenhum DISABLE_CONTROL_ACTION resolve e a próxima tentativa é a
  trava no lado do plugin (host tick). WASD, F, câmera e pulo continuam
  livres; Insert intocado.
- **Menor:** init do plugin agora diz "use o .luau v5.4".

### How to test v0.3.4 (on Juan's PC, after a green Actions build)

Install `.asi` + `.ini` in `plugins/`, `.luau` v5.4 in `scripts/`
(replace BOTH). Log must start `MuseSound3DBox v0.3.4 start`. Testar:
(1) Spotify tocando → Pausar uma vez → Tocar uma vez: a música volta NA
HORA, sem precisar martelar o botão; (2) com o menu aberto (F4): setas
não ligam pisca nem rádio da cabine, Enter não interage, Backspace não
chuta; WASD anda normal; F entra/sai do veículo; (3) no log, procurar as
linhas "trava diag:" — se aparecerem com o menu aberto, dizer QUAIS
nomes; se NÃO aparecerem e o jogo mesmo assim agir, dizer isso também
(é o resultado que decide a próxima correção); (4) sem regressão: LED,
passo de movimento, tampa, volume, faixas.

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
