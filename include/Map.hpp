#pragma once

#include <SFML/System/Vector2.hpp>
#include <string>
#include <vector>

class Map {
public:
    struct Marker {
        char type{};
        sf::Vector2f pos{};
    };

    struct RayHit {
        bool hit = false;
        sf::Vector2f point{};
        float distance = 0.f;
        int tileX = 0;
        int tileY = 0;
        bool side = false;
    };

    bool loadFromFile(const std::string& path, std::string* error = nullptr);
    bool validate(std::string* error = nullptr) const;

    bool isInside(int x, int y) const;
    bool isWall(int x, int y) const;
    bool isWallAt(sf::Vector2f p) const;
    bool isBlockedCircle(sf::Vector2f center, float radius) const;
    char tile(int x, int y) const;

    RayHit castRay(sf::Vector2f origin, sf::Vector2f direction, float maxDistance = 50.f) const;

    int width() const { return m_width; }
    int height() const { return m_height; }
    const std::vector<std::string>& grid() const { return m_grid; }
    sf::Vector2f playerStart() const { return m_playerStart; }
    const std::vector<Marker>& pickupMarkers() const { return m_pickups; }
    const std::vector<sf::Vector2f>& spawnPoints() const { return m_spawns; }

private:
    int m_width = 0;
    int m_height = 0;
    std::vector<std::string> m_grid;
    sf::Vector2f m_playerStart{1.5f, 1.5f};
    std::vector<Marker> m_pickups;
    std::vector<sf::Vector2f> m_spawns;
};
