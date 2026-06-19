#include "HUD.hpp"
#include "Player.hpp"
#include "Utilities.hpp"
#include "Weapon.hpp"
#include <algorithm>
#include <cmath>
#include <filesystem>
#include <sstream>

namespace {
void tryLoadTexture(sf::Texture& tex, const std::string& path) {
    if (std::filesystem::exists(path)) {
        tex.loadFromFile(path);
        tex.setSmooth(false); // pixel-art assets should stay sharp while scaling
    }
}
}

HUD::HUD() { loadTextures(); }

HUD::Layout HUD::makeLayout(const sf::RenderWindow& window) const {
    const sf::Vector2u ws = window.getSize();

    Layout layout;
    layout.screenW = std::max(1.f, static_cast<float>(ws.x));
    layout.screenH = std::max(1.f, static_cast<float>(ws.y));
    layout.centerX = layout.screenW * 0.5f;
    layout.centerY = layout.screenH * 0.5f;

    const float scaleX = layout.screenW / 1280.f;
    const float scaleY = layout.screenH / 720.f;
    layout.scale = util::clamp(std::min(scaleX, scaleY), 0.70f, 1.85f);
    layout.safeX = 22.f * layout.scale;
    layout.safeY = 20.f * layout.scale;
    return layout;
}

void HUD::loadTextures() {
    if (m_loaded) return;
    tryLoadTexture(m_crosshair, "assets/textures/ui_crosshair.png");
    tryLoadTexture(m_iconHp, "assets/textures/ui_hp_icon.png");
    tryLoadTexture(m_iconShield, "assets/textures/ui_shield_icon.png");
    tryLoadTexture(m_iconAmmo, "assets/textures/ui_ammo_icon.png");
    tryLoadTexture(m_iconScore, "assets/textures/ui_score_icon.png");
    tryLoadTexture(m_iconWave, "assets/textures/ui_wave_icon.png");

    tryLoadTexture(m_weaponRifle, "assets/textures/weapon_rifle_hud.png");
    tryLoadTexture(m_weaponLaser, "assets/textures/weapon_laser_hud.png");
    tryLoadTexture(m_weaponRail, "assets/textures/weapon_railgun_hud.png");
    tryLoadTexture(m_weaponPlasma, "assets/textures/weapon_plasma_hud.png");

    tryLoadTexture(m_muzzleRifle, "assets/textures/muzzle_rifle.png");
    tryLoadTexture(m_muzzleLaser, "assets/textures/muzzle_laser.png");
    tryLoadTexture(m_muzzleRail, "assets/textures/muzzle_railgun.png");
    tryLoadTexture(m_muzzlePlasma, "assets/textures/muzzle_plasma.png");
    m_loaded = true;
}

const sf::Texture* HUD::currentWeaponTexture(WeaponType type) const {
    switch (type) {
        case WeaponType::Rifle: return &m_weaponRifle;
        case WeaponType::Laser: return &m_weaponLaser;
        case WeaponType::Railgun: return &m_weaponRail;
        case WeaponType::Plasma: return &m_weaponPlasma;
    }
    return nullptr;
}

const sf::Texture* HUD::currentMuzzleTexture(WeaponType type) const {
    switch (type) {
        case WeaponType::Rifle: return &m_muzzleRifle;
        case WeaponType::Laser: return &m_muzzleLaser;
        case WeaponType::Railgun: return &m_muzzleRail;
        case WeaponType::Plasma: return &m_muzzlePlasma;
    }
    return nullptr;
}

std::string HUD::weaponDisplayName(WeaponType type) const {
    switch (type) {
        case WeaponType::Rifle: return "Винтовка";
        case WeaponType::Laser: return "Лазер";
        case WeaponType::Railgun: return "Рельсотрон";
        case WeaponType::Plasma: return "Плазма";
    }
    return "Оружие";
}

void HUD::setFont(const sf::Font* font) { m_font = font; }

void HUD::drawBar(sf::RenderWindow& window,
                  sf::Vector2f pos,
                  sf::Vector2f size,
                  float value01,
                  sf::Color color,
                  sf::Color back,
                  float outlineThickness) {
    sf::RectangleShape bg(size);
    bg.setPosition(pos);
    bg.setFillColor(back);
    window.draw(bg);

    sf::RectangleShape fg({size.x * util::clamp(value01, 0.f, 1.f), size.y});
    fg.setPosition(pos);
    fg.setFillColor(color);
    window.draw(fg);

    sf::RectangleShape outline(size);
    outline.setPosition(pos);
    outline.setFillColor(sf::Color::Transparent);
    outline.setOutlineColor(sf::Color(22, 22, 26));
    outline.setOutlineThickness(outlineThickness * 2.f);
    window.draw(outline);

    outline.setOutlineColor(sf::Color(205, 210, 220));
    outline.setOutlineThickness(outlineThickness);
    window.draw(outline);
}

void HUD::drawText(sf::RenderWindow& window, const std::string& str, sf::Vector2f pos, unsigned size, sf::Color fill, float outlineScale) {
    if (!m_font) return;
    sf::Text text;
    text.setFont(*m_font);
    text.setString(util::utf8(str));
    text.setCharacterSize(size);
    text.setFillColor(fill);
    text.setOutlineColor(sf::Color(5, 5, 8));
    text.setOutlineThickness(std::max(1.f, static_cast<float>(size) * outlineScale));
    text.setPosition(pos);
    window.draw(text);
}

void HUD::drawCenteredText(sf::RenderWindow& window, const std::string& str, sf::Vector2f center, unsigned size, sf::Color fill, float outlineScale) {
    if (!m_font) return;
    sf::Text text;
    text.setFont(*m_font);
    text.setString(util::utf8(str));
    text.setCharacterSize(size);
    text.setFillColor(fill);
    text.setOutlineColor(sf::Color(5, 5, 8));
    text.setOutlineThickness(std::max(1.f, static_cast<float>(size) * outlineScale));
    const sf::FloatRect bounds = text.getLocalBounds();
    text.setOrigin(bounds.left + bounds.width / 2.f, bounds.top + bounds.height / 2.f);
    text.setPosition(center);
    window.draw(text);
}

void HUD::drawIcon(sf::RenderWindow& window, const sf::Texture& tex, sf::Vector2f center, float size) {
    if (tex.getSize().x == 0) return;
    sf::Sprite sprite(tex);
    sprite.setOrigin(static_cast<float>(tex.getSize().x) / 2.f, static_cast<float>(tex.getSize().y) / 2.f);
    sprite.setPosition(center);
    sprite.setScale(size / static_cast<float>(tex.getSize().x), size / static_cast<float>(tex.getSize().y));
    window.draw(sprite);
}

void HUD::drawMuzzleFlash(sf::RenderWindow& window,
                          WeaponType type,
                          const sf::Texture& texture,
                          sf::Vector2f weaponBase,
                          float targetWeaponHeight,
                          float alpha01,
                          float scale) {
    if (texture.getSize().x == 0 || alpha01 <= 0.01f) return;

    sf::Vector2f offset{};
    float size = 82.f * scale;
    switch (type) {
        case WeaponType::Rifle:
            offset = {-0.20f * targetWeaponHeight, -0.61f * targetWeaponHeight};
            size = 78.f * scale;
            break;
        case WeaponType::Laser:
            offset = {-0.19f * targetWeaponHeight, -0.58f * targetWeaponHeight};
            size = 88.f * scale;
            break;
        case WeaponType::Railgun:
            offset = {-0.22f * targetWeaponHeight, -0.61f * targetWeaponHeight};
            size = 105.f * scale;
            break;
        case WeaponType::Plasma:
            offset = {-0.17f * targetWeaponHeight, -0.56f * targetWeaponHeight};
            size = 88.f * scale;
            break;
    }

    sf::Sprite flash(texture);
    flash.setOrigin(static_cast<float>(texture.getSize().x) / 2.f, static_cast<float>(texture.getSize().y) / 2.f);
    flash.setPosition(weaponBase + offset);
    flash.setScale(size / static_cast<float>(texture.getSize().x), size / static_cast<float>(texture.getSize().y));
    flash.setColor(sf::Color(255, 255, 255, static_cast<sf::Uint8>(255.f * util::clamp(alpha01, 0.f, 1.f))));
    window.draw(flash, sf::BlendAdd);
}

void HUD::draw(sf::RenderWindow& window, const Player& player, const EnemySpawner& spawner, int score) {
    const Layout l = makeLayout(window);
    const float s = l.scale;

    const unsigned textSize = static_cast<unsigned>(std::round(18.f * s));
    const unsigned weaponTextSize = static_cast<unsigned>(std::round(13.f * s));
    const unsigned warnSize = static_cast<unsigned>(std::round(std::max(18.f, l.screenH * 0.032f)));

    const float barsW = 300.f * s;
    const float barsH = 14.f * s;
    const float barGap = 6.f * s;
    const float barBlockBottom = l.screenH - 36.f * s;
    const float barsX = l.centerX - barsW * 0.5f;
    const float shieldY = barBlockBottom - barsH * 2.f - barGap;
    const float hpY = shieldY + barsH + barGap;

    sf::Vector2f weaponBase{l.centerX + l.screenW * 0.14f, l.screenH + 10.f * s};
    float targetWeaponHeight = util::clamp(l.screenH * 0.58f, 260.f * s, 560.f * s);

    if (const sf::Texture* weaponTex = currentWeaponTexture(player.currentWeaponType())) {
        if (weaponTex->getSize().x > 0) {
            sf::Sprite weapon(*weaponTex);
            weapon.setOrigin(static_cast<float>(weaponTex->getSize().x) / 2.f,
                             static_cast<float>(weaponTex->getSize().y));
            const float weaponScale = targetWeaponHeight / static_cast<float>(weaponTex->getSize().y);
            weapon.setScale(weaponScale, weaponScale);
            weapon.setPosition(weaponBase);
            window.draw(weapon);
        }
    }

    const Weapon& w = player.currentWeapon();
    if (const sf::Texture* flashTex = currentMuzzleTexture(player.currentWeaponType())) {
        drawMuzzleFlash(window, player.currentWeaponType(), *flashTex, weaponBase, targetWeaponHeight, w.muzzleFlash01(), s);
    }

    drawIcon(window, m_iconShield, {barsX - 24.f * s, shieldY + barsH * 0.5f}, 22.f * s);
    drawBar(window, {barsX, shieldY}, {barsW, barsH}, player.shield() / player.maxShield(), sf::Color(60, 140, 255), sf::Color(20, 40, 70), std::max(1.f, 1.f * s));

    drawIcon(window, m_iconHp, {barsX - 24.f * s, hpY + barsH * 0.5f}, 22.f * s);
    drawBar(window, {barsX, hpY}, {barsW, barsH}, player.hp() / player.maxHp(), sf::Color(60, 230, 80), sf::Color(70, 20, 20), std::max(1.f, 1.f * s));

    std::ostringstream ammo;
    if (player.currentWeaponType() == WeaponType::Rifle) ammo << w.primaryAmmo() << " / " << w.secondaryAmmo();
    else if (player.currentWeaponType() == WeaponType::Laser) ammo << static_cast<int>(w.ammoSeconds() + 0.5f) << " сек";
    else ammo << w.primaryAmmo();
    if (w.isReloading()) ammo << "   ПЕРЕЗАРЯДКА";
    if (w.isLocked()) ammo << "   ПЕРЕГРЕВ";

    const float ammoX = barsX + barsW + 46.f * s;
    const float ammoY = shieldY - 3.f * s;
    drawIcon(window, m_iconAmmo, {ammoX - 18.f * s, ammoY + 13.f * s}, 22.f * s);
    drawText(window, weaponDisplayName(player.currentWeaponType()) + "  " + ammo.str(), {ammoX, ammoY}, weaponTextSize, sf::Color(215, 215, 218), 0.09f);

    if (player.currentWeaponType() == WeaponType::Laser) {
        drawBar(window, {ammoX, ammoY + 30.f * s}, {160.f * s, 10.f * s}, w.heat01(), sf::Color(255, 180, 40), sf::Color(60, 35, 20), std::max(1.f, 1.f * s));
    }
    if (player.currentWeaponType() == WeaponType::Railgun && w.charge01() > 0.f) {
        drawBar(window, {l.centerX - 80.f * s, shieldY - 24.f * s}, {160.f * s, 10.f * s}, w.charge01(), sf::Color(80, 230, 255), sf::Color(20, 40, 50), std::max(1.f, 1.f * s));
    }

    // Top icons were too small, so these corner HUD icons are intentionally larger.
    const float topIcon = 44.f * s;
    drawIcon(window, m_iconWave, {l.safeX + topIcon * 0.5f, l.safeY + topIcon * 0.5f}, topIcon);
    std::ostringstream left;
    left << "Мобов осталось: " << spawner.remainingInWave() << " / " << spawner.totalInWave() << "\n";
    left << "Волна: " << spawner.currentWave() << " / " << spawner.totalWaves();
    drawText(window, left.str(), {l.safeX + topIcon + 12.f * s, l.safeY + 1.f * s}, textSize, sf::Color(220, 220, 224));

    std::ostringstream right;
    right << "Очки: " << score;
    const float scoreBlockW = 230.f * s;
    drawIcon(window, m_iconScore, {l.screenW - scoreBlockW, l.safeY + topIcon * 0.5f}, topIcon);
    drawText(window, right.str(), {l.screenW - scoreBlockW + topIcon * 0.62f, l.safeY + 7.f * s}, textSize, sf::Color(220, 220, 224));

    // Center warnings for ammo/reload state.
    bool noAmmo = false;
    bool emptyRifleMagazine = false;
    if (player.currentWeaponType() == WeaponType::Rifle) {
        emptyRifleMagazine = (w.primaryAmmo() <= 0 && w.secondaryAmmo() > 0 && !w.isReloading());
        noAmmo = (w.primaryAmmo() <= 0 && w.secondaryAmmo() <= 0);
    } else if (player.currentWeaponType() == WeaponType::Laser) {
        noAmmo = w.ammoSeconds() <= 0.05f;
    } else {
        noAmmo = w.primaryAmmo() <= 0;
    }

    if (emptyRifleMagazine) {
        drawCenteredText(window, "Магазин пустой", {l.centerX, l.centerY + 64.f * s}, warnSize, sf::Color(225, 225, 225), 0.10f);
        drawCenteredText(window, "Нажмите R для перезарядки", {l.centerX, l.centerY + 96.f * s}, warnSize, sf::Color(225, 225, 225), 0.10f);
    } else if (noAmmo) {
        drawCenteredText(window, "У вас нет боеприпасов", {l.centerX, l.centerY + 64.f * s}, warnSize, sf::Color(255, 55, 55), 0.10f);
        drawCenteredText(window, "Найдите оружие на поле боя", {l.centerX, l.centerY + 96.f * s}, warnSize, sf::Color(255, 55, 55), 0.10f);
    }

    if (m_crosshair.getSize().x > 0) {
        drawIcon(window, m_crosshair, {l.centerX, l.centerY}, 34.f * s);
    } else {
        const float c = 8.f * s;
        sf::Vertex cross[] = {
            sf::Vertex({l.centerX - c, l.centerY}, sf::Color::White),
            sf::Vertex({l.centerX + c, l.centerY}, sf::Color::White),
            sf::Vertex({l.centerX, l.centerY - c}, sf::Color::White),
            sf::Vertex({l.centerX, l.centerY + c}, sf::Color::White)
        };
        window.draw(cross, 2, sf::Lines);
        window.draw(cross + 2, 2, sf::Lines);
    }
}
