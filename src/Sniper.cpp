#include "Sniper.hpp"

#include "Game.hpp"
#include "Projectile.hpp"
#include "Utilities.hpp"

Sniper::Sniper(sf::Vector2f pos, float hpMultiplier, float speedMultiplier)
    : Enemy(EnemyType::Sniper, pos, 60.f * hpMultiplier, 1.2f * speedMultiplier,
            20.f, 15) {}

void Sniper::update(Game& game, float dt) {
  if (dead()) return;
  if (m_attackCooldown > 0.f) m_attackCooldown -= dt;
  const float dist = util::distance(m_position, game.player().position());
  if (dist <= m_detection) {
    if (dist > 8.f) moveToward(game, game.player().position(), m_speed, dt);
    if (m_attackCooldown <= 0.f && canSeePlayer(game)) {
      sf::Vector2f dir =
          util::normalize({game.player().position().x - m_position.x,
                           game.player().position().y - m_position.y});
      game.addProjectile(
          Projectile(m_position + dir * 0.45f, dir, 10.f,
                     25.f * game.difficultySettings().enemyDamageMultiplier,
                     ProjectileOwner::Enemy, sf::Color(190, 90, 255), 0.11f));
      m_attackCooldown = 2.5f;
    }
  }
  separateFromOthers(game, dt);
}
