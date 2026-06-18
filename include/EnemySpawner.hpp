#pragma once

#include <SFML/System/Vector2.hpp>
#include <vector>

class Game;

enum class Difficulty {
    Easy,
    Medium,
    Hard
};

struct DifficultySettings {
    float enemyDamageMultiplier = 1.f;
    float enemyHpMultiplier = 1.f;
    float enemySpeedMultiplier = 1.f;
    float enemyCountMultiplier = 1.f;
    int waves = 5;
};

class EnemySpawner {
public:
    void configure(Difficulty difficulty, const std::vector<sf::Vector2f>& spawnPoints);
    void reset();
    void update(Game& game, float dt);
    void onEnemyKilled();

    int currentWave() const { return m_currentWave + 1; }
    int totalWaves() const { return m_settings.waves; }
    int remainingInWave() const;
    int totalInWave() const { return m_totalThisWave; }
    bool complete() const { return m_complete; }
    DifficultySettings settings() const { return m_settings; }

private:
    struct WavePlan {
        int grunts = 0;
        int snipers = 0;
        int brutes = 0;
    };

    void startWave();
    WavePlan makeWave(int waveIndex) const;
    bool spawnOne(Game& game);
    sf::Vector2f findSpawnPosition(Game& game, bool* ok) const;

    Difficulty m_difficulty = Difficulty::Medium;
    DifficultySettings m_settings;
    std::vector<sf::Vector2f> m_spawnPoints;

    int m_currentWave = 0;
    WavePlan m_remainingToSpawn;
    int m_totalThisWave = 0;
    int m_spawnedThisWave = 0;
    int m_killedThisWave = 0;
    float m_spawnTimer = 0.f;
    float m_nextWaveTimer = 1.f;
    bool m_waitingNextWave = true;
    bool m_complete = false;
};
