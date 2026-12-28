// menu_f6.h — v0.3.11: decisão pura do bind F4→Insert+F6 (ms3d:menu).
//
// O .luau v5.10 emite {"open":1} quando o menu abre e {"open":0} quando
// fecha, SÓ na transição — em TABELA (v0.3.10). A v5.8 emitia uma STRING
// ('{"open":1}') e o host entregava o literal JSON escapado
// ("{\"open\":1}"), que esta função rejeita (o needle "open" nunca casa)
// — foi por isso que o teste em jogo da v0.3.9 nunca soltou o cursor.
// A forma em string continua sendo rejeitada de propósito (o fix é o
// emit em tabela); a forma em tabela é a única válida. O plugin manda
// Insert+F6 via SendInput nos dois casos: o Insert (0x2D, tecla
// estendida) liga/desliga o overlay do núcleo — sem ele os cliques não
// chegam ao ImGui (o WndProc do overlay só alimenta o mouse quando o
// overlay está visível; o F4 não toca nisso) — e o F6 (0x75) solta/
// devolve o cursor do runner. Sem o Insert, o teste da v0.3.10 soltou
// o cursor mas nenhum clique abria nada (log vise-a6e13001.log).
// SEGURANÇA DO INSERT: o reload_key do ViceHook no PC do Juan é Scroll
// Lock (ViceHook.ini: reload_key=145), não Insert.
//
// Funções puras e testáveis (smoke/test_0311.cpp): não dependem do host
// nem de nenhum estado do plugin — só do payload.
#pragma once

#include <array>
#include <cstdlib>
#include <string_view>

namespace ms3d {

// Teclas enviadas a cada transição do menu, NESTA ORDEM: Insert primeiro
// (overlay visível — os cliques passam a chegar) e F6 depois (cursor
// livre). Vale para abrir (open=1) e fechar (open=0). Valores VK em
// decimal, sem windows.h: VK_INSERT = 0x2D = 45, VK_F6 = 0x75 = 117.
inline constexpr std::array<int, 2> kMenuKeys = {45, 117};

// Decisão do ms3d:menu. Retorna:
//   1  — menu abriu  (mandar Insert+F6: overlay visível, cursor livre)
//   0  — menu fechou (mandar Insert+F6: overlay some, cursor volta)
//  -1  — payload inválido (nada a mandar: sem campo "open", valor que
//        não é número, ou número diferente de 0/1).
// A busca é por chave, igual a json_int em plugin.cpp (sem biblioteca
// JSON no SDK). O valor é lido com strtol e tem que ser EXATAMENTE 0
// ou 1 — {"open":10} não vale como 1 (o "0" depois do "1" invalida).
inline int decide_menu_f6(std::string_view payload) {
    const std::string_view needle = "\"open\"";
    const size_t at = payload.find(needle);
    if (at == std::string_view::npos) return -1;
    const size_t colon = payload.find(':', at + needle.size());
    if (colon == std::string_view::npos) return -1;
    size_t i = colon + 1;
    while (i < payload.size() && (payload[i] == ' ' || payload[i] == '\t'))
        ++i;
    if (i >= payload.size()) return -1;
    char* end = nullptr;
    const long v = std::strtol(payload.data() + i, &end, 10);
    if (end == payload.data() + i) return -1;
    // Depois do número só pode vir fim, vírgula, espaço ou } — um
    // segundo dígito ({"open":10}) ou letra invalida.
    if (end < payload.data() + payload.size() &&
        *end != ',' && *end != '}' && *end != ' ' && *end != '\t')
        return -1;
    if (v == 1) return 1;
    if (v == 0) return 0;
    return -1;
}

// --- v0.3.14: teclas do menu com HOLD (o cursor bugava ao apertar F4
// várias vezes — log vise-4dcf6d6d.log + vídeo 8,6 s, 2026-12-28).
//
// MECANISMO (provado no fonte do VISE + no teste da v0.3.10):
// são DOIS toggles independentes por borda, sem estado absoluto —
//   (1) Insert → visible_ do overlay (core/src/dx12_imgui_overlay.cpp:
//   cada WM_KEYDOWN de Insert não-repetido chama toggle_visible(); o
//   WndProc só entrega o mouse ao ImGui com visible_ — por isso o
//   Insert existe e NÃO pode sair: sem ele o menu não é clicável,
//   provado no fonte e no teste da v0.3.10, só com F6, que soltou o
//   cursor mas NENHUM clique abriu nada);
//   (2) F6 → trava de cursor do RUNNER (vodka.exe, fonte fechada — o
//   cursor que o Juan vê é o ponteiro DO WINDOWS liberado pelo F6, NÃO
//   o do ImGui: com use_default_window=false, io.MouseDrawCursor =
//   visible_ && cursor_visible_, e cursor_visible_ nunca é setado por
//   ninguém na árvore; na v0.3.10 o cursor soltou com visible_ em
//   falso, o que só o ponteiro do SO explica).
// Até a v0.3.13 o plugin mandava os dois pulsos com hold ZERO (down+up
// no mesmo SendInput, sem espera). Um pulso de 0 ms é invisível para
// qualquer consumidor que leia o estado da tecla por AMOSTRAGEM
// (GetAsyncKeyState bit 15, "tecla pressionada AGORA"): se a amostra
// cai antes do down ou depois do up, o toggle se perde — e como os
// dois toggles consomem o mesmo fluxo por caminhos diferentes (WndProc
// por mensagem, que nunca perde; runner por caminho desconhecido),
// UM se perde e o outro não: os dois ficam dessincronizados por um,
// e o cursor fica solto com o menu fechado (ou preso com ele aberto).
// O sintoma é intermitente e piora ao apertar F4 várias vezes seguidas
// porque cada transição é mais uma chance de o pulso cair entre duas
// amostras. O log estava equilibrado (35/35, Insert 70 / F6 70) porque
// o log só conta o que o plugin ENVIOU, não o que o runner VIU.
//
// FIX: cada tecla vai com HOLD de 40 ms (down, espera, up) e intervalo
// de 20 ms entre Insert e F6. Números: um poll a 60 Hz amostra a cada
// ~16,7 ms — 40 ms garante 2+ amostras com a tecla pressionada, em
// qualquer fase; 20 ms de intervalo separa os dois toggles para o
// runner não fundi-los; 40 ms está longe dos ~500 ms do auto-repeat
// do Windows, então nenhum repeat é gerado. A ordem continua
// Insert→F6 e as teclas continuam as mesmas (kMenuKeys).
// O plano abaixo é puro e testável (smoke/test_0314.cpp): a execução
// (SendInput + Sleep) vive em plugin.cpp e segue o plano à risca.
//
// INSERT MANTIDO (pedido do Juan, 2026-12-28 20:36, "tira o insert tmb
// acredito q n seja ultil" — AVALIADO, NÃO APLICADO): tirar o Insert
// NÃO consertaria o cursor (o descompasso é do toggle do F6 no runner)
// e MATARIA os cliques (sem visible_, o WndProc não entrega o mouse ao
// ImGui; F2 está DESLIGADO na config real do núcleo; o plugin luau não
// expõe nenhuma API de visibilidade — a bridge v1 só desenha — e
// vise_core_set_menu_open só seta um flag). O conserto limpo no host
// (docs/vise-host-patch-overlay-visible.md) exporia a visibilidade
// ABSOLUTA ao plugin luau — aí sim o Insert poderia sair.
inline constexpr int kMenuKeyHoldMs = 40;  // down→up de CADA tecla
inline constexpr int kMenuKeyGapMs = 20;   // entre Insert e F6

// Um evento do plano de envio: tecla, direção, espera ANTES de enviar.
// wait_before_ms é a espera desde o evento anterior (0 no primeiro).
struct MenuKeyEvent {
    int vk;
    bool down;
    int wait_before_ms;
};

// O plano de envio de UMA transição do menu (abrir ou fechar — o
// mesmo nos dois sentidos): Insert down, hold 40 ms, Insert up,
// intervalo 20 ms, F6 down, hold 40 ms, F6 up. Total ~100 ms por
// transição (o debounce do F4 é ~300 ms, então não há pressa).
inline constexpr std::array<MenuKeyEvent, 4> menu_key_plan() noexcept
{
    return std::array<MenuKeyEvent, 4>{{
        {45, true, 0},                  // Insert down
        {45, false, kMenuKeyHoldMs},    // Insert up (hold 40 ms)
        {117, true, kMenuKeyGapMs},     // F6 down (intervalo 20 ms)
        {117, false, kMenuKeyHoldMs},   // F6 up (hold 40 ms)
    }};
}

}  // namespace ms3d
