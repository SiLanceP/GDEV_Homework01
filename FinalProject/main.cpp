#include <raylib.h>
#include <raymath.h>
#include <vector>
#include <utility>
#include "entt.hpp"
#include "player_hud.hpp"
#include "sprite_assets.hpp"

const int WINDOW_WIDTH = 1280;
const int WINDOW_HEIGHT = 720;
const float FPS = 60;
const float PLAYER_SPEED = 300.0f;
const float PLAYER_RADIUS = 20.0f;
const float CHASER_SPEED = 120.0f;
const float CHASER_RADIUS = 18.0f;
const int CHASER_HP = 3;
const float INVINCIBLE_TIME = 1.0f;
const float SHOOT_COOLDOWN = 0.25f; 
const float BULLET_SPEED = 500.0f;
const float BULLET_RADIUS = 6.0f;
const float BULLET_LIFETIME = 1.5f;
const float SPREAD_ANGLE = 0.2f;
const float SPLITTER_SPEED = 90.0f;
const float SPLITTER_RADIUS = 30.0f;
const int SPLITTER_HP = 3;
const int SPLITTER_PIECES = 3;
const float MINI_SPEED = 150.0f;
const float MINI_RADIUS = 12.0f;
const int MINI_HP = 1;
const float WIZARD_SPEED = 90.0f;
const float WIZARD_RADIUS = 20.0f;
const int WIZARD_HP = 2;
const float WIZARD_KEEP_DISTANCE = 350.0f;
const float WIZARD_DISTANCE_MARGIN = 50.0f;
const float WIZARD_SHOOT_COOLDOWN = 2.0f;
const float WIZARD_BULLET_SPEED = 250.0f;
const float WIZARD_BULLET_RADIUS = 8.0f;
const float WIZARD_BULLET_LIFETIME = 4.0f;
const int WIZARD_BULLET_DAMAGE = 1;
const float BOSS_SPEED = 80.0f;
const float BOSS_RADIUS = 70.0f;
const int BOSS_HP = 40;
const int BOSS_STAGE = 6;
const float STAGE_SPAWN_INTERVAL = 1.5f;
const float STAGE_BREAK_TIME = 3.0f;
const float SPEED_BOOST_MULTIPLIER = 1.6f;
const float SPEED_BOOST_TIME = 5.0f;
const float POWERUP_RADIUS = 20.0f;
const float POWERUP_LIFETIME = 20.0f;
const float MELEE_RANGE = 40.0f; //range of melee attacks
const float MELEE_RADIUS = 35.0f; //hit circle

//g++ Main.cpp -o out -std=c++17 -I raylib/ -L raylib/ -lraylib -lopengl32 -lgdi32 -lwinmm

enum PlayerClass { KNIGHT = 0, ARCHER = 1};

struct ClassStats {
    const char* name;
    const char* desc1;
    const char* desc2;
    const char* passive;
    int hp;
    int armor;
    int damage;             //damage of each bullet
    int projectiles;        //bullets fired per shot
    float hp_bonus; //knight passive
    float speed_bonus; // movespeed for archer passive
    float attack_cooldown; //to prevent animation looping when spamming the attack button
    Color color;
};

const ClassStats CLASS_STATS[3] = {
    //  name      desc1                 desc2                              passive             hp  armor  damage  projectiles  color
    { "Knight", "Melee Attacks",        "High Armor and HP",               "HP +10%",          8,  8,     1,      1,           DARKBLUE },
    { "Archer",   "Ranged Attacks",     "Fast and Attacks from range",     "Character SPD +5%", 5,  3,     1,      1,           SKYBLUE },
};

enum GameState { STATE_CLASS_SELECT, STATE_PLAYING };

enum EnemyType { ENEMY_CHASER, ENEMY_SPLITTER, ENEMY_WIZARD };

struct StageInfo {
    int chasers;
    int splitters;
    int wizards;
};

const StageInfo STAGES[5] = {
    { 4,       0,         0 },
    { 6,       1,         0 },
    { 6,       2,         1 },
    { 8,       3,         2 },
    { 10,      4,         3 },
};

struct StageState {
    int number = 1;
    std::vector<int> spawn_queue;
    float spawn_timer = 0.0f;
    float break_timer = 0.0f;
    bool won = false;
};

struct TransformComponent {
    Vector2 position;
};

struct VelocityComponent {
    Vector2 velocity;
};

struct CircleComponent {
    float radius;
};

struct ColorComponent {
    Color color;
};

struct ChaserComponent {
    float speed;
};

struct SelfDestructComponent {
    float time_left;
};

struct SplitOnDestroyComponent {
    int count;
};

struct DestroyComponent {};

struct PlayerComponent {
    float speed;
    Vector2 facing;
    float shoot_timer;
    float invincible_timer;
    int damage;
    int projectile_count;
    float speed_boost_timer;
    PlayClass player_class;
    float attack_cooldown_timer;
    bool just_attacked = false; //for attack animations
};

struct HealthComponent {
    int hp;
};

struct EnemyComponent {};

struct BulletComponent {
    int damage;
};

struct WizardComponent {
    float shoot_timer;
};

struct EnemyBulletComponent {
    int damage;
};

struct SpeedPowerupComponent {};

//RandomFloat helper
float RandomFloat(float min, float max) {
    return min + (max - min) * (GetRandomValue(0, 10000) / 10000.0f);
}

//can be used for Spawning enemy maybe
/*
entt::entity SpawnAsteroid(entt::registry& registry, Vector2 position) {
    entt::entity e = registry.create();

    registry.emplace<TransformComponent>(e, position);
    registry.emplace<CircleComponent>(e, RandomFloat(20.0f,50.0f));

    float direction = RandomFloat(0.0f, 2.0f * PI);
    float speed = RandomFloat(50.0f, 250.0f);

    registry.emplace<VelocityComponent>(e, Vector2{ cosf(direction) * speed, sinf(direction) * speed });

    ColorComponent& color = registry.emplace<ColorComponent>(e, GRAY);
    RandomCircleProperties(registry, e, color);

    return e;
}
*/

entt::entity SpawnPlayer(entt::registry& registry, Vector2 position, PlayerClass player_class) {
    const ClassStats& stats = CLASS_STATS[player_class];   // ADDED
    entt::entity e = registry.create();
    int max_hp = (int)ceilf(stats.hp * (1.0f + stats.hp_bonus)); // Apply HP bonus for Knight
    float speed = PLAYER_SPEED * (1.0f + stats.speed_bonus); // Apply speed bonus for Archer

    registry.emplace<TransformComponent>(e, position);
    registry.emplace<VelocityComponent>(e, Vector2{ 0.0f, 0.0f });
    registry.emplace<CircleComponent>(e, PLAYER_RADIUS);
    registry.emplace<ColorComponent>(e, stats.color);
    registry.emplace<PlayerComponent>(e, speed, Vector2{ 1.0f, 0.0f }, 0.0f, 0.0f, stats.damage, stats.projectiles, 0.0f);
    registry.emplace<HealthComponent>(e, max_hp);
    return e;
}

entt::entity SpawnChaser(entt::registry& registry, Vector2 position) {
    entt::entity e = registry.create();

    registry.emplace<TransformComponent>(e, position);
    registry.emplace<VelocityComponent>(e, Vector2{ 0.0f, 0.0f });
    registry.emplace<CircleComponent>(e, CHASER_RADIUS);
    registry.emplace<ColorComponent>(e, RED);
    registry.emplace<ChaserComponent>(e, CHASER_SPEED);
    registry.emplace<EnemyComponent>(e);
    registry.emplace<HealthComponent>(e, CHASER_HP);

    return e;
}

entt::entity SpawnSplitter(entt::registry& registry, Vector2 position) {
    entt::entity e = registry.create();

    registry.emplace<TransformComponent>(e, position);
    registry.emplace<VelocityComponent>(e, Vector2{ 0.0f, 0.0f });
    registry.emplace<CircleComponent>(e, SPLITTER_RADIUS);
    registry.emplace<ColorComponent>(e, ORANGE);
    registry.emplace<ChaserComponent>(e, SPLITTER_SPEED);
    registry.emplace<EnemyComponent>(e);
    registry.emplace<HealthComponent>(e, SPLITTER_HP);
    registry.emplace<SplitOnDestroyComponent>(e, SPLITTER_PIECES);

    return e;
}

entt::entity SpawnMiniSplitter(entt::registry& registry, Vector2 position) {
    entt::entity e = registry.create();

    registry.emplace<TransformComponent>(e, position);
    registry.emplace<VelocityComponent>(e, Vector2{ 0.0f, 0.0f });
    registry.emplace<CircleComponent>(e, MINI_RADIUS);
    registry.emplace<ColorComponent>(e, GOLD);
    registry.emplace<ChaserComponent>(e, MINI_SPEED);
    registry.emplace<EnemyComponent>(e);
    registry.emplace<HealthComponent>(e, MINI_HP);

    return e;
}

entt::entity SpawnWizard(entt::registry& registry, Vector2 position) {
    entt::entity e = registry.create();

    registry.emplace<TransformComponent>(e, position);
    registry.emplace<VelocityComponent>(e, Vector2{ 0.0f, 0.0f });
    registry.emplace<CircleComponent>(e, WIZARD_RADIUS);
    registry.emplace<ColorComponent>(e, PURPLE);
    registry.emplace<EnemyComponent>(e);
    registry.emplace<HealthComponent>(e, WIZARD_HP);
    registry.emplace<WizardComponent>(e, RandomFloat(0.5f, WIZARD_SHOOT_COOLDOWN));

    return e;
}

entt::entity SpawnSpeedPowerup(entt::registry& registry, Vector2 position) {
    entt::entity e = registry.create();

    registry.emplace<TransformComponent>(e, position);
    registry.emplace<CircleComponent>(e, POWERUP_RADIUS);
    registry.emplace<ColorComponent>(e, LIME);
    registry.emplace<SpeedPowerupComponent>(e);
    registry.emplace<SelfDestructComponent>(e, POWERUP_LIFETIME);

    return e;
}

entt::entity SpawnBoss(entt::registry& registry, Vector2 position) {
    entt::entity e = registry.create();

    registry.emplace<TransformComponent>(e, position);
    registry.emplace<VelocityComponent>(e, Vector2{ 0.0f, 0.0f });
    registry.emplace<CircleComponent>(e, BOSS_RADIUS);
    registry.emplace<ColorComponent>(e, MAROON);
    registry.emplace<ChaserComponent>(e, BOSS_SPEED);
    registry.emplace<EnemyComponent>(e);
    registry.emplace<HealthComponent>(e, BOSS_HP);

    return e;
}

entt::entity SpawnBullet(entt::registry& registry, Vector2 position, Vector2 direction, int damage) {
    entt::entity e = registry.create();

    registry.emplace<TransformComponent>(e, position);
    registry.emplace<VelocityComponent>(e, Vector2Scale(direction, BULLET_SPEED));
    registry.emplace<CircleComponent>(e, BULLET_RADIUS);
    registry.emplace<ColorComponent>(e, BLACK);
    registry.emplace<BulletComponent>(e, damage);   // CHANGED: was BULLET_DAMAGE
    registry.emplace<SelfDestructComponent>(e, BULLET_LIFETIME);

    return e;
}

entt::entity SpawnEnemyBullet(entt::registry& registry, Vector2 position, Vector2 direction) {
    entt::entity e = registry.create();

    registry.emplace<TransformComponent>(e, position);
    registry.emplace<VelocityComponent>(e, Vector2Scale(direction, WIZARD_BULLET_SPEED));
    registry.emplace<CircleComponent>(e, WIZARD_BULLET_RADIUS);
    registry.emplace<ColorComponent>(e, MAGENTA);
    registry.emplace<EnemyBulletComponent>(e, WIZARD_BULLET_DAMAGE);
    registry.emplace<SelfDestructComponent>(e, WIZARD_BULLET_LIFETIME);

    return e;
}

Vector2 RandomEdgePosition() {
    int side = GetRandomValue(0, 3);
    if (side == 0) return { RandomFloat(0.0f, (float)WINDOW_WIDTH), 0.0f };
    if (side == 1) return { RandomFloat(0.0f, (float)WINDOW_WIDTH), (float)WINDOW_HEIGHT };
    if (side == 2) return { 0.0f, RandomFloat(0.0f, (float)WINDOW_HEIGHT) };
    return { (float)WINDOW_WIDTH, RandomFloat(0.0f, (float)WINDOW_HEIGHT) };
}

bool FindNearestPlayer(entt::registry& registry, Vector2 from, Vector2& result) {
    bool found = false;
    float best_distance = 0.0f;

    auto players = registry.view<PlayerComponent, TransformComponent>();
    for (auto p : players) {
        Vector2 pos = registry.get<TransformComponent>(p).position;
        float d = Vector2Distance(from, pos);
        if (!found || d < best_distance) {
            found = true;
            best_distance = d;
            result = pos;
        }
    }
    return found;
}

void HurtPlayer(entt::registry& registry, entt::entity player_entity, int damage) {
    PlayerComponent& player = registry.get<PlayerComponent>(player_entity);
    if (player.invincible_timer > 0.0f) return;

    HealthComponent& health = registry.get<HealthComponent>(player_entity);
    health.hp -= damage;
    player.invincible_timer = INVINCIBLE_TIME;

    if (health.hp <= 0) {
        registry.emplace_or_replace<DestroyComponent>(player_entity);
    }
}

void PlayerMovement(entt::registry& registry, float delta_time) {
    auto view = registry.view<PlayerComponent, VelocityComponent>();
    for (auto e : view) {
        PlayerComponent& p = registry.get<PlayerComponent>(e);
        VelocityComponent& v = registry.get<VelocityComponent>(e);

        Vector2 dir = { 0.0f, 0.0f };
        if (IsKeyDown(KEY_W)) dir.y -= 1.0f;
        if (IsKeyDown(KEY_S)) dir.y += 1.0f;
        if (IsKeyDown(KEY_A)) dir.x -= 1.0f;
        if (IsKeyDown(KEY_D)) dir.x += 1.0f;

        if (Vector2Length(dir) > 0.0f) {
            dir = Vector2Normalize(dir);
            p.facing = dir;
        }

        float speed = p.speed;
        p.speed_boost_timer -= delta_time;
        if (p.speed_boost_timer > 0.0f) {
            speed *= SPEED_BOOST_MULTIPLIER;
        }

        v.velocity = Vector2Scale(dir, speed);
    }
}

void PlayerShoot(entt::registry& registry, float delta_time) {
    auto view = registry.view<PlayerComponent>();
    for (auto e : view) {
        PlayerComponent& p = registry.get<PlayerComponent>(e);
        if (p.player_class != ARCHER) continue; // Only allow shooting for Archer class
        Vector2 pos = registry.get<TransformComponent>(e).position;

        p.shoot_timer -= delta_time;

        if (IsKeyDown(KEY_SPACE) && p.shoot_timer <= 0.0f) {
            for (int i = 0; i < p.projectile_count; i++) {
                float offset = (i - (p.projectile_count - 1) / 2.0f) * SPREAD_ANGLE;
                Vector2 direction = Vector2Rotate(p.facing, offset);
                Vector2 start = Vector2Add(pos, Vector2Scale(direction, PLAYER_RADIUS + BULLET_RADIUS));
                SpawnBullet(registry, start, direction, p.damage);
            }
            p.shoot_timer = p.attack_cooldown;
            p.just_attacked = true; // Set just_attacked to true when shooting
        }
    }
}

//Melee attack for Knight class
Vector2 GetMeleeCenter(Vector2 player_pos, Vector2 facing) {
    return Vector2Add(player_pos, Vector2Scale(facing, MELEE_RANGE));
}

void PlayerMelee(entt::registry& registry, float delta_time) {
    
}

void CircleMovement(entt::registry& registry, float delta_time) {
    auto view = registry.view<TransformComponent, VelocityComponent>();
    for (auto e : view) {
        auto& t = registry.get<TransformComponent>(e);
        auto& v = registry.get<VelocityComponent>(e);
        t.position = Vector2Add(t.position, Vector2Scale(v.velocity, delta_time));
    }
}

void KeepInScreen(entt::registry& registry) {
    auto view = registry.view<TransformComponent, CircleComponent>(entt::exclude<BulletComponent, EnemyBulletComponent>);
    for (auto e : view) {
        auto& t = registry.get<TransformComponent>(e);
        float r = registry.get<CircleComponent>(e).radius;

        t.position.x = Clamp(t.position.x, r, WINDOW_WIDTH - r);
        t.position.y = Clamp(t.position.y, r, WINDOW_HEIGHT - r);
    }
}

void DrawCircles(entt::registry& registry) {
    auto view = registry.view<TransformComponent, CircleComponent, ColorComponent>(entt::exclude<SpeedPowerupComponent>);
    for (auto e : view) {
        DrawCircleV(registry.get<TransformComponent>(e).position, registry.get<CircleComponent>(e).radius, registry.get<ColorComponent>(e).color);
    }
}

int ClassSelectInput() {
    if (IsKeyPressed(KEY_ONE)) return KNIGHT;
    if (IsKeyPressed(KEY_TWO)) return ARCHER;
    return -1;
}

void DrawClassSelect(const PlayerHud& hud) {
    const char* title = "CHOOSE YOUR CLASS";
    DrawText(title, (WINDOW_WIDTH - MeasureText(title, 48)) / 2, 70, 48, BLACK);

    const int card_width = 400;
    const int card_height = 380;
    const int gap = 60;
    int start_x = (WINDOW_WIDTH - (2 * card_width + gap)) / 2;
    int y = 170;

    for (int i = 0; i < 2; i++) {
        const ClassStats& c = CLASS_STATS[i];
        int x = start_x + i * (card_width + gap);

        DrawRectangleLines(x, y, card_width, card_height, BLACK);

        const Texture2D& tex = (i == KNIGHT) ? hud.swordsmanIdleTex : hud.archerIdleTex;
        if (tex.id != 0 && tex.width >= 100) {
            int frameCount = tex.width / 100;
            if (frameCount < 1) frameCount = 1;
            int frame = static_cast<int>(GetTime() * 6.0f) % frameCount;
            Rectangle src = (i == KNIGHT) ? Rectangle{frame * 100.0f + 39.0f, 34.0f, 28.0f, 28.0f} : Rectangle{frame * 100.0f + 37.0f, 34.0f, 26.0f, 26.0f};
            Rectangle dst{ x + (card_width - 96.0f) / 2.0f, y + 24.0f, 96.0f, 96.0f};
            DrawTexturePro(tex, src, dst, Vector2{ 0.0f, 0.0f }, 0.0f, WHITE);
        } else {
            DrawCircle(x + card_width / 2, y + 72, PLAYER_RADIUS * 2, c.color);
        }
        
        const char* header = TextFormat("[%d] %s", i + 1, c.name);
        DrawText(header, x + (card_width - MeasureText(header, 30)) / 2, y + 134, 30, BLACK);
        DrawLine(x + 24, y + 174, x + card_width - 24, y + 174, BLACK);
        DrawText(TextFormat("HP: %d", c.hp), x + 28, y + 190, 22, RED);
        DrawText(TextFormat("Armor: %d", c.armor), x + 170, y + 190, 22, GRAY);

        DrawText(c.desc1, x + 28, y + 232, 19, DARKGRAY);
        if (c.desc2[0] != '\0') {
            DrawText(c.desc2, x + 28, y + 258, 19, DARKGRAY);
        }
        DrawText(c.passive, x + 28, y + 318, 20, DARKGRAY);
    }

    const char* hint = "Press 1 for KNIGHT or 2 for ARCHER";
    DrawText(hint, (WINDOW_WIDTH - MeasureText(hint, 22)) / 2, 590, 22, DARKGRAY);
}

void DrawFacing(entt::registry& registry) {
    auto view = registry.view<PlayerComponent, TransformComponent>();
    for (auto e : view) {
        Vector2 pos = registry.get<TransformComponent>(e).position;
        Vector2 facing = registry.get<PlayerComponent>(e).facing;
        DrawLineEx(pos, Vector2Add(pos, Vector2Scale(facing, PLAYER_RADIUS + 10.0f)), 3.0f, BLACK);
    }
}

void DrawHealth(entt::registry& registry) {
    auto view = registry.view<HealthComponent, TransformComponent, CircleComponent>();
    for (auto e : view) {
        Vector2 pos = registry.get<TransformComponent>(e).position;
        float r = registry.get<CircleComponent>(e).radius;
        int hp = registry.get<HealthComponent>(e).hp;
        DrawText(TextFormat("%d", hp), (int)pos.x - 5, (int)(pos.y - r - 22), 20, BLACK);
    }
}

void StartStage(entt::registry& registry, StageState& stage) {
    stage.spawn_queue.clear();
    stage.spawn_timer = 0.0f;

    int powerup_count = stage.number - 1;
    for (int i = 0; i < powerup_count; i++) {
        float strip_width = (WINDOW_WIDTH - 200.0f) / powerup_count;
        float x = 100.0f + strip_width * i + RandomFloat(0.0f, strip_width);
        float y = RandomFloat(100.0f, WINDOW_HEIGHT - 100.0f);
        SpawnSpeedPowerup(registry, Vector2{ x, y });
    }

    if (stage.number == BOSS_STAGE) {
        SpawnBoss(registry, Vector2{ WINDOW_WIDTH / 2.0f, 150.0f });
        return;
    }

    const StageInfo& info = STAGES[stage.number - 1];
    for (int i = 0; i < info.chasers; i++)   stage.spawn_queue.push_back(ENEMY_CHASER);
    for (int i = 0; i < info.splitters; i++) stage.spawn_queue.push_back(ENEMY_SPLITTER);
    for (int i = 0; i < info.wizards; i++)   stage.spawn_queue.push_back(ENEMY_WIZARD);

    for (int i = (int)stage.spawn_queue.size() - 1; i > 0; i--) {
        int j = GetRandomValue(0, i);
        std::swap(stage.spawn_queue[i], stage.spawn_queue[j]);
    }
}

void UpdateStage(entt::registry& registry, StageState& stage, float delta_time) {
    if (stage.won) return;

    if (stage.break_timer > 0.0f) {
        stage.break_timer -= delta_time;
        if (stage.break_timer <= 0.0f) {
            stage.number++;
            StartStage(registry, stage);
        }
        return;
    }

    if (!stage.spawn_queue.empty()) {
        stage.spawn_timer += delta_time;
        if (stage.spawn_timer >= STAGE_SPAWN_INTERVAL) {
            stage.spawn_timer = 0.0f;

            int type = stage.spawn_queue.back();
            stage.spawn_queue.pop_back();
            Vector2 pos = RandomEdgePosition();

            if (type == ENEMY_CHASER) {
                SpawnChaser(registry, pos);
            } else if (type == ENEMY_SPLITTER) {
                SpawnSplitter(registry, pos);
            } else {
                SpawnWizard(registry, pos);
            }
        }
        return;
    }

    if (registry.view<EnemyComponent>().size() == 0) {
        if (stage.number == BOSS_STAGE) {
            stage.won = true;
        } else {
            stage.break_timer = STAGE_BREAK_TIME;
        }
    }
}

void DrawStageInfo(const StageState& stage) {
    if (stage.number == BOSS_STAGE) {
        const char* bossText = "BOSS STAGE";
        DrawText(bossText, (WINDOW_WIDTH - MeasureText(bossText, 20)) / 2, 68, 20, MAROON);
    }

    if (stage.break_timer > 0.0f) {
        const char* text = "STAGE CLEARED";
        DrawText(text, (WINDOW_WIDTH - MeasureText(text, 60)) / 2, WINDOW_HEIGHT / 2 - 30, 60, DARKGREEN);
    }

    if (stage.won) {
        const char* text = "YOU WIN";
        DrawText(text, (WINDOW_WIDTH - MeasureText(text, 60)) / 2, WINDOW_HEIGHT / 2 - 30, 60, DARKGREEN);
    }
}

void ChaserMovement(entt::registry& registry) {
    auto chasers = registry.view<ChaserComponent, TransformComponent, VelocityComponent>();

    for (auto c : chasers) {
        TransformComponent& t = registry.get<TransformComponent>(c);
        VelocityComponent& v = registry.get<VelocityComponent>(c);
        ChaserComponent& chaser = registry.get<ChaserComponent>(c);

        Vector2 target;
        if (!FindNearestPlayer(registry, t.position, target) || Vector2Distance(t.position, target) < 1.0f) {
            v.velocity = Vector2Zero();
            continue;
        }

        v.velocity = Vector2Scale(Vector2Normalize(Vector2Subtract(target, t.position)), chaser.speed);
    }
}

void WizardMovement(entt::registry& registry) {
    auto wizards = registry.view<WizardComponent, TransformComponent, VelocityComponent>();

    for (auto w : wizards) {
        TransformComponent& t = registry.get<TransformComponent>(w);
        VelocityComponent& v = registry.get<VelocityComponent>(w);

        Vector2 target;
        if (!FindNearestPlayer(registry, t.position, target)) {
            v.velocity = Vector2Zero();
            continue;
        }

        float distance = Vector2Distance(t.position, target);
        Vector2 toward_player = Vector2Normalize(Vector2Subtract(target, t.position));

        if (distance > WIZARD_KEEP_DISTANCE + WIZARD_DISTANCE_MARGIN) {
            v.velocity = Vector2Scale(toward_player, WIZARD_SPEED);
        } else if (distance < WIZARD_KEEP_DISTANCE - WIZARD_DISTANCE_MARGIN) {
            v.velocity = Vector2Scale(toward_player, -WIZARD_SPEED);
        } else {
            v.velocity = Vector2Zero();
        }
    }
}

void WizardShoot(entt::registry& registry, float delta_time) {
    auto wizards = registry.view<WizardComponent>();

    for (auto w : wizards) {
        WizardComponent& wizard = registry.get<WizardComponent>(w);
        wizard.shoot_timer -= delta_time;
        if (wizard.shoot_timer > 0.0f) continue;

        Vector2 pos = registry.get<TransformComponent>(w).position;
        Vector2 target;
        if (!FindNearestPlayer(registry, pos, target)) continue;

        Vector2 direction = Vector2Normalize(Vector2Subtract(target, pos));
        Vector2 start = Vector2Add(pos, Vector2Scale(direction, WIZARD_RADIUS + WIZARD_BULLET_RADIUS));
        SpawnEnemyBullet(registry, start, direction);

        wizard.shoot_timer = WIZARD_SHOOT_COOLDOWN;
    }
}

void BulletHitEnemy(entt::registry& registry) {
    auto bullets = registry.view<BulletComponent, TransformComponent, CircleComponent>();
    auto enemies = registry.view<EnemyComponent, HealthComponent, TransformComponent, CircleComponent>();

    for (auto b : bullets) {
        BulletComponent& bullet = registry.get<BulletComponent>(b);
        Vector2 b_pos = registry.get<TransformComponent>(b).position;
        float b_radius = registry.get<CircleComponent>(b).radius;

        for (auto e : enemies) {
            Vector2 e_pos = registry.get<TransformComponent>(e).position;
            float e_radius = registry.get<CircleComponent>(e).radius;

            if (CheckCollisionCircles(b_pos, b_radius, e_pos, e_radius)) {
                HealthComponent& health = registry.get<HealthComponent>(e);
                health.hp -= bullet.damage;

                registry.emplace_or_replace<DestroyComponent>(b);
                if (health.hp <= 0) {
                    registry.emplace_or_replace<DestroyComponent>(e);
                }
                break;
            }
        }
    }
}

void UpdateInvincibility(entt::registry& registry, float delta_time) {
    auto view = registry.view<PlayerComponent>();
    for (auto e : view) {
        registry.get<PlayerComponent>(e).invincible_timer -= delta_time;
    }
}

void EnemyTouchPlayer(entt::registry& registry) {
    auto players = registry.view<PlayerComponent, TransformComponent, CircleComponent>();
    auto enemies = registry.view<EnemyComponent, TransformComponent, CircleComponent>();

    for (auto p : players) {
        Vector2 p_pos = registry.get<TransformComponent>(p).position;
        float p_radius = registry.get<CircleComponent>(p).radius;

        for (auto e : enemies) {
            Vector2 e_pos = registry.get<TransformComponent>(e).position;
            float e_radius = registry.get<CircleComponent>(e).radius;

            if (CheckCollisionCircles(p_pos, p_radius, e_pos, e_radius)) {
                HurtPlayer(registry, p, 1);
                break;
            }
        }
    }
}

void EnemyBulletHitPlayer(entt::registry& registry) {
    auto bullets = registry.view<EnemyBulletComponent, TransformComponent, CircleComponent>();
    auto players = registry.view<PlayerComponent, TransformComponent, CircleComponent>();

    for (auto b : bullets) {
        EnemyBulletComponent& bullet = registry.get<EnemyBulletComponent>(b);
        Vector2 b_pos = registry.get<TransformComponent>(b).position;
        float b_radius = registry.get<CircleComponent>(b).radius;

        for (auto p : players) {
            Vector2 p_pos = registry.get<TransformComponent>(p).position;
            float p_radius = registry.get<CircleComponent>(p).radius;

            if (CheckCollisionCircles(b_pos, b_radius, p_pos, p_radius)) {
                HurtPlayer(registry, p, bullet.damage);
                registry.emplace_or_replace<DestroyComponent>(b);
                break;
            }
        }
    }
}

void PickupPowerups(entt::registry& registry) {
    auto players = registry.view<PlayerComponent, TransformComponent, CircleComponent>();
    auto powerups = registry.view<SpeedPowerupComponent, TransformComponent, CircleComponent>();

    for (auto p : players) {
        Vector2 p_pos = registry.get<TransformComponent>(p).position;
        float p_radius = registry.get<CircleComponent>(p).radius;

        for (auto u : powerups) {
            Vector2 u_pos = registry.get<TransformComponent>(u).position;
            float u_radius = registry.get<CircleComponent>(u).radius;

            if (CheckCollisionCircles(p_pos, p_radius, u_pos, u_radius)) {
                registry.get<PlayerComponent>(p).speed_boost_timer = SPEED_BOOST_TIME;
                registry.emplace_or_replace<DestroyComponent>(u);
                break;
            }
        }
    }
}

void DrawPowerups(entt::registry& registry) {
    auto view = registry.view<SpeedPowerupComponent, TransformComponent, CircleComponent, ColorComponent>();
    for (auto e : view) {
        Vector2 pos = registry.get<TransformComponent>(e).position;
        float r = registry.get<CircleComponent>(e).radius;
        Color color = registry.get<ColorComponent>(e).color;

        Vector2 top = { pos.x, pos.y - r };
        Vector2 left = { pos.x - r, pos.y };
        Vector2 right = { pos.x + r, pos.y };
        DrawTriangle(top, left, right, color);
        DrawTriangleLines(top, left, right, DARKGREEN);

        Rectangle shaft = { pos.x - r / 3.0f, pos.y, r * 2.0f / 3.0f, r };
        DrawRectangleRec(shaft, color);
        DrawRectangleLinesEx(shaft, 2.0f, DARKGREEN);
    }
}

void DrawPowerupInfo(entt::registry& registry) {
    auto view = registry.view<PlayerComponent>();
    for (auto e : view) {
        float time_left = registry.get<PlayerComponent>(e).speed_boost_timer;
        if (time_left > 0.0f) {
            DrawText(TextFormat("Speed boost: %.1f", time_left), 10, 65, 24, DARKGREEN);
        }
    }
}

void Destroy(entt::registry& registry) {
    std::vector<entt::entity> to_destroy;
    auto view = registry.view<DestroyComponent>();
    for (auto e : view) {
        to_destroy.push_back(e);
    }

    for (entt::entity e : to_destroy) {
        if (registry.all_of<SplitOnDestroyComponent, TransformComponent>(e)) {
            int count = registry.get<SplitOnDestroyComponent>(e).count;
            Vector2 pos = registry.get<TransformComponent>(e).position;
            for (int i = 0; i < count; i++) {
                Vector2 offset = { RandomFloat(-15.0f, 15.0f), RandomFloat(-15.0f, 15.0f) };
                SpawnMiniSplitter(registry, Vector2Add(pos, offset));
            }
        }
        registry.destroy(e);
    }
}

void SelfDestruct(entt::registry& registry, float delta_time) {
    auto view = registry.view<SelfDestructComponent>();
    for (auto e : view) {
        SelfDestructComponent& sd = registry.get<SelfDestructComponent>(e);
        sd.time_left -= delta_time;
        if (sd.time_left <= 0.0f) {
            registry.emplace_or_replace<DestroyComponent>(e);
        }
    }
}

void SyncHudFromGame(entt::registry& registry, const StageState& stage, PlayerHud& hud) {
    hud.state.currentWave = stage.number;

    auto players = registry.view<PlayerComponent, HealthComponent>();
    if (players.begin() != players.end()) {
        auto p = *players.begin();
        hud.state.hp = static_cast<float>(registry.get<HealthComponent>(p).hp);

        float boost = registry.get<PlayerComponent>(p).speed_boost_timer;
        if (boost > 0.0f) {
            hud.AddStatusEffect("speed_buff", "SPD+", StatusKind::BUFF, SPEED_BOOST_TIME, Color{ 72, 215, 130, 255 });
            for (auto& eff : hud.state.statusEffects) {
                if (eff.id == "speed_buff") {
                    eff.timeLeft = boost;
                    break;
                }
            }
        } else {
            hud.RemoveStatusEffect("speed_buff");
        }
    } else {
        hud.state.hp = 0.0f;
        hud.RemoveStatusEffect("speed_buff");
    }
}

int main() {
    InitWindow(WINDOW_WIDTH, WINDOW_HEIGHT, "Roguelike");
    SetTargetFPS(FPS);

    entt::registry registry;
    GameState state = STATE_CLASS_SELECT;
    StageState stage;


    PlayerHud hud;
    hud.Init("Game Assets");

    while (!WindowShouldClose()) {
        float delta_time = GetFrameTime();

        if (state == STATE_CLASS_SELECT) {
            int choice = ClassSelectInput();
            if (choice != -1) {
                SpawnPlayer(registry, Vector2{ WINDOW_WIDTH / 2.0f, WINDOW_HEIGHT / 2.0f }, (PlayerClass)choice);
                StartStage(registry, stage);
                hud.state.maxHp = (float)registry.get<HealthComponent>(player).hp;
                hud.state.hp = hud.state.maxHp;
                hud.state.maxArmor = static_cast<float>(CLASS_STATS[choice].armor);
                hud.state.armor = hud.state.maxArmor;
                hud.state.score = 0;
                hud.state.elapsedSeconds = 0.0f;
                hud.state.currentWave = stage.number;
                hud.state.hero = (choice == ARCHER) ? HeroType::ARCHER : HeroType::SWORDSMAN;
                hud.ClearStatusEffects();
                state = STATE_PLAYING;
            }

            BeginDrawing();
            ClearBackground(WHITE);
            DrawClassSelect(hud);
            EndDrawing();
            continue;
        }

        UpdateStage(registry, stage, delta_time);
        PlayerMovement(registry, delta_time);
        PlayerShoot(registry, delta_time);
        ChaserMovement(registry);
        WizardMovement(registry);
        WizardShoot(registry, delta_time);
        CircleMovement(registry, delta_time);
        KeepInScreen(registry);
        BulletHitEnemy(registry);
        UpdateInvincibility(registry, delta_time);
        EnemyTouchPlayer(registry);
        EnemyBulletHitPlayer(registry);
        PickupPowerups(registry);   // ADDED
        SelfDestruct(registry, delta_time);
        for (auto e : registry.view<DestroyComponent, EnemyComponent>()) {
            (void)e;
            hud.state.score += 100;
        }
        Destroy(registry);
        SyncHudFromGame(registry, stage, hud);
        if (registry.view<PlayerComponent>().size() > 0 && !stage.won) {
            hud.Update(delta_time);
        }

        BeginDrawing();
        ClearBackground(WHITE);
        DrawCircles(registry);
        DrawPowerups(registry);
        DrawFacing(registry);
        DrawHealth(registry);
        DrawStageInfo(stage);
        hud.Draw(WINDOW_WIDTH, WINDOW_HEIGHT);
        DrawText("WASD to move, SPACE to shoot", 16, WINDOW_HEIGHT - 32, 20, DARKGRAY);

        if (registry.view<PlayerComponent>().size() == 0) {
            DrawText("GAME OVER", WINDOW_WIDTH / 2 - 160, WINDOW_HEIGHT / 2 - 30, 60, RED);
        }
        EndDrawing();
    }

    hud.Unload();
    CloseWindow();
    return 0;
}