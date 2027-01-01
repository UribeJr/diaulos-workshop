// A Pokémon for the battle calculation, as Duel.Fighter reads it: [species, level, item, stats, moves]
#pragma once
#include <nlohmann/json.hpp>

#include "panel.h"

namespace Ds {
inline nlohmann::json Rated(const DsRated& r) {
    using Json = nlohmann::json;
    Json moves = Json::array();
    for (const DsRatedMove& m : r.moves) {
        if (m.number != 0) moves.push_back(Json::array({ m.type, m.power, m.accuracy, m.physical, m.effect, m.chance, m.number }));
    }
    return Json::array({ r.species, r.level, r.item, r.stats, std::move(moves) });
}
} // namespace Ds
