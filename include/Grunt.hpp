#pragma once

#include "Enemy.hpp"

class Grunt : public Enemy {
public:
    Grunt(sf::Vector2f pos, float hpMultiplier, float speedMultiplier);
    void update(Game& game, float dt) override;
    std::string name() const override { return "Grunt"; }
    sf::Color color() const override { return sf::Color(235, 150, 70); }
};
