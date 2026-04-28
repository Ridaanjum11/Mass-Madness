#pragma once
#include <vector>
#include <string>
#include "Agent.h"

enum class GameState   { PLAYING, GAME_OVER };
enum class Difficulty  { EASY, MEDIUM, HARD };

struct DifficultyConfig {
    float botSpeedMult;
    float botDecisionRate;
    float botAggressionBias;
    int   initialFollowers;
    float neutralSpawnRate;
};

static const DifficultyConfig DIFFICULTY_CONFIGS[3] = {
    { 0.80f, 2.2f, 4,  3, 4.0f },  // EASY
    { 1.00f, 1.6f, 2,  4, 5.0f },  // MEDIUM
    { 1.25f, 0.9f, 0,  6, 7.0f },  // HARD
};

struct TeamAIState {
    float targetX, targetY;
    float decisionTimer;
    float aggressionTimer;
    bool  fleeing;
    bool  hunting;
    std::string botName;
};

struct Obstacle {
    float x, y, w, h;
    int   type; // 0=building  1=park  2=stadium  3=shop  4=skyscraper
};

enum class PowerUpKind { SPEED, SHIELD, MAGNET };

struct PowerUp {
    float       x, y;
    PowerUpKind kind;
    bool        active;
    float       respawnTimer;
};

// Crowd momentum
static constexpr float CROWD_MOMENTUM_BASE    = 1.0f;
static constexpr float CROWD_MOMENTUM_PENALTY = 0.008f;

struct TeamAIDecision {
    float targetX, targetY;
    bool  fleeing, hunting;
    float aggressionTimer;
};

class Simulation {
public:
    float worldW, worldH;

    std::vector<Agent*> agents;
    Agent* leaders[NUM_TEAMS];
    int    teamSize[NUM_TEAMS];

    int    playerTeam;
    std::string playerName;

    std::vector<Obstacle> obstacles;
    std::vector<PowerUp>  powerUps;

    // ── Tightened orbit radius — followers cluster closer ─────────────────────
    float collectRadius;
    float absorptionRadius;
    float followerOrbitRadius;   // was 42, now 26 — much tighter crowd

    float     gameTimeRemaining;
    float     neutralRespawnTimer;
    float     botSpawnTimer;
    int       nextBotTeamIdx;
    GameState state;
    int       winnerTeam;
    Difficulty difficulty;

    TeamAIState      aiState[NUM_TEAMS];
    TeamAIDecision   aiDecision[NUM_TEAMS];
    unsigned int     rngState;

    Simulation(float w, float h, int playerTeam, Difficulty diff);
    ~Simulation();

    void spawnNeutralAgents(int count);
    void spawnTeam(int team, float leaderX, float leaderY, int numFollowers, bool humanLeader);
    void spawnObstacles();
    void spawnPowerUps();
    void spawnNewBot();
    void update(float deltaTime);

    int   getNeutralCount()   const;
    int   getTotalCitizens()  const;
    float getTeamPercent(int team) const;
    bool  checkWinCondition();
    bool  isInsideObstacle(float x, float y, float radius) const;

    void parallelUpdateAgents(float deltaTime);
    void parallelAIDecisions(float deltaTime);

private:
    void updateNeutralAgents(float deltaTime);
    void updateFollowers(float deltaTime);
    void updateAILeaders(float deltaTime);
    void handleCollections();
    void handleAbsorptions();
    void handlePowerUps(float deltaTime);
    void applyCrowdMomentum();
    void resolveObstacleCollisions();
    void removeDeadAgents();

    TeamAIDecision computeTeamDecision(int team, float deltaTime);

    Agent* findNearestNeutral(float x, float y)              const;
    Agent* findNearestEnemyLeader(int myTeam, float x, float y) const;
    int    findLargestEnemyTeam(int myTeam)                  const;
    int    findSmallestEnemyTeam(int myTeam)                 const;
    float  fastRandFloat(float lo, float hi);
    unsigned int fastRand();

    static const char* BOT_NAMES[20];
};
