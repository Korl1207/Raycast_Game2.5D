#include "Enemy.hpp"
#include "Collision.hpp"
#include "Game.hpp"
#include "Utilities.hpp"
#include <algorithm>

Enemy::Enemy(EnemyType type, sf::Vector2f pos, float hp, float speed, float detection, int score)
    : m_type(type), m_position(pos), m_hp(hp), m_speed(speed), m_detection(detection), m_score(score) {}

void Enemy::takeDamage(float damage) {
    m_hp = std::max(0.f, m_hp - damage);
}

bool Enemy::canSeePlayer(Game& game) const {
    return game.hasLineOfSight(m_position, game.player().position());
}

void Enemy::moveToward(Game& game, sf::Vector2f target, float speed, float dt) {
    sf::Vector2f dir = util::normalize({target.x - m_position.x, target.y - m_position.y});
    sf::Vector2f next = collision::slideMove(m_position, dir * speed * dt, m_radius, game.map());
    if (game.canEnemyMoveTo(next, m_radius, this)) m_position = next;
}

void Enemy::separateFromOthers(Game& game, float dt) {
    sf::Vector2f push{0.f, 0.f};
    for (const auto& other : game.enemies()) {
        if (other.get() == this || other->dead()) continue;
        sf::Vector2f d{m_position.x - other->position().x, m_position.y - other->position().y};
        float len = util::length(d);
        if (len > 0.001f && len < m_radius + other->radius()) push += d / len;
    }
    if (util::lengthSquared(push) > 0.001f) {
        sf::Vector2f next = collision::slideMove(m_position, util::normalize(push) * dt * 1.2f, m_radius, game.map());
        if (game.canEnemyMoveTo(next, m_radius, this)) m_position = next;
    }
}
