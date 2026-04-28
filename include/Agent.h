#pragma once
#include <cmath>
#include <string>

// ── Team IDs ──────────────────────────────────────────────────────────────────
#define TEAM_RED     0
#define TEAM_GREEN   1
#define TEAM_BLUE    2
#define TEAM_YELLOW  3
#define TEAM_ORANGE  4
#define TEAM_PURPLE  5
#define TEAM_NEUTRAL 6
#define NUM_TEAMS    6   // 6 AI/player teams total

enum class AgentType {
    NEUTRAL,
    TEAM_LEADER,
    TEAM_FOLLOWER
};

class Agent {
public:
    float x, y;
    float vx, vy;
    float radius;
    float speed;
    int   team;
    AgentType type;
    bool  isHumanControlled;
    bool  alive;

    float wanderTimer;
    float wanderDirX, wanderDirY;
    float formOffsetX, formOffsetY;

    // Stickman animation state
    float walkCycle;   // 0..2*PI, advances each frame
    float facingAngle; // direction the stickman faces

    // Power-up effects
    float speedBoostTimer;
    float shieldTimer;
    float magnetTimer;

    Agent(float px, float py, int t = TEAM_NEUTRAL, AgentType at = AgentType::NEUTRAL);

    void  update(float deltaTime, float worldW, float worldH);
    void  setVelocity(float newVx, float newVy);
    void  moveTowards(float targetX, float targetY, float spd);
    float distanceTo(float tx, float ty) const;
    float distanceTo(const Agent* other) const;

    bool hasSpeedBoost() const { return speedBoostTimer > 0.f; }
    bool hasShield()     const { return shieldTimer     > 0.f; }
    bool hasMagnet()     const { return magnetTimer     > 0.f; }
};
