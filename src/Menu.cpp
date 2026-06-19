#include "Menu.hpp"
#include "Utilities.hpp"
#include <algorithm>
#include <cmath>
#include <filesystem>
#include <sstream>

namespace {
void tryLoadTexture(sf::Texture& tex, const std::string& path) {
    if (std::filesystem::exists(path)) {
        tex.loadFromFile(path);
        tex.setSmooth(false);
    }
}
}

Menu::Menu() { loadTextures(); }

void Menu::loadTextures() {
    if (m_loaded) return;
    tryLoadTexture(m_background, "assets/textures/menu_background.png");
    tryLoadTexture(m_buttonNormal, "assets/textures/menu_button_normal.png");
    tryLoadTexture(m_buttonHover, "assets/textures/menu_button_hover.png");
    m_loaded = true;
}

void Menu::setFont(const sf::Font* font) { m_font = font; }

Menu::Layout Menu::makeLayout(sf::Vector2u size) const {
    Layout l;
    l.screenW = std::max(1.f, static_cast<float>(size.x));
    l.screenH = std::max(1.f, static_cast<float>(size.y));
    l.centerX = l.screenW * 0.5f;
    l.scale = util::clamp(std::min(l.screenW / 1280.f, l.screenH / 720.f), 0.72f, 1.90f);
    return l;
}

std::vector<Menu::Button> Menu::buildButtons(sf::Vector2u size, Screen screen, Difficulty difficulty) const {
    const Layout l = makeLayout(size);
    std::vector<Button> buttons;

    const float bw = 360.f * l.scale;
    const float bh = 64.f * l.scale;
    const float gap = 18.f * l.scale;
    const float x = l.centerX - bw / 2.f;

    int count = 0;
    if (screen == Screen::Main) count = 3;
    else if (screen == Screen::Difficulty || screen == Screen::MapSelect) count = 4;
    else if (screen == Screen::Victory) count = 1;

    float y = std::max(185.f * l.scale, l.screenH * 0.35f);
    if (count > 0) {
        const float totalH = count * bh + (count - 1) * gap;
        y = std::min(y, l.screenH - totalH - 54.f * l.scale);
    }

    auto add = [&](const std::string& text, Action action) {
        buttons.push_back({sf::FloatRect(x, y, bw, bh), text, action});
        y += bh + gap;
    };

    if (screen == Screen::Main) {
        add("Начать игру", Action::Start);
        add("Настройки", Action::OpenDifficulty);
        add("Выход", Action::Exit);
    } else if (screen == Screen::Difficulty) {
        add(difficulty == Difficulty::Easy ? "Лёгкая ✓" : "Лёгкая", Action::Easy);
        add(difficulty == Difficulty::Medium ? "Средняя ✓" : "Средняя", Action::Medium);
        add(difficulty == Difficulty::Hard ? "Сложная ✓" : "Сложная", Action::Hard);
        add("Назад", Action::BackToMain);
    } else if (screen == Screen::MapSelect) {
        add("Карта 1", Action::SelectMap1);
        add("Карта 2", Action::SelectMap2);
        add("Карта 3", Action::SelectMap3);
        add("Назад", Action::BackToMain);
    } else if (screen == Screen::Victory) {
        add("Продолжить", Action::ContinueToMaps);
    }
    return buttons;
}

bool Menu::contains(const Button& b, sf::Vector2f p) const { return b.rect.contains(p); }

Menu::Action Menu::handleEvent(const sf::Event& event, const sf::RenderWindow& window, Screen screen) {
    if (event.type != sf::Event::MouseButtonPressed || event.mouseButton.button != sf::Mouse::Left) return Action::None;
    sf::Vector2f p = window.mapPixelToCoords({event.mouseButton.x, event.mouseButton.y});
    for (const auto& b : buildButtons(window.getSize(), screen, Difficulty::Medium)) {
        if (contains(b, p)) return b.action;
    }
    return Action::None;
}

void Menu::drawBackground(sf::RenderWindow& window, const Layout& layout) {
    if (m_background.getSize().x > 0) {
        sf::Sprite bg(m_background);
        bg.setScale(layout.screenW / static_cast<float>(m_background.getSize().x),
                    layout.screenH / static_cast<float>(m_background.getSize().y));
        window.draw(bg);
    } else {
        window.clear(sf::Color(18, 22, 34));
    }

    // Dark veil improves text readability over the illustrated background.
    sf::RectangleShape veil({layout.screenW, layout.screenH});
    veil.setFillColor(sf::Color(0, 0, 0, 80));
    window.draw(veil);
}

void Menu::drawButton(sf::RenderWindow& window, const Button& button, bool hover, float scale) {
    const sf::Texture* tex = hover ? &m_buttonHover : &m_buttonNormal;
    if (tex->getSize().x > 0) {
        sf::Sprite sprite(*tex);
        sprite.setPosition(button.rect.left, button.rect.top);
        sprite.setScale(button.rect.width / static_cast<float>(tex->getSize().x),
                        button.rect.height / static_cast<float>(tex->getSize().y));
        window.draw(sprite);
    } else {
        sf::RectangleShape rect({button.rect.width, button.rect.height});
        rect.setPosition(button.rect.left, button.rect.top);
        rect.setFillColor(hover ? sf::Color(85, 105, 150) : sf::Color(55, 65, 95));
        rect.setOutlineColor(sf::Color(15, 15, 18));
        rect.setOutlineThickness(4.f * scale);
        window.draw(rect);
        rect.setFillColor(sf::Color::Transparent);
        rect.setOutlineColor(sf::Color(165, 165, 170));
        rect.setOutlineThickness(2.f * scale);
        window.draw(rect);
    }

    if (m_font) {
        sf::Text t;
        t.setFont(*m_font);
        t.setString(util::utf8(button.text));
        t.setCharacterSize(static_cast<unsigned>(std::round(27.f * scale)));
        t.setFillColor(hover ? sf::Color(240, 240, 245) : sf::Color(190, 190, 195));
        t.setOutlineColor(sf::Color(0, 0, 0));
        t.setOutlineThickness(std::max(2.f, 3.f * scale));
        sf::FloatRect bounds = t.getLocalBounds();
        t.setOrigin(bounds.left + bounds.width / 2.f, bounds.top + bounds.height / 2.f);
        t.setPosition(button.rect.left + button.rect.width / 2.f, button.rect.top + button.rect.height / 2.f - 2.f * scale);
        window.draw(t);
    }
}

void Menu::drawTitle(sf::RenderWindow& window, const std::string& text, float y, unsigned size, sf::Color fill) {
    if (!m_font) return;
    sf::Text t;
    t.setFont(*m_font);
    t.setString(util::utf8(text));
    t.setCharacterSize(size);
    t.setFillColor(fill);
    t.setOutlineColor(sf::Color(0, 0, 0));
    t.setOutlineThickness(std::max(2.f, static_cast<float>(size) * 0.11f));
    sf::FloatRect b = t.getLocalBounds();
    t.setOrigin(b.left + b.width / 2.f, b.top + b.height / 2.f);
    t.setPosition(static_cast<float>(window.getSize().x) / 2.f, y);
    window.draw(t);
}

void Menu::draw(sf::RenderWindow& window, Screen screen, Difficulty difficulty, int score, float deathTimer) {
    const Layout l = makeLayout(window.getSize());
    drawBackground(window, l);

    const unsigned titleSize = static_cast<unsigned>(std::round(46.f * l.scale));
    const unsigned subSize = static_cast<unsigned>(std::round(30.f * l.scale));
    const float titleY = 112.f * l.scale;

    if (screen == Screen::Main) drawTitle(window, "ПИКСЕЛЬНЫЙ ШУТЕР 2.5D", titleY, titleSize);
    else if (screen == Screen::Difficulty) drawTitle(window, "Сложность", titleY, titleSize);
    else if (screen == Screen::MapSelect) drawTitle(window, "Выбор карты", titleY, titleSize);
    else if (screen == Screen::Death) {
        drawTitle(window, "ВЫ УМЕРЛИ", 180.f * l.scale, static_cast<unsigned>(std::round(56.f * l.scale)), sf::Color(230, 65, 65));
        std::ostringstream ss;
        ss << "Респавн через " << static_cast<int>(deathTimer + 1.f);
        drawTitle(window, ss.str(), 270.f * l.scale, subSize);
        return;
    } else if (screen == Screen::Victory) {
        drawTitle(window, "УРОВЕНЬ ПРОЙДЕН!", 135.f * l.scale, static_cast<unsigned>(std::round(48.f * l.scale)), sf::Color(220, 235, 220));
        std::ostringstream ss;
        ss << "Очки: " << score;
        drawTitle(window, ss.str(), 200.f * l.scale, subSize);
    }

    sf::Vector2f mouse = window.mapPixelToCoords(sf::Mouse::getPosition(window));
    for (const auto& b : buildButtons(window.getSize(), screen, difficulty)) {
        drawButton(window, b, contains(b, mouse), l.scale);
    }
}
