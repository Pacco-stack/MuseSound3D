// menu_f6.h — v0.3.10: decisão pura do bind F4→F6 (ms3d:menu).
//
// O .luau v5.9 emite {"open":1} quando o menu abre e {"open":0} quando
// fecha, SÓ na transição — em TABELA (v0.3.10). A v5.8 emitia uma STRING
// ('{"open":1}') e o host entregava o literal JSON escapado
// ("{\"open\":1}"), que esta função rejeita (o needle "open" nunca casa)
// — foi por isso que o teste em jogo da v0.3.9 nunca soltou o cursor.
// A forma em string continua sendo rejeitada de propósito (o fix é o
// emit em tabela); a forma em tabela é a única válida. O plugin manda o
// F6 via SendInput nos dois casos (ao abrir, o F6 do VISE libera o
// cursor no jogo; ao fechar, o cursor volta — se o F6 for toggle; se for
// só soltar, o envio é inofensivo). Mesmo mecanismo do AutoHotkey, de
// dentro do plugin.
//
// Função pura e testável (smoke/test_0310.cpp): não depende do host nem
// de nenhum estado do plugin — só do payload.
#pragma once

#include <cstdlib>
#include <string_view>

namespace ms3d {

// Decisão do ms3d:menu. Retorna:
//   1  — menu abriu  (mandar F6: cursor livre)
//   0  — menu fechou (mandar F6: cursor volta)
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
