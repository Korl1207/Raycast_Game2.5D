#include "App.hpp"

App::App()
    : m_window(sf::VideoMode(1280, 720), "2.5D SFML Raycast Shooter", sf::Style::Default),
      m_game(m_window) {
    m_window.setFramerateLimit(120);
    m_window.setVerticalSyncEnabled(false);
}

void App::run() {
    sf::Clock clock;
    const float fixedDt = 1.f / 60.f;
    float accumulator = 0.f;

    while (m_window.isOpen()) {
        sf::Event event{};
        while (m_window.pollEvent(event)) {
            if (event.type == sf::Event::Closed) {
                m_window.close();
            }

            // Required for resize/maximize: keep the game coordinate system equal
            // to the current window size. Without this, the image stays tied to
            // the old 1280x720 view and looks broken after pressing maximize.
            if (event.type == sf::Event::Resized) {
                sf::FloatRect visibleArea(
                    0.f,
                    0.f,
                    static_cast<float>(event.size.width),
                    static_cast<float>(event.size.height));
                m_window.setView(sf::View(visibleArea));
            }

            m_game.handleEvent(event);
        }

        accumulator += clock.restart().asSeconds();
        if (accumulator > 0.25f) accumulator = 0.25f;
        while (accumulator >= fixedDt) {
            m_game.update(fixedDt);
            accumulator -= fixedDt;
        }

        m_window.clear();
        m_game.draw();
        m_window.display();
    }
}
