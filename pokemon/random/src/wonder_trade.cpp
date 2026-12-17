#include "wl/pokemon/rand/wonder_trade.h"

#include <algorithm>
#include <cstdlib>
#include <string>
#include <string_view>

namespace wl::pokemon::rand {
namespace {

struct Line { std::size_t index; const char* text; };
// Un personaje: los números de sus dos Pokémon (en el orden del juego original), el mensaje ancla donde aparecen los dos
// nombres y los mensajes que los nombran.
struct Npc { int given, wanted; std::size_t anchor; std::vector<Line> lines; };

constexpr const char* kOffer = "¡Hagamos un intercambio prodigioso!\nA cambio de uno de tus Pokémon,\nte daré una sorpresa.";
constexpr const char* kDone = "¡Listo! ¡Ya está hecho!\n¡Espero que te guste la sorpresa!";
constexpr const char* kAny = "¡Elige el Pokémon que quieras!\n¡Cualquiera me vale!";
constexpr const char* kTrained = "¡El Pokémon que me intercambiaste\nse ha hecho muy fuerte!{vbe01:}\n¡Si lo ves, no lo reconoces, seguro!{vbe01:}";
constexpr const char* kProve = "¡Vamos! ¡Te voy a demostrar lo bien\nque he entrenado a tu Pokémon!{vbe01:}";

const std::vector<Npc>& npcs() {
    static const std::vector<Npc> all{
        // Petilil y Cottonee: cada edición usa uno de los dos bancos.
        {548, 546, 2, {{2, kOffer}, {4, kDone}, {5, kAny}}},
        {526, 587, 0, {{0, "¡Eh, tú! ¿Te animas a hacer un\nintercambio prodigioso?{vbe01:}\nMe das uno de tus Pokémon y yo te\ndoy otro, ¡pero es una sorpresa!"},
                       {2, "¡Oh! ¡Oooh! ¡Pero qué monada de Pokémon!{vbe01:}\n¡Espero que te guste la sorpresa que\nte llevas!"},
                       {3, kAny}}},
        {465, 226, 0, {{0, "¡Eeeh, tú!\n¿Te apetece un intercambio prodigioso?{vbe01:}\nMe das un Pokémon y a cambio te doy\notro. ¡Es una sorpresa, vamos, hombre!"},
                       {2, "¡Eeeh! El Pokémon que te he dado\nes la repera, que lo sepas.{vbe01:}\nY ya verás como hago del tuyo\ntodo un señor Pokémon, ¡vamos, hombre!"},
                       {3, "¡No, no! ¡Ni hablar del peluquín!\n¡Elige uno de tus Pokémon y punto pelota!"}}},
        {479, 132, 0, {{0, "¡Oye! ¿Te apetece un intercambio\nprodigioso?{vbe01:}\nMe das uno de tus Pokémon y yo te doy\notro por sorpresa. ¡Me haría ilusión!"},
                       {2, "¡Ay, muchas gracias!\nCuida bien del Pokémon que te doy, ¿eh?{vbe01:}\n¡Yo también voy a cuidar al que me\nhas dado, lo prometo!"},
                       {3, kAny},
                       {5, "¡Muchas gracias por haber hecho un\nintercambio prodigioso conmigo!{vbe01:}\nMe encanta no saber qué voy a recibir."}}},
        {424, 530, 4, {{4, "Oye, no sé si vas a querer...,\npero ¿te animas a hacer un intercambio\nprodigioso conmigo?"},
                       {6, "¡Mi Pokémon es muy fuerte, que lo sepas!{vbe01:}\nPor cierto, voy a entrenar bastante el\ntuyo, así que echemos un combate{vbe00:}\nla próxima vez que nos veamos, ¿vale?"},
                       {8, kTrained}, {10, kProve}}},
        {65, 450, 12, {{12, "¡Uf! ¡Ha sido genial!{vbe01:}\nOye, no es por ser pesada, pero...\n¿te animas a hacer un intercambio\nprodigioso conmigo?{vbe01:}\n¡Yo te doy un Pokémon sorpresa!\n¡Venga, vamos a intercambiar!"},
                       {14, "¡Que sepas que el Pokémon que te he\ndado es muy bueno!{vbe01:}\nPor cierto, voy a entrenar bastante el\ntuyo, así que echemos un combate{vbe00:}\nla próxima vez que nos veamos, ¿vale?"},
                       {16, kTrained}, {18, kProve}}},
    };
    return all;
}

using Raw = std::vector<std::uint16_t>;

bool contains(const Raw& text, const Raw& part) {
    return !part.empty() && std::search(text.begin(), text.end(), part.begin(), part.end()) != text.end();
}
bool contains(const Raw& text, std::string_view part) { return contains(text, wonder_chars(part)); }

}  // namespace

std::vector<std::uint16_t> wonder_chars(std::string_view text) {
    std::vector<std::uint16_t> out;
    std::string plain;
    const auto flush = [&] {
        if (plain.empty()) return;
        auto chars = to_gen5_chars(plain);
        chars.pop_back();  // sin el terminador
        out.insert(out.end(), chars.begin(), chars.end());
        plain.clear();
    };
    for (std::size_t i = 0; i < text.size();) {
        if (text[i] == '{' && i + 2 < text.size() && text[i + 1] == 'v') {
            const auto close = text.find('}', i);
            const auto colon = text.find(':', i);
            if (close != std::string_view::npos && colon != std::string_view::npos && colon < close) {
                flush();
                out.push_back(0xF000);
                out.push_back(static_cast<std::uint16_t>(std::strtoul(std::string(text.substr(i + 2, colon - i - 2)).c_str(), nullptr, 16)));
                std::vector<std::uint16_t> args;
                for (std::size_t at = colon + 1; at < close;) {
                    auto comma = text.find(',', at);
                    if (comma == std::string_view::npos || comma > close) comma = close;
                    if (comma > at) args.push_back(static_cast<std::uint16_t>(std::strtoul(std::string(text.substr(at, comma - at)).c_str(), nullptr, 10)));
                    at = comma + 1;
                }
                out.push_back(static_cast<std::uint16_t>(args.size()));
                out.insert(out.end(), args.begin(), args.end());
                i = close + 1;
                continue;
            }
        }
        plain += text[i++];
    }
    flush();
    return out;
}

int wonder_min_level(const WonderCandidate& c) {
    int level = c.stage <= 0 ? 1 : c.stage == 1 ? 16 : 32;
    if (c.bst >= 600) level = std::max(level, 50);
    else if (c.bst >= 540) level = std::max(level, 38);
    else if (c.bst >= 500) level = std::max(level, 28);
    else if (c.bst >= 450) level = std::max(level, 20);
    return std::clamp(level, 1, 100);
}

Bytes wonder_trade_table(const std::vector<WonderCandidate>& candidates, std::uint64_t key, std::uint32_t offers) {
    if (candidates.size() < 2 || candidates.size() > 4096 || !offers || (offers >> 31)) return {};
    Bytes file{'G', '5', 'W', 'T', 1, 0};
    const auto put = [&](std::uint64_t value, int bytes) {
        for (int i = 0; i < bytes; ++i) file.push_back(static_cast<std::uint8_t>(value >> (8 * i)));
    };
    put(candidates.size(), 2);
    put(offers, 4);
    put(key, 8);
    for (const auto& c : candidates) {
        if (c.species < 1 || c.species > 2047) return {};
        put(static_cast<std::uint64_t>(c.species), 2);
        put(static_cast<std::uint64_t>(wonder_min_level(c)), 1);
        put(0, 1);
    }
    return file;
}

int wonder_story_dialogues(std::vector<Bytes>& banks, const std::function<std::vector<std::uint16_t>(int)>& name,
                           std::set<std::size_t>& changed) {
    int rewritten = 0;
    for (std::size_t bank = 0; bank < banks.size(); ++bank) {
        auto messages = decode_gen5_raw(banks[bank]);
        if (messages.empty()) continue;
        bool edited = false;
        for (const auto& npc : npcs()) {
            if (npc.anchor >= messages.size() || !contains(messages[npc.anchor], name(npc.given)) ||
                !contains(messages[npc.anchor], name(npc.wanted)))
                continue;
            for (const auto& line : npc.lines) {
                if (line.index >= messages.size()) continue;
                messages[line.index] = wonder_chars(line.text);
                messages[line.index].push_back(0xFFFF);
                ++rewritten;
                edited = true;
            }
        }
        // Los amigos del Videomisor (Julián y Belinda): ofrecen un Pokémon «de otra región» cuyo nombre sale de una variable.
        // Son los mensajes de oferta (104 y 107), de agradecimiento (105 y 108) y la pregunta de confirmación (120).
        if (messages.size() > 120 && contains(messages[104], "otra región diferente") && contains(messages[107], "otra región por") &&
            contains(messages[120], "¿Quieres intercambiar a")) {
            static const std::vector<Line> friends{
                {104, "Oye, oye, {v100:0}.{vbe01:}\nHace poco viajé a otra región diferente\npor motivos de trabajo y traje de allí{vbe00:}\nun Pokémon sorpresa para ti.{vbe01:}\n¿Quieres hacer un intercambio prodigioso?\nMe da igual cuál me ofrezcas.{vbe01:}"},
                {107, "Eh, buenas, {v100:0}.{vbe01:}\nHace poco estuve en otra región por\nmotivos de trabajo y traje de allí{vbe00:}\nun Pokémon sorpresa para ti.{vbe01:}\n¿Quieres hacer un intercambio prodigioso?\nMe da igual cuál me ofrezcas.{vbe01:}"},
                {105, "¡Muchas gracias!\n¡Tu Pokémon también parece contento!{vbe01:}"},
                {108, "¡Muchas gracias!\n¡Tu Pokémon también parece contento!{vbe01:}"},
                {120, "¿Quieres hacer un intercambio\nprodigioso con {v101:2}?{vbe01:}"}};
            for (const auto& line : friends) {
                messages[line.index] = wonder_chars(line.text);
                messages[line.index].push_back(0xFFFF);
                ++rewritten;
            }
            edited = true;
        }
        if (edited) {
            banks[bank] = encode_gen5_raw(messages, banks[bank]);
            changed.insert(bank);
        }
    }
    return rewritten;
}

}  // namespace wl::pokemon::rand
