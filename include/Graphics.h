#pragma once
#include <SFML/Graphics.hpp>
#include "Simulation.h"

struct TeamColors { sf::Color primary, light, dark; };

// ── Color picker result ───────────────────────────────────────────────────────
struct MenuResult {
    bool   valid;
    int    playerTeam;
    Difficulty difficulty;
    std::string playerName;
};


// ── Sound manager — DISABLED (SFML 3.0 Audio API changed) ──────────────────
class SoundManager {
public:
    SoundManager();
    void playCollect() {};
    void playAbsorb() {};
    void playPowerUp() {};
    void playGameOver(bool won) {};
    void playMenuClick() {};
};

class Graphics {
public:
    sf::RenderWindow   window;
    sf::Font           font;
    bool               fontLoaded;
    sf::CircleShape    agentCircle;
    sf::RectangleShape mapBlock, hudBar;

    SoundManager       sounds;

    static const TeamColors COLORS[NUM_TEAMS + 1];
    static const char* TEAM_NAMES[NUM_TEAMS];
    static const char* COLOR_LABELS[NUM_TEAMS];   // now actual colour names

    Graphics(unsigned int width, unsigned int height);
    bool isOpen() const;
    bool wantsRestart();

    MenuResult runMenu();

    void processEvents(Simulation* sim);
    void render(Simulation* sim);

    // ── Sound trigger helpers (called from render loop) ───────────────────────
    void checkAndPlaySounds(Simulation* sim);

private:
    float windowW, windowH;
    float camX, camY;
    bool  keyUp, keyDown, keyLeft, keyRight;
    bool  restartRequested;

    // For sound event detection
    int   prevNeutralCount;
    int   prevPlayerTeamSize;
    bool  gameOverSoundPlayed;

    // Menu helpers
    void drawMenuBackground(float t);
    void drawStarfield();
    void drawShootingStars(float t);
    void drawCitySkyline(sf::Color factionAccent);
    void drawCornerBracket(float x, float y, float w, float h, int corner,
                          sf::Color col, float len);
    void drawCardPanel(float x, float y, float w, float h, sf::Color accent, float t);
    void drawColorSwatch(float cx, float cy, float r, int teamIdx,
                         bool selected, bool hovered, float t);
    void drawDifficultyButton(float x, float y, float w, float h,
                              const std::string& label, bool selected, bool hovered,
                              sf::Color accent);

    // Game rendering
    sf::Vector2f worldToScreen(float wx, float wy) const;
    void updateCamera(Simulation* sim);
    void drawBackground(Simulation* sim);
    void drawObstacles(Simulation* sim);
    void drawPowerUps(Simulation* sim);

    void drawStickman(float wx, float wy, sf::Color col, float scale,
                      float walkPhase, bool isPlayer,
                      bool hasShield, bool hasSpeedBoost, bool hasMagnet,
                      const std::string& nameTag = "", int followerCount = -1);

    void drawAgents(Simulation* sim);
    void drawHUD(Simulation* sim);
    void drawGameOver(Simulation* sim);
    void applyPlayerInput(Simulation* sim, float dt);

    // Power-up icon helpers
    void drawSpeedIcon (float cx, float cy, float r, sf::Color col, float pulse);
    void drawShieldIcon(float cx, float cy, float r, sf::Color col, float pulse);
    void drawMagnetIcon(float cx, float cy, float r, sf::Color col, float pulse);
};
