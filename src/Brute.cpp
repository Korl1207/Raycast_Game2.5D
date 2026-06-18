#include "Brute.hpp"
#include "Game.hpp"
#include "Utilities.hpp"

Brute::Brute(sf::Vector2f pos, float hpMultiplier, float speedMultiplier)
    : Enemy(EnemyType::Brute, pos, 300.f * hpMultiplier, 1.8f * speedMultiplier, 15.f, 30) {
    m_radius = 0.48f;
}

void Brute::update(Game& game, float dt) {
    if (dead()) return;
    if (m_attackCooldown > 0.f) m_attackCooldown -= dt;
    if (m_chargeCooldown > 0.f) m_chargeCooldown -= dt;
    if (m_stunTimer > 0.f) {
        m_stunTimer -= dt;
        return;
    }

    const float dist = util::distance(m_position, game.player().position());

    if (m_charging) {
        m_chargeTimer -= dt;
        sf::Vector2f next = m_position + m_chargeDir * 6.f * dt;
        if (game.map().isBlockedCircle(next, m_radius)) {
            m_charging = false;
            m_stunTimer = 1.f;
            m_chargeCooldown = 4.f;
            game.addExplosion(m_position, sf::Color(210, 60, 60), 0.6f, 0.2f);
            return;
        }
        if (dist > 10.f || m_chargeTimer <= 0.f) {
            m_charging = false;
            m_chargeCooldown = 3.f;
            return;
        }
        m_position = next;
        if (util::distance(m_position, game.player().position()) <= 1.5f) {
            game.damagePlayer(30.f * game.difficultySettings().enemyDamageMultiplier);
            m_charging = false;
            m_chargeCooldown = 4.f;
            game.addExplosion(m_position, sf::Color(255, 90, 40), 1.5f, 0.2f);
        }
        return;
    }

    if (dist <= m_detection) {
        if (dist >= 5.f && dist <= 8.f && m_chargeCooldown <= 0.f && canSeePlayer(game)) {
            m_charging = true;
            m_chargeTimer = 2.f;
            m_chargeDir = util::normalize({game.player().position().x - m_position.x, game.player().position().y - m_position.y});
            return;
        }

        moveToward(game, game.player().position(), m_speed, dt);
        if (dist <= 12.f && m_attackCooldown <= 0.f && canSeePlayer(game)) {
            game.damagePlayer(4.f * game.difficultySettings().enemyDamageMultiplier);
            game.addLine(m_position, game.player().position(), sf::Color(255, 70, 50), 0.04f, 1.3f);
            m_attackCooldown = 0.125f;
        }
    }
    separateFromOthers(game, dt);
}
