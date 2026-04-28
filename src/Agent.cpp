#include "../include/Agent.h"
#include <cmath>

Agent::Agent(float px, float py, int t, AgentType at)
    : x(px), y(py), vx(0.f), vy(0.f),
      radius(5.f), speed(90.f),
      team(t), type(at),
      isHumanControlled(false),
      alive(true),
      wanderTimer(0.f), wanderDirX(1.f), wanderDirY(0.f),
      formOffsetX(0.f), formOffsetY(0.f),
      walkCycle(0.f), facingAngle(0.f),
      speedBoostTimer(0.f), shieldTimer(0.f), magnetTimer(0.f)
{
    if (type == AgentType::TEAM_LEADER)   { radius = 9.f;  speed = 120.f; }
    if (type == AgentType::TEAM_FOLLOWER) { speed = 105.f; }
}

float Agent::distanceTo(float tx, float ty) const {
    float dx = tx - x, dy = ty - y;
    return std::sqrt(dx*dx + dy*dy);
}
float Agent::distanceTo(const Agent* other) const { return distanceTo(other->x, other->y); }

void Agent::setVelocity(float newVx, float newVy) {
    vx = newVx; vy = newVy;
    if (newVx != 0.f || newVy != 0.f)
        facingAngle = std::atan2(newVy, newVx);
}

void Agent::moveTowards(float targetX, float targetY, float spd) {
    float dx = targetX - x, dy = targetY - y;
    float dist = std::sqrt(dx*dx + dy*dy);
    if (dist > 1.f) {
        vx = (dx/dist)*spd;
        vy = (dy/dist)*spd;
        facingAngle = std::atan2(dy, dx);
    } else {
        vx = 0.f; vy = 0.f;
    }
}

void Agent::update(float deltaTime, float worldW, float worldH) {
    // Tick power-up timers
    if (speedBoostTimer > 0.f) speedBoostTimer -= deltaTime;
    if (shieldTimer     > 0.f) shieldTimer     -= deltaTime;
    if (magnetTimer     > 0.f) magnetTimer     -= deltaTime;

    x += vx * deltaTime;
    y += vy * deltaTime;

    // Advance walk animation when moving
    float spd2 = vx*vx + vy*vy;
    if (spd2 > 100.f)
        walkCycle += deltaTime * 6.f;
    if (walkCycle > 6.2832f) walkCycle -= 6.2832f;

    float margin = radius + 2.f;
    if (x < margin)          { x = margin;          vx =  std::abs(vx); }
    if (x > worldW - margin) { x = worldW - margin; vx = -std::abs(vx); }
    if (y < margin)          { y = margin;           vy =  std::abs(vy); }
    if (y > worldH - margin) { y = worldH - margin; vy = -std::abs(vy); }
}