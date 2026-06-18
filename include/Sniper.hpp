#pragma once

#include "Enemy.hpp"

class Sniper : public Enemy {
public:
    Sniper(sf::Vector2f pos, float hpMultiplier, float speedMultiplier);
    void update(Game& game, float dt) override;
    std::string name() const override { return "Sniper"; }
    sf::Color color() const override { return sf::Color(170, 80, 235); }
};
