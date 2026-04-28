#include <iostream>
#include <cstdlib>
#include <ctime>
#include "../include/Simulation.h"
#include "../include/Graphics.h"

// ── World layout —positions relative to 2400×1600 world ──────────────────────
static const float WORLD_W = 2400.f;
static const float WORLD_H = 1600.f;

// Spawn positions for each team — one per corner + mid-edges
static const float SPAWN_X[NUM_TEAMS] = { 200.f, 2200.f,  200.f, 2200.f, 1200.f, 1200.f };
static const float SPAWN_Y[NUM_TEAMS] = { 160.f,  160.f, 1440.f, 1440.f,  160.f, 1440.f };

static void setupSimulation(Simulation& sim, int playerTeam, Difficulty diff){
    const DifficultyConfig& cfg = DIFFICULTY_CONFIGS[(int)diff];

    for(int t=0; t<NUM_TEAMS; t++){
        bool isHuman = (t == playerTeam);
        sim.spawnTeam(t, SPAWN_X[t], SPAWN_Y[t], cfg.initialFollowers, isHuman);
    }
    sim.spawnNeutralAgents(350);
}

int main(){
    std::cout << "================================================\n";
    std::cout << "   MASS MADNESS  —  Crowd Simulation Game\n";
    std::cout << "================================================\n";
    std::cout << "Arrow Keys : Move your leader\n";
    std::cout << "R          : Restart (on Game Over screen)\n";
    std::cout << "ESC        : Quit\n";
    std::cout << "Power-ups  : S=Speed  P=Shield  M=Magnet\n";
    std::cout << "================================================\n";
    std::cout << "Parallel computing:\n";
    std::cout << "  OpenMP  — agent physics + AI loops\n";
    std::cout << "  MPI-pattern — per-team AI rank decisions\n";
    std::cout << "  OpenCL  — obstacle GPU kernel (needs -DUSE_OPENCL)\n";
    std::cout << "================================================\n\n";
    std::cout.flush();

    const unsigned WIN_W = 1200;
    const unsigned WIN_H = 800;

    try {
        Graphics gfx(WIN_W, WIN_H);
        if(!gfx.isOpen()){ std::cerr << "ERROR: Could not open window!\n"; return 1; }

        // ── Run pre-game menu ──────────────────────────────────────────────
        MenuResult menu = gfx.runMenu();
        if(!menu.valid || !gfx.isOpen()){
            std::cout << "Exited from menu.\n";
            return 0;
        }

        std::cout << "Player chose colour slot " << menu.playerTeam
                  << "  difficulty=" << (int)menu.difficulty << "\n\n";
        std::cout.flush();

        // ── Outer restart loop ─────────────────────────────────────────────
        while(gfx.isOpen()){
            Simulation sim(WORLD_W, WORLD_H, menu.playerTeam, menu.difficulty);
            sim.playerName = menu.playerName;
            setupSimulation(sim, menu.playerTeam, menu.difficulty);

            std::cout << "World: " << WORLD_W << "x" << WORLD_H << "\n";
            std::cout << "Agents spawned: " << sim.agents.size() << "\n";
            std::cout << "Power-ups: " << sim.powerUps.size() << "\n";
            std::cout.flush();

            sf::Clock clock;
            int  frameCount = 0;
            bool printed    = false;

            // ── Inner game loop ────────────────────────────────────────────
            while(gfx.isOpen()){
                float dt = clock.restart().asSeconds();
                if(dt > 0.05f) dt = 0.05f;

                gfx.processEvents(&sim);
                sim.update(dt);
                gfx.render(&sim);

                frameCount++;
                if(frameCount % 120 == 0){
                    int secs = (int)sim.gameTimeRemaining;
                    std::cout << "Time:" << secs/60 << "m" << secs%60 << "s";
                    for(int t=0;t<NUM_TEAMS;t++)
                        if(t==menu.playerTeam) std::cout << " [YOU]:" << sim.teamSize[t];
                        else std::cout << " " << sim.aiState[t].botName << ":" << sim.teamSize[t];
                    std::cout << " N:" << sim.getNeutralCount() << "\n";
                    std::cout.flush();
                }

                if(sim.state == GameState::GAME_OVER){
                    if(!printed){
                        std::cout << "\n*** GAME OVER ***\n";
                        if(sim.winnerTeam == menu.playerTeam)
                            std::cout << "*** YOU WIN! ***\n";
                        else
                            std::cout << "*** " << sim.aiState[sim.winnerTeam].botName << " WINS! ***\n";
                        printed = true;
                    }
                    if(gfx.wantsRestart()){
                        std::cout << "\n--- Restarting ---\n\n";
                        std::cout.flush();
                        break;
                    }
                }
            }
            if(!gfx.isOpen()) break;
        }

    } catch(const std::exception& e){
        std::cerr << "Exception: " << e.what() << "\n"; return 1;
    }
    return 0;
}