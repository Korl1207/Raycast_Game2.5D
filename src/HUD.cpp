#include "HUD.hpp"

#include <algorithm>
#include <cmath>
#include <filesystem>
#include <sstream>

#include "Player.hpp"
#include "Utilities.hpp"
#include "Weapon.hpp"

namespace {
void tryLoadTexture(sf::Texture& tex, const std::string& path) {
  if (std::filesystem::exists(path)) {
    tex.loadFromFile(path);
    tex.setSmooth(false);  // пиксельные ассеты должны оставаться резкими при
                           // масштабировании
  }
}
}  // namespace

HUD::HUD() { loadTextures(); }

HUD::Layout HUD::makeLayout(const sf::RenderWindow& window) const {
  const sf::Vector2u ws = window.getSize();

  Layout layout;
  layout.screenW = std::max(1.f, static_cast<float>(ws.x));
  layout.screenH = std::max(1.f, static_cast<float>(ws.y));
  layout.centerX = layout.screenW * 0.5f;
  layout.centerY = layout.screenH * 0.5f;

  // Базовый интерфейс проектировался под 1280x720.
  // Берём минимальный коэффициент, чтобы HUD не расползался по
  // вертикали/горизонтали.
  const float scaleX = layout.screenW / 1280.f;
  const float scaleY = layout.screenH / 720.f;
  layout.scale = util::clamp(std::min(scaleX, scaleY), 0.65f, 1.75f);

  // Безопасные отступы тоже масштабируются, чтобы HUD аккуратно держался краёв.
  layout.safeX = 20.f * layout.scale;
  layout.safeY = 18.f * layout.scale;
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
  m_loaded = true;
}

const sf::Texture* HUD::currentWeaponTexture(WeaponType type) const {
  switch (type) {
    case WeaponType::Rifle:
      return &m_weaponRifle;
    case WeaponType::Laser:
      return &m_weaponLaser;
    case WeaponType::Railgun:
      return &m_weaponRail;
    case WeaponType::Plasma:
      return &m_weaponPlasma;
  }
  return nullptr;
}

void HUD::setFont(const sf::Font* font) { m_font = font; }

void HUD::drawBar(sf::RenderWindow& window, sf::Vector2f pos, sf::Vector2f size,
                  float value01, sf::Color color, sf::Color back,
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
  outline.setOutlineColor(sf::Color(220, 220, 220));
  outline.setOutlineThickness(outlineThickness);
  window.draw(outline);
}

void HUD::drawText(sf::RenderWindow& window, const std::string& str,
                   sf::Vector2f pos, unsigned size) {
  if (!m_font) return;
  sf::Text text;
  text.setFont(*m_font);
  text.setString(util::utf8(str));
  text.setCharacterSize(size);
  text.setFillColor(sf::Color::White);
  text.setOutlineColor(sf::Color(15, 15, 20));
  text.setOutlineThickness(std::max(1.f, static_cast<float>(size) * 0.07f));
  text.setPosition(pos);
  window.draw(text);
}

void HUD::drawIcon(sf::RenderWindow& window, const sf::Texture& tex,
                   sf::Vector2f center, float size) {
  if (tex.getSize().x == 0) return;
  sf::Sprite sprite(tex);
  sprite.setOrigin(static_cast<float>(tex.getSize().x) / 2.f,
                   static_cast<float>(tex.getSize().y) / 2.f);
  sprite.setPosition(center);
  sprite.setScale(size / static_cast<float>(tex.getSize().x),
                  size / static_cast<float>(tex.getSize().y));
  window.draw(sprite);
}

void HUD::draw(sf::RenderWindow& window, const Player& player,
               const EnemySpawner& spawner, int score) {
  const Layout l = makeLayout(window);
  const float s = l.scale;

  const unsigned textSize = static_cast<unsigned>(std::round(20.f * s));
  // const unsigned smallTextSize = static_cast<unsigned>(std::round(18.f * s));

  // Нижний центральный блок: щит + здоровье.
  const float barsW = 300.f * s;
  const float barsH = 14.f * s;
  const float barGap = 6.f * s;
  const float barBlockBottom = l.screenH - 36.f * s;
  const float barsX = l.centerX - barsW * 0.5f;
  const float shieldY = barBlockBottom - barsH * 2.f - barGap;
  const float hpY = shieldY + barsH + barGap;

  // Оружие масштабируется от высоты экрана и всегда сидит снизу справа от
  // центра, чтобы не перекрывать полностью полоски здоровья.
  if (const sf::Texture* weaponTex =
          currentWeaponTexture(player.currentWeaponType())) {
    if (weaponTex->getSize().x > 0) {
      sf::Sprite weapon(*weaponTex);
      weapon.setOrigin(static_cast<float>(weaponTex->getSize().x) / 2.f,
                       static_cast<float>(weaponTex->getSize().y));

      const float targetH =
          util::clamp(l.screenH * 0.58f, 260.f * s, 560.f * s);
      const float weaponScale =
          targetH / static_cast<float>(weaponTex->getSize().y);
      weapon.setScale(weaponScale, weaponScale);
      weapon.setPosition(l.centerX + l.screenW * 0.14f, l.screenH + 10.f * s);
      window.draw(weapon);
    }
  }

  drawIcon(window, m_iconShield, {barsX - 24.f * s, shieldY + barsH * 0.5f},
           22.f * s);
  drawBar(window, {barsX, shieldY}, {barsW, barsH},
          player.shield() / player.maxShield(), sf::Color(60, 140, 255),
          sf::Color(20, 40, 70), std::max(1.f, 1.f * s));

  drawIcon(window, m_iconHp, {barsX - 24.f * s, hpY + barsH * 0.5f}, 22.f * s);
  drawBar(window, {barsX, hpY}, {barsW, barsH}, player.hp() / player.maxHp(),
          sf::Color(60, 230, 80), sf::Color(70, 20, 20),
          std::max(1.f, 1.f * s));

  // Блок боезапаса выравнивается относительно полосок и держится справа от них.
  const Weapon& w = player.currentWeapon();
  std::ostringstream ammo;
  if (player.currentWeaponType() == WeaponType::Rifle)
    ammo << w.primaryAmmo() << " / " << w.secondaryAmmo();
  else if (player.currentWeaponType() == WeaponType::Laser)
    ammo << static_cast<int>(w.ammoSeconds() + 0.5f) << " sec";
  else
    ammo << w.primaryAmmo();
  if (w.isReloading()) ammo << "   RELOAD";
  if (w.isLocked()) ammo << "   OVERHEAT";

  const float ammoX = barsX + barsW + 46.f * s;
  const float ammoY = shieldY - 3.f * s;
  drawIcon(window, m_iconAmmo, {ammoX - 18.f * s, ammoY + 13.f * s}, 22.f * s);
  drawText(window, w.name() + "  " + ammo.str(), {ammoX, ammoY}, textSize);

  if (player.currentWeaponType() == WeaponType::Laser) {
    drawBar(window, {ammoX, ammoY + 30.f * s}, {160.f * s, 10.f * s},
            w.heat01(), sf::Color(255, 180, 40), sf::Color(60, 35, 20),
            std::max(1.f, 1.f * s));
  }

  if (player.currentWeaponType() == WeaponType::Railgun && w.charge01() > 0.f) {
    drawBar(window, {l.centerX - 80.f * s, shieldY - 24.f * s},
            {160.f * s, 10.f * s}, w.charge01(), sf::Color(80, 230, 255),
            sf::Color(20, 40, 50), std::max(1.f, 1.f * s));
  }

  // Левый верхний блок всегда прижат к левому верхнему safe-area.
  drawIcon(window, m_iconWave, {l.safeX + 14.f * s, l.safeY + 14.f * s},
           28.f * s);
  std::ostringstream left;
  left << "Ostalos mobov: " << spawner.remainingInWave() << " / "
       << spawner.totalInWave() << "\n";
  left << "Volna: " << spawner.currentWave() << " / " << spawner.totalWaves();
  drawText(window, left.str(), {l.safeX + 34.f * s, l.safeY - 2.f * s},
           textSize);

  // Правый верхний блок выравнивается от правого края экрана.
  std::ostringstream right;
  right << "Score: " << score;
  const float scoreBlockW = 172.f * s;
  drawIcon(window, m_iconScore, {l.screenW - scoreBlockW, l.safeY + 16.f * s},
           28.f * s);
  drawText(window, right.str(), {l.screenW - scoreBlockW + 20.f * s, l.safeY},
           textSize);

  // Прицел всегда строго в центре экрана и тоже масштабируется.
  if (m_crosshair.getSize().x > 0) {
    drawIcon(window, m_crosshair, {l.centerX, l.centerY}, 34.f * s);
  } else {
    const float c = 8.f * s;
    sf::Vertex cross[] = {
        sf::Vertex({l.centerX - c, l.centerY}, sf::Color::White),
        sf::Vertex({l.centerX + c, l.centerY}, sf::Color::White),
        sf::Vertex({l.centerX, l.centerY - c}, sf::Color::White),
        sf::Vertex({l.centerX, l.centerY + c}, sf::Color::White)};
    window.draw(cross, 2, sf::Lines);
    window.draw(cross + 2, 2, sf::Lines);
  }
}
