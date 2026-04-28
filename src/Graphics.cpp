// ════════════════════════════════════════════════════════════════════════════
//  Graphics.cpp  —  Mass Madness  (v4 — PROFESSIONAL UI REDESIGN)
//
//  Front page overhaul:
//    • Animated starfield with shooting stars
//    • Layered city skyline with colored windows
//    • Two-step card layout with corner accent brackets
//    • Dynamic faction accent color (title recolors on selection)
//    • Hex faction tiles with neon selection glow
//    • Pill-style color-coded difficulty selector
//    • Cinematic game-over scorecard (unchanged from v3)
// ════════════════════════════════════════════════════════════════════════════
#include "../include/Graphics.h"
#include <SFML/Graphics.hpp>
#include <string>
#include <cmath>
#include <sstream>
#include <iomanip>
#include <algorithm>
#include <vector>
#include <cstring>

// ─────────────────────────────────────────────────────────────────────────────
//  SoundManager — DISABLED in SFML 3.0 (audio API changed)
// ─────────────────────────────────────────────────────────────────────────────
SoundManager::SoundManager() {}

// ─────────────────────────────────────────────────────────────────────────────
//  Colour palette & static data
// ─────────────────────────────────────────────────────────────────────────────
const TeamColors Graphics::COLORS[NUM_TEAMS + 1] = {
    { sf::Color(220, 50,  50), sf::Color(255,110,110), sf::Color(140, 15, 15) },  // RED
    { sf::Color( 50,200,  80), sf::Color(110,255,140), sf::Color( 15,130, 35) },  // GREEN
    { sf::Color( 60,100, 220), sf::Color(110,155,255), sf::Color( 15, 45,150) },  // BLUE
    { sf::Color(230,200,  30), sf::Color(255,240, 90), sf::Color(150,120,  0) },  // YELLOW
    { sf::Color(230,120,  20), sf::Color(255,175, 80), sf::Color(160, 70,  0) },  // ORANGE
    { sf::Color(160, 60, 210), sf::Color(210,120,255), sf::Color(100, 20,150) },  // PURPLE
    { sf::Color(220,220, 220), sf::Color(255,255,255), sf::Color(150,150,150) },  // NEUTRAL
};
const char* Graphics::TEAM_NAMES[NUM_TEAMS]   = {"RED","GREEN","BLUE","YELLOW","ORANGE","PURPLE"};
const char* Graphics::COLOR_LABELS[NUM_TEAMS] = {"RED","GREEN","BLUE","YELLOW","ORANGE","PURPLE"};

// ─────────────────────────────────────────────────────────────────────────────
//  Constructor
// ─────────────────────────────────────────────────────────────────────────────
Graphics::Graphics(unsigned int width, unsigned int height)
    : fontLoaded(false), windowW((float)width), windowH((float)height),
      camX(-1.f), camY(-1.f),
      keyUp(false), keyDown(false), keyLeft(false), keyRight(false),
      restartRequested(false),
      prevNeutralCount(-1), prevPlayerTeamSize(-1), gameOverSoundPlayed(false)
{
    window.create(sf::VideoMode({width, height}), "Mass Madness");
    window.setFramerateLimit(60);

    fontLoaded = font.openFromFile("C:/Windows/Fonts/segoeui.ttf") ||
                 font.openFromFile("C:/Windows/Fonts/calibri.ttf") ||
                 font.openFromFile("C:/Windows/Fonts/arial.ttf");

    agentCircle.setPointCount(16);
    hudBar.setSize({1.f,1.f}); mapBlock.setSize({1.f,1.f});
}

bool Graphics::isOpen()       const { return window.isOpen(); }
bool Graphics::wantsRestart() { bool r=restartRequested; restartRequested=false; return r; }

// ─────────────────────────────────────────────────────────────────────────────
//  Sound event detection
// ─────────────────────────────────────────────────────────────────────────────
void Graphics::checkAndPlaySounds(Simulation* sim)
{
    int curNeutral    = sim->getNeutralCount();
    int curPlayerSize = sim->teamSize[sim->playerTeam];

    if (prevNeutralCount > 0 && curNeutral < prevNeutralCount &&
        curPlayerSize > prevPlayerTeamSize)
        sounds.playCollect();

    if (sim->state == GameState::GAME_OVER && !gameOverSoundPlayed) {
        gameOverSoundPlayed = true;
        sounds.playGameOver(sim->winnerTeam == sim->playerTeam);
    }

    prevNeutralCount    = curNeutral;
    prevPlayerTeamSize  = curPlayerSize;
}

// ─────────────────────────────────────────────────────────────────────────────
//  Starfield helpers — used by both menu screens
// ─────────────────────────────────────────────────────────────────────────────

// Draw stable pseudo-random star field (deterministic so it doesn't flicker)
void Graphics::drawStarfield()
{
    unsigned rng = 0xDEADBEEFu;
    for (int i = 0; i < 200; i++) {
        rng = rng * 1664525u + 1013904223u;
        float sx = (float)(rng % (unsigned)windowW);
        rng = rng * 1664525u + 1013904223u;
        float sy = (float)(rng % (unsigned)windowH);
        rng = rng * 1664525u + 1013904223u;
        float brightness = (float)(rng & 0xFF) / 255.f;
        unsigned sz = (rng >> 8) & 2;

        sf::CircleShape star(0.3f + (float)sz * 0.2f);
        star.setOrigin({star.getRadius(), star.getRadius()});
        star.setPosition({sx, sy});
        star.setFillColor(sf::Color(200, 200, 220, (std::uint8_t)(100 + 110 * brightness)));
        window.draw(star);
    }
}

// Draw three animated shooting stars
void Graphics::drawShootingStars(float t)
{
    for (int i = 0; i < 3; i++) {
        float phase = std::fmod(t * 0.65f + i * 1.8f, 4.0f);
        if (phase >= 2.6f) continue;
        float progress = phase / 2.6f;
        float startX = windowW * (0.08f + i * 0.38f);
        float startY = windowH * (0.05f + i * 0.12f);
        float endX   = startX + windowW * 0.32f;
        float endY   = startY + windowH * 0.38f;

        float currX = startX + (endX - startX) * progress;
        float currY = startY + (endY - startY) * progress;
        float tailP = std::max(0.f, progress - 0.18f);
        float tailX = startX + (endX - startX) * tailP;
        float tailY = startY + (endY - startY) * tailP;

        std::uint8_t alpha = (std::uint8_t)((1.f - progress) * 190.f);
        sf::Vertex trail[2];
        trail[0].position = {tailX, tailY};
        trail[1].position = {currX, currY};
        trail[0].color = sf::Color(200, 210, 255, 0);
        trail[1].color = sf::Color(220, 230, 255, alpha);
        window.draw(trail, 2, sf::PrimitiveType::Lines);

        sf::CircleShape dot(1.8f);
        dot.setOrigin({1.8f, 1.8f});
        dot.setPosition({currX, currY});
        dot.setFillColor(sf::Color(255, 255, 255, alpha));
        window.draw(dot);
    }
}

// Draw city skyline at the bottom of the screen
// windowCol = colour-tinted window colours influenced by selected faction
void Graphics::drawCitySkyline(sf::Color factionAccent)
{
    struct Building { float xFrac, wFrac, h; };
    static const Building blds[] = {
        {0.00f, 0.11f, 190.f},
        {0.10f, 0.08f, 260.f},
        {0.17f, 0.13f, 215.f},
        {0.29f, 0.07f, 175.f},
        {0.35f, 0.16f, 295.f},
        {0.50f, 0.09f, 230.f},
        {0.58f, 0.11f, 205.f},
        {0.68f, 0.14f, 265.f},
        {0.81f, 0.10f, 185.f},
        {0.90f, 0.10f, 245.f},
    };
    const int nBlds = (int)(sizeof(blds)/sizeof(blds[0]));
    float skylineY = windowH - 2.f;

    // Base window colour palette blended toward faction accent
    sf::Color winCols[] = {
        sf::Color(70,  180, 255),
        sf::Color(100, 220, 255),
        sf::Color(255, 150, 100),
        sf::Color(200, 100, 255),
        sf::Color(100, 255, 200),
    };
    // Subtly shift first colour toward faction
    winCols[0] = sf::Color(
        (winCols[0].r + factionAccent.r) / 2,
        (winCols[0].g + factionAccent.g) / 2,
        (winCols[0].b + factionAccent.b) / 2
    );

    static float beaconT = 0.f; beaconT += 0.016f;

    for (int bi = 0; bi < nBlds; bi++) {
        float bx = blds[bi].xFrac * windowW;
        float bw = blds[bi].wFrac * windowW;
        float bh = blds[bi].h;

        // Building body
        sf::RectangleShape bldg({bw, bh});
        bldg.setPosition({bx, skylineY - bh});
        bldg.setFillColor(sf::Color(5, 8, 15));
        bldg.setOutlineColor(sf::Color(20, 35, 70, 50));
        bldg.setOutlineThickness(0.5f);
        window.draw(bldg);

        // Windows
        int cols = std::max(1, (int)(bw / 26.f));
        int rows = std::max(1, (int)(bh / 20.f));
        float wW = (bw - 8.f) / (float)cols;
        float wH = (bh - 8.f) / (float)rows;
        int domCol = bi % 5;

        for (int r = 0; r < rows; r++) {
            for (int c = 0; c < cols; c++) {
                unsigned seed = ((unsigned)(bx * 17) + r * 13 + c * 19) ^ (bi * 7);
                bool isLit = false;
                if      (bi % 3 == 0) isLit = (seed & 3) < 3;
                else if (bi % 3 == 1) isLit = ((r + c) % 2 == 0) && ((seed >> 4) & 1);
                else                  isLit = (seed % 127) > 50;
                if (!isLit) continue;

                float ls = std::min(wW, wH) * 0.52f;
                float wx = bx + 4.f + c * wW + (wW - ls) / 2.f;
                float wy = (skylineY - bh) + 4.f + r * wH + (wH - ls) / 2.f;

                int ci = (domCol + (c + r) % 2) % 5;
                sf::Color lc = winCols[ci];

                sf::RectangleShape win({ls, ls});
                win.setPosition({wx, wy});
                win.setFillColor(lc);
                window.draw(win);

                sf::CircleShape glow(ls / 2.f + 1.2f);
                glow.setOrigin({glow.getRadius(), glow.getRadius()});
                glow.setPosition({wx + ls / 2.f, wy + ls / 2.f});
                glow.setFillColor(sf::Color(lc.r, lc.g, lc.b, 22));
                window.draw(glow);
            }
        }

        // Antenna on two tallest buildings
        if (blds[bi].h >= 260.f) {
            float ax = bx + bw / 2.f;
            sf::RectangleShape ant({2.f, 24.f});
            ant.setPosition({ax - 1.f, skylineY - bh - 24.f});
            ant.setFillColor(sf::Color(50, 70, 110));
            window.draw(ant);
            float bp = 0.5f + 0.5f * std::sin(beaconT * 4.f);
            sf::CircleShape beacon(3.f);
            beacon.setOrigin({3.f, 3.f});
            beacon.setPosition({ax, skylineY - bh - 26.f});
            beacon.setFillColor(sf::Color(60, 120, 255, (std::uint8_t)(110 + 110 * bp)));
            window.draw(beacon);
        }
    }

    // Ground strip
    sf::RectangleShape ground({windowW, 3.f});
    ground.setPosition({0.f, windowH - 3.f});
    ground.setFillColor(sf::Color(10, 16, 32));
    window.draw(ground);
}

// ─────────────────────────────────────────────────────────────────────────────
//  Helper — draw a corner bracket (L-shape accent)
//  corner: 0=TL, 1=TR, 2=BL, 3=BR
// ─────────────────────────────────────────────────────────────────────────────
void Graphics::drawCornerBracket(float x, float y, float w, float h,
                                  int corner, sf::Color col, float len)
{
    float hx = x, hy = y;
    // Adjust origin for each corner
    if (corner == 1) hx = x + w;
    if (corner == 2) hy = y + h;
    if (corner == 3) { hx = x + w; hy = y + h; }

    float dx = (corner == 0 || corner == 2) ? 1.f : -1.f;
    float dy = (corner == 0 || corner == 1) ? 1.f : -1.f;

    sf::Vertex hLine[2], vLine[2];
    hLine[0].position = {hx,        hy};
    hLine[1].position = {hx + dx * len, hy};
    vLine[0].position = {hx,        hy};
    vLine[1].position = {hx,        hy + dy * len};
    for (auto& v : hLine) v.color = col;
    for (auto& v : vLine) v.color = col;
    window.draw(hLine, 2, sf::PrimitiveType::Lines);
    window.draw(vLine, 2, sf::PrimitiveType::Lines);
}

// ─────────────────────────────────────────────────────────────────────────────
//  Helper — draw a card panel with corner brackets
// ─────────────────────────────────────────────────────────────────────────────
void Graphics::drawCardPanel(float x, float y, float w, float h,
                              sf::Color accent, float t)
{
    float pulse = 0.5f + 0.5f * std::sin(t * 1.8f);

    // Drop shadow
    sf::RectangleShape shadow({w + 10.f, h + 10.f});
    shadow.setPosition({x + 5.f, y + 8.f});
    shadow.setFillColor(sf::Color(0, 0, 0, 130));
    window.draw(shadow);

    // Main body
    sf::RectangleShape body({w, h});
    body.setPosition({x, y});
    body.setFillColor(sf::Color(10, 14, 28, 230));
    body.setOutlineColor(sf::Color(accent.r, accent.g, accent.b,
                                    (std::uint8_t)(55 + 35 * pulse)));
    body.setOutlineThickness(1.f);
    window.draw(body);

    // Left accent strip
    sf::RectangleShape strip({3.f, h});
    strip.setPosition({x, y});
    strip.setFillColor(sf::Color(accent.r, accent.g, accent.b,
                                  (std::uint8_t)(160 + 70 * pulse)));
    window.draw(strip);

    // Corner brackets
    sf::Color bktCol(accent.r, accent.g, accent.b, (std::uint8_t)(200 + 50 * pulse));
    float bl = 14.f;
    drawCornerBracket(x, y, w, h, 0, bktCol, bl);
    drawCornerBracket(x, y, w, h, 1, bktCol, bl);
    drawCornerBracket(x, y, w, h, 2, bktCol, bl);
    drawCornerBracket(x, y, w, h, 3, bktCol, bl);
}

// ─────────────────────────────────────────────────────────────────────────────
//  REDESIGNED: Colour swatch — hexagonal tile with neon outline
// ─────────────────────────────────────────────────────────────────────────────
void Graphics::drawColorSwatch(float cx, float cy, float r,
                                int teamIdx, bool selected, bool hovered, float t)
{
    sf::Color col  = COLORS[teamIdx].primary;
    sf::Color lite = COLORS[teamIdx].light;

    const int N = 6;
    sf::ConvexShape hex; hex.setPointCount(N);
    float hexR = r + (selected ? 6.f : hovered ? 3.f : 0.f);
    for (int i = 0; i < N; i++) {
        float angle = 3.14159f / 180.f * (60.f * i - 30.f);
        hex.setPoint(i, {cx + hexR * std::cos(angle), cy + hexR * std::sin(angle)});
    }

    sf::Color fillCol = selected
        ? sf::Color(col.r, col.g, col.b, 210)
        : (hovered ? sf::Color(col.r, col.g, col.b, 130)
                   : sf::Color(col.r / 5, col.g / 5, col.b / 5, 150));
    hex.setFillColor(fillCol);

    float pulse = selected ? (0.5f + 0.5f * std::sin(t * 4.f)) : 0.f;
    hex.setOutlineThickness(selected ? 2.5f : 1.2f);
    hex.setOutlineColor(selected
        ? sf::Color(lite.r, lite.g, lite.b, (std::uint8_t)(190 + 55 * pulse))
        : (hovered ? sf::Color(col.r, col.g, col.b, 190)
                   : sf::Color(col.r / 2, col.g / 2, col.b / 2, 110)));
    window.draw(hex);

    // Animated outer glow ring when selected
    if (selected) {
        float gr = hexR + 7.f + 3.f * pulse;
        sf::ConvexShape glow; glow.setPointCount(N);
        for (int i = 0; i < N; i++) {
            float angle = 3.14159f / 180.f * (60.f * i - 30.f);
            glow.setPoint(i, {cx + gr * std::cos(angle), cy + gr * std::sin(angle)});
        }
        glow.setFillColor(sf::Color::Transparent);
        glow.setOutlineColor(sf::Color(col.r, col.g, col.b, (std::uint8_t)(55 + 40 * pulse)));
        glow.setOutlineThickness(4.f);
        window.draw(glow);
    }

    // Letter initial inside hex
    if (fontLoaded) {
        std::string ltr(1, COLOR_LABELS[teamIdx][0]);
        sf::Text lt(font, ltr, (unsigned)(r * 0.80f));
        lt.setStyle(sf::Text::Bold);
        auto lb = lt.getLocalBounds();
        lt.setOrigin({lb.size.x / 2.f + lb.position.x, lb.size.y / 2.f + lb.position.y});
        lt.setPosition({cx, cy - r * 0.04f});
        lt.setFillColor(selected ? sf::Color::White
                                 : sf::Color(lite.r, lite.g, lite.b, 190));
        window.draw(lt);

        // Name label below hex
        sf::Text lbl(font, COLOR_LABELS[teamIdx], 11);
        lbl.setStyle(selected ? sf::Text::Bold : sf::Text::Regular);
        auto llb = lbl.getLocalBounds();
        lbl.setOrigin({llb.size.x / 2.f, 0.f});
        lbl.setPosition({cx, cy + hexR + 5.f});
        lbl.setFillColor(selected ? lite : sf::Color(85, 100, 140));
        window.draw(lbl);
    }
}

// ─────────────────────────────────────────────────────────────────────────────
//  REDESIGNED: Difficulty button — pill-style
// ─────────────────────────────────────────────────────────────────────────────
void Graphics::drawDifficultyButton(float x, float y, float w, float h,
                                     const std::string& label,
                                     bool selected, bool hovered, sf::Color accent)
{
    sf::RectangleShape bg({w, h});
    bg.setPosition({x, y});
    if (selected)
        bg.setFillColor(sf::Color(accent.r, accent.g, accent.b, 190));
    else if (hovered)
        bg.setFillColor(sf::Color(accent.r / 4, accent.g / 4, accent.b / 4, 150));
    else
        bg.setFillColor(sf::Color(14, 18, 30, 200));
    bg.setOutlineColor(selected ? sf::Color(accent.r, accent.g, accent.b, 255)
                                : (hovered ? sf::Color(accent.r / 2, accent.g / 2, accent.b / 2, 200)
                                           : sf::Color(38, 50, 72, 180)));
    bg.setOutlineThickness(selected ? 2.f : 1.f);
    window.draw(bg);

    if (selected) {
        sf::RectangleShape bar({3.f, h});
        bar.setPosition({x, y});
        bar.setFillColor(sf::Color::White);
        window.draw(bar);
    }

    if (fontLoaded) {
        sf::Text txt(font, label, 14);
        txt.setStyle(sf::Text::Bold);
        auto lb = txt.getLocalBounds();
        txt.setOrigin({lb.size.x / 2.f, lb.size.y / 2.f});
        txt.setPosition({x + w / 2.f, y + h / 2.f - 2.f});
        txt.setFillColor(selected ? sf::Color::White
                                  : (hovered ? sf::Color(accent.r, accent.g, accent.b, 215)
                                             : sf::Color(90, 108, 145)));
        window.draw(txt);
    }
}

// ─────────────────────────────────────────────────────────────────────────────
//  Main menu
// ─────────────────────────────────────────────────────────────────────────────
MenuResult Graphics::runMenu()
{
    MenuResult result{false, 0, Difficulty::MEDIUM, "PLAYER"};
    int   selectedColor = 0;
    Difficulty selectedDiff = Difficulty::MEDIUM;
    float t = 0.f;
    sf::Clock clock;
    float cx = windowW / 2.f;

    // ══════════════════════════════════════════════════════════════════════════
    //  SCREEN 1 — COMMANDER NAME INPUT
    //  • Starfield + city skyline background
    //  • Centred "MASS / MADNESS" title with dynamic faction accent
    //  • Compact card with corner bracket accents
    //  • Blinking cursor, CONTINUE button
    // ══════════════════════════════════════════════════════════════════════════
    {
        std::string playerName;
        bool enteringName = true;
        float cursorBlink = 0.f;

        while (window.isOpen() && enteringName) {
            float dt = clock.restart().asSeconds();
            t += dt;
            cursorBlink += dt;

            while (auto ev = window.pollEvent()) {
                if (ev->is<sf::Event::Closed>()) { window.close(); return result; }
                if (auto* ke = ev->getIf<sf::Event::KeyPressed>()) {
                    if (ke->code == sf::Keyboard::Key::Escape) { window.close(); return result; }
                    if (ke->code == sf::Keyboard::Key::Enter && !playerName.empty()) {
                        result.playerName = playerName;
                        sounds.playMenuClick();
                        enteringName = false;
                        break;
                    }
                    if (ke->code == sf::Keyboard::Key::Backspace && !playerName.empty())
                        playerName.pop_back();
                }
                if (auto* te = ev->getIf<sf::Event::TextEntered>()) {
                    if (te->unicode >= 32 && te->unicode <= 126 && playerName.size() < 18)
                        playerName += (char)te->unicode;
                }
            }

            // ── Background ────────────────────────────────────────────────────
            window.clear(sf::Color(6, 8, 14));
            sf::RectangleShape base({windowW, windowH});
            base.setFillColor(sf::Color(7, 9, 16));
            window.draw(base);

            drawStarfield();
            drawShootingStars(t);

            // Screen 1 always uses a fixed deep blue accent — team colour
            // hasn't been chosen yet so we never inherit red from team 0.
            sf::Color factionAccent = sf::Color(60, 120, 230);

            if (!fontLoaded) {
                drawCitySkyline(factionAccent);
                window.display();
                continue;
            }

            // ── Top bar ───────────────────────────────────────────────────────
            {
                sf::RectangleShape topAccent({windowW, 2.f});
                topAccent.setFillColor(sf::Color(factionAccent.r, factionAccent.g,
                                                  factionAccent.b, 130));
                window.draw(topAccent);

                sf::Text verTxt(font, "v3.0", 10);
                verTxt.setFillColor(sf::Color(25, 45, 85));
                verTxt.setPosition({12.f, 8.f});
                window.draw(verTxt);

                sf::Text tagTxt(font, "TACTICAL", 10);
                tagTxt.setStyle(sf::Text::Bold);
                tagTxt.setFillColor(sf::Color(20, 40, 75));
                auto tb = tagTxt.getLocalBounds();
                tagTxt.setOrigin({tb.size.x, 0.f});
                tagTxt.setPosition({windowW - 12.f, 8.f});
                window.draw(tagTxt);
            }

            // ── Title: MASS / MADNESS ─────────────────────────────────────────
            float titleY = windowH * 0.10f;
            {
                // MASS
                sf::Text shadow1(font, "MASS", 62);
                shadow1.setStyle(sf::Text::Bold);
                auto sb1 = shadow1.getLocalBounds();
                shadow1.setOrigin({sb1.size.x / 2.f + sb1.position.x,
                                   sb1.size.y / 2.f + sb1.position.y});
                shadow1.setPosition({cx + 2.f, titleY + 2.f});
                shadow1.setFillColor(sf::Color(0, 0, 0, 90));
                window.draw(shadow1);

                sf::Text word1(font, "MASS", 62);
                word1.setStyle(sf::Text::Bold);
                auto wb1 = word1.getLocalBounds();
                word1.setOrigin({wb1.size.x / 2.f + wb1.position.x,
                                 wb1.size.y / 2.f + wb1.position.y});
                word1.setPosition({cx, titleY});
                word1.setFillColor(sf::Color(230, 238, 255));
                window.draw(word1);

                // MADNESS (tinted by faction)
                sf::Text shadow2(font, "MADNESS", 62);
                shadow2.setStyle(sf::Text::Bold);
                auto sb2 = shadow2.getLocalBounds();
                shadow2.setOrigin({sb2.size.x / 2.f + sb2.position.x,
                                   sb2.size.y / 2.f + sb2.position.y});
                shadow2.setPosition({cx + 2.f, titleY + 52.f + 2.f});
                shadow2.setFillColor(sf::Color(0, 0, 0, 90));
                window.draw(shadow2);

                sf::Text word2(font, "MADNESS", 62);
                word2.setStyle(sf::Text::Bold);
                auto wb2 = word2.getLocalBounds();
                word2.setOrigin({wb2.size.x / 2.f + wb2.position.x,
                                 wb2.size.y / 2.f + wb2.position.y});
                word2.setPosition({cx, titleY + 52.f});
                word2.setFillColor(factionAccent);
                window.draw(word2);

                // Separator line
                float lineW = 220.f;
                float pulse = 0.5f + 0.5f * std::sin(t * 2.f);
                sf::RectangleShape line({lineW, 2.f});
                line.setOrigin({lineW / 2.f, 1.f});
                line.setPosition({cx, titleY + 108.f});
                line.setFillColor(sf::Color(factionAccent.r, factionAccent.g,
                                             factionAccent.b, (std::uint8_t)(160 + 70 * pulse)));
                window.draw(line);

                // Tagline
                sf::Text tagline(font, "Claim the city   Crush the opposition", 12);
                auto tlb = tagline.getLocalBounds();
                tagline.setOrigin({tlb.size.x / 2.f, 0.f});
                tagline.setPosition({cx, titleY + 116.f});
                tagline.setFillColor(sf::Color(95, 125, 180));
                window.draw(tagline);
            }

            // ── Input card ────────────────────────────────────────────────────
            float cardW = 320.f, cardH = 178.f;
            float cardX = cx - cardW / 2.f;
            float cardY = windowH * 0.46f - cardH / 2.f;

            drawCardPanel(cardX, cardY, cardW, cardH, factionAccent, t);

            // Card header strip
            sf::RectangleShape header({cardW, 30.f});
            header.setPosition({cardX, cardY});
            header.setFillColor(sf::Color(14, 20, 40, 235));
            window.draw(header);

            // Header dots
            for (int di = 0; di < 3; di++) {
                sf::CircleShape dot(3.f); dot.setOrigin({3.f, 3.f});
                dot.setPosition({cardX + 12.f + di * 12.f, cardY + 15.f});
                dot.setFillColor(di == 0 ? factionAccent : sf::Color(20, 35, 65));
                window.draw(dot);
            }

            if (fontLoaded) {
                sf::Text hdrTxt(font, "SETUP", 10);
                hdrTxt.setStyle(sf::Text::Bold);
                hdrTxt.setFillColor(factionAccent);
                hdrTxt.setPosition({cardX + 48.f, cardY + 9.f});
                window.draw(hdrTxt);

                sf::Text stepTxt(font, "STEP 1 / 2", 9);
                auto stb = stepTxt.getLocalBounds();
                stepTxt.setOrigin({stb.size.x, 0.f});
                stepTxt.setPosition({cardX + cardW - 10.f, cardY + 9.f});
                stepTxt.setFillColor(sf::Color(25, 45, 85));
                window.draw(stepTxt);
            }

            // Label
            float bodyY = cardY + 34.f;
            if (fontLoaded) {
                sf::Text lbl(font, "COMMANDER NAME", 10);
                lbl.setStyle(sf::Text::Bold);
                lbl.setFillColor(sf::Color(85, 120, 185));
                lbl.setPosition({cardX + 14.f, bodyY + 6.f});
                window.draw(lbl);
            }

            // Input field
            float ibX = cardX + 10.f, ibY = bodyY + 22.f;
            float ibW = cardW - 20.f, ibH = 42.f;
            bool hasText = !playerName.empty();

            sf::RectangleShape inputBox({ibW, ibH});
            inputBox.setPosition({ibX, ibY});
            inputBox.setFillColor(sf::Color(6, 9, 20));
            inputBox.setOutlineColor(hasText ? sf::Color(factionAccent.r, factionAccent.g,
                                                          factionAccent.b, 200)
                                             : sf::Color(40, 65, 120, 170));
            inputBox.setOutlineThickness(1.5f);
            window.draw(inputBox);

            if (fontLoaded) {
                std::string dispText = hasText ? playerName : "e.g.  BLADE";
                sf::Text nameTxt(font, dispText, 20);
                nameTxt.setStyle(sf::Text::Bold);
                auto nb = nameTxt.getLocalBounds();
                nameTxt.setOrigin({0.f, nb.size.y / 2.f});
                nameTxt.setPosition({ibX + 10.f, ibY + ibH / 2.f - 1.f});
                nameTxt.setFillColor(hasText ? sf::Color(215, 230, 255)
                                              : sf::Color(35, 60, 110));
                window.draw(nameTxt);

                // Cursor
                if (hasText && std::fmod(cursorBlink, 1.0f) > 0.5f) {
                    sf::RectangleShape cur({2.f, 22.f});
                    auto nb2 = nameTxt.getLocalBounds();
                    cur.setPosition({ibX + 10.f + nb2.size.x + 3.f, ibY + 10.f});
                    cur.setFillColor(sf::Color(factionAccent.r, factionAccent.g,
                                               factionAccent.b, 230));
                    window.draw(cur);
                }
            }

            // Continue / Type Name button
            float btnY = ibY + ibH + 10.f;
            float btnH2 = 36.f;
            bool canCont = !playerName.empty();
            float pp = 0.5f + 0.5f * std::sin(t * 2.6f);

            sf::RectangleShape btn({ibW, btnH2});
            btn.setPosition({ibX, btnY});
            btn.setFillColor(canCont
                ? sf::Color(factionAccent.r / 3, factionAccent.g / 3,
                             factionAccent.b / 3, (std::uint8_t)(140 + 55 * pp))
                : sf::Color(14, 20, 36, 150));
            btn.setOutlineColor(canCont
                ? sf::Color(factionAccent.r, factionAccent.g,
                             factionAccent.b, (std::uint8_t)(190 + 55 * pp))
                : sf::Color(28, 42, 72, 120));
            btn.setOutlineThickness(canCont ? 1.5f : 1.f);
            window.draw(btn);

            // Arrow in button
            if (canCont) {
                float ax = ibX + ibW - 20.f, ay = btnY + btnH2 / 2.f;
                sf::ConvexShape arr; arr.setPointCount(3);
                arr.setPoint(0, {0.f, -5.f}); arr.setPoint(1, {0.f, 5.f});
                arr.setPoint(2, {9.f, 0.f});
                arr.setPosition({ax, ay});
                arr.setFillColor(sf::Color(COLORS[selectedColor].light.r,
                                            COLORS[selectedColor].light.g,
                                            COLORS[selectedColor].light.b,
                                            (std::uint8_t)(200 + 50 * pp)));
                window.draw(arr);
            }

            if (fontLoaded) {
                sf::Text btnTxt(font, canCont ? "NEXT" : "TYPE YOUR NAME", 13);
                btnTxt.setStyle(sf::Text::Bold);
                auto btb = btnTxt.getLocalBounds();
                btnTxt.setOrigin({btb.size.x / 2.f, btb.size.y / 2.f});
                btnTxt.setPosition({ibX + (ibW - (canCont ? 20.f : 0.f)) / 2.f,
                                    btnY + btnH2 / 2.f - 1.f});
                btnTxt.setFillColor(canCont
                    ? sf::Color(210, 228, 255, (std::uint8_t)(200 + 50 * pp))
                    : sf::Color(45, 65, 105));
                window.draw(btnTxt);
            }

            // City skyline
            drawCitySkyline(factionAccent);

            // Bottom hint
            if (fontLoaded) {
                sf::Text hint(font, "ARROWS · MOVE  |  R · RESTART  |  ESC · QUIT", 9);
                auto hb = hint.getLocalBounds();
                hint.setOrigin({hb.size.x / 2.f, 0.f});
                hint.setPosition({cx, windowH - 18.f});
                hint.setFillColor(sf::Color(65, 95, 155));
                window.draw(hint);
            }

            window.display();
        }
    }

    // ══════════════════════════════════════════════════════════════════════════
    //  SCREEN 2 — FACTION + DIFFICULTY
    //  • Same starfield/skyline background
    //  • Title accent updates live as faction changes
    //  • Hex faction grid  |  pill difficulty row  |  LAUNCH button
    // ══════════════════════════════════════════════════════════════════════════
    clock.restart();
    t = 0.f;
    int focusRow = 0;

    while (window.isOpen()) {
        float dt = clock.restart().asSeconds();
        t += dt;

        sf::Vector2i mp = sf::Mouse::getPosition(window);
        float mx = (float)mp.x, my = (float)mp.y;

        // Layout constants
        const float HEX_Y   = windowH * 0.38f;
        const float HEX_R   = 40.f;
        const float HEX_SP  = 104.f;
        const float HEX_X0  = cx - (NUM_TEAMS - 1) * HEX_SP * 0.5f;
        const float DB_Y    = windowH * 0.60f;
        const float DB_W    = 148.f, DB_H = 44.f, DB_GAP = 10.f;
        const float DB_X0   = cx - (1.5f * DB_W + DB_GAP);
        const float PLAY_W  = 260.f, PLAY_H = 52.f;
        const float PLAY_X  = cx - PLAY_W / 2.f;
        const float PLAY_Y  = windowH * 0.78f;

        while (auto ev = window.pollEvent()) {
            if (ev->is<sf::Event::Closed>()) { window.close(); return result; }
            if (auto* ke = ev->getIf<sf::Event::KeyPressed>()) {
                if (ke->code == sf::Keyboard::Key::Escape) { window.close(); return result; }
                if (ke->code == sf::Keyboard::Key::Enter ||
                    ke->code == sf::Keyboard::Key::Space) {
                    result.valid = true; result.playerTeam = selectedColor;
                    result.difficulty = selectedDiff;
                    sounds.playMenuClick(); return result;
                }
                if (ke->code == sf::Keyboard::Key::Up || ke->code == sf::Keyboard::Key::Down)
                    focusRow = 1 - focusRow;
                if (ke->code == sf::Keyboard::Key::Left) {
                    if (focusRow == 0) selectedColor = (selectedColor + NUM_TEAMS - 1) % NUM_TEAMS;
                    else               selectedDiff = (Difficulty)(((int)selectedDiff + 2) % 3);
                }
                if (ke->code == sf::Keyboard::Key::Right) {
                    if (focusRow == 0) selectedColor = (selectedColor + 1) % NUM_TEAMS;
                    else               selectedDiff = (Difficulty)(((int)selectedDiff + 1) % 3);
                }
            }
            if (auto* me = ev->getIf<sf::Event::MouseButtonPressed>()) {
                if (me->button == sf::Mouse::Button::Left) {
                    for (int i = 0; i < NUM_TEAMS; i++) {
                        float hx = HEX_X0 + i * HEX_SP;
                        float dx = mx - hx, dy = my - HEX_Y;
                        if (dx*dx + dy*dy < (HEX_R + 18.f)*(HEX_R + 18.f)) {
                            if (selectedColor != i) sounds.playMenuClick();
                            selectedColor = i; focusRow = 0;
                        }
                    }
                    for (int d = 0; d < 3; d++) {
                        float bx = DB_X0 + d * (DB_W + DB_GAP);
                        if (mx >= bx && mx <= bx+DB_W && my >= DB_Y && my <= DB_Y+DB_H) {
                            if ((int)selectedDiff != d) sounds.playMenuClick();
                            selectedDiff = (Difficulty)d; focusRow = 1;
                        }
                    }
                    if (mx >= PLAY_X && mx <= PLAY_X+PLAY_W && my >= PLAY_Y && my <= PLAY_Y+PLAY_H) {
                        result.valid = true; result.playerTeam = selectedColor;
                        result.difficulty = selectedDiff;
                        sounds.playMenuClick(); return result;
                    }
                }
            }
        }

        // ── Background ────────────────────────────────────────────────────────
        window.clear(sf::Color(6, 8, 14));
        sf::RectangleShape base({windowW, windowH});
        base.setFillColor(sf::Color(7, 9, 16));
        window.draw(base);

        drawStarfield();
        drawShootingStars(t);

        sf::Color selC  = COLORS[selectedColor].primary;
        sf::Color selL  = COLORS[selectedColor].light;
        float pulse = 0.5f + 0.5f * std::sin(t * 2.2f);

        // ── Top accent bar ────────────────────────────────────────────────────
        {
            sf::RectangleShape topBar({windowW, 3.f});
            topBar.setFillColor(sf::Color(selC.r, selC.g, selC.b,
                                          (std::uint8_t)(175 + 65 * pulse)));
            window.draw(topBar);
            sf::RectangleShape topGlow({windowW, 20.f});
            topGlow.setFillColor(sf::Color(selC.r, selC.g, selC.b,
                                            (std::uint8_t)(16 + 12 * pulse)));
            window.draw(topGlow);
        }

        if (fontLoaded) {
            // Step indicator
            sf::Text step(font, "STEP 2 / 2", 10);
            step.setStyle(sf::Text::Bold);
            auto stb = step.getLocalBounds();
            step.setOrigin({stb.size.x / 2.f, stb.size.y / 2.f});
            step.setPosition({cx, 18.f});
            step.setFillColor(sf::Color(75, 108, 185));
            window.draw(step);

            // Welcome
            sf::Text welcome(font, "WELCOME" + result.playerName, 16);
            welcome.setStyle(sf::Text::Bold);
            auto wb = welcome.getLocalBounds();
            welcome.setOrigin({wb.size.x / 2.f, wb.size.y / 2.f});
            welcome.setPosition({cx, 40.f});
            welcome.setFillColor(sf::Color(selL.r, selL.g, selL.b,
                                            (std::uint8_t)(190 + 55 * pulse)));
            window.draw(welcome);

            // Title: MASS / MADNESS (compact, top area)
            sf::Text mmass(font, "MASS  MADNESS", 28);
            mmass.setStyle(sf::Text::Bold);
            auto mmb = mmass.getLocalBounds();
            mmass.setOrigin({mmb.size.x / 2.f, mmb.size.y / 2.f});
            mmass.setPosition({cx, windowH * 0.13f});
            mmass.setFillColor(sf::Color(selC.r, selC.g, selC.b,
                                          (std::uint8_t)(140 + 60 * pulse)));
            window.draw(mmass);

            // ── Section: CHOOSE FACTION ──────────────────────────────────────
            sf::Text sec1(font, "CHOOSE YOUR FACTION", 12);
            sec1.setStyle(sf::Text::Bold);
            auto s1b = sec1.getLocalBounds();
            sec1.setOrigin({s1b.size.x / 2.f, s1b.size.y / 2.f});
            sec1.setPosition({cx, windowH * 0.245f});
            sec1.setFillColor(focusRow == 0 ? sf::Color(195, 210, 242)
                                             : sf::Color(55, 78, 125));
            window.draw(sec1);

            // Flanking lines
            float lineW2 = 100.f, lineY2 = windowH * 0.245f;
            sf::RectangleShape lL({lineW2, 1.f});
            lL.setPosition({cx - lineW2 - 72.f, lineY2});
            lL.setFillColor(sf::Color(30, 48, 90)); window.draw(lL);
            sf::RectangleShape lR({lineW2, 1.f});
            lR.setPosition({cx + 72.f, lineY2});
            lR.setFillColor(sf::Color(30, 48, 90)); window.draw(lR);
        }

        // ── Colour swatches ───────────────────────────────────────────────────
        for (int i = 0; i < NUM_TEAMS; i++) {
            float hx = HEX_X0 + i * HEX_SP;
            float dx = mx - hx, dy = my - HEX_Y;
            bool hov = (dx*dx + dy*dy < (HEX_R + 18.f)*(HEX_R + 18.f));
            drawColorSwatch(hx, HEX_Y, HEX_R, i, i == selectedColor, hov, t);
        }

        if (fontLoaded) {
            // Selected faction label
            sf::Text factionName(font, std::string(COLOR_LABELS[selectedColor]) + "  FACTION", 17);
            factionName.setStyle(sf::Text::Bold);
            auto fnb = factionName.getLocalBounds();
            factionName.setOrigin({fnb.size.x / 2.f, fnb.size.y / 2.f});
            factionName.setPosition({cx, HEX_Y + HEX_R + 36.f});
            factionName.setFillColor(sf::Color(selL.r, selL.g, selL.b,
                                                (std::uint8_t)(195 + 55 * pulse)));
            window.draw(factionName);

            // Divider
            sf::RectangleShape div({windowW * 0.58f, 1.f});
            div.setOrigin({windowW * 0.29f, 0.f});
            div.setPosition({cx, windowH * 0.558f});
            div.setFillColor(sf::Color(24, 36, 68));
            window.draw(div);

            // ── Section: DIFFICULTY ──────────────────────────────────────────
            sf::Color dAccColors[3] = {sf::Color(50,200,80), sf::Color(230,195,30), sf::Color(220,120,30)};
            sf::Text sec2(font, "SELECT DIFFICULTY", 12);
            sec2.setStyle(sf::Text::Bold);
            auto s2b = sec2.getLocalBounds();
            sec2.setOrigin({s2b.size.x / 2.f, s2b.size.y / 2.f});
            sec2.setPosition({cx, windowH * 0.570f});
            sec2.setFillColor(focusRow == 1 ? dAccColors[(int)selectedDiff]
                                             : sf::Color(55, 78, 125));
            window.draw(sec2);
        }

        // ── Difficulty buttons ────────────────────────────────────────────────
        const char* dLabels[3] = {"EASY", "MEDIUM", "HARD"};
        sf::Color   dAccents[3] = {sf::Color(50,200,80), sf::Color(230,195,30), sf::Color(220,120,30)};
        for (int d = 0; d < 3; d++) {
            float bx = DB_X0 + d * (DB_W + DB_GAP);
            bool hov = (mx >= bx && mx <= bx+DB_W && my >= DB_Y && my <= DB_Y+DB_H);
            drawDifficultyButton(bx, DB_Y, DB_W, DB_H, dLabels[d],
                                 (int)selectedDiff == d, hov, dAccents[d]);
        }

        if (fontLoaded) {
            const char* diffDesc[3] = {
                "Relaxed    more neutrals, slower AI",
                "Balanced    recommended for most players",
                "Brutal   aggressive AI, fast pace"
            };
            sf::Text diffHint(font, diffDesc[(int)selectedDiff], 11);
            auto dhb = diffHint.getLocalBounds();
            diffHint.setOrigin({dhb.size.x / 2.f, dhb.size.y / 2.f});
            diffHint.setPosition({cx, DB_Y + DB_H + 18.f});
            diffHint.setFillColor(sf::Color(105, 135, 190));
            window.draw(diffHint);
        }

        // ── LAUNCH button ─────────────────────────────────────────────────────
        bool playHov = (mx >= PLAY_X && mx <= PLAY_X+PLAY_W && my >= PLAY_Y && my <= PLAY_Y+PLAY_H);
        float pp2 = 0.5f + 0.5f * std::sin(t * 2.8f);

        // Outer glow rect
        sf::RectangleShape playGlow({PLAY_W + 14.f, PLAY_H + 14.f});
        playGlow.setPosition({PLAY_X - 7.f, PLAY_Y - 7.f});
        playGlow.setFillColor(sf::Color::Transparent);
        playGlow.setOutlineColor(sf::Color(selC.r, selC.g, selC.b,
                                            (std::uint8_t)(50 + 60 * pp2)));
        playGlow.setOutlineThickness(2.f);
        window.draw(playGlow);

        // Corner brackets on launch button
        drawCornerBracket(PLAY_X, PLAY_Y, PLAY_W, PLAY_H, 0,
            sf::Color(selL.r, selL.g, selL.b, (std::uint8_t)(140 + 80 * pp2)), 12.f);
        drawCornerBracket(PLAY_X, PLAY_Y, PLAY_W, PLAY_H, 1,
            sf::Color(selL.r, selL.g, selL.b, (std::uint8_t)(140 + 80 * pp2)), 12.f);
        drawCornerBracket(PLAY_X, PLAY_Y, PLAY_W, PLAY_H, 2,
            sf::Color(selL.r, selL.g, selL.b, (std::uint8_t)(140 + 80 * pp2)), 12.f);
        drawCornerBracket(PLAY_X, PLAY_Y, PLAY_W, PLAY_H, 3,
            sf::Color(selL.r, selL.g, selL.b, (std::uint8_t)(140 + 80 * pp2)), 12.f);

        sf::RectangleShape playBg({PLAY_W, PLAY_H});
        playBg.setPosition({PLAY_X, PLAY_Y});
        playBg.setFillColor(sf::Color(selC.r / 4, selC.g / 4, selC.b / 4,
                                       (std::uint8_t)(140 + 55 * pp2)));
        playBg.setOutlineColor(sf::Color(selC.r, selC.g, selC.b,
                                          (std::uint8_t)(190 + 55 * pp2)));
        playBg.setOutlineThickness(playHov ? 2.f : 1.f);
        window.draw(playBg);

        // Arrow inside button
        {
            float ax = PLAY_X + PLAY_W - 24.f, ay = PLAY_Y + PLAY_H / 2.f;
            sf::ConvexShape arr; arr.setPointCount(3);
            arr.setPoint(0, {0.f, -6.f}); arr.setPoint(1, {0.f, 6.f});
            arr.setPoint(2, {11.f, 0.f});
            arr.setPosition({ax, ay});
            arr.setFillColor(sf::Color(selL.r, selL.g, selL.b,
                                        (std::uint8_t)(190 + 55 * pp2)));
            window.draw(arr);
        }

        if (fontLoaded) {
            sf::Text pt(font, "LAUNCH  GAME", 19);
            pt.setStyle(sf::Text::Bold);
            auto pb = pt.getLocalBounds();
            pt.setOrigin({pb.size.x / 2.f, pb.size.y / 2.f});
            pt.setPosition({cx - 8.f, PLAY_Y + PLAY_H / 2.f - 2.f});
            pt.setFillColor(sf::Color(215, 230, 255, (std::uint8_t)(200 + 45 * pp2)));
            window.draw(pt);

            sf::Text hint3(font, "Arrow keys to select     Enter or click to launch", 10);
            hint3.setFillColor(sf::Color(70, 100, 165));
            auto hb3 = hint3.getLocalBounds();
            hint3.setOrigin({hb3.size.x / 2.f, 0.f});
            hint3.setPosition({cx, PLAY_Y + PLAY_H + 12.f});
            window.draw(hint3);
        }

        // No city skyline on screen 2 — buildings overlap faction swatches & difficulty buttons

        window.display();
    }
    return result;
}

// ─────────────────────────────────────────────────────────────────────────────
//  Game rendering helpers
// ─────────────────────────────────────────────────────────────────────────────
sf::Vector2f Graphics::worldToScreen(float wx, float wy) const {
    return {wx - camX, wy - camY};
}

void Graphics::updateCamera(Simulation* sim)
{
    Agent* player = sim->leaders[sim->playerTeam];
    if (!player) return;
    float targetCamX = player->x - windowW * 0.5f;
    float targetCamY = player->y - windowH * 0.5f;
    targetCamX = std::max(0.f, std::min(sim->worldW - windowW, targetCamX));
    targetCamY = std::max(0.f, std::min(sim->worldH - windowH, targetCamY));

    // camX/camY initialised to -1 so we snap on the very first frame of each
    // game session, ensuring the player is perfectly centred on game-start.
    if (camX < 0.f) {
        camX = targetCamX;
        camY = targetCamY;
    } else {
        camX += (targetCamX - camX) * 0.13f;
        camY += (targetCamY - camY) * 0.13f;
    }
}

void Graphics::processEvents(Simulation* sim)
{
    while (auto event = window.pollEvent()) {
        if (event->is<sf::Event::Closed>()) window.close();
        if (auto* ke = event->getIf<sf::Event::KeyPressed>()) {
            switch (ke->code) {
                case sf::Keyboard::Key::Up:    keyUp    = true;  break;
                case sf::Keyboard::Key::Down:  keyDown  = true;  break;
                case sf::Keyboard::Key::Left:  keyLeft  = true;  break;
                case sf::Keyboard::Key::Right: keyRight = true;  break;
                case sf::Keyboard::Key::Escape: window.close();  break;
                case sf::Keyboard::Key::R:
                    if (sim->state == GameState::GAME_OVER) {
                        restartRequested = true;
                        gameOverSoundPlayed = false;
                    }
                    break;
                default: break;
            }
        }
        if (auto* ke = event->getIf<sf::Event::KeyReleased>()) {
            switch (ke->code) {
                case sf::Keyboard::Key::Up:    keyUp    = false; break;
                case sf::Keyboard::Key::Down:  keyDown  = false; break;
                case sf::Keyboard::Key::Left:  keyLeft  = false; break;
                case sf::Keyboard::Key::Right: keyRight = false; break;
                default: break;
            }
        }
    }
    applyPlayerInput(sim, 1.f/60.f);
}

void Graphics::applyPlayerInput(Simulation* sim, float)
{
    Agent* player = sim->leaders[sim->playerTeam];
    if (!player || !player->isHumanControlled) return;
    if (sim->state == GameState::GAME_OVER) return;
    float spd = player->speed * (player->hasSpeedBoost() ? 1.5f : 1.0f);
    float vx = 0.f, vy = 0.f;
    if (keyUp)    vy -= spd;
    if (keyDown)  vy += spd;
    if (keyLeft)  vx -= spd;
    if (keyRight) vx += spd;
    if (vx != 0.f && vy != 0.f) { vx *= 0.7071f; vy *= 0.7071f; }
    player->setVelocity(vx, vy);
}

// ─────────────────────────────────────────────────────────────────────────────
//  Background (in-game city grid)
// ─────────────────────────────────────────────────────────────────────────────
void Graphics::drawBackground(Simulation* sim)
{
    float ww = sim->worldW, wh = sim->worldH;
    sf::RectangleShape ground({ww, wh});
    ground.setPosition(worldToScreen(0,0));
    ground.setFillColor(sf::Color(20,26,36));
    window.draw(ground);

    float bigRoadW=40.f, bigCellW=320.f, bigCellH=260.f, smallRoadW=22.f;
    sf::Color mainRoad(42,50,64), sideRoad(34,42,54);
    sf::Color roadMark(72,88,108,90), pavement(30,38,50);

    for(float y=0;y<wh;y+=bigCellH){
        sf::RectangleShape p({ww,bigRoadW+8.f});
        p.setPosition(worldToScreen(0,y-bigRoadW*.5f-4.f));
        p.setFillColor(pavement); window.draw(p);
    }
    for(float x=0;x<ww;x+=bigCellW){
        sf::RectangleShape p({bigRoadW+8.f,wh});
        p.setPosition(worldToScreen(x-bigRoadW*.5f-4.f,0));
        p.setFillColor(pavement); window.draw(p);
    }
    for(float y=0;y<wh;y+=bigCellH){
        sf::RectangleShape r({ww,bigRoadW});
        r.setPosition(worldToScreen(0,y-bigRoadW*.5f));
        r.setFillColor(mainRoad); window.draw(r);
        for(float x=0;x<ww;x+=36.f){
            sf::RectangleShape d({16.f,4.f});
            d.setPosition(worldToScreen(x,y-2.f));
            d.setFillColor(roadMark); window.draw(d);
        }
    }
    for(float x=0;x<ww;x+=bigCellW){
        sf::RectangleShape r({bigRoadW,wh});
        r.setPosition(worldToScreen(x-bigRoadW*.5f,0));
        r.setFillColor(mainRoad); window.draw(r);
        for(float y=0;y<wh;y+=36.f){
            sf::RectangleShape d({4.f,16.f});
            d.setPosition(worldToScreen(x-2.f,y));
            d.setFillColor(roadMark); window.draw(d);
        }
    }
    for(float y=bigCellH*.5f;y<wh;y+=bigCellH){
        sf::RectangleShape r({ww,smallRoadW});
        r.setPosition(worldToScreen(0,y-smallRoadW*.5f));
        r.setFillColor(sideRoad); window.draw(r);
    }
    for(float x=bigCellW*.5f;x<ww;x+=bigCellW){
        sf::RectangleShape r({smallRoadW,wh});
        r.setPosition(worldToScreen(x-smallRoadW*.5f,0));
        r.setFillColor(sideRoad); window.draw(r);
    }
    sf::Color blockC[]={sf::Color(24,31,44),sf::Color(27,35,48),sf::Color(22,29,41)};
    int ci=0;
    for(float y=0;y<wh-bigCellH;y+=bigCellH)
        for(float x=0;x<ww-bigCellW;x+=bigCellW){
            sf::RectangleShape bl({bigCellW-bigRoadW,bigCellH-bigRoadW});
            bl.setPosition(worldToScreen(x+bigRoadW*.5f,y+bigRoadW*.5f));
            bl.setFillColor(blockC[ci%3]); ci++;
            window.draw(bl);
        }
}

// ─────────────────────────────────────────────────────────────────────────────
//  Obstacles
// ─────────────────────────────────────────────────────────────────────────────
void Graphics::drawObstacles(Simulation* sim)
{
    static float beaconT = 0.f; beaconT += 0.016f;

    for (const auto& o : sim->obstacles) {
        auto sp = worldToScreen(o.x, o.y);

        if (o.type == 1) {
            sf::RectangleShape park({o.w, o.h});
            park.setPosition(sp);
            park.setFillColor(sf::Color(28,60,36));
            park.setOutlineColor(sf::Color(40,90,50)); park.setOutlineThickness(2.f);
            window.draw(park);
            for(float ty=o.y+12;ty<o.y+o.h-10;ty+=22)
                for(float tx=o.x+12;tx<o.x+o.w-10;tx+=20){
                    sf::CircleShape tree(6.f); tree.setOrigin({6.f,6.f});
                    tree.setPosition(worldToScreen(tx,ty));
                    tree.setFillColor(sf::Color(35,100,45)); window.draw(tree);
                    sf::CircleShape tree2(4.f); tree2.setOrigin({4.f,4.f});
                    tree2.setPosition(worldToScreen(tx,ty-5.f));
                    tree2.setFillColor(sf::Color(45,130,55)); window.draw(tree2);
                }
        } else if (o.type == 2) {
            sf::RectangleShape s({o.w,o.h}); s.setPosition(sp);
            s.setFillColor(sf::Color(40,50,70));
            s.setOutlineColor(sf::Color(80,100,140)); s.setOutlineThickness(3.f);
            window.draw(s);
            sf::CircleShape arena(std::min(o.w,o.h)*0.38f);
            float ar=arena.getRadius(); arena.setOrigin({ar,ar});
            arena.setPosition(worldToScreen(o.x+o.w/2.f,o.y+o.h/2.f));
            arena.setFillColor(sf::Color(35,90,40));
            arena.setOutlineColor(sf::Color(50,140,60)); arena.setOutlineThickness(2.f);
            window.draw(arena);
        } else if (o.type == 4) {
            sf::RectangleShape bld({o.w,o.h}); bld.setPosition(sp);
            bld.setFillColor(sf::Color(30,38,55));
            bld.setOutlineColor(sf::Color(70,90,130)); bld.setOutlineThickness(2.5f);
            window.draw(bld);
            for(float wy=o.y+8;wy<o.y+o.h-6;wy+=14)
                for(float wx=o.x+8;wx<o.x+o.w-6;wx+=14){
                    sf::RectangleShape win({7.f,7.f}); win.setPosition(worldToScreen(wx,wy));
                    bool lit=(((int)(wx*17)+(int)(wy*11))%5>1);
                    win.setFillColor(lit?sf::Color(180,200,255,200):sf::Color(25,35,50));
                    window.draw(win);
                }
            float antX=o.x+o.w/2.f;
            sf::RectangleShape ant({2.f,22.f}); ant.setPosition(worldToScreen(antX-1.f,o.y-22.f));
            ant.setFillColor(sf::Color(160,180,220)); window.draw(ant);
            float beacon = 0.5f+0.5f*std::sin(beaconT*4.f);
            sf::CircleShape dot(3.5f); dot.setOrigin({3.5f,3.5f});
            dot.setPosition(worldToScreen(antX,o.y-24.f));
            dot.setFillColor(sf::Color(60,120,255,(std::uint8_t)(120+120*beacon)));
            window.draw(dot);
        } else {
            sf::Color bldCol=(o.type==3)?sf::Color(50,45,70):sf::Color(38,46,60);
            sf::Color outCol=(o.type==3)?sf::Color(90,80,120):sf::Color(58,72,92);
            sf::RectangleShape bld({o.w,o.h}); bld.setPosition(sp);
            bld.setFillColor(bldCol); bld.setOutlineColor(outCol); bld.setOutlineThickness(2.f);
            window.draw(bld);
            sf::RectangleShape roof({o.w,5.f}); roof.setPosition(worldToScreen(o.x,o.y-5.f));
            roof.setFillColor(sf::Color(o.type==3?70:55, o.type==3?60:68, o.type==3?90:85));
            window.draw(roof);
            for(float wy=o.y+10;wy<o.y+o.h-8;wy+=18)
                for(float wx=o.x+10;wx<o.x+o.w-8;wx+=16){
                    sf::RectangleShape win({8.f,8.f}); win.setPosition(worldToScreen(wx,wy));
                    bool lit=((int)(wx*3+(int)wy*7))%5>1;
                    win.setFillColor(lit?sf::Color(220,200,80,200):sf::Color(30,40,55));
                    window.draw(win);
                }
            if(o.type==3){
                sf::RectangleShape sign({o.w-10.f,8.f}); sign.setPosition(worldToScreen(o.x+5.f,o.y+4.f));
                sign.setFillColor(sf::Color(180,140,60,200)); window.draw(sign);
            }
        }
    }
}

// ─────────────────────────────────────────────────────────────────────────────
//  Power-up icon helpers
// ─────────────────────────────────────────────────────────────────────────────
void Graphics::drawSpeedIcon(float cx, float cy, float r, sf::Color col, float pulse)
{
    float s = r * 0.72f;
    sf::ConvexShape bolt; bolt.setPointCount(7);
    bolt.setPoint(0, { s*0.2f, -s});
    bolt.setPoint(1, {-s*0.05f, -s*0.1f});
    bolt.setPoint(2, { s*0.35f, -s*0.1f});
    bolt.setPoint(3, {-s*0.2f,  s});
    bolt.setPoint(4, { s*0.05f,  s*0.08f});
    bolt.setPoint(5, {-s*0.35f,  s*0.08f});
    bolt.setPoint(6, { s*0.2f, -s});
    bolt.setPosition({cx, cy});
    bolt.setFillColor(sf::Color(col.r,col.g,col.b,(std::uint8_t)(200+40*pulse)));
    window.draw(bolt);
}

void Graphics::drawShieldIcon(float cx, float cy, float r, sf::Color col, float pulse)
{
    float s = r * 0.72f;
    sf::ConvexShape sh; sh.setPointCount(6);
    sh.setPoint(0, {0.f,    -s});
    sh.setPoint(1, { s*0.8f,-s*0.4f});
    sh.setPoint(2, { s*0.8f, s*0.3f});
    sh.setPoint(3, {0.f,     s});
    sh.setPoint(4, {-s*0.8f, s*0.3f});
    sh.setPoint(5, {-s*0.8f,-s*0.4f});
    sh.setPosition({cx, cy});
    sh.setFillColor(sf::Color(col.r,col.g,col.b,(std::uint8_t)(200+40*pulse)));
    window.draw(sh);
}

void Graphics::drawMagnetIcon(float cx, float cy, float r, sf::Color col, float pulse)
{
    float s = r * 0.62f;
    sf::RectangleShape L({s*0.38f, s*1.2f});
    L.setOrigin({s*0.38f/2.f, s*1.2f/2.f});
    L.setPosition({cx - s*0.4f, cy + s*0.1f});
    L.setFillColor(sf::Color(col.r,col.g,col.b,(std::uint8_t)(200+40*pulse)));
    window.draw(L);
    sf::RectangleShape R({s*0.38f, s*1.2f});
    R.setOrigin({s*0.38f/2.f, s*1.2f/2.f});
    R.setPosition({cx + s*0.4f, cy + s*0.1f});
    R.setFillColor(sf::Color(col.r,col.g,col.b,(std::uint8_t)(200+40*pulse)));
    window.draw(R);
    sf::RectangleShape top({s*1.18f, s*0.38f});
    top.setOrigin({s*1.18f/2.f, s*0.38f/2.f});
    top.setPosition({cx, cy - s*0.6f});
    top.setFillColor(sf::Color(col.r,col.g,col.b,(std::uint8_t)(200+40*pulse)));
    window.draw(top);
    sf::RectangleShape tipL({s*0.38f, s*0.32f}), tipR({s*0.38f, s*0.32f});
    tipL.setOrigin({s*0.38f/2.f,0.f}); tipR.setOrigin({s*0.38f/2.f,0.f});
    tipL.setPosition({cx - s*0.4f, cy + s*0.62f});
    tipR.setPosition({cx + s*0.4f, cy + s*0.62f});
    tipL.setFillColor(sf::Color(40,80,200,220)); tipR.setFillColor(sf::Color(80,150,255,220));
    window.draw(tipL); window.draw(tipR);
}

// ─────────────────────────────────────────────────────────────────────────────
//  Power-ups
// ─────────────────────────────────────────────────────────────────────────────
void Graphics::drawPowerUps(Simulation* sim)
{
    static float t = 0.f; t += 0.016f;
    for (const auto& pu : sim->powerUps) {
        if (!pu.active) continue;
        auto sp = worldToScreen(pu.x, pu.y);
        float cx = sp.x, cy = sp.y;
        float pulse = 0.5f + 0.5f*std::sin(t*3.f + pu.x*0.01f);

        sf::Color col;
        switch (pu.kind) {
            case PowerUpKind::SPEED:  col = sf::Color(80,200,255);  break;
            case PowerUpKind::SHIELD: col = sf::Color(100,255,160); break;
            case PowerUpKind::MAGNET: col = sf::Color(255,200,60);  break;
            default:                  col = sf::Color::White;       break;
        }

        float gR = 20.f + 4.f*pulse;
        sf::CircleShape glow(gR); glow.setOrigin({gR,gR}); glow.setPosition({cx,cy});
        glow.setFillColor(sf::Color(col.r,col.g,col.b,(std::uint8_t)(35+25*pulse)));
        glow.setOutlineColor(sf::Color(col.r,col.g,col.b,(std::uint8_t)(130+80*pulse)));
        glow.setOutlineThickness(2.f);
        window.draw(glow);

        sf::CircleShape icon(13.f); icon.setOrigin({13.f,13.f}); icon.setPosition({cx,cy});
        icon.setFillColor(sf::Color(col.r,col.g,col.b,190));
        window.draw(icon);

        const char* puLabels[3] = {"SPD", "SHD", "MAG"};
        int kindIdx = (pu.kind == PowerUpKind::SPEED) ? 0 : (pu.kind == PowerUpKind::SHIELD) ? 1 : 2;
        if (fontLoaded) {
            sf::Text puTxt(font, puLabels[kindIdx], 11);
            puTxt.setStyle(sf::Text::Bold);
            auto ptb = puTxt.getLocalBounds();
            puTxt.setOrigin({ptb.size.x / 2.f, ptb.size.y / 2.f});
            puTxt.setPosition({cx, cy});
            puTxt.setFillColor(sf::Color(10, 10, 20, (std::uint8_t)(220 + 30 * pulse)));
            window.draw(puTxt);
        }
    }
}

// ─────────────────────────────────────────────────────────────────────────────
//  Stickman
// ─────────────────────────────────────────────────────────────────────────────
void Graphics::drawStickman(float wx, float wy, sf::Color col, float scale,
                              float walkPhase, bool isPlayer,
                              bool hasShield, bool hasSpeedBoost, bool hasMagnet,
                              const std::string& nameTag, int followerCount)
{
    auto sp = worldToScreen(wx, wy);
    float sx = sp.x, sy = sp.y;

    float headR    = 7.f  * scale;
    float bodyLen  = 12.f * scale;
    float upperLeg = 10.f * scale;
    float lowerLeg = 9.f  * scale;
    float armLen   = 8.f  * scale;
    float lw       = 3.0f * scale;

    float footY   = sy;
    float kneeY   = footY  - lowerLeg;
    float hipY    = kneeY  - upperLeg;
    float shouldY = hipY   - bodyLen;
    float headY   = shouldY - headR - 1.f;

    float swing = std::sin(walkPhase);

    auto drawLimb = [&](float x1, float y1, float x2, float y2, float hw, sf::Color lc) {
        float dx = x2-x1, dy = y2-y1;
        float len = std::sqrt(dx*dx+dy*dy);
        if (len < 0.001f) return;
        float nx = -dy/len*hw, ny = dx/len*hw;
        sf::Vertex q[4];
        q[0].position = {x1+nx, y1+ny};
        q[1].position = {x1-nx, y1-ny};
        q[2].position = {x2-nx, y2-ny};
        q[3].position = {x2+nx, y2+ny};
        for (auto& v : q) v.color = lc;
        window.draw(q, 4, sf::PrimitiveType::TriangleFan);
    };

    if (hasShield) {
        static float st = 0.f; st += 0.016f;
        float p2 = 0.5f+0.5f*std::sin(st*4.f);
        sf::CircleShape shield(headR*3.6f + 2.f*p2);
        float sr = shield.getRadius(); shield.setOrigin({sr,sr});
        shield.setPosition({sx, headY+bodyLen*0.5f});
        shield.setFillColor(sf::Color(80,255,160,(std::uint8_t)(25+18*p2)));
        shield.setOutlineColor(sf::Color(80,255,160,(std::uint8_t)(150+70*p2)));
        shield.setOutlineThickness(2.f); window.draw(shield);
    }
    if (hasSpeedBoost) {
        for (int tr = 1; tr <= 3; tr++) {
            sf::CircleShape trail(headR*(1.f-tr*0.2f));
            float tr2 = trail.getRadius(); trail.setOrigin({tr2,tr2});
            trail.setPosition({sx - tr*6.f*scale, headY + tr*2.f});
            trail.setFillColor(sf::Color(80,180,255,(std::uint8_t)(80-tr*20)));
            window.draw(trail);
        }
    }
    if (hasMagnet) {
        static float mt = 0.f; mt += 0.016f;
        sf::CircleShape ring(headR*5.2f);
        float rr = ring.getRadius(); ring.setOrigin({rr,rr});
        ring.setPosition({sx, headY+bodyLen*0.5f});
        ring.setFillColor(sf::Color::Transparent);
        ring.setOutlineColor(sf::Color(255,200,60,(std::uint8_t)(75+55*std::sin(mt*6.f))));
        ring.setOutlineThickness(2.f); window.draw(ring);
    }

    sf::CircleShape head(headR);
    head.setOrigin({headR,headR}); head.setPosition({sx,headY});
    head.setFillColor(col);
    head.setOutlineColor(sf::Color(0,0,0,90));
    head.setOutlineThickness(1.2f*scale);
    window.draw(head);

    sf::CircleShape hilight(headR*0.45f);
    float hr2 = hilight.getRadius(); hilight.setOrigin({hr2,hr2});
    hilight.setPosition({sx - headR*0.22f, headY - headR*0.22f});
    hilight.setFillColor(sf::Color(255,255,255,50));
    window.draw(hilight);

    {
        float shW = lw * 2.2f, hipW = lw * 1.3f;
        sf::Vertex torso[4];
        torso[0].position = {sx - shW, shouldY};
        torso[1].position = {sx + shW, shouldY};
        torso[2].position = {sx + hipW, hipY};
        torso[3].position = {sx - hipW, hipY};
        for (auto& v : torso) v.color = col;
        window.draw(torso, 4, sf::PrimitiveType::TriangleFan);
    }

    float armSwingX = swing * armLen * 0.50f;
    drawLimb(sx, shouldY, sx + armLen*0.60f + armSwingX, shouldY + armLen, lw*0.75f, col);
    drawLimb(sx, shouldY, sx - armLen*0.60f - armSwingX, shouldY + armLen, lw*0.75f, col);

    float legSwingX = swing * (upperLeg + lowerLeg) * 0.35f;
    drawLimb(sx, hipY, sx + legSwingX + upperLeg*0.15f, footY, lw*0.80f, col);
    drawLimb(sx, hipY, sx - legSwingX - upperLeg*0.15f, footY, lw*0.80f, col);

    if (isPlayer) {
        float crownY = headY - headR - 3.f*scale;
        sf::RectangleShape cBase({headR*2.4f, 3.f*scale});
        cBase.setOrigin({headR*1.2f, 1.5f*scale});
        cBase.setPosition({sx, crownY+5.f*scale});
        cBase.setFillColor(sf::Color(255,210,0)); window.draw(cBase);
        for (int i = 0; i < 3; i++) {
            sf::ConvexShape spike; spike.setPointCount(3);
            spike.setPoint(0, {-2.8f*scale, 0.f});
            spike.setPoint(1, { 2.8f*scale, 0.f});
            spike.setPoint(2, { 0.f, -8.f*scale});
            spike.setPosition({sx + (i-1)*headR*0.95f, crownY+5.f*scale});
            spike.setFillColor(sf::Color(255,220,0)); window.draw(spike);
        }
    }

    if (!nameTag.empty() && fontLoaded) {
        float tagY = headY - headR - (isPlayer ? 14.f*scale : 10.f*scale);
        sf::Text lbl(font, nameTag, (unsigned)(isPlayer ? 12*scale : 10*scale));
        lbl.setStyle(sf::Text::Bold);
        auto lb = lbl.getLocalBounds();
        lbl.setOrigin({lb.size.x/2.f, lb.size.y/2.f});
        lbl.setPosition({sx, tagY});
        sf::Text shadow2 = lbl; shadow2.setFillColor(sf::Color(0,0,0,160));
        shadow2.setPosition({sx+1.f, tagY+1.f}); window.draw(shadow2);
        lbl.setFillColor(isPlayer ? sf::Color(255,255,200) : sf::Color(220,230,255));
        window.draw(lbl);
    }

    if (followerCount >= 0 && fontLoaded) {
        std::string cnt = std::to_string(followerCount);
        float bR  = 8.f * scale;
        float badX = sx + headR + 2.f, badY = headY - headR;
        sf::CircleShape badge(bR); badge.setOrigin({bR,bR}); badge.setPosition({badX, badY});
        badge.setFillColor(sf::Color(30,35,50,210));
        badge.setOutlineColor(col); badge.setOutlineThickness(1.5f);
        window.draw(badge);
        sf::Text cntTxt(font, cnt, (unsigned)(9*scale));
        auto cb = cntTxt.getLocalBounds();
        cntTxt.setOrigin({cb.size.x/2.f, cb.size.y/2.f});
        cntTxt.setPosition({badX, badY});
        cntTxt.setFillColor(sf::Color::White);
        window.draw(cntTxt);
    }
}

// ─────────────────────────────────────────────────────────────────────────────
//  Draw all agents
// ─────────────────────────────────────────────────────────────────────────────
void Graphics::drawAgents(Simulation* sim)
{
    for (int pass = 0; pass < 2; pass++) {
        for (auto* a : sim->agents) {
            if (!a->alive) continue;
            bool isLeader = (a->type == AgentType::TEAM_LEADER);
            if (pass == 0 && isLeader)  continue;
            if (pass == 1 && !isLeader) continue;

            int ci = (a->team >= 0 && a->team < NUM_TEAMS) ? a->team : NUM_TEAMS;
            sf::Color col = COLORS[ci].primary;
            if (a->team == TEAM_NEUTRAL)   col = sf::Color(195,200,215);
            else if (isLeader)             col = COLORS[ci].light;

            float scale = 0.75f;
            if (isLeader)             scale = 1.1f;
            if (a->isHumanControlled) scale = 1.5f;

            std::string nameTag;
            int followerBadge = -1;
            if (isLeader) {
                if (a->isHumanControlled) {
                    nameTag = sim->playerName;
                } else {
                    for (int t = 0; t < NUM_TEAMS; t++)
                        if (sim->leaders[t] == a)
                            nameTag = sim->aiState[t].botName;
                }
                int team = a->team;
                followerBadge = (sim->teamSize[team] > 1) ? sim->teamSize[team]-1 : 0;
            }

            drawStickman(a->x, a->y, col, scale, a->walkCycle, a->isHumanControlled,
                         a->hasShield(), a->hasSpeedBoost(), a->hasMagnet(),
                         nameTag, isLeader ? followerBadge : -1);
        }
    }
}

// ─────────────────────────────────────────────────────────────────────────────
//  HUD
// ─────────────────────────────────────────────────────────────────────────────
void Graphics::drawHUD(Simulation* sim)
{
    if (!fontLoaded) return;
    static float hudT = 0.f; hudT += 0.016f;

    // ── 1. TIMER ──────────────────────────────────────────────────────────────
    {
        int secs = (int)sim->gameTimeRemaining;
        int mins = secs / 60, s2 = secs % 60;
        std::ostringstream oss;
        oss << std::setw(2) << std::setfill('0') << mins
            << ":" << std::setw(2) << std::setfill('0') << s2;

        bool urgent = (sim->gameTimeRemaining <= 15.f);
        bool urgBlink = urgent && ((int)(sim->gameTimeRemaining * 2) % 2 == 0);
        sf::Color tc = urgent ? (urgBlink ? sf::Color(80, 140, 255) : sf::Color(130, 180, 255))
                               : sf::Color(225, 235, 255);

        float tbW = 130.f, tbH = 48.f;
        float tbX = windowW / 2.f - tbW / 2.f, tbY = 8.f;

        if (urgent) {
            sf::RectangleShape urgGlow({tbW + 14.f, tbH + 14.f});
            urgGlow.setPosition({tbX - 7.f, tbY - 7.f});
            urgGlow.setFillColor(sf::Color(0,0,0,0));
            urgGlow.setOutlineColor(sf::Color(60, 120, 255, (std::uint8_t)(80 + 80 * std::sin(hudT * 6.f))));
            urgGlow.setOutlineThickness(3.f);
            window.draw(urgGlow);
        }

        sf::RectangleShape tbg({tbW, tbH});
        tbg.setPosition({tbX, tbY});
        tbg.setFillColor(sf::Color(5, 8, 18, 210));
        tbg.setOutlineColor(urgent ? sf::Color(60, 120, 255, 180) : sf::Color(55, 78, 130, 200));
        tbg.setOutlineThickness(1.5f);
        window.draw(tbg);

        sf::Text tlbl(font, "Time", 9);
        tlbl.setFillColor(sf::Color(70, 95, 150));
        auto tllb = tlbl.getLocalBounds();
        tlbl.setOrigin({tllb.size.x / 2.f, 0.f});
        tlbl.setPosition({windowW / 2.f, tbY + 5.f});
        window.draw(tlbl);

        sf::Text tt(font, oss.str(), 26);
        tt.setStyle(sf::Text::Bold);
        tt.setFillColor(tc);
        auto ttb = tt.getLocalBounds();
        tt.setOrigin({ttb.size.x / 2.f, ttb.size.y / 2.f});
        tt.setPosition({windowW / 2.f, tbY + 32.f});
        window.draw(tt);

        const char* dL[3] = {"EASY", "MEDIUM", "HARD"};
        sf::Color   dC[3] = {sf::Color(50, 200, 80), sf::Color(230, 195, 30), sf::Color(220, 120, 30)};
        sf::Color dc = dC[(int)sim->difficulty];
        sf::RectangleShape dbg({88.f, 20.f});
        dbg.setPosition({windowW / 2.f - 44.f, tbY + tbH + 4.f});
        dbg.setFillColor(sf::Color(dc.r, dc.g, dc.b, 90));
        dbg.setOutlineColor(sf::Color(dc.r, dc.g, dc.b, 160));
        dbg.setOutlineThickness(1.f);
        window.draw(dbg);
        sf::Text dlt(font, dL[(int)sim->difficulty], 11);
        dlt.setStyle(sf::Text::Bold);
        auto dlb = dlt.getLocalBounds();
        dlt.setOrigin({dlb.size.x / 2.f, dlb.size.y / 2.f});
        dlt.setPosition({windowW / 2.f, tbY + tbH + 14.f});
        dlt.setFillColor(sf::Color::White);
        window.draw(dlt);
    }

    // ── 2. LEADERBOARD ────────────────────────────────────────────────────────
    {
        int order[NUM_TEAMS];
        for (int i = 0; i < NUM_TEAMS; i++) order[i] = i;
        for (int i = 1; i < NUM_TEAMS; i++) {
            int key = order[i], j = i - 1;
            while (j >= 0 && sim->teamSize[order[j]] < sim->teamSize[key]) {
                order[j + 1] = order[j]; j--;
            }
            order[j + 1] = key;
        }

        float pw = 218.f, rowH = 32.f;
        float ph = rowH * NUM_TEAMS + 44.f;
        float px = 10.f, py = 10.f;
        int total = (int)sim->agents.size();

        sf::RectangleShape panelShadow({pw + 8.f, ph + 8.f});
        panelShadow.setPosition({px + 4.f, py + 6.f});
        panelShadow.setFillColor(sf::Color(0, 0, 0, 100));
        window.draw(panelShadow);

        sf::RectangleShape panel({pw, ph});
        panel.setPosition({px, py});
        panel.setFillColor(sf::Color(5, 8, 18, 210));
        panel.setOutlineColor(sf::Color(50, 72, 115, 200));
        panel.setOutlineThickness(1.5f);
        window.draw(panel);

        sf::RectangleShape headerBar({pw, 28.f});
        headerBar.setPosition({px, py});
        headerBar.setFillColor(sf::Color(15, 22, 42, 240));
        window.draw(headerBar);
        sf::RectangleShape headerAccent({pw, 2.f});
        headerAccent.setPosition({px, py});
        headerAccent.setFillColor(sf::Color(65, 95, 185));
        window.draw(headerAccent);

        sf::Text headerTxt(font, "Leaderboard", 12);
        headerTxt.setStyle(sf::Text::Bold);
        headerTxt.setFillColor(sf::Color(100, 130, 195));
        auto htb = headerTxt.getLocalBounds();
        headerTxt.setOrigin({htb.size.x / 2.f, htb.size.y / 2.f});
        headerTxt.setPosition({px + pw / 2.f, py + 14.f});
        window.draw(headerTxt);

        for (int rank = 0; rank < NUM_TEAMS; rank++) {
            int t = order[rank];
            float ry = py + 32.f + rank * rowH;
            bool isMe = (t == sim->playerTeam);
            bool alive = (sim->leaders[t] != nullptr);

            if (isMe) {
                sf::RectangleShape rowBg({pw - 4.f, rowH - 2.f});
                rowBg.setPosition({px + 2.f, ry + 1.f});
                rowBg.setFillColor(sf::Color(COLORS[t].dark.r, COLORS[t].dark.g,
                                             COLORS[t].dark.b, 60));
                window.draw(rowBg);
            }

            sf::Text rankTxt(font, "#" + std::to_string(rank + 1), 10);
            rankTxt.setFillColor(alive ? sf::Color(80, 100, 145) : sf::Color(45, 55, 75));
            rankTxt.setPosition({px + 5.f, ry + 9.f});
            window.draw(rankTxt);

            sf::CircleShape dot(4.5f); dot.setOrigin({4.5f, 4.5f});
            dot.setPosition({px + 26.f, ry + rowH / 2.f});
            dot.setFillColor(alive ? COLORS[t].primary : sf::Color(40, 48, 62));
            window.draw(dot);

            std::string lbl = (t == sim->playerTeam) ? sim->playerName : TEAM_NAMES[t];
            if (lbl.size() > 9) lbl = lbl.substr(0, 9);
            sf::Text lt(font, lbl, 12);
            lt.setStyle(isMe ? sf::Text::Bold : sf::Text::Regular);
            lt.setFillColor(alive ? (isMe ? COLORS[t].light : sf::Color(195, 208, 235))
                                  : sf::Color(60, 72, 92));
            lt.setPosition({px + 36.f, ry + 9.f});
            window.draw(lt);

            float pct = (total > 0) ? (float)sim->teamSize[t] / (float)total : 0.f;
            float barX = px + 36.f, barW = pw - 46.f, barY = ry + rowH - 10.f;
            sf::RectangleShape barbg({barW, 5.f});
            barbg.setPosition({barX, barY});
            barbg.setFillColor(sf::Color(18, 24, 40));
            window.draw(barbg);
            if (pct > 0.f) {
                sf::RectangleShape fill({barW * pct, 5.f});
                fill.setPosition({barX, barY});
                fill.setFillColor(alive ?
                    sf::Color(COLORS[t].primary.r, COLORS[t].primary.g,
                              COLORS[t].primary.b, isMe ? 220 : 160) :
                    sf::Color(35, 42, 58));
                window.draw(fill);
                sf::RectangleShape fillHi({barW * pct, 2.f});
                fillHi.setPosition({barX, barY});
                fillHi.setFillColor(sf::Color(COLORS[t].light.r, COLORS[t].light.g,
                                              COLORS[t].light.b, 80));
                window.draw(fillHi);
            }

            std::ostringstream pctStr;
            pctStr << std::fixed << std::setprecision(0) << pct * 100.f << "%";
            sf::Text pctTxt(font, pctStr.str(), 10);
            auto ptb = pctTxt.getLocalBounds();
            pctTxt.setOrigin({ptb.size.x, 0.f});
            pctTxt.setFillColor(alive ? (isMe ? COLORS[t].light : sf::Color(140, 158, 195))
                                      : sf::Color(55, 65, 85));
            pctTxt.setPosition({px + pw - 6.f, ry + 6.f});
            window.draw(pctTxt);

            if (isMe && alive) {
                float pp2 = 0.5f + 0.5f * std::sin(hudT * 3.5f);
                sf::ConvexShape arrow; arrow.setPointCount(3);
                arrow.setPoint(0, {0.f, -4.f});
                arrow.setPoint(1, {0.f,  4.f});
                arrow.setPoint(2, {6.f,  0.f});
                arrow.setPosition({px + pw - 6.f, ry + rowH / 2.f});
                arrow.setFillColor(sf::Color(COLORS[t].light.r, COLORS[t].light.g,
                                             COLORS[t].light.b, (std::uint8_t)(160 + 80 * pp2)));
                window.draw(arrow);
            }
        }

        sf::RectangleShape footDiv({pw - 20.f, 1.f});
        footDiv.setPosition({px + 10.f, py + ph - 18.f});
        footDiv.setFillColor(sf::Color(38, 52, 85));
        window.draw(footDiv);
        sf::Text nt(font, "Neutrals: " + std::to_string(sim->getNeutralCount()), 10);
        nt.setFillColor(sf::Color(85, 105, 148));
        auto ntb = nt.getLocalBounds();
        nt.setOrigin({ntb.size.x / 2.f, 0.f});
        nt.setPosition({px + pw / 2.f, py + ph - 15.f});
        window.draw(nt);
    }

    // ── 3. POWER-UP TRAY ─────────────────────────────────────────────────────
    {
        Agent* pLdr = sim->leaders[sim->playerTeam];
        if (pLdr) {
            struct PUInfo { bool active; const char* label; sf::Color col; };
            PUInfo infos[3] = {
                {pLdr->hasSpeedBoost(), "SPEED",  sf::Color(80, 200, 255)},
                {pLdr->hasShield(),     "SHIELD", sf::Color(100, 255, 160)},
                {pLdr->hasMagnet(),     "MAGNET", sf::Color(255, 200, 60)},
            };

            float slotW = 70.f, slotH = 62.f, slotGap = 8.f;
            float trayW = 3.f * slotW + 2.f * slotGap + 20.f;
            float trayX = windowW / 2.f - trayW / 2.f;
            float trayY = windowH - slotH - 20.f;

            sf::RectangleShape trayBg({trayW, slotH + 14.f});
            trayBg.setPosition({trayX - 4.f, trayY - 7.f});
            trayBg.setFillColor(sf::Color(5, 8, 18, 200));
            trayBg.setOutlineColor(sf::Color(50, 72, 115, 180));
            trayBg.setOutlineThickness(1.f);
            window.draw(trayBg);

            sf::Text trayLbl(font, "Power-ups", 10);
            trayLbl.setFillColor(sf::Color(65, 88, 135));
            auto tlb2 = trayLbl.getLocalBounds();
            trayLbl.setOrigin({tlb2.size.x / 2.f, 0.f});
            trayLbl.setPosition({windowW / 2.f, trayY - 5.f});
            window.draw(trayLbl);

            for (int i = 0; i < 3; i++) {
                float sx = trayX + 10.f + i * (slotW + slotGap);
                float sy = trayY;
                float pulse = 0.5f + 0.5f * std::sin(hudT * 4.f + i * 1.1f);
                bool active = infos[i].active;

                sf::RectangleShape slot({slotW, slotH});
                slot.setPosition({sx, sy});
                slot.setFillColor(active ?
                    sf::Color(infos[i].col.r, infos[i].col.g, infos[i].col.b,
                              (std::uint8_t)(30 + 20 * pulse)) :
                    sf::Color(12, 18, 32, 180));
                slot.setOutlineColor(active ?
                    sf::Color(infos[i].col.r, infos[i].col.g, infos[i].col.b,
                              (std::uint8_t)(140 + 90 * pulse)) :
                    sf::Color(35, 48, 75));
                slot.setOutlineThickness(active ? 2.f : 1.f);
                window.draw(slot);

                float iconCX = sx + slotW / 2.f, iconCY = sy + slotH * 0.38f;
                sf::Color iconCol = active ? infos[i].col : sf::Color(45, 58, 82);
                const char* bigLabels[3] = {"SPD", "SHD", "MAG"};
                sf::Text bigLbl(font, bigLabels[i], 20);
                bigLbl.setStyle(sf::Text::Bold);
                auto blb = bigLbl.getLocalBounds();
                bigLbl.setOrigin({blb.size.x / 2.f, blb.size.y / 2.f});
                bigLbl.setPosition({iconCX, iconCY});
                bigLbl.setFillColor(sf::Color(iconCol.r, iconCol.g, iconCol.b,
                                              active ? (std::uint8_t)(210 + 40 * pulse) : 120));
                window.draw(bigLbl);

                sf::Text lbl(font, infos[i].label, 9);
                lbl.setStyle(active ? sf::Text::Bold : sf::Text::Regular);
                auto llb = lbl.getLocalBounds();
                lbl.setOrigin({llb.size.x / 2.f, 0.f});
                lbl.setPosition({sx + slotW / 2.f, sy + slotH - 16.f});
                lbl.setFillColor(active ?
                    sf::Color(infos[i].col.r, infos[i].col.g, infos[i].col.b,
                              (std::uint8_t)(200 + 50 * pulse)) :
                    sf::Color(48, 62, 92));
                window.draw(lbl);

                if (active) {
                    sf::RectangleShape actRing({slotW + 6.f, slotH + 6.f});
                    actRing.setPosition({sx - 3.f, sy - 3.f});
                    actRing.setFillColor(sf::Color(0,0,0,0));
                    actRing.setOutlineColor(sf::Color(infos[i].col.r, infos[i].col.g,
                                                      infos[i].col.b, (std::uint8_t)(60 * pulse)));
                    actRing.setOutlineThickness(3.f);
                    window.draw(actRing);
                }
            }
        }
    }

    // ── 4. MINI-MAP ───────────────────────────────────────────────────────────
    {
        float mmW = 175.f, mmH = 116.f;
        float mmX = windowW - mmW - 10.f, mmY = 10.f;
        float scaleX = mmW / sim->worldW, scaleY = mmH / sim->worldH;

        sf::RectangleShape mmShadow({mmW + 8.f, mmH + 24.f});
        mmShadow.setPosition({mmX + 4.f, mmY + 6.f});
        mmShadow.setFillColor(sf::Color(0, 0, 0, 90));
        window.draw(mmShadow);

        sf::RectangleShape mmBg({mmW, mmH});
        mmBg.setPosition({mmX, mmY});
        mmBg.setFillColor(sf::Color(6, 10, 20, 215));
        mmBg.setOutlineColor(sf::Color(50, 72, 115, 200));
        mmBg.setOutlineThickness(1.5f);
        window.draw(mmBg);

        sf::RectangleShape mmHeader({mmW, 18.f});
        mmHeader.setPosition({mmX, mmY});
        mmHeader.setFillColor(sf::Color(12, 18, 36, 240));
        window.draw(mmHeader);
        sf::RectangleShape mmAccent({mmW, 2.f});
        mmAccent.setPosition({mmX, mmY});
        mmAccent.setFillColor(sf::Color(50, 78, 155));
        window.draw(mmAccent);
        sf::Text mmLbl(font, "Map", 10);
        mmLbl.setFillColor(sf::Color(80, 108, 170));
        auto mlb = mmLbl.getLocalBounds();
        mmLbl.setOrigin({mlb.size.x / 2.f, mlb.size.y / 2.f});
        mmLbl.setPosition({mmX + mmW / 2.f, mmY + 9.f});
        window.draw(mmLbl);

        float mapOffY = 18.f;

        for (const auto& o : sim->obstacles) {
            sf::RectangleShape ob({o.w * scaleX, o.h * scaleY});
            ob.setPosition({mmX + o.x * scaleX, mmY + mapOffY + o.y * scaleY});
            ob.setFillColor(sf::Color(22, 30, 48));
            window.draw(ob);
        }

        for (auto* a : sim->agents) {
            if (!a->alive) continue;
            bool ldr2 = (a->type == AgentType::TEAM_LEADER);
            float dr = ldr2 ? 3.5f : 1.5f;
            sf::CircleShape dot(dr); dot.setOrigin({dr, dr});
            dot.setPosition({mmX + a->x * scaleX, mmY + mapOffY + a->y * scaleY});
            int ci = (a->team >= 0 && a->team < NUM_TEAMS) ? a->team : NUM_TEAMS;
            sf::Color dc2 = ldr2 ? COLORS[ci].light : COLORS[ci].primary;
            dot.setFillColor(dc2);
            window.draw(dot);
        }

        for (const auto& pu : sim->powerUps) {
            if (!pu.active) continue;
            sf::CircleShape pd(2.f); pd.setOrigin({2.f, 2.f});
            pd.setPosition({mmX + pu.x * scaleX, mmY + mapOffY + pu.y * scaleY});
            sf::Color pc = (pu.kind == PowerUpKind::SPEED) ? sf::Color(80, 200, 255) :
                           (pu.kind == PowerUpKind::SHIELD) ? sf::Color(100, 255, 160) :
                                                               sf::Color(255, 200, 60);
            pd.setFillColor(pc); window.draw(pd);
        }

        sf::RectangleShape vp({windowW * scaleX, windowH * scaleY});
        vp.setPosition({mmX + camX * scaleX, mmY + mapOffY + camY * scaleY});
        vp.setFillColor(sf::Color::Transparent);
        vp.setOutlineColor(sf::Color(200, 215, 255, 140));
        vp.setOutlineThickness(1.5f);
        window.draw(vp);

        Agent* pLdr = sim->leaders[sim->playerTeam];
        if (pLdr) {
            float pp2 = 0.5f + 0.5f * std::sin(hudT * 5.f);
            sf::CircleShape pdot(4.5f + 1.5f * pp2);
            float pdr = pdot.getRadius(); pdot.setOrigin({pdr, pdr});
            pdot.setPosition({mmX + pLdr->x * scaleX, mmY + mapOffY + pLdr->y * scaleY});
            pdot.setFillColor(sf::Color(255, 255, 255, (std::uint8_t)(180 + 70 * pp2)));
            window.draw(pdot);
        }

        sf::Text hint(font, "Arrows to move   ESC to quit", 9);
        hint.setFillColor(sf::Color(40, 58, 90));
        auto hintb = hint.getLocalBounds();
        hint.setOrigin({hintb.size.x / 2.f, 0.f});
        hint.setPosition({mmX + mmW / 2.f, mmY + mmH + 4.f});
        window.draw(hint);
    }
}

// ─────────────────────────────────────────────────────────────────────────────
//  Game Over screen — cinematic scorecard
// ─────────────────────────────────────────────────────────────────────────────
void Graphics::drawGameOver(Simulation* sim)
{
    static float goT = 0.f; goT += 0.016f;

    sf::RectangleShape ov({windowW, windowH});
    ov.setFillColor(sf::Color(0, 0, 0, 215));
    window.draw(ov);

    if (!fontLoaded) return;

    int winner    = sim->winnerTeam;
    bool playerWon = (winner == sim->playerTeam);
    float pulse    = 0.5f + 0.5f * std::sin(goT * 2.2f);

    sf::Color accentCol = playerWon ? sf::Color(50, 235, 130) : sf::Color(60, 120, 230);
    sf::Color dimCol    = playerWon ? sf::Color(20, 80, 50)   : sf::Color(10, 25, 70);
    std::string headline = playerWon ? "VICTORY" : "DEFEATED";

    {
        sf::RectangleShape bar({windowW, 4.f});
        bar.setFillColor(sf::Color(accentCol.r, accentCol.g, accentCol.b, (std::uint8_t)(200 + 50*pulse)));
        window.draw(bar);
        sf::RectangleShape glow({windowW, 22.f});
        glow.setFillColor(sf::Color(accentCol.r, accentCol.g, accentCol.b, (std::uint8_t)(18 + 14*pulse)));
        window.draw(glow);
    }

    float cw = 540.f, ch = 480.f;
    float px = windowW/2.f - cw/2.f, py = windowH/2.f - ch/2.f;

    sf::RectangleShape shadow({cw+20.f, ch+20.f});
    shadow.setPosition({px-10.f, py+8.f});
    shadow.setFillColor(sf::Color(0, 0, 0, 160));
    window.draw(shadow);

    sf::RectangleShape panel({cw, ch});
    panel.setPosition({px, py});
    panel.setFillColor(sf::Color(10, 12, 20));
    panel.setOutlineColor(sf::Color(accentCol.r, accentCol.g, accentCol.b,
                                    (std::uint8_t)(130 + 80*pulse)));
    panel.setOutlineThickness(1.5f);
    window.draw(panel);

    sf::RectangleShape strip({4.f, ch});
    strip.setPosition({px, py});
    strip.setFillColor(sf::Color(accentCol.r, accentCol.g, accentCol.b,
                                  (std::uint8_t)(180 + 70*pulse)));
    window.draw(strip);

    for (float gy = py + 18.f; gy < py + ch; gy += 22.f) {
        sf::RectangleShape line({cw - 8.f, 1.f});
        line.setPosition({px + 4.f, gy});
        line.setFillColor(sf::Color(255, 255, 255, 5));
        window.draw(line);
    }

    {
        sf::RectangleShape hbar({cw, 80.f});
        hbar.setPosition({px, py});
        hbar.setFillColor(sf::Color(dimCol.r, dimCol.g, dimCol.b, 160));
        window.draw(hbar);

        // Glow layer — subtle bloom behind the text
        sf::Text halo(font, headline, 64);
        halo.setStyle(sf::Text::Bold);
        halo.setFillColor(sf::Color(0,0,0,0));
        halo.setOutlineColor(sf::Color(accentCol.r, accentCol.g, accentCol.b,
                                        (std::uint8_t)(40 + 30*pulse)));
        halo.setOutlineThickness(14.f);
        auto hb0 = halo.getLocalBounds();
        halo.setOrigin({hb0.size.x/2.f + hb0.position.x, hb0.size.y/2.f + hb0.position.y});
        halo.setPosition({windowW/2.f, py + 40.f});
        window.draw(halo);

        // Crisp readable text on top — white fill with thin accent outline
        sf::Text h(font, headline, 64);
        h.setStyle(sf::Text::Bold);
        h.setFillColor(sf::Color(235, 245, 255));
        h.setOutlineColor(sf::Color(accentCol.r, accentCol.g, accentCol.b,
                                    (std::uint8_t)(180 + 60*pulse)));
        h.setOutlineThickness(3.f);
        auto hb = h.getLocalBounds();
        h.setOrigin({hb.size.x/2.f + hb.position.x, hb.size.y/2.f + hb.position.y});
        h.setPosition({windowW/2.f, py + 40.f});
        window.draw(h);
    }

    {
        std::string sub;
        sf::Color subC = sf::Color(160, 175, 210);
        if (playerWon) {
            sub = sim->playerName + " rules the streets!";
            subC = sf::Color(accentCol.r, accentCol.g, accentCol.b, 200);
        } else if (winner >= 0 && winner < NUM_TEAMS) {
            sub = sim->aiState[winner].botName + " conquered the city.";
            subC = COLORS[winner].light;
        } else {
            sub = "Time ran out...";
        }
        sf::Text subTxt(font, sub, 16);
        auto sb = subTxt.getLocalBounds();
        subTxt.setOrigin({sb.size.x/2.f, sb.size.y/2.f});
        subTxt.setPosition({windowW/2.f, py + 96.f});
        subTxt.setFillColor(subC);
        window.draw(subTxt);
    }

    {
        sf::RectangleShape div({cw - 48.f, 1.f});
        div.setPosition({px + 24.f, py + 118.f});
        div.setFillColor(sf::Color(35, 48, 85));
        window.draw(div);
        sf::Text standLbl(font, "FINAL STANDINGS", 11);
        standLbl.setStyle(sf::Text::Bold);
        auto slb = standLbl.getLocalBounds();
        standLbl.setOrigin({slb.size.x/2.f, slb.size.y/2.f});
        standLbl.setPosition({windowW/2.f, py + 134.f});
        standLbl.setFillColor(sf::Color(80, 110, 180));
        window.draw(standLbl);
    }

    int sorder[NUM_TEAMS];
    for (int i = 0; i < NUM_TEAMS; i++) sorder[i] = i;
    for (int i = 1; i < NUM_TEAMS; i++) {
        int key = sorder[i]; int j = i - 1;
        while (j >= 0 && sim->teamSize[sorder[j]] < sim->teamSize[key]) {
            sorder[j+1] = sorder[j]; j--;
        }
        sorder[j+1] = key;
    }

    int total = (int)sim->agents.size();
    float rowStartY = py + 152.f, rowH = 36.f;

    for (int rank = 0; rank < NUM_TEAMS; rank++) {
        int t = sorder[rank];
        bool isW  = (t == winner), isMe = (t == sim->playerTeam);
        float pct = (total > 0) ? (float)sim->teamSize[t] / (float)total : 0.f;
        float ry  = rowStartY + rank * rowH;

        if (isW || isMe) {
            sf::RectangleShape rowBg({cw - 48.f, rowH - 3.f});
            rowBg.setPosition({px + 24.f, ry + 1.f});
            rowBg.setFillColor(isW ? sf::Color(accentCol.r/5, accentCol.g/5, accentCol.b/5, 80)
                                   : sf::Color(COLORS[t].dark.r/2, COLORS[t].dark.g/2, COLORS[t].dark.b/2, 60));
            window.draw(rowBg);
        }
        if (isW) {
            sf::RectangleShape mark({3.f, rowH - 3.f});
            mark.setPosition({px + 24.f, ry + 1.f});
            mark.setFillColor(accentCol);
            window.draw(mark);
        }

        sf::Text rankT(font, std::to_string(rank+1), 11);
        rankT.setFillColor(sf::Color(40, 58, 100));
        rankT.setPosition({px + 32.f, ry + 10.f});
        window.draw(rankT);

        sf::CircleShape dot(5.f); dot.setOrigin({5.f,5.f});
        dot.setPosition({px + 60.f, ry + rowH/2.f});
        dot.setFillColor(COLORS[t].primary);
        window.draw(dot);

        std::string nameStr = isMe ? (sim->playerName + "  (YOU)") : TEAM_NAMES[t];
        sf::Text nameT(font, nameStr, 14);
        nameT.setStyle((isW || isMe) ? sf::Text::Bold : sf::Text::Regular);
        nameT.setFillColor(isW ? accentCol : (isMe ? COLORS[t].light : sf::Color(120, 138, 175)));
        nameT.setPosition({px + 74.f, ry + 8.f});
        window.draw(nameT);

        float barX = px + 74.f, barW2 = cw - 150.f, barY = ry + rowH - 11.f;
        sf::RectangleShape barBg({barW2, 4.f});
        barBg.setPosition({barX, barY});
        barBg.setFillColor(sf::Color(14, 20, 36));
        window.draw(barBg);
        if (pct > 0.f) {
            sf::RectangleShape fill({barW2 * pct, 4.f});
            fill.setPosition({barX, barY});
            fill.setFillColor(sf::Color(COLORS[t].primary.r, COLORS[t].primary.g,
                                        COLORS[t].primary.b, isW ? 230 : 150));
            window.draw(fill);
        }

        std::ostringstream ps; ps << std::fixed << std::setprecision(1) << pct*100.f << "%";
        sf::Text pctT(font, ps.str(), 12);
        pctT.setStyle(isW ? sf::Text::Bold : sf::Text::Regular);
        auto ptb = pctT.getLocalBounds();
        pctT.setOrigin({ptb.size.x, ptb.size.y/2.f});
        pctT.setFillColor(isW ? accentCol : sf::Color(90, 108, 148));
        pctT.setPosition({px + cw - 26.f, ry + rowH/2.f - 4.f});
        window.draw(pctT);
    }

    float bdY = py + ch - 76.f;
    {
        sf::RectangleShape div({cw - 48.f, 1.f});
        div.setPosition({px + 24.f, bdY});
        div.setFillColor(sf::Color(28, 40, 72));
        window.draw(div);
    }

    float bY   = bdY + 14.f;
    float btnW = 200.f, btnH = 44.f;
    float btn1X = windowW/2.f - btnW - 10.f;
    float btn2X = windowW/2.f + 10.f;
    float fa    = 0.5f + 0.5f * std::sin(goT * 4.2f);

    {
        sf::RectangleShape bg({btnW, btnH}); bg.setPosition({btn1X, bY});
        bg.setFillColor(sf::Color(15, 58, 20, (std::uint8_t)(160 + 55*fa)));
        bg.setOutlineColor(sf::Color(45, 195, 70, (std::uint8_t)(160 + 80*fa)));
        bg.setOutlineThickness(1.5f);
        window.draw(bg);
        sf::RectangleShape ab({3.f, btnH}); ab.setPosition({btn1X, bY});
        ab.setFillColor(sf::Color(50, 210, 80, (std::uint8_t)(180 + 70*fa)));
        window.draw(ab);
        sf::Text rt(font, "R - Play Again", 15);
        rt.setStyle(sf::Text::Bold);
        auto rb = rt.getLocalBounds();
        rt.setOrigin({rb.size.x/2.f, rb.size.y/2.f});
        rt.setPosition({btn1X + btnW/2.f, bY + btnH/2.f - 2.f});
        rt.setFillColor(sf::Color(80, 230, 100, (std::uint8_t)(200 + 50*fa)));
        window.draw(rt);
    }

    {
        sf::RectangleShape bg({btnW, btnH}); bg.setPosition({btn2X, bY});
        bg.setFillColor(sf::Color(10, 18, 55, 145));
        bg.setOutlineColor(sf::Color(45, 75, 165, 160));
        bg.setOutlineThickness(1.5f);
        window.draw(bg);
        sf::RectangleShape ab({3.f, btnH}); ab.setPosition({btn2X, bY});
        ab.setFillColor(sf::Color(60, 100, 210, 180));
        window.draw(ab);
        sf::Text et(font, "ESC - Exit", 15);
        et.setStyle(sf::Text::Bold);
        auto eb = et.getLocalBounds();
        et.setOrigin({eb.size.x/2.f, eb.size.y/2.f});
        et.setPosition({btn2X + btnW/2.f, bY + btnH/2.f - 2.f});
        et.setFillColor(sf::Color(110, 150, 230));
        window.draw(et);
    }
}

// ─────────────────────────────────────────────────────────────────────────────
//  Main render
// ─────────────────────────────────────────────────────────────────────────────
void Graphics::render(Simulation* sim)
{
    // Reset camera snap on a fresh game (camX goes back to -1 after restart
    // is processed so the player is again centred on first visible frame).
    if (sim->state == GameState::PLAYING && sim->gameTimeRemaining > 89.9f)
        camX = -1.f;

    window.clear(sf::Color(8,10,18));
    updateCamera(sim);
    drawBackground(sim);
    drawObstacles(sim);
    drawPowerUps(sim);
    drawAgents(sim);
    drawHUD(sim);
    if (sim->state == GameState::GAME_OVER) drawGameOver(sim);

    checkAndPlaySounds(sim);
    window.display();
}