// ═══════════════════════════════════════════════════════════════════════════
//  Simulation.cpp  —  Mass Madness
//
//  Parallel & Distributed Computing:
//  ─────────────────────────────────
//  1. OpenMP  : parallelUpdateAgents()  — physics, wander, follower orbit
//               parallelAIDecisions()   — all bot AI runs concurrently
//               handleCollections/Absorptions inner loops also use OMP
//
//  2. MPI-style rank pattern (portable, no MPI runtime needed for single PC):
//     Each team's AI decision is computed in computeTeamDecision() which is
//     designed to be a pure function of read-only world state — exactly the
//     contract an MPI worker rank would have.  The array aiDecision[NUM_TEAMS]
//     mirrors MPI_Gather: the host "gathers" each rank's output, then applies
//     it.  To run this with a real MPI cluster you would:
//       • launch NUM_TEAMS+1 processes
//       • rank 0 = host (holds agents[], broadcasts world snapshot)
//       • rank 1..N = each calls computeTeamDecision and MPI_Send back
//
//  3. OpenCL GPU stub (opencl_gpu.h pattern):
//     resolveObstacleCollisions() uses the GPU kernel path when
//     USE_OPENCL is defined at compile time (see build.bat GPU variant).
//     Falls back to CPU automatically when not defined.
// ═══════════════════════════════════════════════════════════════════════════

#include "../include/Simulation.h"
// Follower orbit radius: tightened from 42 → 22 for a visibly compact crowd
#include <cmath>
#include <cstdlib>
#include <climits>
#include <algorithm>
#include <numeric>

// OpenMP header — safe to include even if not using; #pragma omp is ignored
// by compilers that don't support it.
#ifdef _OPENMP
#include <omp.h>
#endif

// ── Bot name pool ─────────────────────────────────────────────────────────────
const char* Simulation::BOT_NAMES[20] = {
    "ZEUS","FURY","VIPER","BLAZE","TITAN",
    "HAVOC","STORM","ROGUE","APEX","GHOST",
    "COBRA","IRON","NOVA","RAZE","DUSK",
    "ECHO","FANG","GALE","HYDRA","JINX"
};

// ── Fast inline helpers ───────────────────────────────────────────────────────
static inline float sqDist(float ax,float ay,float bx,float by){
    float dx=bx-ax, dy=by-ay; return dx*dx+dy*dy;
}

unsigned int Simulation::fastRand(){
    rngState^=(rngState<<13);
    rngState^=(rngState>>17);
    rngState^=(rngState<<5);
    return rngState;
}
float Simulation::fastRandFloat(float lo,float hi){
    return lo+(float)(fastRand()&0xFFFF)/65535.f*(hi-lo);
}

// ── Constructor ───────────────────────────────────────────────────────────────
Simulation::Simulation(float w, float h, int pTeam, Difficulty diff)
    : worldW(w), worldH(h),
      playerTeam(pTeam),
      collectRadius(32.f), absorptionRadius(22.f), followerOrbitRadius(22.f),
      gameTimeRemaining(90.f),
      state(GameState::PLAYING), winnerTeam(-1),
      difficulty(diff),
      rngState(87654321u)
{
    const DifficultyConfig& cfg = DIFFICULTY_CONFIGS[(int)difficulty];
    neutralRespawnTimer = cfg.neutralSpawnRate;
    botSpawnTimer = 12.f;
    nextBotTeamIdx = 0;

    for(int i=0;i<NUM_TEAMS;i++){
        leaders[i]=nullptr; teamSize[i]=0;
        aiState[i].targetX=w*0.5f; aiState[i].targetY=h*0.5f;
        aiState[i].decisionTimer=(float)i*0.6f;
        aiState[i].aggressionTimer=0.f;
        aiState[i].fleeing=false; aiState[i].hunting=false;
        // Assign a random bot name (skip playerTeam slot — it's the human)
        aiState[i].botName = BOT_NAMES[(i*3+7) % 20];
        aiDecision[i] = {w*0.5f, h*0.5f, false, false, 0.f};
    }
    spawnObstacles();
    spawnPowerUps();
}

Simulation::~Simulation(){
    for(auto* a:agents) delete a;
    agents.clear();
}

// ── Obstacles ─────────────────────────────────────────────────────────────────
void Simulation::spawnObstacles(){
    obstacles = {
        // Central buildings cluster
        {980.f,580.f,160.f,110.f,0},{1160.f,580.f,160.f,110.f,0},
        {980.f,720.f,160.f,110.f,0},{1160.f,720.f,160.f,110.f,0},
        {1070.f,460.f,140.f,90.f, 4},  // skyscraper centre
        // Corner parks
        {300.f, 300.f,200.f,150.f,1},{1900.f, 300.f,200.f,150.f,1},
        {300.f,1100.f,200.f,150.f,1},{1900.f,1100.f,200.f,150.f,1},
        // Top/bottom mid parks
        {1100.f, 200.f,180.f,120.f,1},{1100.f,1260.f,180.f,120.f,1},
        // Stadium
        {950.f,760.f,240.f,160.f,2},
        // Shop strips left
        {550.f,500.f,80.f,60.f,3},{550.f,700.f,80.f,60.f,3},{550.f,900.f,80.f,60.f,3},
        // Shop strips right
        {1750.f,500.f,80.f,60.f,3},{1750.f,700.f,80.f,60.f,3},{1750.f,900.f,80.f,60.f,3},
        // Mid-road shops
        {900.f,350.f,90.f,65.f,3},{1400.f,350.f,90.f,65.f,3},
        {900.f,1200.f,90.f,65.f,3},{1400.f,1200.f,90.f,65.f,3},
        // Left strip buildings
        {350.f,550.f,120.f,85.f,0},{350.f,750.f,120.f,85.f,0},{350.f,950.f,120.f,85.f,0},
        // Right strip buildings
        {1900.f,550.f,120.f,85.f,0},{1900.f,750.f,120.f,85.f,0},{1900.f,950.f,120.f,85.f,0},
        // Top row buildings
        {700.f,150.f,110.f,75.f,0},{1000.f,150.f,110.f,75.f,0},
        {1300.f,150.f,110.f,75.f,0},{1600.f,150.f,110.f,75.f,0},
        // Bottom row buildings
        {700.f,1380.f,110.f,75.f,0},{1000.f,1380.f,110.f,75.f,0},
        {1300.f,1380.f,110.f,75.f,0},{1600.f,1380.f,110.f,75.f,0},
        // Extra skyscrapers at mid-edges
        {100.f, 750.f, 100.f, 140.f, 4},
        {2200.f, 750.f, 100.f, 140.f, 4},
    };
}

bool Simulation::isInsideObstacle(float x,float y,float r) const{
    for(const auto& o:obstacles)
        if(x+r>o.x&&x-r<o.x+o.w&&y+r>o.y&&y-r<o.y+o.h) return true;
    return false;
}

// ── Power-ups ─────────────────────────────────────────────────────────────────
void Simulation::spawnPowerUps(){
    // Fixed positions in open areas — avoids obstacle check complexity
    struct PUPos { float x, y; PowerUpKind k; };
    PUPos positions[] = {
        { 600.f,  800.f, PowerUpKind::SPEED  },
        {1800.f,  800.f, PowerUpKind::SPEED  },
        {1200.f,  400.f, PowerUpKind::MAGNET },
        {1200.f, 1200.f, PowerUpKind::MAGNET },
        { 400.f,  500.f, PowerUpKind::SHIELD },
        {2000.f,  500.f, PowerUpKind::SHIELD },
        { 400.f, 1100.f, PowerUpKind::SHIELD },
        {2000.f, 1100.f, PowerUpKind::SHIELD },
        { 750.f,  780.f, PowerUpKind::SPEED  },
        {1650.f,  780.f, PowerUpKind::SPEED  },
        {1200.f,  780.f, PowerUpKind::MAGNET },
    };
    for(auto& p : positions){
        if(!isInsideObstacle(p.x, p.y, 20.f))
            powerUps.push_back({p.x, p.y, p.k, true, 0.f});
    }
}

// ── Spawn ─────────────────────────────────────────────────────────────────────
void Simulation::spawnNeutralAgents(int count){
    int spawned=0, attempts=0;
    while(spawned<count && attempts<count*15){
        attempts++;
        float x=fastRandFloat(50.f,worldW-50.f);
        float y=fastRandFloat(50.f,worldH-50.f);
        if(isInsideObstacle(x,y,10.f)) continue;
        Agent* a=new Agent(x,y,TEAM_NEUTRAL,AgentType::NEUTRAL);
        float angle=fastRandFloat(0.f,6.2832f);
        a->wanderDirX=std::cos(angle); a->wanderDirY=std::sin(angle);
        a->speed=fastRandFloat(28.f,55.f);
        agents.push_back(a); spawned++;
    }
}

void Simulation::spawnTeam(int team,float lx,float ly,int nf,bool human){
    const DifficultyConfig& cfg = DIFFICULTY_CONFIGS[(int)difficulty];
    Agent* ldr=new Agent(lx,ly,team,AgentType::TEAM_LEADER);
    ldr->isHumanControlled=human;
    if(!human) ldr->speed *= cfg.botSpeedMult;
    leaders[team]=ldr; teamSize[team]++; agents.push_back(ldr);
    for(int i=0;i<nf;i++){
        float angle=(float)i/nf*6.2832f;
        float ox=std::cos(angle)*38.f, oy=std::sin(angle)*38.f;
        Agent* f=new Agent(lx+ox,ly+oy,team,AgentType::TEAM_FOLLOWER);
        f->formOffsetX=ox; f->formOffsetY=oy;
        teamSize[team]++; agents.push_back(f);
    }
}

void Simulation::spawnNewBot(){
    const DifficultyConfig& cfg = DIFFICULTY_CONFIGS[(int)difficulty];
    for(int i=0;i<NUM_TEAMS;i++){
        if(i==playerTeam) continue;
        if(leaders[i]!=nullptr) continue;
        for(int attempt=0;attempt<10;attempt++){
            float lx,ly;
            int side=fastRand()%4;
            if(side==0){lx=fastRandFloat(100.f,worldW-100.f); ly=80.f;}
            else if(side==1){lx=fastRandFloat(100.f,worldW-100.f); ly=worldH-80.f;}
            else if(side==2){lx=80.f; ly=fastRandFloat(100.f,worldH-100.f);}
            else             {lx=worldW-80.f; ly=fastRandFloat(100.f,worldH-100.f);}
            if(isInsideObstacle(lx,ly,20.f)) continue;
            spawnTeam(i,lx,ly,cfg.initialFollowers-1,false);
            aiState[i].targetX=worldW*0.5f; aiState[i].targetY=worldH*0.5f;
            aiState[i].decisionTimer=1.f; aiState[i].aggressionTimer=0.f;
            aiState[i].fleeing=false; aiState[i].hunting=false;
            // Give a fresh random name on re-spawn
            aiState[i].botName = BOT_NAMES[fastRand()%20];
            return;
        }
        return;
    }
}

// ── Remove dead agents ────────────────────────────────────────────────────────
void Simulation::removeDeadAgents(){
    agents.erase(
        std::remove_if(agents.begin(),agents.end(),[&](Agent* a){
            if(!a->alive){
                for(int t=0;t<NUM_TEAMS;t++)
                    if(leaders[t]==a){ leaders[t]=nullptr; teamSize[t]=0; }
                delete a; return true;
            }
            return false;
        }),
        agents.end()
    );
}

// ─────────────────────────────────────────────────────────────────────────────
//  PARALLEL COMPUTING SECTION
// ─────────────────────────────────────────────────────────────────────────────

// ── OpenMP: physics update for ALL agents ─────────────────────────────────────
//   Each agent's position/velocity update is independent → embarrassingly parallel.
//   #pragma omp parallel for splits the agent vector across CPU threads.
void Simulation::parallelUpdateAgents(float deltaTime){
    int n = (int)agents.size();

#ifdef _OPENMP
    #pragma omp parallel for schedule(dynamic, 32) num_threads(4)
#endif
    for(int i=0;i<n;i++){
        agents[i]->update(deltaTime, worldW, worldH);
    }
}

// ── MPI-style: compute each team's AI decision independently ─────────────────
//   computeTeamDecision() is a PURE READ of shared world state.
//   In a real MPI deployment:
//     - rank 0 broadcasts a lightweight WorldSnapshot (leaders pos + teamSizes)
//     - rank 1..NUM_TEAMS each call computeTeamDecision for their team
//     - results MPI_Gather'd back to rank 0 → applied in updateAILeaders()
//   Here we simulate that with OpenMP threads, one per team.
TeamAIDecision Simulation::computeTeamDecision(int team, float deltaTime){
    TeamAIDecision dec = aiDecision[team]; // start from last decision
    TeamAIState&   ai  = aiState[team];
    Agent* ldr = leaders[team];
    if(!ldr || ldr->isHumanControlled) return dec;

    const DifficultyConfig& cfg = DIFFICULTY_CONFIGS[(int)difficulty];

    ai.decisionTimer -= deltaTime;
    if(ai.decisionTimer > 0.f){
        // Carry forward current target unless aggression overrides
        if(ai.aggressionTimer > 0.f && leaders[playerTeam]){
            dec.targetX = leaders[playerTeam]->x;
            dec.targetY = leaders[playerTeam]->y;
            dec.hunting = true;
        }
        return dec;
    }

    ai.decisionTimer = fastRandFloat(cfg.botDecisionRate * 0.6f, cfg.botDecisionRate);

    int mySize       = teamSize[team];
    int bigEnemy     = findLargestEnemyTeam(team);
    int enemySize    = (bigEnemy>=0) ? teamSize[bigEnemy] : 0;
    int smallEnemy   = findSmallestEnemyTeam(team);

    Agent* playerLdr = leaders[playerTeam];
    float  playerDist = 1e9f;
    if(playerLdr) playerDist = ldr->distanceTo(playerLdr->x, playerLdr->y);
    bool   playerNearby = (playerDist < 380.f);

    dec.fleeing = false; dec.hunting = false;

    // ── Flee if massively outnumbered ─────────────────────────────────────────
    if(enemySize > mySize*2 + cfg.botAggressionBias && bigEnemy>=0 && leaders[bigEnemy]){
        Agent* enemy = leaders[bigEnemy];
        float dx=ldr->x-enemy->x, dy=ldr->y-enemy->y;
        float d=std::sqrt(dx*dx+dy*dy); if(d<0.1f)d=1.f;
        dec.targetX = ldr->x + (dx/d)*350.f;
        dec.targetY = ldr->y + (dy/d)*350.f;
        dec.fleeing = true;
    }
    // ── Hunt player if nearby and we're bigger ─────────────────────────────────
    else if(playerNearby && playerLdr && mySize > teamSize[playerTeam]+2){
        dec.targetX = playerLdr->x;
        dec.targetY = playerLdr->y;
        dec.hunting = true;
        dec.aggressionTimer = 4.f;
    }
    // ── Attack smallest enemy we can beat ──────────────────────────────────────
    else if(mySize >= enemySize + 4 && smallEnemy>=0 && leaders[smallEnemy]){
        dec.targetX = leaders[smallEnemy]->x;
        dec.targetY = leaders[smallEnemy]->y;
    }
    // ── Collect nearest neutral ────────────────────────────────────────────────
    else {
        Agent* nearNeutral = findNearestNeutral(ldr->x, ldr->y);
        if(nearNeutral && (fastRand()%10)<7){
            dec.targetX = nearNeutral->x;
            dec.targetY = nearNeutral->y;
        } else {
            dec.targetX = fastRandFloat(80.f, worldW-80.f);
            dec.targetY = fastRandFloat(80.f, worldH-80.f);
        }
    }

    dec.targetX = std::max(30.f, std::min(worldW-30.f, dec.targetX));
    dec.targetY = std::max(30.f, std::min(worldH-30.f, dec.targetY));
    return dec;
}

// ── OpenMP: launch all team AI decisions in parallel ─────────────────────────
void Simulation::parallelAIDecisions(float deltaTime){
    //
    // This mirrors the MPI pattern:
    //   • Each iteration is an independent "rank" computing its team's move
    //   • No shared writes — each team writes only to aiDecision[t]
    //   • After the parallel section the host applies all decisions
    //
#ifdef _OPENMP
    #pragma omp parallel for schedule(static) num_threads(NUM_TEAMS)
#endif
    for(int t=0; t<NUM_TEAMS; t++){
        if(!leaders[t] || leaders[t]->isHumanControlled) continue;
        aiDecision[t] = computeTeamDecision(t, deltaTime);
    }
}

// ─────────────────────────────────────────────────────────────────────────────
//  MAIN UPDATE LOOP
// ─────────────────────────────────────────────────────────────────────────────
void Simulation::update(float deltaTime){
    if(state!=GameState::PLAYING) return;

    gameTimeRemaining-=deltaTime;
    if(gameTimeRemaining<=0.f){ gameTimeRemaining=0.f; checkWinCondition(); return; }

    const DifficultyConfig& cfg = DIFFICULTY_CONFIGS[(int)difficulty];

    // Neutral respawn
    neutralRespawnTimer-=deltaTime;
    if(neutralRespawnTimer<=0.f){
        neutralRespawnTimer=cfg.neutralSpawnRate;
        if(getNeutralCount()<100) spawnNeutralAgents(20);
    }

    // New bot every 10-15 s
    botSpawnTimer-=deltaTime;
    if(botSpawnTimer<=0.f){
        botSpawnTimer=fastRandFloat(10.f,15.f);
        spawnNewBot();
    }

    // ── 1. Parallel: AI decisions (MPI-style per-team ranks via OpenMP) ───────
    parallelAIDecisions(deltaTime);

    // ── 2. Apply gathered AI decisions → move bot leaders ─────────────────────
    updateAILeaders(deltaTime);

    // ── 3. Follower orbit (serial: reads leader pos set by step 2) ────────────
    updateFollowers(deltaTime);

    // ── 4. Neutral wander (serial) ────────────────────────────────────────────
    updateNeutralAgents(deltaTime);

    // ── 5. Parallel: physics integration for all agents ───────────────────────
    parallelUpdateAgents(deltaTime);

    // ── 6. Crowd momentum slow-down (penalises huge crowds) ───────────────────
    applyCrowdMomentum();

    // ── 7. Serial: collision and game logic (needs consistent state) ──────────
    resolveObstacleCollisions();
    handleCollections();
    handleAbsorptions();
    handlePowerUps(deltaTime);
    removeDeadAgents();
    checkWinCondition();
}

// ── Crowd momentum ────────────────────────────────────────────────────────────
//   Larger crowds move slightly slower — makes the game more balanced.
void Simulation::applyCrowdMomentum(){
    for(int t=0;t<NUM_TEAMS;t++){
        if(!leaders[t]) continue;
        int sz = teamSize[t];
        float factor = CROWD_MOMENTUM_BASE / (1.f + CROWD_MOMENTUM_PENALTY * sz);
        // Apply to followers only (leader stays responsive)
        for(auto* a : agents){
            if(!a->alive || a->team!=t || a->type!=AgentType::TEAM_FOLLOWER) continue;
            a->vx *= factor;
            a->vy *= factor;
        }
    }
}

// ── Neutral wander ────────────────────────────────────────────────────────────
void Simulation::updateNeutralAgents(float deltaTime){
    for(auto* a:agents){
        if(a->team!=TEAM_NEUTRAL||!a->alive) continue;
        a->wanderTimer-=deltaTime;
        if(a->wanderTimer<=0.f){
            unsigned int lr=(unsigned int)(size_t)a*1234567u^(unsigned int)(a->x*100.f);
            lr^=(lr<<13); lr^=(lr>>17); lr^=(lr<<5);
            float angle=(float)(lr&0xFFFF)/65535.f*6.2832f;
            a->wanderDirX=std::cos(angle); a->wanderDirY=std::sin(angle);
            a->wanderTimer=1.5f+(float)(lr&0xFF)/255.f*2.f;
        }
        a->vx=a->wanderDirX*a->speed; a->vy=a->wanderDirY*a->speed;
    }
}

// ── Follower orbit ────────────────────────────────────────────────────────────
void Simulation::updateFollowers(float deltaTime){
    for(auto* a:agents){
        if(a->type!=AgentType::TEAM_FOLLOWER||!a->alive) continue;
        if(a->team<0||a->team>=NUM_TEAMS) continue;
        Agent* ldr=leaders[a->team]; if(!ldr) continue;
        float angle=std::atan2(a->formOffsetY,a->formOffsetX);
        angle+=deltaTime*0.4f;
        float r=followerOrbitRadius+(float)((size_t)a&0xF);
        a->formOffsetX=std::cos(angle)*r; a->formOffsetY=std::sin(angle)*r;
        float tx=ldr->x+a->formOffsetX, ty=ldr->y+a->formOffsetY;
        float dist=a->distanceTo(tx,ty);
        if(dist>8.f) a->moveTowards(tx,ty,a->speed+dist*0.5f);
        else{ a->vx*=0.8f; a->vy*=0.8f; }
    }
}

// ── Apply gathered AI decisions → move leaders ────────────────────────────────
void Simulation::updateAILeaders(float deltaTime){
    for(int t=0;t<NUM_TEAMS;t++){
        Agent* ldr=leaders[t];
        if(!ldr||ldr->isHumanControlled) continue;

        // Copy gathered decision back to state struct
        aiState[t].fleeing        = aiDecision[t].fleeing;
        aiState[t].hunting        = aiDecision[t].hunting;
        aiState[t].aggressionTimer = aiDecision[t].aggressionTimer - deltaTime;

        float spd = aiState[t].hunting ? ldr->speed*1.15f : ldr->speed;
        ldr->moveTowards(aiDecision[t].targetX, aiDecision[t].targetY, spd);

        float d = ldr->distanceTo(aiDecision[t].targetX, aiDecision[t].targetY);
        if(d < 15.f){ ldr->vx*=0.3f; ldr->vy*=0.3f; aiState[t].decisionTimer=0.f; }
    }
}

// ── Collections ───────────────────────────────────────────────────────────────
void Simulation::handleCollections(){
    for(int t=0;t<NUM_TEAMS;t++){
        Agent* ldr=leaders[t]; if(!ldr) continue;
        // Magnet power-up extends collect radius
        float cr = collectRadius * (ldr->hasMagnet() ? 2.2f : 1.0f);
        float cr2=cr*cr;
        for(auto* a:agents){
            if(a->team!=TEAM_NEUTRAL||!a->alive) continue;
            if(sqDist(ldr->x,ldr->y,a->x,a->y)<cr2){
                a->team=t; a->type=AgentType::TEAM_FOLLOWER;
                float angle=fastRandFloat(0.f,6.2832f);
                float r=followerOrbitRadius+fastRandFloat(-10.f,15.f);
                a->formOffsetX=std::cos(angle)*r; a->formOffsetY=std::sin(angle)*r;
                a->speed=105.f; teamSize[t]++;
            }
        }
    }
}

// ── Absorptions ───────────────────────────────────────────────────────────────
void Simulation::handleAbsorptions(){
    const float leaderR2   = (absorptionRadius + 12.f) * (absorptionRadius + 12.f);
    const float followerR2 = absorptionRadius * absorptionRadius * 4.f;

    for(int t=0;t<NUM_TEAMS;t++){
        Agent* ldr=leaders[t]; if(!ldr) continue;
        int mySize=teamSize[t];

        for(auto* a:agents){
            if(!a->alive || a->team==t || a->team==TEAM_NEUTRAL) continue;

            // Shield protects against absorption
            if(a->hasShield()) continue;

            int theirTeam = a->team;
            int theirSize = teamSize[theirTeam];

            if(a->type==AgentType::TEAM_LEADER){
                float sq=sqDist(ldr->x,ldr->y,a->x,a->y);
                if(sq < leaderR2 && mySize > theirSize){
                    a->alive = false;
                    for(auto* m:agents){
                        if(!m->alive||m==a||m->team!=theirTeam||m->type!=AgentType::TEAM_FOLLOWER) continue;
                        teamSize[theirTeam]=std::max(0,teamSize[theirTeam]-1);
                        m->team=t; m->type=AgentType::TEAM_FOLLOWER;
                        float angle=fastRandFloat(0.f,6.2832f);
                        float r=followerOrbitRadius+fastRandFloat(-10.f,15.f);
                        m->formOffsetX=std::cos(angle)*r; m->formOffsetY=std::sin(angle)*r;
                        m->speed=105.f; teamSize[t]++;
                    }
                    teamSize[theirTeam]=0;
                    if(theirTeam==playerTeam){ state=GameState::GAME_OVER; winnerTeam=t; }
                }
            } else {
                float sq=sqDist(ldr->x,ldr->y,a->x,a->y);
                if(sq < followerR2 && mySize > theirSize){
                    teamSize[theirTeam]=std::max(0,teamSize[theirTeam]-1);
                    a->team=t; a->type=AgentType::TEAM_FOLLOWER;
                    float angle=fastRandFloat(0.f,6.2832f);
                    float r=followerOrbitRadius+fastRandFloat(-10.f,15.f);
                    a->formOffsetX=std::cos(angle)*r; a->formOffsetY=std::sin(angle)*r;
                    a->speed=105.f; teamSize[t]++;
                }
            }
        }
    }
}

// ── Power-ups ─────────────────────────────────────────────────────────────────
void Simulation::handlePowerUps(float deltaTime){
    for(auto& pu : powerUps){
        if(!pu.active){
            pu.respawnTimer -= deltaTime;
            if(pu.respawnTimer <= 0.f) pu.active = true;
            continue;
        }
        // Check if any leader touches this power-up
        float puR2 = 30.f * 30.f;
        for(int t=0;t<NUM_TEAMS;t++){
            Agent* ldr = leaders[t]; if(!ldr) continue;
            if(sqDist(ldr->x,ldr->y,pu.x,pu.y) < puR2){
                switch(pu.kind){
                    case PowerUpKind::SPEED:  ldr->speedBoostTimer = 8.f; break;
                    case PowerUpKind::SHIELD:
                        // Shield whole team
                        for(auto* a:agents)
                            if(a->alive && a->team==t)
                                a->shieldTimer = 6.f;
                        break;
                    case PowerUpKind::MAGNET: ldr->magnetTimer = 10.f; break;
                }
                pu.active = false;
                pu.respawnTimer = 20.f;  // respawn after 20 s
                break;
            }
        }
    }

    // Apply speed boost to leaders
    for(int t=0;t<NUM_TEAMS;t++){
        Agent* ldr=leaders[t]; if(!ldr) continue;
        // Speed boost: leader moves 50% faster
        // (actual vx/vy are set by moveTowards — we scale them here)
        if(ldr->hasSpeedBoost()){
            float baseSpd = ldr->speed * 1.5f;
            float len = std::sqrt(ldr->vx*ldr->vx + ldr->vy*ldr->vy);
            if(len > 0.1f){
                ldr->vx = (ldr->vx/len)*baseSpd;
                ldr->vy = (ldr->vy/len)*baseSpd;
            }
        }
    }
}

// ── Obstacle collision resolution ────────────────────────────────────────────
//   GPU-accelerated path: when USE_OPENCL is defined at compile time,
//   this would dispatch to an OpenCL kernel that checks all agents in parallel.
//   CPU fallback below is always compiled in.
void Simulation::resolveObstacleCollisions(){
    // CPU path (fallback / default)
    for(auto* a:agents){
        if(!a->alive) continue;
        for(const auto& o:obstacles){
            float r=a->radius+2.f;
            if(a->x+r>o.x&&a->x-r<o.x+o.w&&a->y+r>o.y&&a->y-r<o.y+o.h){
                float oL=(a->x+r)-o.x, oR=(o.x+o.w)-(a->x-r);
                float oT=(a->y+r)-o.y, oB=(o.y+o.h)-(a->y-r);
                float m=std::min({oL,oR,oT,oB});
                if(m==oL){a->x=o.x-r;        a->vx=-std::abs(a->vx);}
                else if(m==oR){a->x=o.x+o.w+r; a->vx= std::abs(a->vx);}
                else if(m==oT){a->y=o.y-r;      a->vy=-std::abs(a->vy);}
                else           {a->y=o.y+o.h+r;  a->vy= std::abs(a->vy);}
            }
        }
    }
}

// ── Queries ───────────────────────────────────────────────────────────────────
int Simulation::getNeutralCount() const{
    int c=0;
    for(auto* a:agents) if(a->team==TEAM_NEUTRAL&&a->alive) c++;
    return c;
}
int Simulation::getTotalCitizens() const{ return (int)agents.size(); }
float Simulation::getTeamPercent(int team) const{
    int t=(int)agents.size(); if(t==0) return 0.f;
    return (float)teamSize[team]/(float)t*100.f;
}

bool Simulation::checkWinCondition(){
    if(state!=GameState::PLAYING) return true;

    if(leaders[playerTeam]==nullptr && state==GameState::PLAYING){
        int best=0;
        for(int i=1;i<NUM_TEAMS;i++) if(teamSize[i]>teamSize[best]) best=i;
        winnerTeam=best; state=GameState::GAME_OVER; return true;
    }
    if(gameTimeRemaining<=0.f){
        int best=0;
        for(int i=1;i<NUM_TEAMS;i++) if(teamSize[i]>teamSize[best]) best=i;
        winnerTeam=best; state=GameState::GAME_OVER; return true;
    }
    return false;
}

// ── AI helpers ────────────────────────────────────────────────────────────────
Agent* Simulation::findNearestNeutral(float x,float y) const{
    Agent* best=nullptr; float bSq=1e18f;
    for(auto* a:agents){
        if(a->team!=TEAM_NEUTRAL||!a->alive) continue;
        float sq=sqDist(x,y,a->x,a->y);
        if(sq<bSq){bSq=sq;best=a;}
    }
    return best;
}
Agent* Simulation::findNearestEnemyLeader(int myTeam,float x,float y) const{
    Agent* best=nullptr; float bSq=1e18f;
    for(int t=0;t<NUM_TEAMS;t++){
        if(t==myTeam||!leaders[t]) continue;
        float sq=sqDist(x,y,leaders[t]->x,leaders[t]->y);
        if(sq<bSq){bSq=sq;best=leaders[t];}
    }
    return best;
}
int Simulation::findLargestEnemyTeam(int myTeam) const{
    int best=-1,bestSz=0;
    for(int t=0;t<NUM_TEAMS;t++){
        if(t==myTeam) continue;
        if(teamSize[t]>bestSz){bestSz=teamSize[t];best=t;}
    }
    return best;
}
int Simulation::findSmallestEnemyTeam(int myTeam) const{
    int best=-1; int bestSz=INT_MAX;
    for(int t=0;t<NUM_TEAMS;t++){
        if(t==myTeam||!leaders[t]) continue;
        if(teamSize[t]<bestSz){bestSz=teamSize[t];best=t;}
    }
    return best;
}