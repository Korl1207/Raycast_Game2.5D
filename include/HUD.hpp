#pragma once

#include <SFML/Graphics.hpp>
#include "EnemySpawner.hpp"
#include "Weapon.hpp"

class Player;

class HUD {
public:
    HUD();
    void setFont(const sf::Font* font);
    void draw(sf::RenderWindow& window, const Player& player, const EnemySpawner& spawner, int score);

private:
    struct Layout {
        float scale = 1.f;
        float safeX = 20.f;
        float safeY = 18.f;
        float centerX = 640.f;
        float centerY = 360.f;
        float screenW = 1280.f;
        float screenH = 720.f;
    };

    Layout makeLayout(const sf::RenderWindow& window) const;

    void loadTextures();
    const sf::Texture* currentWeaponTexture(WeaponType type) const;
    const sf::Texture* currentMuzzleTexture(WeaponType type) const;

    void drawBar(sf::RenderWindow& window,
                 sf::Vector2f pos,
                 sf::Vector2f size,
                 float value01,
                 sf::Color color,
                 sf::Color back,
                 float outlineThickness);

    void drawText(sf::RenderWindow& window,
                  const std::string& str,
                  sf::Vector2f pos,
                  unsigned size = 20,
                  sf::Color fill = sf::Color::White,
                  float outlineScale = 0.08f);

    void drawCenteredText(sf::RenderWindow& window,
                          const std::string& str,
                          sf::Vector2f center,
                          unsigned size,
                          sf::Color fill,
                          float outlineScale = 0.09f);

    void drawIcon(sf::RenderWindow& window,
                  const sf::Texture& tex,
                  sf::Vector2f center,
                  float size);

    void drawMuzzleFlash(sf::RenderWindow& window,
                         WeaponType type,
                         const sf::Texture& texture,
                         sf::Vector2f weaponBase,
                         float targetWeaponHeight,
                         float alpha01,
                         float scale);

    std::string weaponDisplayName(WeaponType type) const;

    const sf::Font* m_font = nullptr;
    bool m_loaded = false;

    sf::Texture m_crosshair;
    sf::Texture m_iconHp;
    sf::Texture m_iconShield;
    sf::Texture m_iconAmmo;
    sf::Texture m_iconScore;
    sf::Texture m_iconWave;

    sf::Texture m_weaponRifle;
    sf::Texture m_weaponLaser;
    sf::Texture m_weaponRail;
    sf::Texture m_weaponPlasma;

    sf::Texture m_muzzleRifle;
    sf::Texture m_muzzleLaser;
    sf::Texture m_muzzleRail;
    sf::Texture m_muzzlePlasma;
};
