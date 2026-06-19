#pragma once

#include <SFML/Graphics.hpp>
#include <array>
#include <vector>
#include "Map.hpp"
#include "Pickup.hpp"
#include "Enemy.hpp"
#include "Projectile.hpp"

class Player;

struct LineVisual {
    enum class Kind {
        Bullet,
        Laser,
        Rail
    };

    sf::Vector2f a;
    sf::Vector2f b;
    sf::Color color;
    float timeLeft = 0.f;
    float totalTime = 0.f;
    float thickness = 2.f;
    Kind kind = Kind::Bullet;
};

struct ExplosionVisual {
    sf::Vector2f pos;
    sf::Color color;
    float radius = 0.4f;
    float timeLeft = 0.f;
};

class Renderer {
public:
    Renderer();
    void draw(sf::RenderWindow& window,
              const Map& map,
              const Player& player,
              const std::vector<Enemy*>& enemies,
              const std::vector<Pickup>& pickups,
              const std::vector<Projectile>& projectiles,
              const std::vector<LineVisual>& lines,
              const std::vector<ExplosionVisual>& explosions);

private:
    struct Billboard {
        sf::Vector2f pos;
        const sf::Texture* texture = nullptr;
        sf::Color color = sf::Color::White;
        float radius = 0.35f;
        float height = 1.f;
        float distSq = 0.f;
        bool additive = false;
    };

    void loadTextures();
    const sf::Texture* wallTextureFor(int tileX, int tileY) const;
    const sf::Texture* pickupTextureFor(PickupType type) const;
    const sf::Texture* enemyTextureFor(EnemyType type) const;
    const sf::Texture* projectileTextureFor(const Projectile& projectile) const;
    const sf::Texture* explosionTextureFor(const ExplosionVisual& explosion) const;

    void drawRaycastWalls(sf::RenderWindow& window, const Map& map, const Player& player);
    void drawBillboards(sf::RenderWindow& window, const Player& player, std::vector<Billboard>& sprites);
    void drawWorldLine(sf::RenderWindow& window, const Player& player, const LineVisual& line);
    bool projectPoint(const Player& player, sf::Vector2f point, float& screenX, float& depth) const;

    std::vector<float> m_zBuffer;
    bool m_loaded = false;

    std::array<sf::Texture, 3> m_wallTextures;
    sf::Texture m_floorTexture;
    sf::Texture m_ceilingTexture;
    sf::Texture m_skyTexture;

    sf::Texture m_enemyGrunt;
    sf::Texture m_enemySniper;
    sf::Texture m_enemyBrute;

    sf::Texture m_pickupHealth;
    sf::Texture m_pickupRifleAmmo;
    sf::Texture m_pickupLaser;
    sf::Texture m_pickupRailgun;
    sf::Texture m_pickupPlasma;

    sf::Texture m_projectilePlasma;
    sf::Texture m_projectileSniper;
    sf::Texture m_explosionPlasma;
    sf::Texture m_explosionRail;
};
