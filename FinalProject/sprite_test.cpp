#include <raylib.h>
#include <raymath.h>
#include <array>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <string>
#include "sprite_assets.hpp"

namespace {

constexpr int SCREEN_W = 1280;
constexpr int SCREEN_H = 720;
constexpr float DEFAULT_HITBOX_RADIUS = 20.0f;

const char* GetCharacterRole(CharacterId id) {
    switch (id) {
        case CharacterId::SWORDSMAN:       return "Playable 1";
        case CharacterId::ARCHER:          return "Playable 2";
        case CharacterId::ORC:
        case CharacterId::SKELETON:
        case CharacterId::SLIME:           return "Melee Normal";
        case CharacterId::BLOOD_MONSTER:
        case CharacterId::DEMON:           return "Melee Special";
        case CharacterId::ELITE_ORC:
        case CharacterId::ORC_RIDER:
        case CharacterId::WEREBEAR:
        case CharacterId::WEREWOLF:        return "Big Melee";
        case CharacterId::NECROMANCER:
        case CharacterId::SKELETON_ARCHER: return "Range Enemy";
        case CharacterId::LANCER:          return "Mini Boss";
        default:                           return "";
    }
}

const char* GetAnimStateName(AnimState state) {
    switch (state) {
        case AnimState::IDLE:     return "Idle";
        case AnimState::WALK:     return "Walk";
        case AnimState::WALK02:   return "Walk02";
        case AnimState::ATTACK01: return "Attack01";
        case AnimState::ATTACK02: return "Attack02";
        case AnimState::ATTACK03: return "Attack03";
        case AnimState::BLOCK:    return "Block";
        case AnimState::SUMMON:   return "Summon";
        case AnimState::HURT:     return "Hurt";
        case AnimState::DEATH:    return "Death";
        default:                  return "Unknown";
    }
}

bool IsAttackState(AnimState s) {
    return s == AnimState::ATTACK01 || s == AnimState::ATTACK02 || s == AnimState::ATTACK03;
}

void DrawSubtleGrid(int step) {
    Color lineCol{ 40, 45, 55, 255 };
    for (int x = 0; x < SCREEN_W; x += step) {
        DrawLine(x, 0, x, SCREEN_H, lineCol);
    }
    for (int y = 0; y < SCREEN_H; y += step) {
        DrawLine(0, y, SCREEN_W, y, lineCol);
    }
}

void DrawCenteredText(const char* text, int cx, int y, int fontSize, Color color) {
    int w = MeasureText(text, fontSize);
    DrawText(text, cx - w / 2, y, fontSize, color);
}

void DrawCharacterFrame(const AnimStrip& strip, int frame, Vector2 pos, float scale,
                        bool facingLeft, bool showDebug, float hitboxRadius = DEFAULT_HITBOX_RADIUS) {
    if (!strip.loaded || strip.frameCount <= 0) {
        return;
    }

    int clampedFrame = frame;
    if (clampedFrame < 0) clampedFrame = 0;
    if (clampedFrame >= strip.frameCount) clampedFrame = strip.frameCount - 1;

    Rectangle src{
        static_cast<float>(clampedFrame * strip.frameSize),
        0.0f,
        facingLeft ? -static_cast<float>(strip.frameSize) : static_cast<float>(strip.frameSize),
        static_cast<float>(strip.frameSize)
    };

    float drawSize = static_cast<float>(strip.frameSize) * scale;
    Rectangle dest{ pos.x, pos.y, drawSize, drawSize };
    Vector2 origin{ drawSize * 0.5f, drawSize * 0.5f };

    DrawTexturePro(strip.tex, src, dest, origin, 0.0f, WHITE);

    if (showDebug) {
        Rectangle frameRect{ pos.x - origin.x, pos.y - origin.y, drawSize, drawSize };
        DrawRectangleLinesEx(frameRect, 1.0f, Color{ 255, 220, 80, 95 });
        DrawCircleLinesV(pos, hitboxRadius, Color{ 255, 80, 80, 230 });
        DrawLine(static_cast<int>(pos.x) - 6, static_cast<int>(pos.y),
                 static_cast<int>(pos.x) + 6, static_cast<int>(pos.y), Color{ 80, 230, 140, 220 });
        DrawLine(static_cast<int>(pos.x), static_cast<int>(pos.y) - 6,
                 static_cast<int>(pos.x), static_cast<int>(pos.y) + 6, Color{ 80, 230, 140, 220 });
    }
}

void DrawProjectileFrame(const ProjectileSprite& proj, int frame, Vector2 pos, float scale, float rotationDeg) {
    if (!proj.loaded || proj.frameCount <= 0) {
        return;
    }

    int clamped = frame;
    if (clamped < 0) clamped = 0;
    if (clamped >= proj.frameCount) clamped = proj.frameCount - 1;

    Rectangle src{
        static_cast<float>(clamped * proj.frameWidth),
        0.0f,
        static_cast<float>(proj.frameWidth),
        static_cast<float>(proj.frameHeight)
    };

    float drawW = static_cast<float>(proj.frameWidth) * scale;
    float drawH = static_cast<float>(proj.frameHeight) * scale;
    Rectangle dest{ pos.x, pos.y, drawW, drawH };
    Vector2 origin{ drawW * 0.5f, drawH * 0.5f };

    DrawTexturePro(proj.tex, src, dest, origin, rotationDeg, WHITE);
}

void RenderPlayableAndScalesScene(const SpriteAssetBank& bank) {
    ClearBackground(Color{ 30, 34, 42, 255 });
    DrawSubtleGrid(32);

    // Top section: Playable Characters @ 3.0x Scale
    DrawRectangle(16, 10, 1248, 372, Color{ 22, 25, 32, 185 });
    DrawRectangleLines(16, 10, 1248, 372, Color{ 70, 80, 98, 255 });
    DrawText("Playable Characters @ 3.0x Scale (No Shadows, TEXTURE_FILTER_POINT)", 28, 18, 20, RAYWHITE);

    const std::array<int, 5> colX = { 275, 465, 655, 845, 1075 };
    const std::array<const char*, 5> colHeaders = {
        "Idle (f0)", "Walk (f2)", "Attack01 (mid)", "Attack02 (mid)", "Flip Left + Hitbox (r=20)"
    };

    for (size_t c = 0; c < colX.size(); ++c) {
        DrawCenteredText(colHeaders[c], colX[c], 48, 15, Color{ 170, 205, 255, 255 });
    }

    const std::array<CharacterId, 2> playableIds = {
        CharacterId::SWORDSMAN,
        CharacterId::ARCHER
    };
    const std::array<int, 2> rowY = { 145, 285 };

    for (size_t r = 0; r < playableIds.size(); ++r) {
        const CharacterAnimSet& set = bank.GetCharacter(playableIds[r]);
        DrawText(set.name, 32, rowY[r] - 10, 18, WHITE);
        DrawText(GetCharacterRole(playableIds[r]), 32, rowY[r] + 12, 13, Color{ 150, 165, 185, 255 });

        const AnimStrip& idle = set.Get(AnimState::IDLE);
        const AnimStrip& walk = set.Get(AnimState::WALK);
        const AnimStrip& atk1 = set.Get(AnimState::ATTACK01);
        const AnimStrip& atk2 = set.Get(AnimState::ATTACK02);

        DrawCharacterFrame(idle, 0, Vector2{ static_cast<float>(colX[0]), static_cast<float>(rowY[r]) }, 3.0f, false, false);
        DrawCharacterFrame(walk, 2, Vector2{ static_cast<float>(colX[1]), static_cast<float>(rowY[r]) }, 3.0f, false, false);
        DrawCharacterFrame(atk1, atk1.frameCount / 2, Vector2{ static_cast<float>(colX[2]), static_cast<float>(rowY[r]) }, 3.0f, false, false);
        DrawCharacterFrame(atk2, atk2.frameCount / 2, Vector2{ static_cast<float>(colX[3]), static_cast<float>(rowY[r]) }, 3.0f, false, false);
        DrawCharacterFrame(idle, 0, Vector2{ static_cast<float>(colX[4]), static_cast<float>(rowY[r]) }, 3.0f, true, true, DEFAULT_HITBOX_RADIUS);
    }

    // Bottom-left section: Scale Comparison vs r=20 Hitbox
    DrawRectangle(16, 396, 684, 310, Color{ 22, 25, 32, 185 });
    DrawRectangleLines(16, 396, 684, 310, Color{ 70, 80, 98, 255 });
    DrawText("Scale Comparison vs r=20 Hitbox (Swordsman Idle)", 28, 406, 18, RAYWHITE);
    DrawText("Red circle = 20px collision radius | Yellow box = 100x100 padded cell", 28, 428, 13, Color{ 210, 210, 170, 255 });

    const std::array<float, 4> scales = { 2.0f, 2.5f, 3.0f, 4.0f };
    const std::array<int, 4> scaleX = { 100, 235, 390, 575 };
    const AnimStrip& swordsmanIdle = bank.GetCharacter(CharacterId::SWORDSMAN).Get(AnimState::IDLE);
    const int scaleY = 562;

    for (size_t i = 0; i < scales.size(); ++i) {
        DrawCharacterFrame(swordsmanIdle, 0, Vector2{ static_cast<float>(scaleX[i]), static_cast<float>(scaleY) },
                           scales[i], false, true, DEFAULT_HITBOX_RADIUS);
        DrawCenteredText(TextFormat("%.1fx", scales[i]), scaleX[i], 675, 16, WHITE);
    }

    // Bottom-right section: Projectiles
    DrawRectangle(714, 396, 550, 310, Color{ 22, 25, 32, 185 });
    DrawRectangleLines(714, 396, 550, 310, Color{ 70, 80, 98, 255 });
    DrawText("Projectiles (Arrows @ 2.5x, Magic @ 2.0x)", 728, 406, 18, RAYWHITE);

    const std::array<ProjectileId, 3> arrows = {
        ProjectileId::NORMAL_ARROW, ProjectileId::BOUNCE_ARROW, ProjectileId::PIERCING_ARROW
    };
    const std::array<const char*, 3> arrowNames = { "Normal", "Bounce", "Piercing" };
    const std::array<int, 3> arrowX = { 805, 985, 1165 };

    for (size_t i = 0; i < arrows.size(); ++i) {
        const ProjectileSprite& p = bank.GetProjectile(arrows[i]);
        DrawProjectileFrame(p, 0, Vector2{ static_cast<float>(arrowX[i]) - 28.0f, 472.0f }, 2.5f, 0.0f);
        DrawProjectileFrame(p, 0, Vector2{ static_cast<float>(arrowX[i]) + 28.0f, 472.0f }, 2.5f, -35.0f);
        DrawCenteredText(arrowNames[i], arrowX[i], 505, 14, Color{ 195, 210, 230, 255 });
    }

    const ProjectileSprite& fireMagic = bank.GetProjectile(ProjectileId::FIRE_MAGIC);
    DrawProjectileFrame(fireMagic, 1, Vector2{ 805.0f, 595.0f }, 2.0f, 0.0f);
    DrawCenteredText("Fire Fly (f1)", 805, 650, 14, Color{ 255, 185, 120, 255 });

    DrawProjectileFrame(fireMagic, 5, Vector2{ 925.0f, 595.0f }, 2.0f, 0.0f);
    DrawCenteredText("Fire Hit (f5)", 925, 650, 14, Color{ 255, 185, 120, 255 });

    const ProjectileSprite& iceMagic = bank.GetProjectile(ProjectileId::ICE_MAGIC);
    DrawProjectileFrame(iceMagic, 3, Vector2{ 1065.0f, 595.0f }, 2.0f, 0.0f);
    DrawCenteredText("Ice Fly (f3)", 1065, 650, 14, Color{ 140, 215, 255, 255 });

    DrawProjectileFrame(iceMagic, 7, Vector2{ 1185.0f, 595.0f }, 2.0f, 0.0f);
    DrawCenteredText("Ice Hit (f7)", 1185, 650, 14, Color{ 140, 215, 255, 255 });
}

void RenderRosterScene(const SpriteAssetBank& bank, bool animate, float elapsedSec, bool showDebug) {
    ClearBackground(Color{ 30, 34, 42, 255 });
    DrawSubtleGrid(32);

    DrawRectangle(0, 0, SCREEN_W, 48, Color{ 18, 21, 27, 240 });
    DrawLine(0, 48, SCREEN_W, 48, Color{ 70, 80, 98, 255 });
    DrawText(TextFormat("All %d Organized Characters - Idle & Mid-Attack01 (@ 2.6x Scale)",
                        static_cast<int>(CharacterId::COUNT)),
             22, 13, 21, RAYWHITE);
    DrawText(TextFormat("SpriteAssetBank::LoadAll() = OK (%d/%d Characters, %d/%d Projectiles)",
                        static_cast<int>(CharacterId::COUNT), static_cast<int>(CharacterId::COUNT),
                        static_cast<int>(ProjectileId::COUNT), static_cast<int>(ProjectileId::COUNT)),
             730, 16, 15, Color{ 120, 235, 155, 255 });

    constexpr int cols = 5;
    constexpr int cardW = 236;
    constexpr int cardH = 200;
    constexpr int gap = 14;
    constexpr int startX = 22;
    constexpr int startY = 66;

    const size_t total = static_cast<size_t>(CharacterId::COUNT);
    for (size_t i = 0; i < total; ++i) {
        int col = static_cast<int>(i % cols);
        int row = static_cast<int>(i / cols);
        int x = startX + col * (cardW + gap);
        int y = startY + row * (cardH + gap);

        CharacterId id = static_cast<CharacterId>(i);
        const CharacterAnimSet& set = bank.GetCharacter(id);
        const AnimStrip& idle = set.Get(AnimState::IDLE);
        const AnimStrip& atk = set.Get(AnimState::ATTACK01);

        DrawRectangle(x, y, cardW, cardH, Color{ 22, 25, 32, 200 });
        DrawRectangleLines(x, y, cardW, cardH, Color{ 68, 78, 96, 255 });

        DrawCenteredText(set.name, x + cardW / 2, y + 10, 16, WHITE);
        DrawCenteredText(GetCharacterRole(id), x + cardW / 2, y + 30, 12, Color{ 145, 175, 220, 255 });

        int idleFrame = animate && idle.frameCount > 0
            ? static_cast<int>(elapsedSec * idle.fps) % idle.frameCount
            : 0;
        int atkFrame = animate && atk.frameCount > 0
            ? static_cast<int>(elapsedSec * atk.fps) % atk.frameCount
            : (atk.frameCount / 2);

        DrawCharacterFrame(idle, idleFrame, Vector2{ static_cast<float>(x + 68), static_cast<float>(y + 128) }, 2.6f, false, showDebug);
        DrawCharacterFrame(atk, atkFrame, Vector2{ static_cast<float>(x + 162), static_cast<float>(y + 128) }, 2.6f, false, showDebug);

        DrawCenteredText("Idle", x + 68, y + 180, 12, Color{ 170, 180, 195, 255 });
        DrawCenteredText("Attack01", x + 162, y + 180, 12, Color{ 170, 180, 195, 255 });
    }
}

bool ExportRenderTexturePng(RenderTexture2D rt, const std::string& path) {
    Image img = LoadImageFromTexture(rt.texture);
    ImageFlipVertical(&img);
    bool ok = ExportImage(img, path.c_str());
    UnloadImage(img);
    return ok;
}

} // namespace

int main(int argc, char* argv[]) {
    bool captureMode = false;
    std::string outDir;
    if (argc >= 3 && std::strcmp(argv[1], "--capture") == 0) {
        captureMode = true;
        outDir = argv[2];
    }

    ChangeDirectory(GetApplicationDirectory());

    if (captureMode) {
        SetConfigFlags(FLAG_WINDOW_HIDDEN);
        InitWindow(SCREEN_W, SCREEN_H, "Sprite Test Capture");
        if (!IsWindowReady()) {
            std::fprintf(stderr, "Failed to initialize hidden window for capture.\n");
            return 1;
        }

        SpriteAssetBank bank;
        if (!bank.LoadAll("Game Assets")) {
            std::fprintf(stderr, "SpriteAssetBank::LoadAll(\"Game Assets\") failed.\n");
            bank.UnloadAll();
            CloseWindow();
            return 1;
        }

        RenderTexture2D rt = LoadRenderTexture(SCREEN_W, SCREEN_H);

        BeginTextureMode(rt);
        RenderPlayableAndScalesScene(bank);
        EndTextureMode();
        if (!ExportRenderTexturePng(rt, outDir + "/preview_playable_and_scales.png")) {
            std::fprintf(stderr, "Failed to export preview_playable_and_scales.png\n");
            UnloadRenderTexture(rt);
            bank.UnloadAll();
            CloseWindow();
            return 1;
        }

        BeginTextureMode(rt);
        RenderRosterScene(bank, false, 0.0f, false);
        EndTextureMode();
        if (!ExportRenderTexturePng(rt, outDir + "/preview_all_roster.png")) {
            std::fprintf(stderr, "Failed to export preview_all_roster.png\n");
            UnloadRenderTexture(rt);
            bank.UnloadAll();
            CloseWindow();
            return 1;
        }

        UnloadRenderTexture(rt);
        bank.UnloadAll();
        CloseWindow();
        return 0;
    }

    InitWindow(SCREEN_W, SCREEN_H, "FinalProject - Sprite Previewer");
    SetTargetFPS(60);

    SpriteAssetBank bank;
    bool loadedAll = bank.LoadAll("Game Assets");

    bool rosterView = false;
    bool showDebug = true;
    bool darkBg = true;
    float scale = 3.0f;
    size_t charIndex = 0;

    Vector2 playerPos{ SCREEN_W * 0.5f, SCREEN_H * 0.5f };
    bool facingLeft = false;
    AnimState state = AnimState::IDLE;
    int currentFrame = 0;
    float animTimer = 0.0f;
    bool animFinished = false;
    bool attackQueued = false;
    AnimState queuedAttack = AnimState::ATTACK01;
    float elapsedSec = 0.0f;

    auto setAnimState = [&](AnimState nextState) {
        if (state != nextState) {
            state = nextState;
            currentFrame = 0;
            animTimer = 0.0f;
            animFinished = false;
        }
    };

    auto triggerOneShot = [&](AnimState oneShot) {
        if (state == AnimState::DEATH) {
            return;
        }

        const CharacterAnimSet& set = bank.GetCharacter(static_cast<CharacterId>(charIndex));
        if (!set.Has(oneShot)) {
            return;
        }

        if (IsAttackState(oneShot) && IsAttackState(state) && !animFinished) {
            attackQueued = true;
            queuedAttack = oneShot;
            return;
        }

        if (!IsAttackState(oneShot)) {
            attackQueued = false;
        }

        state = oneShot;
        currentFrame = 0;
        animTimer = 0.0f;
        animFinished = false;
    };

    while (!WindowShouldClose()) {
        float dt = GetFrameTime();
        elapsedSec += dt;

        if (IsKeyPressed(KEY_TAB)) {
            rosterView = !rosterView;
        }
        if (IsKeyPressed(KEY_F1)) {
            showDebug = !showDebug;
        }
        if (IsKeyPressed(KEY_B)) {
            darkBg = !darkBg;
        }

        if (!rosterView) {
            if (IsKeyPressed(KEY_Q)) {
                charIndex = (charIndex + static_cast<size_t>(CharacterId::COUNT) - 1) % static_cast<size_t>(CharacterId::COUNT);
                state = AnimState::IDLE;
                currentFrame = 0;
                animTimer = 0.0f;
                animFinished = false;
                attackQueued = false;
            }
            if (IsKeyPressed(KEY_E)) {
                charIndex = (charIndex + 1) % static_cast<size_t>(CharacterId::COUNT);
                state = AnimState::IDLE;
                currentFrame = 0;
                animTimer = 0.0f;
                animFinished = false;
                attackQueued = false;
            }

            if (IsKeyDown(KEY_UP))   scale = Clamp(scale + 1.5f * dt, 1.5f, 5.0f);
            if (IsKeyDown(KEY_DOWN)) scale = Clamp(scale - 1.5f * dt, 1.5f, 5.0f);

            if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) || IsKeyPressed(KEY_ONE))   triggerOneShot(AnimState::ATTACK01);
            if (IsMouseButtonPressed(MOUSE_BUTTON_RIGHT) || IsKeyPressed(KEY_TWO))  triggerOneShot(AnimState::ATTACK02);
            if (IsKeyPressed(KEY_THREE)) triggerOneShot(AnimState::ATTACK03);
            if (IsKeyPressed(KEY_FOUR))  triggerOneShot(AnimState::BLOCK);
            if (IsKeyPressed(KEY_FIVE))  triggerOneShot(AnimState::SUMMON);
            if (IsKeyPressed(KEY_H))     triggerOneShot(AnimState::HURT);
            if (IsKeyPressed(KEY_X))     triggerOneShot(AnimState::DEATH);
            if (IsKeyPressed(KEY_R)) {
                attackQueued = false;
                setAnimState(AnimState::IDLE);
            }

            Vector2 dir{ 0.0f, 0.0f };
            if (IsKeyDown(KEY_W)) dir.y -= 1.0f;
            if (IsKeyDown(KEY_S)) dir.y += 1.0f;
            if (IsKeyDown(KEY_A)) dir.x -= 1.0f;
            if (IsKeyDown(KEY_D)) dir.x += 1.0f;

            bool moving = Vector2Length(dir) > 0.0f;
            if (moving && state != AnimState::DEATH) {
                dir = Vector2Normalize(dir);
                playerPos = Vector2Add(playerPos, Vector2Scale(dir, 300.0f * dt));
                playerPos.x = Clamp(playerPos.x, DEFAULT_HITBOX_RADIUS, SCREEN_W - DEFAULT_HITBOX_RADIUS);
                playerPos.y = Clamp(playerPos.y, DEFAULT_HITBOX_RADIUS, SCREEN_H - DEFAULT_HITBOX_RADIUS);
                if (dir.x < -0.01f) facingLeft = true;
                if (dir.x > 0.01f)  facingLeft = false;
            }

            const CharacterAnimSet& set = bank.GetCharacter(static_cast<CharacterId>(charIndex));
            const AnimStrip& strip = set.Get(state);
            if (strip.loaded && strip.frameCount > 0 && strip.fps > 0.0f) {
                animTimer += dt;
                float frameDuration = 1.0f / strip.fps;
                while (animTimer >= frameDuration) {
                    animTimer -= frameDuration;
                    if (currentFrame + 1 < strip.frameCount) {
                        currentFrame++;
                    } else if (strip.loop) {
                        currentFrame = 0;
                    } else {
                        animFinished = true;
                    }
                }
            }

            const AnimStrip& activeStrip = set.Get(state);
            bool inOneShot = !activeStrip.loop;

            if (inOneShot) {
                if (animFinished && state != AnimState::DEATH) {
                    if (attackQueued && set.Has(queuedAttack)) {
                        attackQueued = false;
                        state = queuedAttack;
                        currentFrame = 0;
                        animTimer = 0.0f;
                        animFinished = false;
                    } else if (IsAttackState(state) && IsMouseButtonDown(MOUSE_BUTTON_LEFT) && set.Has(AnimState::ATTACK01)) {
                        state = AnimState::ATTACK01;
                        currentFrame = 0;
                        animTimer = 0.0f;
                        animFinished = false;
                    } else if (IsAttackState(state) && IsMouseButtonDown(MOUSE_BUTTON_RIGHT) && set.Has(AnimState::ATTACK02)) {
                        state = AnimState::ATTACK02;
                        currentFrame = 0;
                        animTimer = 0.0f;
                        animFinished = false;
                    } else {
                        setAnimState(moving ? AnimState::WALK : AnimState::IDLE);
                    }
                }
            } else {
                setAnimState(moving ? AnimState::WALK : AnimState::IDLE);
            }
        }

        BeginDrawing();
        if (rosterView) {
            RenderRosterScene(bank, true, elapsedSec, showDebug);
            DrawText("TAB: Playground | F1: Debug Boxes", 22, SCREEN_H - 26, 15, Color{ 195, 205, 220, 255 });
        } else {
            ClearBackground(darkBg ? Color{ 30, 34, 42, 255 } : RAYWHITE);
            if (darkBg) {
                DrawSubtleGrid(32);
            }

            const CharacterAnimSet& set = bank.GetCharacter(static_cast<CharacterId>(charIndex));
            const AnimStrip& strip = set.Get(state);
            DrawCharacterFrame(strip, currentFrame, playerPos, scale, facingLeft, showDebug, DEFAULT_HITBOX_RADIUS);

            Color hudText = darkBg ? RAYWHITE : BLACK;
            Color subText = darkBg ? Color{ 175, 200, 235, 255 } : DARKGRAY;
            DrawText(TextFormat("%s (%s)  |  State: %s (%d/%d)  |  Scale: %.1fx  |  Bank: %s%s",
                                set.name, GetCharacterRole(static_cast<CharacterId>(charIndex)),
                                GetAnimStateName(state), currentFrame + 1, strip.frameCount,
                                scale, loadedAll ? "OK" : "PARTIAL",
                                attackQueued ? TextFormat("  |  Queued: %s", GetAnimStateName(queuedAttack)) : ""),
                     16, 14, 20, hudText);
            DrawText("WASD: Move | LMB/1: Atk1 | RMB/2: Atk2 | 3: Atk3 | 4: Block | 5: Summon | H: Hurt | X: Death | R: Reset",
                     16, 42, 15, subText);
            DrawText(TextFormat("Q/E: Switch Character (%d) | Up/Down: Scale | F1: Hitbox/Frame | B: Background | TAB: All Roster",
                                static_cast<int>(CharacterId::COUNT)),
                     16, 62, 15, subText);
        }
        EndDrawing();
    }

    bank.UnloadAll();
    CloseWindow();
    return 0;
}
