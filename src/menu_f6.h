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

}  // namespace ms3d
