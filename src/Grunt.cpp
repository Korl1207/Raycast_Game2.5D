#include "Grunt.hpp"
#include "Game.hpp"
#include "Utilities.hpp"

Grunt::Grunt(sf::Vector2f pos, float hpMultiplier, float speedMultiplier)
    : Enemy(EnemyType::Grunt, pos, 30.f * hpMultiplier, 2.5f * speedMultiplier, 10.f, 7) {}

void Grunt::update(Game& game, float dt) {
    if (dead()) return;
    if (m_attackCooldown > 0.f) m_attackCooldown -= dt;
    const float dist = util::distance(m_position, game.player().position());
    if (dist <= m_detection) {
        moveToward(game, game.player().position(), m_speed, dt);
        if (m_attackCooldown <= 0.f && canSeePlayer(game)) {
            game.damagePlayer(5.f * game.difficultySettings().enemyDamageMultiplier);
            game.addLine(m_position, game.player().position(), sf::Color(255, 180, 60), 0.06f, 1.5f);
            m_attackCooldown = 1.f;
        }
    }
    separateFromOthers(game, dt);
}
