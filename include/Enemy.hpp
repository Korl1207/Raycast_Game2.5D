#pragma once

#include <SFML/Graphics/Color.hpp>
#include <SFML/System/Vector2.hpp>
#include <string>

class Game;

enum class EnemyType {
    Grunt,
    Sniper,
    Brute
};

class Enemy {
public:
    Enemy(EnemyType type, sf::Vector2f pos, float hp, float speed, float detection, int score);
    virtual ~Enemy() = default;

    virtual void update(Game& game, float dt) = 0;
    virtual std::string name() const = 0;
    virtual sf::Color color() const = 0;

    void takeDamage(float damage);
    bool dead() const { return m_hp <= 0.f; }
    sf::Vector2f position() const { return m_position; }
    void setPosition(sf::Vector2f p) { m_position = p; }
    float radius() const { return m_radius; }
    int scoreValue() const { return m_score; }
    EnemyType type() const { return m_type; }
    float hp() const { return m_hp; }

protected:
    bool canSeePlayer(Game& game) const;
    void moveToward(Game& game, sf::Vector2f target, float speed, float dt);
    void separateFromOthers(Game& game, float dt);

    EnemyType m_type;
    sf::Vector2f m_position;
    float m_hp;
    float m_speed;
    float m_detection;
    float m_radius = 0.38f;
    int m_score;
    float m_attackCooldown = 0.f;
};
