#include "Menu.hpp"

#include <sstream>

#include "Utilities.hpp"

void Menu::setFont(const sf::Font* font) { m_font = font; }

// Построение кнопок с относительными размерами
std::vector<Menu::Button> Menu::buildButtons(sf::Vector2u size, Screen screen,
                                             Difficulty difficulty) const {
  std::vector<Button> buttons;
  // Размеры кнопок — в процентах от окна
  const float bw = static_cast<float>(size.x) * 0.30f;   // 30% ширины
  const float bh = static_cast<float>(size.y) * 0.065f;  // 6.5% высоты
  const float x = static_cast<float>(size.x) / 2.f - bw / 2.f;
  float y = static_cast<float>(size.y) * 0.38f;  // стартовая позиция по Y
  const float step =
      bh + static_cast<float>(size.y) * 0.025f;  // отступ между кнопками

  auto add = [&](const std::string& text, Action action) {
    buttons.push_back({sf::FloatRect(x, y, bw, bh), text, action});
    y += step;
  };

  if (screen == Screen::Main) {
    add("Начать игру", Action::Start);
    add("Настройки", Action::OpenDifficulty);
    add("Выход", Action::Exit);
  } else if (screen == Screen::Difficulty) {
    add(difficulty == Difficulty::Easy ? "Лёгкая ✓" : "Лёгкая", Action::Easy);
    add(difficulty == Difficulty::Medium ? "Средняя ✓" : "Средняя",
        Action::Medium);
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

bool Menu::contains(const Button& b, sf::Vector2f p) const {
  return b.rect.contains(p);
}

Menu::Action Menu::handleEvent(const sf::Event& event,
                               const sf::RenderWindow& window, Screen screen) {
  if (event.type != sf::Event::MouseButtonPressed ||
      event.mouseButton.button != sf::Mouse::Left)
    return Action::None;
  sf::Vector2f p =
      window.mapPixelToCoords({event.mouseButton.x, event.mouseButton.y});
  // Используем текущий размер окна для построения кнопок
  for (const auto& b :
       buildButtons(window.getSize(), screen, Difficulty::Medium)) {
    if (contains(b, p)) return b.action;
  }
  return Action::None;
}

void Menu::drawButton(sf::RenderWindow& window, const Button& button,
                      bool hover) {
  sf::RectangleShape rect({button.rect.width, button.rect.height});
  rect.setPosition(button.rect.left, button.rect.top);
  rect.setFillColor(hover ? sf::Color(85, 105, 150) : sf::Color(55, 65, 95));
  rect.setOutlineColor(sf::Color(210, 220, 255));
  rect.setOutlineThickness(2.f);
  window.draw(rect);

  if (m_font) {
    sf::Text t;
    t.setFont(*m_font);
    t.setString(util::utf8(button.text));
    t.setCharacterSize(static_cast<unsigned int>(
        button.rect.height *
        0.45f));  // размер шрифта относительно высоты кнопки
    t.setFillColor(sf::Color::White);
    sf::FloatRect bounds = t.getLocalBounds();
    t.setOrigin(bounds.left + bounds.width / 2.f,
                bounds.top + bounds.height / 2.f);
    t.setPosition(button.rect.left + button.rect.width / 2.f,
                  button.rect.top + button.rect.height / 2.f);
    window.draw(t);
  }
}

void Menu::drawTitle(sf::RenderWindow& window, const std::string& text,
                     float relativeY, unsigned size) {
  if (!m_font) return;
  sf::Text t;
  t.setFont(*m_font);
  t.setString(util::utf8(text));
  t.setCharacterSize(size);
  t.setFillColor(sf::Color(245, 245, 255));
  sf::FloatRect b = t.getLocalBounds();
  t.setOrigin(b.left + b.width / 2.f, b.top + b.height / 2.f);
  // Вычисляем абсолютную Y-позицию как процент от высоты окна
  float yPos = static_cast<float>(window.getSize().y) * relativeY;
  t.setPosition(static_cast<float>(window.getSize().x) / 2.f, yPos);
  window.draw(t);
}

void Menu::draw(sf::RenderWindow& window, Screen screen, Difficulty difficulty,
                int score, float deathTimer) {
  window.clear(sf::Color(18, 22, 34));

  // Получаем размер окна для адаптивных расчётов
  sf::Vector2u size = window.getSize();

  // Заголовки с относительными координатами Y (от 0 до 1)
  if (screen == Screen::Main) {
    drawTitle(window, "2.5D SFML SHOOTER", 0.13f,
              static_cast<unsigned>(size.y * 0.06f));
  } else if (screen == Screen::Difficulty) {
    drawTitle(window, "Сложность", 0.13f,
              static_cast<unsigned>(size.y * 0.06f));
  } else if (screen == Screen::MapSelect) {
    drawTitle(window, "Выбор карты", 0.13f,
              static_cast<unsigned>(size.y * 0.06f));
  } else if (screen == Screen::Death) {
    drawTitle(window, "ВЫ УМЕРЛИ", 0.25f,
              static_cast<unsigned>(size.y * 0.075f));
    std::ostringstream ss;
    ss << "Респавн через " << static_cast<int>(deathTimer + 1.f);
    drawTitle(window, ss.str(), 0.38f, static_cast<unsigned>(size.y * 0.045f));
    return;  // на экране смерти кнопок нет
  } else if (screen == Screen::Victory) {
    drawTitle(window, "УРОВЕНЬ ПРОЙДЕН!", 0.20f,
              static_cast<unsigned>(size.y * 0.07f));
    std::ostringstream ss;
    ss << "Score: " << score;
    drawTitle(window, ss.str(), 0.30f, static_cast<unsigned>(size.y * 0.04f));
    // Кнопки рисуются ниже
  }

  // Рисуем кнопки (для экранов, где они есть)
  sf::Vector2f mouse = window.mapPixelToCoords(sf::Mouse::getPosition(window));
  for (const auto& b : buildButtons(size, screen, difficulty)) {
    drawButton(window, b, contains(b, mouse));
  }
}