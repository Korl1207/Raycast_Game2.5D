#include "Map.hpp"
#include "Utilities.hpp"
#include <cmath>
#include <fstream>
#include <limits>

bool Map::loadFromFile(const std::string& path, std::string* error) {
    std::ifstream in(path);
    if (!in) {
        if (error) *error = "Cannot open map: " + path;
        return false;
    }

    m_grid.clear();
    m_pickups.clear();
    m_spawns.clear();
    m_playerStart = {1.5f, 1.5f};

    std::string line;
    while (std::getline(in, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (!line.empty()) m_grid.push_back(line);
    }

    m_height = static_cast<int>(m_grid.size());
    m_width = m_height ? static_cast<int>(m_grid[0].size()) : 0;

    int playerCount = 0;
    for (int y = 0; y < m_height; ++y) {
        for (int x = 0; x < m_width; ++x) {
            char c = m_grid[y][x];
            sf::Vector2f pos{x + 0.5f, y + 0.5f};
            switch (c) {
                case 'P': m_playerStart = pos; ++playerCount; m_grid[y][x] = ' '; break;
                case 'H': case 'K': case 'L': case 'R': case 'G': m_pickups.push_back({c, pos}); m_grid[y][x] = ' '; break;
                case 'Z': m_spawns.push_back(pos); m_grid[y][x] = ' '; break;
                default: break;
            }
        }
    }

    if (playerCount != 1) {
        if (error) *error = "Map must contain exactly one P marker";
        return false;
    }
    return validate(error);
}

bool Map::validate(std::string* error) const {
    if (m_grid.empty()) {
        if (error) *error = "Map is empty";
        return false;
    }
    const int w = static_cast<int>(m_grid[0].size());
    if (w == 0) {
        if (error) *error = "Map width is zero";
        return false;
    }
    for (const auto& row : m_grid) {
        if (static_cast<int>(row.size()) != w) {
            if (error) *error = "Map must be rectangular";
            return false;
        }
    }
    for (int x = 0; x < w; ++x) {
        if (m_grid.front()[x] != '#' || m_grid.back()[x] != '#') {
            if (error) *error = "Map border must be walls";
            return false;
        }
    }
    for (int y = 0; y < static_cast<int>(m_grid.size()); ++y) {
        if (m_grid[y].front() != '#' || m_grid[y].back() != '#') {
            if (error) *error = "Map border must be walls";
            return false;
        }
    }
    if (m_spawns.size() < 2) {
        if (error) *error = "Map must contain at least two Z spawn points";
        return false;
    }
    return true;
}

bool Map::isInside(int x, int y) const {
    return x >= 0 && y >= 0 && x < m_width && y < m_height;
}

bool Map::isWall(int x, int y) const {
    if (!isInside(x, y)) return true;
    return m_grid[y][x] == '#';
}

bool Map::isWallAt(sf::Vector2f p) const {
    return isWall(static_cast<int>(std::floor(p.x)), static_cast<int>(std::floor(p.y)));
}

bool Map::isBlockedCircle(sf::Vector2f center, float radius) const {
    const int minX = static_cast<int>(std::floor(center.x - radius));
    const int maxX = static_cast<int>(std::floor(center.x + radius));
    const int minY = static_cast<int>(std::floor(center.y - radius));
    const int maxY = static_cast<int>(std::floor(center.y + radius));
    for (int y = minY; y <= maxY; ++y) {
        for (int x = minX; x <= maxX; ++x) {
            if (!isWall(x, y)) continue;
            const float closestX = util::clamp(center.x, static_cast<float>(x), static_cast<float>(x + 1));
            const float closestY = util::clamp(center.y, static_cast<float>(y), static_cast<float>(y + 1));
            const float dx = center.x - closestX;
            const float dy = center.y - closestY;
            if (dx * dx + dy * dy < radius * radius) return true;
        }
    }
    return false;
}

char Map::tile(int x, int y) const {
    if (!isInside(x, y)) return '#';
    return m_grid[y][x];
}

Map::RayHit Map::castRay(sf::Vector2f origin, sf::Vector2f direction, float maxDistance) const {
    direction = util::normalize(direction);
    RayHit result;

    int mapX = static_cast<int>(origin.x);
    int mapY = static_cast<int>(origin.y);

    const float deltaDistX = (std::abs(direction.x) < 0.0001f) ? 1e30f : std::abs(1.f / direction.x);
    const float deltaDistY = (std::abs(direction.y) < 0.0001f) ? 1e30f : std::abs(1.f / direction.y);

    int stepX = 0;
    int stepY = 0;
    float sideDistX = 0.f;
    float sideDistY = 0.f;

    if (direction.x < 0) {
        stepX = -1;
        sideDistX = (origin.x - static_cast<float>(mapX)) * deltaDistX;
    } else {
        stepX = 1;
        sideDistX = (static_cast<float>(mapX) + 1.f - origin.x) * deltaDistX;
    }

    if (direction.y < 0) {
        stepY = -1;
        sideDistY = (origin.y - static_cast<float>(mapY)) * deltaDistY;
    } else {
        stepY = 1;
        sideDistY = (static_cast<float>(mapY) + 1.f - origin.y) * deltaDistY;
    }

    bool side = false;
    float distance = 0.f;
    for (int i = 0; i < 2048 && distance <= maxDistance; ++i) {
        if (sideDistX < sideDistY) {
            sideDistX += deltaDistX;
            mapX += stepX;
            side = false;
        } else {
            sideDistY += deltaDistY;
            mapY += stepY;
            side = true;
        }

        if (side) {
            distance = (static_cast<float>(mapY) - origin.y + (1.f - static_cast<float>(stepY)) / 2.f) / direction.y;
        } else {
            distance = (static_cast<float>(mapX) - origin.x + (1.f - static_cast<float>(stepX)) / 2.f) / direction.x;
        }

        if (isWall(mapX, mapY)) {
            result.hit = true;
            result.distance = distance;
            result.point = {origin.x + direction.x * distance, origin.y + direction.y * distance};
            result.tileX = mapX;
            result.tileY = mapY;
            result.side = side;
            return result;
        }
    }

    result.hit = false;
    result.distance = maxDistance;
    result.point = {origin.x + direction.x * maxDistance, origin.y + direction.y * maxDistance};
    return result;
}
