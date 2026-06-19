#include "Renderer.hpp"
#include "Enemy.hpp"
#include "Pickup.hpp"
#include "Player.hpp"
#include "Projectile.hpp"
#include "Utilities.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <filesystem>

namespace {
void tryLoadTexture(sf::Texture& tex, const std::string& path, bool repeated = false) {
    if (std::filesystem::exists(path)) {
        tex.loadFromFile(path);
        tex.setRepeated(repeated);
        tex.setSmooth(true);
    }
}
}

Renderer::Renderer() { loadTextures(); }

void Renderer::loadTextures() {
    if (m_loaded) return;
    tryLoadTexture(m_wallTextures[0], "assets/textures/wall_concrete.png");
    tryLoadTexture(m_wallTextures[1], "assets/textures/wall_metal_panel.png");
    tryLoadTexture(m_wallTextures[2], "assets/textures/wall_warning_stripes.png");
    tryLoadTexture(m_floorTexture, "assets/textures/floor_cyber_concrete.png", true);
    tryLoadTexture(m_ceilingTexture, "assets/textures/ceiling_dark_panel.png", true);
    tryLoadTexture(m_skyTexture, "assets/textures/Sky.jpg");

    tryLoadTexture(m_enemyGrunt, "assets/textures/enemy_grunt.png");
    tryLoadTexture(m_enemySniper, "assets/textures/enemy_sniper.png");
    tryLoadTexture(m_enemyBrute, "assets/textures/enemy_brute.png");

    tryLoadTexture(m_pickupHealth, "assets/textures/pickup_health.png");
    tryLoadTexture(m_pickupRifleAmmo, "assets/textures/pickup_rifle_ammo.png");
    tryLoadTexture(m_pickupLaser, "assets/textures/pickup_laser_gun.png");
    tryLoadTexture(m_pickupRailgun, "assets/textures/pickup_railgun.png");
    tryLoadTexture(m_pickupPlasma, "assets/textures/pickup_plasma_gun.png");

    tryLoadTexture(m_projectilePlasma, "assets/textures/projectile_plasma.png");
    tryLoadTexture(m_projectileSniper, "assets/textures/projectile_sniper.png");
    tryLoadTexture(m_explosionPlasma, "assets/textures/fx_explosion_plasma.png");
    tryLoadTexture(m_explosionRail, "assets/textures/fx_explosion_railgun.png");
    m_loaded = true;
}

const sf::Texture* Renderer::wallTextureFor(int tileX, int tileY) const {
    return &m_wallTextures[static_cast<std::size_t>((tileX + tileY) % 3)];
}

const sf::Texture* Renderer::pickupTextureFor(PickupType type) const {
    switch (type) {
        case PickupType::Health: return &m_pickupHealth;
        case PickupType::RifleAmmo: return &m_pickupRifleAmmo;
        case PickupType::Laser: return &m_pickupLaser;
        case PickupType::Railgun: return &m_pickupRailgun;
        case PickupType::Plasma: return &m_pickupPlasma;
    }
    return nullptr;
}

const sf::Texture* Renderer::enemyTextureFor(EnemyType type) const {
    switch (type) {
        case EnemyType::Grunt: return &m_enemyGrunt;
        case EnemyType::Sniper: return &m_enemySniper;
        case EnemyType::Brute: return &m_enemyBrute;
    }
    return nullptr;
}

const sf::Texture* Renderer::projectileTextureFor(const Projectile& projectile) const {
    return projectile.owner() == ProjectileOwner::Player ? &m_projectilePlasma : &m_projectileSniper;
}

const sf::Texture* Renderer::explosionTextureFor(const ExplosionVisual& explosion) const {
    return explosion.color.b > explosion.color.g ? &m_explosionRail : &m_explosionPlasma;
}

void Renderer::draw(sf::RenderWindow& window,
                    const Map& map,
                    const Player& player,
                    const std::vector<Enemy*>& enemies,
                    const std::vector<Pickup>& pickups,
                    const std::vector<Projectile>& projectiles,
                    const std::vector<LineVisual>& lines,
                    const std::vector<ExplosionVisual>& explosions) {
    drawRaycastWalls(window, map, player);

    std::vector<Billboard> sprites;
    for (const auto& pickup : pickups) {
        if (!pickup.active()) continue;
        Billboard b;
        b.pos = pickup.position();
        b.texture = pickupTextureFor(pickup.type());
        b.color = sf::Color::White;
        b.radius = 0.28f;
        b.height = 0.65f;
        b.distSq = util::lengthSquared({b.pos.x - player.position().x, b.pos.y - player.position().y});
        sprites.push_back(b);
    }
    for (const auto* enemy : enemies) {
        if (!enemy || enemy->dead()) continue;
        Billboard b;
        b.pos = enemy->position();
        b.texture = enemyTextureFor(enemy->type());
        b.color = sf::Color::White;
        b.radius = enemy->type() == EnemyType::Brute ? 0.65f : enemy->radius() * 1.25f;
        b.height = enemy->type() == EnemyType::Brute ? 1.5f : 1.08f;
        b.distSq = util::lengthSquared({b.pos.x - player.position().x, b.pos.y - player.position().y});
        sprites.push_back(b);
    }
    for (const auto& projectile : projectiles) {
        if (!projectile.alive()) continue;
        Billboard b;
        b.pos = projectile.position();
        b.texture = projectileTextureFor(projectile);
        b.color = sf::Color::White;
        b.radius = projectile.radius() * 1.8f;
        b.height = projectile.radius() * 2.4f;
        b.distSq = util::lengthSquared({b.pos.x - player.position().x, b.pos.y - player.position().y});
        sprites.push_back(b);
    }
    for (const auto& explosion : explosions) {
        Billboard b;
        b.pos = explosion.pos;
        b.texture = explosionTextureFor(explosion);
        b.color = sf::Color::White;
        b.radius = explosion.radius;
        b.height = explosion.radius * 2.f;
        b.distSq = util::lengthSquared({b.pos.x - player.position().x, b.pos.y - player.position().y});
        b.additive = true;
        sprites.push_back(b);
    }

    drawBillboards(window, player, sprites);

    for (const auto& line : lines) {
        drawWorldLine(window, player, line);
    }
}

void Renderer::drawRaycastWalls(sf::RenderWindow& window, const Map& map, const Player& player) {
    const sf::Vector2u size = window.getSize();
    const int w = static_cast<int>(size.x);
    const int h = static_cast<int>(size.y);
    m_zBuffer.assign(w, 1000.f);

    // By default floor and ceiling are simple colors: light gray above and dark gray below.
    // If assets/textures/Sky.jpg exists, it is rendered as a full-window background instead.
    if (m_skyTexture.getSize().x > 0) {
        sf::Sprite sky(m_skyTexture);
        const float scaleX = static_cast<float>(w) / static_cast<float>(m_skyTexture.getSize().x);
        const float scaleY = static_cast<float>(h) / static_cast<float>(m_skyTexture.getSize().y);
        const float coverScale = std::max(scaleX, scaleY);
        sky.setScale(coverScale, coverScale);
        const sf::FloatRect bounds = sky.getGlobalBounds();
        sky.setPosition((static_cast<float>(w) - bounds.width) * 0.5f,
                        (static_cast<float>(h) - bounds.height) * 0.5f);
        window.draw(sky);
    } else {
        sf::RectangleShape ceiling({static_cast<float>(w), static_cast<float>(h) / 2.f});
        ceiling.setPosition(0.f, 0.f);
        ceiling.setFillColor(sf::Color(172, 172, 172));
        window.draw(ceiling);

        sf::RectangleShape floor({static_cast<float>(w), static_cast<float>(h) / 2.f});
        floor.setPosition(0.f, static_cast<float>(h) / 2.f);
        floor.setFillColor(sf::Color(58, 58, 58));
        window.draw(floor);
    }

    for (int x = 0; x < w; ++x) {
        const float cameraX = 2.f * static_cast<float>(x) / static_cast<float>(w) - 1.f;
        sf::Vector2f rayDir = player.direction() + player.cameraPlane() * cameraX;
        sf::Vector2f rayDirNorm = util::normalize(rayDir);
        Map::RayHit hit = map.castRay(player.position(), rayDir, 80.f);

        // Fish-eye fix: Map::castRay returns distance along the current ray.
        // For wall height we need the perpendicular distance to the camera plane.
        // Multiplying by cos(angle) = dot(normalizedRay, viewDirection) removes
        // the curved/fish-eye stretching at the edges of the screen.
        const float fishEyeCorrection = std::max(0.0001f, util::dot(rayDirNorm, player.direction()));
        float perpWallDist = std::max(0.0001f, hit.distance * fishEyeCorrection);
        m_zBuffer[x] = perpWallDist;

        int lineHeight = static_cast<int>(static_cast<float>(h) / perpWallDist);
        int drawStart = -lineHeight / 2 + h / 2;
        int drawEnd = lineHeight / 2 + h / 2;
        drawStart = std::max(0, drawStart);
        drawEnd = std::min(h - 1, drawEnd);

        const sf::Texture* tex = wallTextureFor(hit.tileX, hit.tileY);
        if (tex && tex->getSize().x > 0) {
            float wallX = hit.side ? hit.point.x : hit.point.y;
            wallX -= std::floor(wallX);
            int texX = static_cast<int>(wallX * static_cast<float>(tex->getSize().x));
            if ((!hit.side && rayDir.x > 0.f) || (hit.side && rayDir.y < 0.f)) {
                texX = static_cast<int>(tex->getSize().x) - texX - 1;
            }
            texX = std::max(0, std::min(static_cast<int>(tex->getSize().x) - 1, texX));

            sf::VertexArray quad(sf::Quads, 4);
            quad[0].position = {static_cast<float>(x), static_cast<float>(drawStart)};
            quad[1].position = {static_cast<float>(x + 1), static_cast<float>(drawStart)};
            quad[2].position = {static_cast<float>(x + 1), static_cast<float>(drawEnd + 1)};
            quad[3].position = {static_cast<float>(x), static_cast<float>(drawEnd + 1)};

            quad[0].texCoords = {static_cast<float>(texX), 0.f};
            quad[1].texCoords = {static_cast<float>(texX + 1), 0.f};
            quad[2].texCoords = {static_cast<float>(texX + 1), static_cast<float>(tex->getSize().y)};
            quad[3].texCoords = {static_cast<float>(texX), static_cast<float>(tex->getSize().y)};

            const sf::Uint8 shade = hit.side ? 190 : 255;
            for (int i = 0; i < 4; ++i) quad[i].color = sf::Color(shade, shade, shade);
            sf::RenderStates wallStates;
            wallStates.texture = tex;
            window.draw(quad, wallStates);
        } else {
            sf::Color color = hit.side ? sf::Color(105, 105, 125) : sf::Color(135, 135, 160);
            sf::RectangleShape stripe({1.f, static_cast<float>(drawEnd - drawStart + 1)});
            stripe.setPosition(static_cast<float>(x), static_cast<float>(drawStart));
            stripe.setFillColor(color);
            window.draw(stripe);
        }
    }
}

bool Renderer::projectPoint(const Player& player, sf::Vector2f point, float& screenX, float& depth) const {
    const float screenW = static_cast<float>(m_zBuffer.size());
    sf::Vector2f sprite{point.x - player.position().x, point.y - player.position().y};
    const sf::Vector2f dir = player.direction();
    const sf::Vector2f plane = player.cameraPlane();
    const float invDet = 1.f / (plane.x * dir.y - dir.x * plane.y);
    const float transformX = invDet * (dir.y * sprite.x - dir.x * sprite.y);
    const float transformY = invDet * (-plane.y * sprite.x + plane.x * sprite.y);
    if (transformY <= 0.05f) return false;
    screenX = (screenW / 2.f) * (1.f + transformX / transformY);
    depth = transformY;
    return true;
}

void Renderer::drawBillboards(sf::RenderWindow& window, const Player& player, std::vector<Billboard>& sprites) {
    const sf::Vector2u size = window.getSize();
    const int w = static_cast<int>(size.x);
    const int h = static_cast<int>(size.y);
    std::sort(sprites.begin(), sprites.end(), [](const Billboard& a, const Billboard& b) { return a.distSq > b.distSq; });

    for (const auto& s : sprites) {
        float screenX = 0.f, depth = 0.f;
        if (!projectPoint(player, s.pos, screenX, depth)) continue;
        const int spriteHeight = std::abs(static_cast<int>(static_cast<float>(h) / depth * s.height));
        const int spriteWidth = std::abs(static_cast<int>(static_cast<float>(h) / depth * s.radius * 2.f));
        const int centerX = static_cast<int>(screenX);
        if (centerX < 0 || centerX >= w) continue;
        if (depth >= m_zBuffer[centerX]) continue;

        if (s.texture && s.texture->getSize().x > 0) {
            sf::Sprite sprite(*s.texture);
            sprite.setOrigin(static_cast<float>(s.texture->getSize().x) / 2.f, static_cast<float>(s.texture->getSize().y));
            sprite.setPosition(screenX, static_cast<float>(h) / 2.f + static_cast<float>(spriteHeight) / 2.f);
            sprite.setScale(static_cast<float>(spriteWidth) / static_cast<float>(s.texture->getSize().x),
                            static_cast<float>(spriteHeight) / static_cast<float>(s.texture->getSize().y));
            sprite.setColor(s.color);
            sf::RenderStates states;
            if (s.additive) states.blendMode = sf::BlendAdd;
            window.draw(sprite, states);
        } else {
            int drawStartY = -spriteHeight / 2 + h / 2;
            int drawEndY = spriteHeight / 2 + h / 2;
            int drawStartX = centerX - spriteWidth / 2;
            drawStartY = std::max(0, drawStartY);
            drawEndY = std::min(h - 1, drawEndY);
            sf::RectangleShape rect({static_cast<float>(spriteWidth), static_cast<float>(drawEndY - drawStartY + 1)});
            rect.setPosition(static_cast<float>(drawStartX), static_cast<float>(drawStartY));
            rect.setFillColor(s.color);
            window.draw(rect);
        }
    }
}

void Renderer::drawWorldLine(sf::RenderWindow& window, const Player& player, const LineVisual& line) {
    float ax = 0.f, ad = 0.f, bx = 0.f, bd = 0.f;
    if (!projectPoint(player, line.a, ax, ad) || !projectPoint(player, line.b, bx, bd)) return;

    const float screenH = static_cast<float>(window.getSize().y);
    sf::Vector2f p1{ax, screenH * 0.5f};
    sf::Vector2f p2{bx, screenH * 0.5f};
    sf::Vector2f d{p2.x - p1.x, p2.y - p1.y};
    const float len = util::length(d);
    if (len < 1.f) return;

    const float total = std::max(0.001f, line.totalTime);
    const float life01 = util::clamp(line.timeLeft / total, 0.f, 1.f);

    // Rifle bullets are not drawn as a full solid laser. They are short bright tracers
    // that travel forward and quickly fade out.
    if (line.kind == LineVisual::Kind::Bullet) {
        sf::Vector2f dir{d.x / len, d.y / len};

        const float headT = util::clamp(1.f - life01 + 0.45f, 0.f, 1.f);
        const float tailT = util::clamp(headT - 0.20f, 0.f, 1.f);

        sf::Vector2f tail{p1.x + d.x * tailT, p1.y + d.y * tailT};
        sf::Vector2f head{p1.x + d.x * headT, p1.y + d.y * headT};
        sf::Vector2f seg{head.x - tail.x, head.y - tail.y};
        float segLen = std::max(1.f, util::length(seg));

        sf::RectangleShape glow({segLen, line.thickness * 3.0f});
        glow.setOrigin(0.f, line.thickness * 1.5f);
        glow.setPosition(tail);
        glow.setRotation(std::atan2(seg.y, seg.x) * 180.f / util::PI);
        glow.setFillColor(sf::Color(255, 220, 120, static_cast<sf::Uint8>(80 * life01)));
        window.draw(glow, sf::BlendAdd);

        sf::RectangleShape core({segLen, line.thickness});
        core.setOrigin(0.f, line.thickness / 2.f);
        core.setPosition(tail);
        core.setRotation(std::atan2(seg.y, seg.x) * 180.f / util::PI);
        core.setFillColor(sf::Color(255, 245, 200, static_cast<sf::Uint8>(230 * life01)));
        window.draw(core, sf::BlendAdd);
        return;
    }

    // Laser and railgun are energetic beams. Laser pulses every frame while the mouse
    // is held; railgun is thicker and has a stronger blue-white core.
    const float pulse = 0.75f + 0.25f * std::sin(line.timeLeft * 90.f);
    const float baseThickness = line.thickness * (line.kind == LineVisual::Kind::Laser ? pulse : 1.f);

    sf::Color outer = line.color;
    outer.a = static_cast<sf::Uint8>((line.kind == LineVisual::Kind::Laser ? 95 : 120) * life01);
    sf::Color middle = line.color;
    middle.a = static_cast<sf::Uint8>((line.kind == LineVisual::Kind::Laser ? 160 : 190) * life01);
    sf::Color core = sf::Color::White;
    core.a = static_cast<sf::Uint8>(245 * life01);

    sf::RectangleShape outerLine({len, baseThickness * 4.5f});
    outerLine.setOrigin(0.f, baseThickness * 2.25f);
    outerLine.setPosition(p1);
    outerLine.setRotation(std::atan2(d.y, d.x) * 180.f / util::PI);
    outerLine.setFillColor(outer);
    window.draw(outerLine, sf::BlendAdd);

    sf::RectangleShape midLine({len, baseThickness * 2.1f});
    midLine.setOrigin(0.f, baseThickness * 1.05f);
    midLine.setPosition(p1);
    midLine.setRotation(std::atan2(d.y, d.x) * 180.f / util::PI);
    midLine.setFillColor(middle);
    window.draw(midLine, sf::BlendAdd);

    sf::RectangleShape coreLine({len, std::max(1.2f, baseThickness * 0.55f)});
    coreLine.setOrigin(0.f, std::max(1.2f, baseThickness * 0.55f) / 2.f);
    coreLine.setPosition(p1);
    coreLine.setRotation(std::atan2(d.y, d.x) * 180.f / util::PI);
    coreLine.setFillColor(core);
    window.draw(coreLine, sf::BlendAdd);
}
