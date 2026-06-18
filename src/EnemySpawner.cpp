#include "EnemySpawner.hpp"
#include "Game.hpp"
#include "Utilities.hpp"
#include <algorithm>
#include <cmath>

void EnemySpawner::configure(Difficulty difficulty, const std::vector<sf::Vector2f>& spawnPoints) {
    m_difficulty = difficulty;
    m_spawnPoints = spawnPoints;
    switch (difficulty) {
        case Difficulty::Easy: m_settings = {0.7f, 0.8f, 0.9f, 1.0f, 3}; break;
        case Difficulty::Medium: m_settings = {1.0f, 1.0f, 1.0f, 1.2f, 5}; break;
        case Difficulty::Hard: m_settings = {1.5f, 1.8f, 1.3f, 1.8f, 7}; break;
    }
    reset();
}

void EnemySpawner::reset() {
    m_currentWave = 0;
    m_totalThisWave = 0;
    m_spawnedThisWave = 0;
    m_killedThisWave = 0;
    m_spawnTimer = 0.f;
    m_nextWaveTimer = 1.f;
    m_waitingNextWave = true;
    m_complete = false;
    m_remainingToSpawn = {};
}

EnemySpawner::WavePlan EnemySpawner::makeWave(int waveIndex) const {
    WavePlan plan;
    plan.grunts = 4 + waveIndex * 2;
    plan.snipers = 1 + waveIndex;
    plan.brutes = std::max(0, waveIndex - 1);
    plan.grunts = std::max(1, static_cast<int>(std::round(plan.grunts * m_settings.enemyCountMultiplier)));
    plan.snipers = std::max(1, static_cast<int>(std::round(plan.snipers * m_settings.enemyCountMultiplier)));
    plan.brutes = static_cast<int>(std::round(plan.brutes * m_settings.enemyCountMultiplier));
    return plan;
}

void EnemySpawner::startWave() {
    m_remainingToSpawn = makeWave(m_currentWave);
    m_totalThisWave = m_remainingToSpawn.grunts + m_remainingToSpawn.snipers + m_remainingToSpawn.brutes;
    m_spawnedThisWave = 0;
    m_killedThisWave = 0;
    m_spawnTimer = 0.f;
    m_waitingNextWave = false;
}

void EnemySpawner::update(Game& game, float dt) {
    if (m_complete) return;

    if (m_waitingNextWave) {
        m_nextWaveTimer -= dt;
        if (m_nextWaveTimer <= 0.f) startWave();
        return;
    }

    if (m_spawnedThisWave < m_totalThisWave) {
        m_spawnTimer -= dt;
        if (m_spawnTimer <= 0.f) {
            const int group = util::randomInt(3, 4);
            int spawnedNow = 0;
            for (int i = 0; i < group && m_spawnedThisWave < m_totalThisWave; ++i) {
                if (spawnOne(game)) ++spawnedNow;
                else break;
            }
            m_spawnTimer = spawnedNow > 0 ? 2.f : 3.f;
        }
    }

    if (m_killedThisWave >= m_totalThisWave && m_spawnedThisWave >= m_totalThisWave) {
        ++m_currentWave;
        if (m_currentWave >= m_settings.waves) {
            m_complete = true;
        } else {
            m_waitingNextWave = true;
            m_nextWaveTimer = 3.f;
        }
    }
}

void EnemySpawner::onEnemyKilled() { ++m_killedThisWave; }

int EnemySpawner::remainingInWave() const {
    return std::max(0, m_totalThisWave - m_killedThisWave);
}

bool EnemySpawner::spawnOne(Game& game) {
    bool ok = false;
    sf::Vector2f pos = findSpawnPosition(game, &ok);
    if (!ok) return false;

    EnemyType type = EnemyType::Grunt;
    if (m_remainingToSpawn.brutes > 0) {
        type = EnemyType::Brute;
        --m_remainingToSpawn.brutes;
    } else if (m_remainingToSpawn.snipers > 0) {
        type = EnemyType::Sniper;
        --m_remainingToSpawn.snipers;
    } else if (m_remainingToSpawn.grunts > 0) {
        type = EnemyType::Grunt;
        --m_remainingToSpawn.grunts;
    } else return false;

    game.spawnEnemy(type, pos);
    ++m_spawnedThisWave;
    return true;
}

sf::Vector2f EnemySpawner::findSpawnPosition(Game& game, bool* ok) const {
    *ok = false;
    if (m_spawnPoints.empty()) return {1.5f, 1.5f};

    for (int attempt = 0; attempt < 80; ++attempt) {
        const sf::Vector2f base = m_spawnPoints[util::randomInt(0, static_cast<int>(m_spawnPoints.size()) - 1)];
        sf::Vector2f candidate{base.x + util::randomFloat(-3.f, 3.f), base.y + util::randomFloat(-3.f, 3.f)};
        candidate.x = std::floor(candidate.x) + 0.5f;
        candidate.y = std::floor(candidate.y) + 0.5f;
        if (util::distance(candidate, base) > 3.f) continue;
        if (util::distance(candidate, game.player().position()) < 8.f) continue;
        if (game.map().isBlockedCircle(candidate, 0.45f)) continue;
        if (!game.canEnemyMoveTo(candidate, 0.45f, nullptr)) continue;
        *ok = true;
        return candidate;
    }
    return m_spawnPoints.front();
}
