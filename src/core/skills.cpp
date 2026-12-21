// SPDX-FileCopyrightText: 2026 Zefyro-N
// SPDX-License-Identifier: MIT
#include "skills.hpp"

#include "../config.hpp"
#include "fighter.hpp"
#include "match.hpp"

namespace jimi {

void Skill::onStart(Fighter&, Match&) {}

void Skill::onFrame(Fighter&, Match&, int) {}

std::optional<IntRect> Skill::activeBox(const Fighter& owner) const {
    const MoveData& d = data_;
    if (!d.hasMeleeBox()) return std::nullopt;
    if (!(owner.activeStartup <= owner.skillFrame &&
          owner.skillFrame < owner.activeStartup + d.active)) {
        return std::nullopt;
    }
    return owner.boxRect(d.box);
}

void Skill::onHit(Fighter& attacker, Fighter& defender, Match& match,
                  double originX, double originY) {
    const MoveData& d = data_;
    match.dealHit(attacker, defender, d.damage, d.knockback, d.hitstun, attacker.facing,
                  d.guardDrain, originX, originY, d.key, true);
}

void GroundSlamSkill::onFrame(Fighter& owner, Match& match, int frame) {
    if (frame != owner.activeStartup) return;
    const MoveData& d = data();
    (void)d;
    match.spawnEffect("shockwave",
                      owner.rect.centerX() + owner.facing * 84,
                      config::FLOOR_Y - 6,
                      18, 165.0, owner.styleId);
    match.triggerShake(10, 7.0);
}

} // namespace jimi
