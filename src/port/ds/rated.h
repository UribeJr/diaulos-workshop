// What the battle calculation gets (Duel.java)
#pragma once
#include <nlohmann/json.hpp>

#include "panel.h"

namespace Ds {
// A Duel.Fighter: [species, level, item, stats, moves]. places: with the empty places in between
inline nlohmann::json Rated(const DsRated& r, bool places = false) {
    using Json = nlohmann::json;
    Json moves = Json::array();
    for (const DsRatedMove& m : r.moves) {
        if (places || m.number != 0) moves.push_back(Json::array({ m.type, m.power, m.accuracy, m.physical, m.effect, m.chance, m.number }));
    }
    return Json::array({ r.species, r.level, r.item, r.stats, std::move(moves) });
}

// A Duel.Position, read by BattleHints.java; empty while there is nothing to advise
inline nlohmann::json Fight(const DsFight& f) {
    using Json = nlohmann::json;
    Json all = Json::array();
    if (!f.on) return all;
    for (int side = 0; side < 2; ++side) {
        Json mons = Json::array();
        for (int i = 0; i < f.count[side]; ++i) {
            const DsFighter& m = f.mons[side][i];
            mons.push_back(Json::array({ Rated(m.rated, true), m.types, m.hp, m.status, m.poison, m.substitute, m.pp, m.stages,
                                         m.last, m.disabled, m.encored, m.charging, m.locked, m.count, m.protects, m.perish,
                                         m.gender, m.flags }));
        }
        all.push_back(std::move(mons));
    }
    for (int value : { int(f.replacing), int(f.passing), int(f.held), int(f.weather), int(f.weatherFor), int(f.hidden) }) all.push_back(value);
    for (int side = 0; side < 2; ++side) {
        all.push_back(Json::array({ f.reflect[side], f.screen[side], f.safeguard[side], f.spikes[side], f.future[side], f.futureDamage[side] }));
    }
    return all;
}
} // namespace Ds
