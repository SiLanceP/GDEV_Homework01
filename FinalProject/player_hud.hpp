#pragma once

#include <raylib.h>
#include <raymath.h>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

enum class HeroType {
    SWORDSMAN = 0,
    ARCHER = 1
};

enum class StatusKind {
    BUFF,
    DEBUFF
};

struct StatusEffect {
    std::string id;
    std::string label;
    StatusKind kind = StatusKind::BUFF;
    float duration = 10.0f;
    float timeLeft = 10.0f;
    Color accentColor{ 72, 215, 130, 255 };
};

struct HudState {
    HeroType hero = HeroType::SWORDSMAN;
    float hp = 100.0f;
    float maxHp = 100.0f;
    float armor = 50.0f;
    float maxArmor = 50.0f;
    int score = 0;
    int currentWave = 1;
    float elapsedSeconds = 0.0f;
    std::vector<StatusEffect> statusEffects;
};

struct PlayerHud {
    HudState state;
    Texture2D swordsmanIdleTex{};
    Texture2D archerIdleTex{};
    float portraitAnimTimer = 0.0f;
    bool loaded = false;

    void Init(const std::string& assetsRoot = "Game Assets") {
        Unload();

        std::string resolvedRoot = assetsRoot;
        const std::string probeRel = "/Main Characters/Playable Character 1/Swordsman/Swordsman_Idle.png";
        if (!FileExists((resolvedRoot + probeRel).c_str())) {
            std::string appRoot = std::string(GetApplicationDirectory()) + assetsRoot;
            if (FileExists((appRoot + probeRel).c_str())) {
                resolvedRoot = appRoot;
            }
        }

        const std::string swordsmanPath = resolvedRoot + "/Main Characters/Playable Character 1/Swordsman/Swordsman_Idle.png";
        const std::string archerPath = resolvedRoot + "/Main Characters/Playable Character 2/Archer/Archer_Idle.png";

        if (FileExists(swordsmanPath.c_str())) {
            swordsmanIdleTex = LoadTexture(swordsmanPath.c_str());
            if (swordsmanIdleTex.id != 0) {
                SetTextureFilter(swordsmanIdleTex, TEXTURE_FILTER_POINT);
            }
        }

        if (FileExists(archerPath.c_str())) {
            archerIdleTex = LoadTexture(archerPath.c_str());
            if (archerIdleTex.id != 0) {
                SetTextureFilter(archerIdleTex, TEXTURE_FILTER_POINT);
            }
        }

        loaded = (swordsmanIdleTex.id != 0 || archerIdleTex.id != 0);
    }

    void Unload() {
        if (swordsmanIdleTex.id != 0) {
            UnloadTexture(swordsmanIdleTex);
            swordsmanIdleTex = Texture2D{};
        }
        if (archerIdleTex.id != 0) {
            UnloadTexture(archerIdleTex);
            archerIdleTex = Texture2D{};
        }
        loaded = false;
    }

    void AddStatusEffect(const std::string& id, const std::string& label, StatusKind kind, float duration, Color accentColor) {
        for (auto& effect : state.statusEffects) {
            if (effect.id == id) {
                effect.label = label;
                effect.kind = kind;
                effect.duration = std::max(duration, 0.01f);
                effect.timeLeft = effect.duration;
                effect.accentColor = accentColor;
                return;
            }
        }
        StatusEffect added;
        added.id = id;
        added.label = label;
        added.kind = kind;
        added.duration = std::max(duration, 0.01f);
        added.timeLeft = added.duration;
        added.accentColor = accentColor;
        state.statusEffects.push_back(added);
    }

    void RemoveStatusEffect(const std::string& id) {
        state.statusEffects.erase(
            std::remove_if(state.statusEffects.begin(), state.statusEffects.end(),
                           [&](const StatusEffect& e) { return e.id == id; }),
            state.statusEffects.end()
        );
    }

    void ClearStatusEffects() {
        state.statusEffects.clear();
    }

    void Update(float dt) {
        state.elapsedSeconds += dt;
        portraitAnimTimer += dt;

        for (auto& effect : state.statusEffects) {
            effect.timeLeft -= dt;
        }
        state.statusEffects.erase(
            std::remove_if(state.statusEffects.begin(), state.statusEffects.end(),
                           [](const StatusEffect& e) { return e.timeLeft <= 0.0f; }),
            state.statusEffects.end()
        );
    }

    void Draw(int screenWidth, int /*screenHeight*/) const {
        auto drawBarText = [&](const char* text, int x, int y, int fontSize, Color color) {
            DrawText(text, x + 1, y + 1, fontSize, BLACK);
            DrawText(text, x, y, fontSize, color);
        };

        // 1. Top-Left: Hero Portrait + Health Bar + Armor Bar (no outer box)
        const int portX = 16;
        const int portY = 16;
        const int portSize = 64;

        const Texture2D& activeTex = (state.hero == HeroType::SWORDSMAN) ? swordsmanIdleTex : archerIdleTex;
        if (activeTex.id != 0 && activeTex.width >= 100) {
            int frameCount = std::max(1, activeTex.width / 100);
            int frame = static_cast<int>(portraitAnimTimer * 6.0f) % frameCount;
            Rectangle src{};
            if (state.hero == HeroType::SWORDSMAN) {
                src = Rectangle{ frame * 100.0f + 39.0f, 34.0f, 28.0f, 28.0f };
            } else {
                src = Rectangle{ frame * 100.0f + 37.0f, 34.0f, 26.0f, 26.0f };
            }
            const float pad = 4.0f;
            Rectangle dst{
                static_cast<float>(portX) + pad,
                static_cast<float>(portY) + pad,
                static_cast<float>(portSize) - pad * 2.0f,
                static_cast<float>(portSize) - pad * 2.0f
            };
            DrawTexturePro(activeTex, src, dst, Vector2{ 0.0f, 0.0f }, 0.0f, WHITE);
        } else {
            const char* fallbackInitial = (state.hero == HeroType::SWORDSMAN) ? "S" : "A";
            DrawCircle(portX + portSize / 2, portY + portSize / 2, 18.0f, BLUE);
            int tw = MeasureText(fallbackInitial, 24);
            drawBarText(fallbackInitial, portX + (portSize - tw) / 2, portY + (portSize - 24) / 2, 24, WHITE);
        }
        DrawRectangleLines(portX, portY, portSize, portSize, LIGHTGRAY);

        // Hero Name
        const char* heroName = (state.hero == HeroType::SWORDSMAN) ? "KNIGHT" : "ARCHER";
        drawBarText(heroName, 92, 16, 16, WHITE);

        // Health Bar
        const int barX = 92;
        const int hpBarY = 38;
        const int barW = 220;
        const int hpBarH = 20;
        const float hpRatio = (state.maxHp > 0.0f) ? Clamp(state.hp / state.maxHp, 0.0f, 1.0f) : 0.0f;
        const Color hpFill = (hpRatio < 0.25f) ? ORANGE : RED;

        DrawRectangle(barX, hpBarY, barW, hpBarH, Color{ 55, 55, 55, 255 });
        int hpFillW = static_cast<int>(std::round((barW - 2) * hpRatio));
        if (hpFillW > 0) {
            DrawRectangle(barX + 1, hpBarY + 1, hpFillW, hpBarH - 2, hpFill);
        }
        DrawRectangleLines(barX, hpBarY, barW, hpBarH, BLACK);

        drawBarText("HP", barX + 6, hpBarY + 3, 14, WHITE);
        const char* hpText = TextFormat("%d / %d",
            static_cast<int>(std::ceil(std::max(0.0f, state.hp))),
            static_cast<int>(std::ceil(std::max(0.0f, state.maxHp))));
        int hpTextW = MeasureText(hpText, 14);
        drawBarText(hpText, barX + barW - hpTextW - 6, hpBarY + 3, 14, WHITE);

        // Armor Bar (fully spelled "ARMOR", gray color)
        const int armBarY = 64;
        const int armBarH = 18;
        const float armRatio = (state.maxArmor > 0.0f) ? Clamp(state.armor / state.maxArmor, 0.0f, 1.0f) : 0.0f;

        DrawRectangle(barX, armBarY, barW, armBarH, Color{ 55, 55, 55, 255 });
        int armFillW = static_cast<int>(std::round((barW - 2) * armRatio));
        if (armFillW > 0) {
            DrawRectangle(barX + 1, armBarY + 1, armFillW, armBarH - 2, GRAY);
        }
        DrawRectangleLines(barX, armBarY, barW, armBarH, BLACK);

        drawBarText("ARMOR", barX + 6, armBarY + 3, 12, WHITE);
        const char* armText = TextFormat("%d / %d",
            static_cast<int>(std::ceil(std::max(0.0f, state.armor))),
            static_cast<int>(std::ceil(std::max(0.0f, state.maxArmor))));
        int armTextW = MeasureText(armText, 12);
        drawBarText(armText, barX + barW - armTextW - 6, armBarY + 3, 12, WHITE);

        // 2. Status Effects Row (no outer box, no empty placeholder slots)
        const int statusX = 16;
        const int statusY = 92;
        drawBarText("STATUS:", statusX, statusY + 6, 12, LIGHTGRAY);

        const int maxVisibleEffects = 6;
        const int badgeW = 48;
        const int badgeH = 28;
        const int badgeGap = 6;
        const int badgesStartX = statusX + 58;
        const int activeCount = std::min(static_cast<int>(state.statusEffects.size()), maxVisibleEffects);

        if (activeCount == 0) {
            drawBarText("None", badgesStartX, statusY + 6, 12, LIGHTGRAY);
        } else {
            for (int i = 0; i < activeCount; ++i) {
                const StatusEffect& eff = state.statusEffects[i];
                const bool isBuff = (eff.kind == StatusKind::BUFF);
                const Color badgeColor = isBuff ? Color{ 46, 160, 72, 255 } : Color{ 205, 52, 68, 255 };
                const int bx = badgesStartX + i * (badgeW + badgeGap);
                const int by = statusY;

                DrawRectangle(bx, by, badgeW, badgeH, badgeColor);
                DrawRectangleLines(bx, by, badgeW, badgeH, BLACK);

                int secsLeft = std::max(0, static_cast<int>(std::ceil(eff.timeLeft)));
                drawBarText(eff.label.c_str(), bx + 4, by + 3, 10, WHITE);
                const char* secStr = TextFormat("%ds", secsLeft);
                int secW = MeasureText(secStr, 10);
                drawBarText(secStr, bx + (badgeW - secW) / 2, by + 14, 10, WHITE);

                float ratio = (eff.duration > 0.0f) ? Clamp(eff.timeLeft / eff.duration, 0.0f, 1.0f) : 0.0f;
                int durW = static_cast<int>(std::round(badgeW * ratio));
                DrawRectangle(bx, by + badgeH + 2, badgeW, 3, LIGHTGRAY);
                if (durW > 0) {
                    DrawRectangle(bx, by + badgeH + 2, durW, 3, badgeColor);
                }
            }
        }

        // 3. Top-Center: Current Wave Tracker & Timer (no box)
        const char* waveText = TextFormat("WAVE %d", state.currentWave);
        int waveW = MeasureText(waveText, 24);
        drawBarText(waveText, (screenWidth - waveW) / 2, 16, 24, WHITE);

        int totalSecs = std::max(0, static_cast<int>(state.elapsedSeconds));
        int mins = totalSecs / 60;
        int secs = totalSecs % 60;
        const char* timerText = TextFormat("%02d:%02d", mins, secs);
        int timerW = MeasureText(timerText, 20);
        drawBarText(timerText, (screenWidth - timerW) / 2, 44, 20, LIGHTGRAY);

        // 4. Top-Right: Score Tracker (no box)
        const char* scoreLabel = "SCORE";
        int scoreLabelW = MeasureText(scoreLabel, 14);
        drawBarText(scoreLabel, screenWidth - 16 - scoreLabelW, 16, 14, LIGHTGRAY);

        const char* scoreText = TextFormat("%06d", std::max(0, state.score));
        int scoreW = MeasureText(scoreText, 26);
        drawBarText(scoreText, screenWidth - 16 - scoreW, 34, 26, WHITE);
    }
};
