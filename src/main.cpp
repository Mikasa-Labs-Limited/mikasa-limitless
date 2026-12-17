// ============================================================================
//  MIKASA LABS  |  Technology Without Limits
//  "LIMITLESS" - a neon blue/silver arcade shooter
//  Controls: WASD / Arrows = move, SPACE = fire, P = pause, ESC = quit
// ============================================================================
#include "raylib.h"
#include <algorithm>
#include <cmath>
#include <string>
#include <vector>

// ---- Mikasa Labs palette (from the brand logo) ------------------------------
namespace brand {
const Color NAVY      = {3, 10, 42, 255};
const Color NAVY_DEEP = {1, 5, 24, 255};
const Color ELECTRIC    = {30, 110, 255, 255};
const Color DEEP_BLUE = {10, 30, 160, 255};
const Color CYAN      = {0, 190, 255, 255};
const Color SILVER    = {205, 214, 228, 255};
const Color STEEL     = {120, 135, 160, 255};
const Color PURE      = {245, 248, 255, 255};
}  // namespace brand

constexpr int W = 960;
constexpr int H = 720;

// ---- small helpers ----------------------------------------------------------
static float frand(float a, float b) { return a + (b - a) * (GetRandomValue(0, 10000) / 10000.0f); }

static void tri(Vector2 a, Vector2 b, Vector2 c, Color col) {  // winding-safe triangle
    DrawTriangle(a, b, c, col);
    DrawTriangle(a, c, b, col);
}

static void quad(Vector2 a, Vector2 b, Vector2 c, Vector2 d, Color col) {
    tri(a, b, c, col);
    tri(a, c, d, col);
}

static void drawSpaced(const std::string &s, float cx, float y, int size, float spacing, Color col) {
    float total = 0;
    for (char ch : s) total += MeasureText(std::string(1, ch).c_str(), size) + spacing;
    total -= spacing;
    float x = cx - total / 2;
    for (char ch : s) {
        std::string t(1, ch);
        DrawText(t.c_str(), (int)x, (int)y, size, col);
        x += MeasureText(t.c_str(), size) + spacing;
    }
}

static void drawCentered(const std::string &s, float cx, float y, int size, Color col) {
    DrawText(s.c_str(), (int)(cx - MeasureText(s.c_str(), size) / 2.0f), (int)y, size, col);
}

// The Mikasa "M": silver left half, electric-blue right half.
static void drawLogoM(float cx, float top, float h, float alpha = 1.0f) {
    float w = h * 1.32f, pw = w * 0.20f, x0 = cx - w / 2, x1 = cx + w / 2;
    auto f = [&](Color c) { return Fade(c, alpha); };
    // pillars
    DrawRectangleGradientV((int)x0, (int)top, (int)pw, (int)h, f(brand::PURE), f(brand::STEEL));
    DrawRectangleGradientV((int)(x1 - pw), (int)top, (int)pw, (int)h, f(brand::CYAN), f(brand::DEEP_BLUE));
    // diagonals meeting in the centre
    float dy = h * 0.72f;
    quad({x0 + pw, top}, {x0 + 2 * pw, top}, {cx, top + dy}, {cx - pw, top + dy}, f(brand::SILVER));
    quad({x1 - 2 * pw, top}, {x1 - pw, top}, {cx + pw, top + dy}, {cx, top + dy}, f(brand::ELECTRIC));
    // bevel highlight
    DrawLineEx({x0 + pw, top}, {cx - pw, top + dy}, 2, f(brand::PURE));
    DrawLineEx({x1 - pw, top}, {cx + pw, top + dy}, 2, f(brand::CYAN));
}

// ---- game objects -----------------------------------------------------------
struct Star { Vector2 p; float speed, size; };
struct Bullet { Vector2 p; float vx, vy; };
struct Enemy { Vector2 p; float vy, phase, r, rot; int hp, maxhp; };
struct Particle { Vector2 p, v; float life, maxlife, size; Color c; };
struct PowerUp { Vector2 p; float t; };

enum class State { SPLASH, TITLE, PLAY, OVER };

struct Game {
    State state = State::SPLASH;
    float stateTime = 0;
    Texture2D logo = {};
    bool hasLogo = false;

    std::vector<Star> stars;
    std::vector<Bullet> bullets;
    std::vector<Enemy> enemies;
    std::vector<Particle> parts;
    std::vector<PowerUp> powerups;

    Vector2 player{W / 2.0f, H - 90.0f};
    int score = 0, best = 0, lives = 3, kills = 0, wave = 1;
    float fireCd = 0, spawnCd = 1, invuln = 0, boost = 0, shake = 0;
    bool paused = false;

    void init() {
        if (FileExists("assets/logo_dark.png")) {
            logo = LoadTexture("assets/logo_dark.png");
            SetTextureFilter(logo, TEXTURE_FILTER_BILINEAR);
            hasLogo = logo.id != 0;
        }
        for (int i = 0; i < 110; i++)
            stars.push_back({{frand(0, W), frand(0, H)}, frand(15, 140), frand(1, 2.6f)});
    }
    void shutdown() { if (hasLogo) UnloadTexture(logo); }

    void setState(State s) { state = s; stateTime = 0; }

    void reset() {
        bullets.clear(); enemies.clear(); parts.clear(); powerups.clear();
        player = {W / 2.0f, H - 90.0f};
        score = 0; lives = 3; kills = 0; wave = 1;
        fireCd = 0; spawnCd = 1; invuln = 1.5f; boost = 0; shake = 0; paused = false;
    }

    void burst(Vector2 p, int n, Color c, float speed = 220, float size = 3) {
        for (int i = 0; i < n; i++) {
            float a = frand(0, 6.2832f), s = frand(speed * 0.2f, speed);
            float life = frand(0.3f, 0.8f);
            parts.push_back({p, {std::cos(a) * s, std::sin(a) * s}, life, life, frand(size * 0.5f, size), c});
        }
    }

    // ------------------------------------------------------------------ update
    void update(float dt) {
        stateTime += dt;
        for (auto &s : stars) {
            s.p.y += s.speed * dt * (state == State::PLAY ? 1.8f : 1.0f);
            if (s.p.y > H) { s.p.y = -2; s.p.x = frand(0, W); }
        }

        switch (state) {
        case State::SPLASH:
            if (stateTime > 3.6f || IsKeyPressed(KEY_SPACE) || IsKeyPressed(KEY_ENTER)) setState(State::TITLE);
            break;
        case State::TITLE:
            if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE)) { reset(); setState(State::PLAY); }
            break;
        case State::OVER:
            updateParticles(dt);
            if (stateTime > 0.6f && IsKeyPressed(KEY_ENTER)) { reset(); setState(State::PLAY); }
            break;
        case State::PLAY:
            if (IsKeyPressed(KEY_P)) paused = !paused;
            if (!paused) updatePlay(dt);
            break;
        }
    }

    void updateParticles(float dt) {
        for (auto &p : parts) { p.p.x += p.v.x * dt; p.p.y += p.v.y * dt; p.life -= dt; }
        parts.erase(std::remove_if(parts.begin(), parts.end(), [](const Particle &p) { return p.life <= 0; }), parts.end());
    }

    void updatePlay(float dt) {
        // movement
        float sp = 430;
        Vector2 d{0, 0};
        if (IsKeyDown(KEY_LEFT) || IsKeyDown(KEY_A)) d.x -= 1;
        if (IsKeyDown(KEY_RIGHT) || IsKeyDown(KEY_D)) d.x += 1;
        if (IsKeyDown(KEY_UP) || IsKeyDown(KEY_W)) d.y -= 1;
        if (IsKeyDown(KEY_DOWN) || IsKeyDown(KEY_S)) d.y += 1;
        float len = std::sqrt(d.x * d.x + d.y * d.y);
        if (len > 0) { d.x /= len; d.y /= len; }
        player.x = std::clamp(player.x + d.x * sp * dt, 24.0f, (float)W - 24);
        player.y = std::clamp(player.y + d.y * sp * dt, 80.0f, (float)H - 30);

        // timers
        fireCd -= dt; invuln -= dt; boost -= dt; shake = std::max(0.0f, shake - dt * 30);

        // firing
        if (IsKeyDown(KEY_SPACE) && fireCd <= 0) {
            bool b = boost > 0;
            fireCd = b ? 0.09f : 0.20f;
            bullets.push_back({{player.x, player.y - 24}, 0, -760});
            if (b) {
                bullets.push_back({{player.x - 10, player.y - 14}, -120, -740});
                bullets.push_back({{player.x + 10, player.y - 14}, 120, -740});
            }
        }
        for (auto &b : bullets) { b.p.x += b.vx * dt; b.p.y += b.vy * dt; }
        bullets.erase(std::remove_if(bullets.begin(), bullets.end(),
                      [](const Bullet &b) { return b.p.y < -20 || b.p.x < -20 || b.p.x > W + 20; }), bullets.end());

        // spawning
        wave = 1 + kills / 12;
        spawnCd -= dt;
        if (spawnCd <= 0) {
            spawnCd = std::max(0.28f, 1.05f - wave * 0.07f);
            bool heavy = wave >= 2 && GetRandomValue(0, 100) < 22 + wave * 2;
            Enemy e;
            e.r = heavy ? 30 : 20;
            e.hp = e.maxhp = heavy ? 4 : 1;
            e.p = {frand(40, W - 40), -40};
            e.vy = (heavy ? 70 : 105) + wave * 9 + frand(0, 30);
            e.phase = frand(0, 6.28f);
            e.rot = 0;
            enemies.push_back(e);
        }

        // enemies
        for (auto &e : enemies) {
            e.p.y += e.vy * dt;
            e.p.x += std::sin(stateTime * 1.8f + e.phase) * 70 * dt;
            e.rot += 40 * dt;
        }

        // bullet vs enemy
        for (auto &e : enemies) {
            for (auto &b : bullets) {
                if (b.p.y < -900) continue;
                float dx = b.p.x - e.p.x, dy = b.p.y - e.p.y;
                if (dx * dx + dy * dy < (e.r + 4) * (e.r + 4)) {
                    b.p.y = -999;
                    e.hp--;
                    burst(b.p, 5, brand::CYAN, 160, 2.5f);
                    if (e.hp <= 0) {
                        score += e.maxhp > 1 ? 50 : 10;
                        kills++;
                        burst(e.p, e.maxhp > 1 ? 36 : 20, brand::SILVER, 260, 4);
                        burst(e.p, 14, brand::ELECTRIC, 200, 4);
                        if (GetRandomValue(0, 100) < 12) powerups.push_back({e.p, 0});
                    }
                }
            }
        }
        bullets.erase(std::remove_if(bullets.begin(), bullets.end(), [](const Bullet &b) { return b.p.y < -900; }), bullets.end());

        // enemy vs player / bottom
        for (auto &e : enemies) {
            float dx = player.x - e.p.x, dy = player.y - e.p.y;
            if (invuln <= 0 && dx * dx + dy * dy < (e.r + 14) * (e.r + 14)) {
                e.hp = 0;
                hurt();
            } else if (e.p.y > H + 30) {
                e.hp = 0;
                if (invuln <= 0) hurt(false);
            }
        }
        enemies.erase(std::remove_if(enemies.begin(), enemies.end(), [](const Enemy &e) { return e.hp <= 0; }), enemies.end());

        // power-ups
        for (auto &p : powerups) {
            p.p.y += 110 * dt; p.t += dt;
            float dx = player.x - p.p.x, dy = player.y - p.p.y;
            if (dx * dx + dy * dy < 30 * 30) {
                boost = 8; p.p.y = H + 999; score += 25;
                burst(player, 30, brand::CYAN, 280, 4);
            }
        }
        powerups.erase(std::remove_if(powerups.begin(), powerups.end(), [](const PowerUp &p) { return p.p.y > H + 40; }), powerups.end());

        // engine trail
        if (GetRandomValue(0, 100) < 70)
            parts.push_back({{player.x + frand(-4, 4), player.y + 16}, {frand(-20, 20), frand(120, 220)}, 0.3f, 0.3f, 3,
                             boost > 0 ? brand::CYAN : brand::ELECTRIC});
        updateParticles(dt);

        if (lives <= 0) {
            best = std::max(best, score);
            burst(player, 70, brand::SILVER, 340, 5);
            burst(player, 40, brand::ELECTRIC, 300, 5);
            setState(State::OVER);
        }
    }

    void hurt(bool collision = true) {
        lives--;
        invuln = 2.0f;
        shake = 14;
        burst(player, 30, brand::SILVER, 260, 4);
        if (collision) burst(player, 20, brand::ELECTRIC, 260, 4);
    }

    // -------------------------------------------------------------------- draw
    void drawBackground() {
        DrawRectangleGradientV(0, 0, W, H, brand::NAVY, brand::NAVY_DEEP);
        // faint grid for a "lab" feel
        for (int x = 0; x < W; x += 60) DrawLine(x, 0, x, H, Fade(brand::ELECTRIC, 0.05f));
        for (int y = ((int)(stateTime * 20)) % 60; y < H; y += 60) DrawLine(0, y, W, y, Fade(brand::ELECTRIC, 0.05f));
        for (auto &s : stars) DrawCircleV(s.p, s.size, Fade(brand::SILVER, 0.25f + s.size * 0.2f));
    }

    void drawShip(Vector2 p) {
        bool blink = invuln > 0 && ((int)(invuln * 14) % 2 == 0);
        float a = blink ? 0.35f : 1.0f;
        float flick = 10 + frand(0, 8);
        BeginBlendMode(BLEND_ADDITIVE);
        tri({p.x - 6, p.y + 12}, {p.x + 6, p.y + 12}, {p.x, p.y + 12 + flick}, Fade(boost > 0 ? brand::CYAN : brand::ELECTRIC, 0.9f * a));
        DrawCircleGradient((int)p.x, (int)p.y, 38, Fade(brand::ELECTRIC, 0.25f * a), Fade(brand::ELECTRIC, 0));
        EndBlendMode();
        Vector2 nose{p.x, p.y - 24}, L{p.x - 18, p.y + 16}, R{p.x + 18, p.y + 16}, notch{p.x, p.y + 7};
        tri(nose, L, notch, Fade(brand::SILVER, a));
        tri(nose, notch, R, Fade(brand::ELECTRIC, a));
        DrawLineEx(nose, notch, 1.5f, Fade(brand::PURE, a));
    }

    void drawEnemy(const Enemy &e) {
        Color body = e.maxhp > 1 ? brand::STEEL : brand::SILVER;
        DrawPoly(e.p, 6, e.r, e.rot, body);
        DrawPoly(e.p, 6, e.r * 0.62f, e.rot, brand::NAVY);
        DrawPolyLinesEx(e.p, 6, e.r, e.rot, 2, brand::PURE);
        float core = e.r * 0.28f * (0.8f + 0.2f * std::sin(stateTime * 8));
        BeginBlendMode(BLEND_ADDITIVE);
        DrawCircleV(e.p, core * 2.2f, Fade(brand::CYAN, 0.25f));
        EndBlendMode();
        DrawCircleV(e.p, core, brand::CYAN);
        if (e.maxhp > 1) {  // hp pips
            for (int i = 0; i < e.hp; i++) DrawRectangle((int)(e.p.x - 12 + i * 7), (int)(e.p.y - e.r - 10), 5, 4, brand::ELECTRIC);
        }
    }

    void drawWorld() {
        Camera2D cam{};
        cam.zoom = 1;
        if (shake > 0) cam.offset = {frand(-shake, shake) * 0.4f, frand(-shake, shake) * 0.4f};
        BeginMode2D(cam);
        for (auto &p : powerups) {
            float pulse = 1 + 0.15f * std::sin(p.t * 8);
            BeginBlendMode(BLEND_ADDITIVE);
            DrawCircleGradient((int)p.p.x, (int)p.p.y, 30 * pulse, Fade(brand::CYAN, 0.45f), Fade(brand::CYAN, 0));
            EndBlendMode();
            DrawCircleV(p.p, 13, brand::NAVY);
            DrawCircleLines((int)p.p.x, (int)p.p.y, 13, brand::CYAN);
            drawCentered("M", p.p.x, p.p.y - 8, 18, brand::PURE);
        }
        for (auto &b : bullets) {
            BeginBlendMode(BLEND_ADDITIVE);
            DrawRectangle((int)b.p.x - 4, (int)b.p.y - 12, 8, 24, Fade(brand::CYAN, 0.25f));
            EndBlendMode();
            DrawRectangle((int)b.p.x - 2, (int)b.p.y - 10, 4, 20, brand::PURE);
        }
        for (auto &e : enemies) drawEnemy(e);
        if (state == State::PLAY) drawShip(player);
        BeginBlendMode(BLEND_ADDITIVE);
        for (auto &p : parts) DrawCircleV(p.p, p.size * (p.life / p.maxlife), Fade(p.c, p.life / p.maxlife));
        EndBlendMode();
        EndMode2D();
    }

    void drawHUD() {
        DrawRectangle(0, 0, W, 54, Fade(brand::NAVY_DEEP, 0.85f));
        DrawRectangleGradientH(0, 53, W, 2, brand::SILVER, brand::ELECTRIC);
        drawLogoM(34, 10, 32);
        DrawText(TextFormat("SCORE  %06d", score), 70, 16, 24, brand::PURE);
        drawCentered(TextFormat("WAVE %d", wave), W / 2.0f, 16, 24, brand::CYAN);
        for (int i = 0; i < lives; i++) {
            float x = W - 40.0f - i * 34;
            tri({x, 14}, {x - 12, 40}, {x + 12, 40}, brand::SILVER);
            tri({x, 14}, {x, 34}, {x + 12, 40}, brand::ELECTRIC);
        }
        if (boost > 0) {
            DrawText("LIMITLESS", W - 250, 60, 16, brand::CYAN);
            DrawRectangle(W - 160, 63, 130, 10, Fade(brand::ELECTRIC, 0.25f));
            DrawRectangle(W - 160, 63, (int)(130 * boost / 8.0f), 10, brand::CYAN);
        }
    }

    void drawSplash() {
        float t = stateTime;
        float a = std::clamp(t / 1.0f, 0.0f, 1.0f) * std::clamp((3.6f - t) / 0.6f, 0.0f, 1.0f);
        if (hasLogo) {
            float s = std::min((float)W / logo.width, (float)H / logo.height);
            Rectangle src{0, 0, (float)logo.width, (float)logo.height};
            Rectangle dst{W / 2.0f, H / 2.0f, logo.width * s, logo.height * s};
            DrawTexturePro(logo, src, dst, {dst.width / 2, dst.height / 2}, 0, Fade(WHITE, a));
        } else {
            drawLogoM(W / 2.0f, 150, 210, a);
            drawSpaced("MIKASA", W / 2.0f, 410, 90, 10, Fade(brand::PURE, a));
            drawSpaced("L A B S", W / 2.0f, 510, 40, 20, Fade(brand::CYAN, a));
            drawSpaced("TECHNOLOGY WITHOUT LIMITS", W / 2.0f, 590, 20, 8, Fade(brand::SILVER, a));
        }
    }

    void drawTitle() {
        float bob = std::sin(stateTime * 2) * 6;
        drawLogoM(W / 2.0f, 110 + bob, 150);
        drawSpaced("LIMITLESS", W / 2.0f, 300, 84, 14, brand::PURE);
        DrawRectangle(W / 2 - 260, 395, 520, 3, brand::ELECTRIC);
        drawSpaced("A MIKASA LABS ARCADE SHOOTER", W / 2.0f, 415, 20, 6, brand::SILVER);
        if ((int)(stateTime * 2) % 2 == 0) drawCentered("PRESS ENTER TO LAUNCH", W / 2.0f, 520, 30, brand::CYAN);
        drawCentered("WASD / ARROWS move    SPACE fire    P pause", W / 2.0f, 580, 20, brand::STEEL);
        if (best > 0) drawCentered(TextFormat("BEST  %06d", best), W / 2.0f, 625, 22, brand::SILVER);
        drawSpaced("TECHNOLOGY WITHOUT LIMITS", W / 2.0f, H - 40.0f, 14, 6, Fade(brand::STEEL, 0.8f));
    }

    void drawOver() {
        DrawRectangle(0, 0, W, H, Fade(brand::NAVY_DEEP, 0.7f));
        drawLogoM(W / 2.0f, 130, 110);
        drawSpaced("SYSTEM OFFLINE", W / 2.0f, 280, 60, 8, brand::PURE);
        drawCentered(TextFormat("SCORE  %06d", score), W / 2.0f, 380, 36, brand::CYAN);
        drawCentered(TextFormat("BEST   %06d", best), W / 2.0f, 428, 28, brand::SILVER);
        if (stateTime > 0.6f && (int)(stateTime * 2) % 2 == 0)
            drawCentered("PRESS ENTER TO REBOOT", W / 2.0f, 530, 28, brand::CYAN);
    }

    void draw() {
        drawBackground();
        if (state == State::SPLASH) { drawSplash(); return; }
        if (state == State::TITLE) { drawTitle(); return; }
        drawWorld();
        if (state == State::PLAY) {
            drawHUD();
            if (paused) {
                DrawRectangle(0, 0, W, H, Fade(brand::NAVY_DEEP, 0.6f));
                drawSpaced("PAUSED", W / 2.0f, H / 2.0f - 30, 60, 12, brand::PURE);
            }
        } else {
            drawOver();
        }
    }
};

int main() {
    SetConfigFlags(FLAG_VSYNC_HINT | FLAG_MSAA_4X_HINT);
    InitWindow(W, H, "Mikasa Labs | LIMITLESS - Technology Without Limits");
    ChangeDirectory(GetApplicationDirectory());
    SetTargetFPS(60);

    Game g;
    g.init();
    while (!WindowShouldClose()) {
        g.update(std::min(GetFrameTime(), 0.05f));
        BeginDrawing();
        ClearBackground(brand::NAVY);
        g.draw();
        EndDrawing();
    }
    g.shutdown();
    CloseWindow();
    return 0;
}
