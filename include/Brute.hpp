#pragma once

#include "Enemy.hpp"

class Brute : public Enemy {
public:
    Brute(sf::Vector2f pos, float hpMultiplier, float speedMultiplier);
    void update(Game& game, float dt) override;
    std::string name() const override { return "Brute"; }
    sf::Color color() const override { return sf::Color(210, 60, 60); }

private:
    bool m_charging = false;
    float m_chargeTimer = 0.f;
    float m_stunTimer = 0.f;
    float m_chargeCooldown = 0.f;
    sf::Vector2f m_chargeDir{0.f, 0.f};
};
