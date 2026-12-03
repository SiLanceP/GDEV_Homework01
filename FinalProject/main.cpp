#include <raylib.h>
#include <raymath.h>
#include <vector>
#include <utility>
#include <string>
#include <fstream>
#include <sstream>
#include <algorithm>
#include <cctype>
#include <cmath>
#include "entt.hpp"
#include "player_hud.hpp" //separate hud file just for HUD
#include "sprite_assets.hpp" //separte file just for sprite assets (handled the tedious animation and cutting of the sprite sheets)

// WINDOW SETTINGS
const int WINDOW_WIDTH = 1280;
const int WINDOW_HEIGHT = 720;
const float FPS = 60.0f;

// PLAYER SETTINGS
const float PLAYER_SPEED = 300.0f;
const float PLAYER_RADIUS = 20.0f;
const float INVINCIBLE_TIME = 1.0f;

// PLAYER ATTACK SETTINGS
const float SHOOT_COOLDOWN = 0.25f;
const float BULLET_SPEED = 1500.0f;
const float BULLET_RADIUS = 6.0f;
const float BULLET_LIFETIME = 1.5f;
const float ARROW_SCALE = 2.5f;
const float SPREAD_ANGLE = 0.2f;

// CHASER ENEMY SETTINGS
const float CHASER_SPEED = 80.0f;
const float CHASER_RADIUS = 18.0f;
const int CHASER_HP = 3;

// SPLITTER ENEMY SETTINGS
const float SPLITTER_SPEED = 90.0f;
const float SPLITTER_RADIUS = 30.0f;
const int SPLITTER_HP = 3;
const int SPLITTER_PIECES = 3;

// MINI ENEMY SETTINGS
const float MINI_SPEED = 150.0f;
const float MINI_RADIUS = 12.0f;
const int MINI_HP = 1;

// WIZARD ENEMY SETTINGS
const float WIZARD_SPEED = 90.0f;
const float WIZARD_RADIUS = 20.0f;
const int WIZARD_HP = 2;
const float WIZARD_KEEP_DISTANCE = 350.0f;
const float WIZARD_DISTANCE_MARGIN = 50.0f;

// Wizard projectile settings
const float WIZARD_SHOOT_COOLDOWN = 2.0f;
const float WIZARD_BULLET_SPEED = 250.0f;
const float WIZARD_BULLET_RADIUS = 8.0f;
const float WIZARD_BULLET_LIFETIME = 4.0f;
const int WIZARD_BULLET_DAMAGE = 1;

// BOSS SETTINGS
const float BOSS_SPEED = 80.0f;
const float BOSS_RADIUS = 70.0f;
const int BOSS_HP = 40;
const int BOSS_STAGE = 6;
const float BOSS_SHOOT_COOLDOWN = 2.5f;
const int BOSS_BULLET_COUNT = 14;
const float BOSS_BULLET_TURN_SPEED = 1.2f;
const float BOSS_SPIN_STEP = 0.25f;
const int BOSS_COUNT = 2; 

// STAGE / WAVE SETTINGS
const float STAGE_SPAWN_INTERVAL = 1.5f;
const float STAGE_BREAK_TIME = 3.0f;

// POWER-UP SETTINGS
const float SPEED_BOOST_MULTIPLIER = 1.6f;
const float SPEED_BOOST_TIME = 5.0f;
const float POWERUP_RADIUS = 20.0f;
const float POWERUP_LIFETIME = 20.0f;

// MELEE ATTACK SETTINGS
const float MELEE_RANGE = 55.0f;
const float MELEE_RADIUS = 45.0f;
const float WIDE_SWING_STEP = 12.0f;
const float MAX_MELEE_RADIUS = 100.0f;
const int DEFLECT_STAGE = 4;

// ARENA / MAP SETTINGS
const float MAP_SCALE = 4.0f;
const Color ARENA_VOID_COLOR = { 29, 28, 43, 255 };

// Map walls
const float MAP_WALL_LEFT_PX = 48.0f;
const float MAP_WALL_RIGHT_PX = 48.0f;
const float MAP_WALL_TOP_PX = 80.0f;
const float MAP_WALL_BOTTOM_PX = 48.0f;

// Player Camera and Spawns
const float MAP_CAMERA_MARGIN_PX = 32.0f;
const float SPAWN_CAMERA_MARGIN = 32.0f;

// RICOCHET SETTINGS
const int RICOCHET_STAGE = 4;
const int RICOCHET_BOUNCES = 2;
const float RICOCHET_LIFETIME = 5.0f;
const float RICOCHET_WALL_ELASTICITY = 1.0f;   // lower = loses speed

// DIFFICULTY / SCALING SETTINGS
const float ATTACK_SPEED_STEP = 0.85f;
const float MIN_ATTACK_COOLDOWN = 0.12f;


//g++ main.cpp -o out.exe -std=c++17 -I raylib/ -L raylib/ -lraylib -lopengl32 -lgdi32 -lwinmm

enum PlayerClass { KNIGHT = 0, ARCHER = 1};

struct ClassStats {
    const char* name;
    const char* desc1;
    const char* desc2;
    const char* passive;
    int hp;
    int armor;
    int damage;
    int projectiles; 
    float hp_bonus;
    float speed_bonus;
    float attack_cooldown;
    Color color;
};

const ClassStats CLASS_STATS[2] = {
    //  name      desc1             desc2                          passive            hp armor dmg proj  hp_bonus speed_bonus cooldown  color
    { "Knight", "Melee Attacks",  "High Armor and HP",           "HP +10%",           8,  8,   1,  1,    0.10f,   0.00f,      0.45f,    DARKBLUE },
    { "Archer", "Ranged Attacks", "Fast and Attacks from range", "Character SPD +5%", 5,  3,   1,  1,    0.00f,   0.05f,      0.75f,    SKYBLUE  },
};

enum GameState {
    STATE_MAIN_MENU,
    STATE_CLASS_SELECT,
    STATE_LEADERBOARD,
    STATE_OPTIONS,
    STATE_PLAYING,
    STATE_PAUSED,
    STATE_UPGRADE,
    STATE_NAME_ENTRY
};

enum InputAction {
    ACTION_UP,
    ACTION_DOWN,
    ACTION_LEFT,
    ACTION_RIGHT,
    ACTION_ATTACK,
    ACTION_COUNT
};

const char* ACTION_NAMES[ACTION_COUNT] = { "MOVE UP", "MOVE DOWN", "MOVE LEFT", "MOVE RIGHT", "ATTACK" };
const int DEFAULT_KEYS[ACTION_COUNT] = { KEY_W, KEY_S, KEY_A, KEY_D, KEY_SPACE };
const char* SETTINGS_FILE = "settings.txt";
const char* LEADERBOARD_FILE = "leaderboard.txt";
const int LEADERBOARD_MAX = 10;
const int NAME_MAX_LEN = 12;
const float RUN_END_DELAY = 1.5f;

//Sound effects for UI
Sound ui_click = {};
Sound ui_hover = {};

//Game Sound Effects
struct GameAudio {
    Music main_menu_theme = {};
    Music in_game_theme = {};

    Sound player_attack = {};
    Sound player_hit = {};
    Sound Enemy_hit = {};
    Sound game_over = {};

    void LoadAll() {
        ui_click = LoadSound("Game Assets/UI sounds/OGG/Minimalist13.ogg");
        ui_hover = LoadSound("Game Assets/UI sounds/OGG/Minimalist3.ogg");
        main_menu_theme = LoadMusicStream("Game Assets/Game SFX/Main_menu_theme.wav");
        in_game_theme = LoadMusicStream("Game Assets/Game SFX/In_game_theme.wav");

        if(IsMusicValid(main_menu_theme)) {
            main_menu_theme.looping = true;
            SetMusicVolume(main_menu_theme, 0.5f);
        }
        if(IsMusicValid(in_game_theme)) {
            in_game_theme.looping = true;
            SetMusicVolume(in_game_theme, 0.5f);
        }

        player_attack = LoadSound("Game Assets/Game SFX/player_attack.wav");
        player_hit = LoadSound("Game Assets/Game SFX/player_hit.wav");
        Enemy_hit = LoadSound("Game Assets/Game SFX/Enemy_hurt_and_death.wav");
        game_over = LoadSound("Game Assets/Game SFX/Game_over.wav");
    }
    void play(const Sound& s) const {
        if(IsSoundValid(s)) {
            PlaySound(s);
        }
    }
    void UpdateTheme(bool want_menu, bool want_game) {
        if(IsMusicValid(main_menu_theme)){
            if (want_menu) {
                if (!IsMusicStreamPlaying(main_menu_theme)) PlayMusicStream(main_menu_theme);
                UpdateMusicStream(main_menu_theme);
            } else if (IsMusicStreamPlaying(main_menu_theme)) {
                StopMusicStream(main_menu_theme);
            }
        }
        if (IsMusicValid(in_game_theme)){
            if (want_game) {
                if (!IsMusicStreamPlaying(in_game_theme)) PlayMusicStream(in_game_theme);
                UpdateMusicStream(in_game_theme);
            } else if (IsMusicStreamPlaying(in_game_theme)) {
                StopMusicStream(in_game_theme);
            }
       }
    }

    void UnloadAll() {
        if (IsSoundValid(ui_click)) UnloadSound(ui_click);
        if (IsSoundValid(ui_hover)) UnloadSound(ui_hover);
        if (IsSoundValid(player_attack)) UnloadSound(player_attack);
        if (IsSoundValid(player_hit)) UnloadSound(player_hit);
        if (IsSoundValid(Enemy_hit)) UnloadSound(Enemy_hit);
        if (IsSoundValid(game_over)) UnloadSound(game_over);
        if (IsMusicValid(main_menu_theme)) UnloadMusicStream(main_menu_theme);
        if (IsMusicValid(in_game_theme)) UnloadMusicStream(in_game_theme);
    }
};

struct GameSettings {
    float volume = 0.8f;
    int keys[ACTION_COUNT] = { KEY_W, KEY_S, KEY_A, KEY_D, KEY_SPACE };
};

struct OptionsUI {
    int waiting_action = -1;
    int pending_mouse = -1;
    bool confirm_reset = false;
    bool dragging_volume = false;
};

struct LeaderboardEntry {
    std::string name;
    int score;
    int wave;
    int player_class;
    float seconds;
};

struct ArenaMap {
    Texture2D texture = {};
    float scale = MAP_SCALE;
    float world_width = (float)WINDOW_WIDTH;
    float world_height = (float)WINDOW_HEIGHT;
    std::vector<Rectangle> walls;
    Rectangle camera_bounds = { 0.0f, 0.0f, (float)WINDOW_WIDTH, (float)WINDOW_HEIGHT };
    Rectangle floor_bounds = { 0.0f, 0.0f, (float)WINDOW_WIDTH, (float)WINDOW_HEIGHT };
    bool show_wall_debug = false;
    bool loaded = false;
};

enum EnemyType { ENEMY_CHASER, ENEMY_SPLITTER, ENEMY_WIZARD };

struct StageInfo {
    int chasers;
    int splitters;
    int wizards;
};

const StageInfo STAGES[5] = {
    { 6,       0,         0 },
    { 8,       3,         0 },
    { 10,       6,         3 },
    { 12,       9,         6 },
    { 14,      12,        9 },
};

const StageInfo BOSS_STAGE_MOBS = { 8, 3, 3 };

struct StageState {
    int number = 1;
    std::vector<int> spawn_queue;
    float spawn_timer = 0.0f;
    float break_timer = 0.0f;
    bool won = false;
    bool upgrade_pending = false;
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
    PlayerClass player_class;
    float attack_cooldown;
    bool just_attacked = false; //for attack animations
    bool just_hurt = false; //hit animation
    bool is_dead = false; //death animation
    bool has_ricochet = false;
    float melee_radius = MELEE_RADIUS;
    bool has_deflect = false;
};

struct HealthComponent {
    int hp;
    int max_hp;
};

struct ArmorComponent {
    int armor;
    int max_armor;
};

struct EnemyComponent {
    bool just_attacked = false; //for attack animations
    bool just_hurt = false; //hit animation
    bool is_dead = false; //death animation
};

struct BulletComponent {
    int damage;
    ProjectileId sprite = ProjectileId::NORMAL_ARROW;
};

struct WizardComponent {
    float shoot_timer;
};

struct EnemyBulletComponent {
    int damage;
};

struct BigWizardComponent {
    float shoot_timer;
    float spin_offset;
};

struct CurveComponent {
    float turn_speed;
};

struct SpeedPowerupComponent {};

struct RicochetComponent {};

struct AnimationComponent {
    CharacterId character;
    AnimState state = AnimState::IDLE;
    int frame = 0;
    float timer = 0.0f;
    bool finished = false;
    bool facing_left = false;
    float scale = 3.0f;
};

GameAudio audio;

//RandomFloat helper
float RandomFloat(float min, float max) {
    return min + (max - min) * (GetRandomValue(0, 10000) / 10000.0f);
}

entt::entity SpawnPlayer(entt::registry& registry, Vector2 position, PlayerClass player_class, const SpriteAssetBank& sprites) {
    const ClassStats& stats = CLASS_STATS[player_class];
    entt::entity e = registry.create();
    int max_hp = (int)ceilf(stats.hp * (1.0f + stats.hp_bonus));
    float speed = PLAYER_SPEED * (1.0f + stats.speed_bonus);
    float attack_cd = stats.attack_cooldown;
    if (player_class == ARCHER) {
        const AnimStrip& atk = sprites.GetCharacter(CharacterId::ARCHER).Get(AnimState::ATTACK01);
        if (atk.loaded && atk.frameCount > 0 && atk.fps > 0.0f) {
            attack_cd = (float)atk.frameCount / atk.fps;
        }
    }
    CharacterId sprite = (player_class == KNIGHT) ? CharacterId::SWORDSMAN : CharacterId::ARCHER;
    registry.emplace<AnimationComponent>(e,sprite);
    registry.emplace<TransformComponent>(e, position);
    registry.emplace<VelocityComponent>(e, Vector2{ 0.0f, 0.0f });
    registry.emplace<CircleComponent>(e, PLAYER_RADIUS);
    registry.emplace<ColorComponent>(e, stats.color);
    registry.emplace<PlayerComponent>(e, speed, Vector2{ 1.0f, 0.0f }, 0.0f, 0.0f, stats.damage, stats.projectiles, 0.0f, player_class, attack_cd);
    registry.emplace<HealthComponent>(e, max_hp, max_hp);
    registry.emplace<ArmorComponent>(e, stats.armor, stats.armor);
    return e;
}

entt::entity SpawnChaser(entt::registry& registry, Vector2 position) {
    static const CharacterId chaser_sprites[6] = { 
        CharacterId::ORC, CharacterId::SKELETON, CharacterId::ELITE_ORC,
        CharacterId::ORC_RIDER, CharacterId::WEREBEAR, CharacterId::WEREWOLF
    };
    CharacterId sprite = chaser_sprites[GetRandomValue(0, 5)];
    entt::entity e = registry.create();

    registry.emplace<TransformComponent>(e, position);
    registry.emplace<VelocityComponent>(e, Vector2{ 0.0f, 0.0f });
    registry.emplace<CircleComponent>(e, CHASER_RADIUS);
    registry.emplace<ColorComponent>(e, RED);
    registry.emplace<ChaserComponent>(e, CHASER_SPEED);
    registry.emplace<EnemyComponent>(e);
    registry.emplace<HealthComponent>(e, CHASER_HP, CHASER_HP);
    AnimationComponent& anim = registry.emplace<AnimationComponent>(e, sprite);
    anim.scale = 3.0f;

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
    registry.emplace<HealthComponent>(e, SPLITTER_HP, SPLITTER_HP);
    registry.emplace<SplitOnDestroyComponent>(e, SPLITTER_PIECES);

    AnimationComponent& anim = registry.emplace<AnimationComponent>(e, CharacterId::SLIME);
    anim.scale = 4.2f;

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
    registry.emplace<HealthComponent>(e, MINI_HP, MINI_HP);
    AnimationComponent& anim = registry.emplace<AnimationComponent>(e, CharacterId::SLIME);
    anim.scale = 2.0f;
    return e;
}

entt::entity SpawnWizard(entt::registry& registry, Vector2 position) {
    static const CharacterId wizard_sprites[2] = {
        CharacterId::NECROMANCER, CharacterId::SKELETON_ARCHER 
    };
    CharacterId sprite = wizard_sprites[GetRandomValue(0, 1)];
    entt::entity e = registry.create();

    registry.emplace<TransformComponent>(e, position);
    registry.emplace<VelocityComponent>(e, Vector2{ 0.0f, 0.0f });
    registry.emplace<CircleComponent>(e, WIZARD_RADIUS);
    registry.emplace<ColorComponent>(e, PURPLE);
    registry.emplace<EnemyComponent>(e);
    registry.emplace<HealthComponent>(e, WIZARD_HP, WIZARD_HP);
    registry.emplace<WizardComponent>(e, RandomFloat(0.5f, WIZARD_SHOOT_COOLDOWN));
    AnimationComponent& anim = registry.emplace<AnimationComponent>(e, sprite);
    anim.scale = 3.0f;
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
    registry.emplace<ColorComponent>(e, DARKPURPLE);
    registry.emplace<ChaserComponent>(e, BOSS_SPEED);
    registry.emplace<EnemyComponent>(e);
    registry.emplace<HealthComponent>(e, BOSS_HP, BOSS_HP);
    registry.emplace<BigWizardComponent>(e, RandomFloat(1.0f, BOSS_SHOOT_COOLDOWN), 0.0f);
    AnimationComponent& anim = registry.emplace<AnimationComponent>(e, CharacterId::LANCER);
    anim.scale = 7.0f;

    return e;
}

entt::entity SpawnBullet(entt::registry& registry, Vector2 position, Vector2 direction, int damage, ProjectileId sprite = ProjectileId::NORMAL_ARROW) {
    entt::entity e = registry.create();

    registry.emplace<TransformComponent>(e, position);
    registry.emplace<VelocityComponent>(e, Vector2Scale(direction, BULLET_SPEED));
    registry.emplace<CircleComponent>(e, BULLET_RADIUS);
    registry.emplace<ColorComponent>(e, BLACK);
    registry.emplace<BulletComponent>(e, damage, sprite);   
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

//Animation Helpers
void SetAnimState(AnimationComponent& anim, AnimState next) {
    anim.state = next;
    anim.frame = 0;
    anim.timer = 0.0f;
    anim.finished = false;
}

void AdvanceFrame(AnimationComponent& anim, const SpriteAssetBank& bank, float delta_time) {
    const AnimStrip& strip = bank.GetCharacter(anim.character).Get(anim.state);
    if (!strip.loaded || strip.frameCount <= 0 || strip.fps <= 0.0f) {
        anim.finished = true;
        return;
    }

    anim.timer += delta_time;
    float frame_time = 1.0f / strip.fps;
    while (anim.timer >= frame_time) {
        anim.timer -= frame_time;
        if (anim.frame + 1 < strip.frameCount) anim.frame++;
        else if (strip.loop) anim.frame = 0;
        else anim.finished = true;
    }
}

void UpdatePlayerAnimations(entt::registry& registry, const SpriteAssetBank& bank, float delta_time) {
    auto view = registry.view<AnimationComponent, PlayerComponent, VelocityComponent>();
    for (auto e : view) {
        AnimationComponent& anim = registry.get<AnimationComponent>(e);
        PlayerComponent& player = registry.get<PlayerComponent>(e);
        Vector2 vel = registry.get<VelocityComponent>(e).velocity;

        if (!player.is_dead) {
            if (player.facing.x < -0.01f) anim.facing_left = true;
            if (player.facing.x >  0.01f) anim.facing_left = false;
        }

        if (player.is_dead) {
            if (anim.state != AnimState::DEATH) {
                SetAnimState(anim, AnimState::DEATH);
            }
            player.just_hurt = false;
            player.just_attacked = false;
        }
        else if (player.just_hurt) {
            SetAnimState(anim, AnimState::HURT);
            player.just_hurt = false;
            player.just_attacked = false;
        }
        else {
            bool hurt_playing = (anim.state == AnimState::HURT) && !anim.finished;

            if (!hurt_playing) {
                if (player.just_attacked) {
                    SetAnimState(anim, AnimState::ATTACK01);
                    player.just_attacked = false;
                } else if (anim.state != AnimState::ATTACK01 || anim.finished) {
                    AnimState wanted = (Vector2Length(vel) > 0.0f) ? AnimState::WALK : AnimState::IDLE;
                    if (wanted != anim.state) {
                        SetAnimState(anim, wanted);
                    }
                }
            }
        }

        AdvanceFrame(anim, bank, delta_time);
    }
}

bool FindNearestPlayer(entt::registry& registry, Vector2 from, Vector2& result) {
    bool found = false;
    float best_distance = 0.0f;

    auto players = registry.view<PlayerComponent, TransformComponent>();
    for (auto p : players) {
        if (registry.get<PlayerComponent>(p).is_dead) continue; // Skip dead players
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

void UpdateEnemyAnimations(entt::registry& registry, const SpriteAssetBank& bank, float delta_time) {
    auto view = registry.view<AnimationComponent, EnemyComponent, VelocityComponent, TransformComponent>();
    for (auto e : view) {
        AnimationComponent& anim = registry.get<AnimationComponent>(e);
        EnemyComponent& enemy = registry.get<EnemyComponent>(e);
        Vector2 vel = registry.get<VelocityComponent>(e).velocity;
        Vector2 pos = registry.get<TransformComponent>(e).position;

        if (!enemy.is_dead) {
            if (enemy.just_attacked) {
                Vector2 target;
                if (FindNearestPlayer(registry, pos, target)) {
                    anim.facing_left = (target.x < pos.x);
                }
            } else if (vel.x < -0.01f) {
                anim.facing_left = true;
            } else if (vel.x > 0.01f) {
                anim.facing_left = false;
            } else {
                Vector2 target;
                if (FindNearestPlayer(registry, pos, target)) {
                    anim.facing_left = (target.x < pos.x);
                }
            }
        }

        if (enemy.is_dead) {
            if (anim.state != AnimState::DEATH) {
                SetAnimState(anim, AnimState::DEATH);
            }
            enemy.just_hurt = false;
            enemy.just_attacked = false;
        } else if (enemy.just_hurt) {
            SetAnimState(anim, AnimState::HURT);
            enemy.just_hurt = false;
            enemy.just_attacked = false;
        } else {
            bool hurt_playing = (anim.state == AnimState::HURT) && !anim.finished;
            if (!hurt_playing) {
                if (enemy.just_attacked) {
                    SetAnimState(anim, AnimState::ATTACK01);
                    enemy.just_attacked = false;
                } else if (anim.state != AnimState::ATTACK01 || anim.finished) {
                    AnimState wanted = (Vector2Length(vel) > 1.0f) ? AnimState::WALK : AnimState::IDLE;
                    if (wanted != anim.state) {
                        SetAnimState(anim, wanted);
                    }
                }
            }
        }
        AdvanceFrame(anim, bank, delta_time);

        if (enemy.is_dead && anim.state == AnimState::DEATH && anim.finished) {
            registry.emplace_or_replace<DestroyComponent>(e);
        }
    }
}


bool HurtPlayer(entt::registry& registry, entt::entity player_entity, int damage) {
    PlayerComponent& player = registry.get<PlayerComponent>(player_entity);
    if (player.is_dead || player.invincible_timer > 0.0f) return false;

    int remaining_damage = damage;
    if (registry.all_of<ArmorComponent>(player_entity)) {
        ArmorComponent& armor = registry.get<ArmorComponent>(player_entity);
        if (armor.armor > 0) {
            int absorbed = std::min(armor.armor, remaining_damage);
            armor.armor -= absorbed;
            remaining_damage -= absorbed;
        }
    }

    HealthComponent& health = registry.get<HealthComponent>(player_entity);
    health.hp -= remaining_damage;

    if (health.hp <= 0) {
        health.hp = 0;
        player.is_dead = true;
        player.invincible_timer = 0.0f;
        audio.play(audio.game_over);
    } else {
        player.invincible_timer = INVINCIBLE_TIME;
        player.just_hurt = true;
        audio.play(audio.player_hit);
    }
    return true;
}

void HurtEnemy(entt::registry& registry, entt::entity enemy_entity, int damage) {
    EnemyComponent& enemy = registry.get<EnemyComponent>(enemy_entity);
    if (enemy.is_dead) return;

    HealthComponent& health = registry.get<HealthComponent>(enemy_entity);
    health.hp -= damage;
    audio.play(audio.Enemy_hit);

    if (health.hp <= 0) {
        health.hp = 0;
        enemy.is_dead = true;
        if (registry.all_of<VelocityComponent>(enemy_entity)) {
            registry.get<VelocityComponent>(enemy_entity).velocity = Vector2Zero();
        }
        if (!registry.all_of<AnimationComponent>(enemy_entity)) {
            registry.emplace_or_replace<DestroyComponent>(enemy_entity);
        }
    } else {
        enemy.just_hurt = true;
    }
}

int EncodeMouseBind(int button) {
    return -(button + 1);
}

bool IsMouseBind(int bind) {
    return bind < 0;
}

int DecodeMouseBind(int bind) {
    return -bind - 1;
}

bool BindDown(int key) {
    if (key == KEY_NULL) return false;
    if (IsMouseBind(key)) {
        int mb = DecodeMouseBind(key);
        return mb >= MOUSE_BUTTON_LEFT && mb <= MOUSE_BUTTON_BACK && IsMouseButtonDown(mb);
    }
    return IsKeyDown(key);
}

const char* KeyName(int key) {
    if (key == KEY_NULL) return "";
    if (IsMouseBind(key)) {
        switch (DecodeMouseBind(key)) {
            case MOUSE_BUTTON_LEFT: return "LMB";
            case MOUSE_BUTTON_RIGHT: return "RMB";
            case MOUSE_BUTTON_MIDDLE: return "MMB";
            case MOUSE_BUTTON_SIDE: return "MOUSE 4";
            case MOUSE_BUTTON_EXTRA: return "MOUSE 5";
            case MOUSE_BUTTON_FORWARD: return "MOUSE 6";
            case MOUSE_BUTTON_BACK: return "MOUSE 7";
            default: return "MOUSE";
        }
    }
    if (key >= KEY_A && key <= KEY_Z) return TextFormat("%c", key);
    if (key >= KEY_ZERO && key <= KEY_NINE) return TextFormat("%c", key);
    if (key >= KEY_KP_0 && key <= KEY_KP_9) return TextFormat("NUM %d", key - KEY_KP_0);
    if (key >= KEY_F1 && key <= KEY_F12) return TextFormat("F%d", key - KEY_F1 + 1);
    switch (key) {
        case KEY_SPACE: return "SPACE";
        case KEY_ENTER: return "ENTER";
        case KEY_KP_ENTER: return "ENTER";
        case KEY_TAB: return "TAB";
        case KEY_BACKSPACE: return "BACKSPACE";
        case KEY_UP: return "UP";
        case KEY_DOWN: return "DOWN";
        case KEY_LEFT: return "LEFT";
        case KEY_RIGHT: return "RIGHT";
        case KEY_LEFT_SHIFT: return "L-SHIFT";
        case KEY_RIGHT_SHIFT: return "R-SHIFT";
        case KEY_LEFT_CONTROL: return "L-CTRL";
        case KEY_RIGHT_CONTROL: return "R-CTRL";
        case KEY_LEFT_ALT: return "L-ALT";
        case KEY_RIGHT_ALT: return "R-ALT";
        default: return TextFormat("KEY %d", key);
    }
}

void LoadSettings(GameSettings& settings) {
    std::ifstream file(SETTINGS_FILE);
    if (!file.is_open()) return;

    std::string line;
    while (std::getline(file, line)) {
        std::istringstream iss(line);
        std::string tag;
        if (!(iss >> tag)) continue;
        if (tag == "volume") {
            float v = settings.volume;
            if (iss >> v) settings.volume = Clamp(v, 0.0f, 1.0f);
        } else if (tag.rfind("key", 0) == 0 && tag.size() == 4) {
            int idx = tag[3] - '0';
            int k = 0;
            if (idx >= 0 && idx < ACTION_COUNT && (iss >> k)) {
                settings.keys[idx] = k;
            }
        }
    }
}

void SaveSettings(const GameSettings& settings) {
    std::ofstream file(SETTINGS_FILE);
    if (!file.is_open()) return;

    file << "volume " << TextFormat("%.2f", settings.volume) << "\n";
    for (int i = 0; i < ACTION_COUNT; i++) {
        file << "key" << i << " " << settings.keys[i] << "\n";
    }
}

void SortLeaderboard(std::vector<LeaderboardEntry>& board) {
    std::stable_sort(board.begin(), board.end(), [](const LeaderboardEntry& a, const LeaderboardEntry& b) {
        if (a.score != b.score) return a.score > b.score;
        if (a.wave != b.wave) return a.wave > b.wave;
        return a.seconds < b.seconds;
    });
    if ((int)board.size() > LEADERBOARD_MAX) {
        board.resize(LEADERBOARD_MAX);
    }
}

void LoadLeaderboard(std::vector<LeaderboardEntry>& board) {
    board.clear();
    std::ifstream file(LEADERBOARD_FILE);
    if (!file.is_open()) return;

    std::string line;
    while (std::getline(file, line)) {
        std::istringstream iss(line);
        LeaderboardEntry entry;
        if (!(iss >> entry.score >> entry.wave >> entry.player_class >> entry.seconds)) continue;
        std::getline(iss >> std::ws, entry.name);
        if (entry.name.empty()) entry.name = "PLAYER";
        if (entry.player_class < 0 || entry.player_class > 1) entry.player_class = 0;
        board.push_back(entry);
    }
    SortLeaderboard(board);
}

void SaveLeaderboard(const std::vector<LeaderboardEntry>& board) {
    std::ofstream file(LEADERBOARD_FILE);
    if (!file.is_open()) return;

    for (const auto& entry : board) {
        file << entry.score << " " << entry.wave << " " << entry.player_class << " " << entry.seconds << " " << entry.name << "\n";
    }
}

bool LoadArenaMap(ArenaMap& map, const std::string& image_path, int fallback_w = WINDOW_WIDTH, int fallback_h = WINDOW_HEIGHT) {
    map = ArenaMap{};

    map.texture = LoadTexture(image_path.c_str());
    if (map.texture.id == 0) {
        map.world_width = (float)fallback_w;
        map.world_height = (float)fallback_h;
        map.camera_bounds = { 0.0f, 0.0f, (float)fallback_w, (float)fallback_h };
        map.floor_bounds = { 0.0f, 0.0f, (float)fallback_w, (float)fallback_h };
        return false;
    }

    SetTextureFilter(map.texture, TEXTURE_FILTER_POINT);

    map.world_width = (float)map.texture.width * map.scale;
    map.world_height = (float)map.texture.height * map.scale;

    float left = MAP_WALL_LEFT_PX * map.scale;
    float right = map.world_width - MAP_WALL_RIGHT_PX * map.scale;
    float top = MAP_WALL_TOP_PX * map.scale;
    float bottom = map.world_height - MAP_WALL_BOTTOM_PX * map.scale;

    map.floor_bounds = { left, top, right - left, bottom - top };

    float margin = MAP_CAMERA_MARGIN_PX * map.scale;
    map.camera_bounds = { margin, margin, map.world_width - margin * 2.0f, map.world_height - margin * 2.0f };

    map.walls.push_back(Rectangle{ 0.0f, 0.0f, map.world_width, top });
    map.walls.push_back(Rectangle{ 0.0f, bottom, map.world_width, map.world_height - bottom });
    map.walls.push_back(Rectangle{ 0.0f, 0.0f, left, map.world_height });
    map.walls.push_back(Rectangle{ right, 0.0f, map.world_width - right, map.world_height });

    map.loaded = true;
    return true;
}

void UnloadArenaMap(ArenaMap& map) {
    if (map.texture.id != 0) {
        UnloadTexture(map.texture);
        map.texture = {};
    }
    map.walls.clear();
    map.loaded = false;
}

Camera2D InitArenaCamera(Vector2 target, int screen_width, int screen_height) {
    Camera2D cam{};
    cam.offset = Vector2{ screen_width * 0.5f, screen_height * 0.5f };
    cam.target = Vector2{ roundf(target.x), roundf(target.y) };
    cam.rotation = 0.0f;
    cam.zoom = 1.0f;
    return cam;
}

void UpdateArenaCamera(Camera2D& camera, const ArenaMap& map, Vector2 focus, int screen_width, int screen_height) {
    float half_w = (screen_width * 0.5f) / camera.zoom;
    float half_h = (screen_height * 0.5f) / camera.zoom;

    float min_x = map.camera_bounds.x + half_w;
    float max_x = map.camera_bounds.x + map.camera_bounds.width - half_w;
    float min_y = map.camera_bounds.y + half_h;
    float max_y = map.camera_bounds.y + map.camera_bounds.height - half_h;

    float tx = (min_x <= max_x) ? Clamp(focus.x, min_x, max_x) : (map.camera_bounds.x + map.camera_bounds.width * 0.5f);
    float ty = (min_y <= max_y) ? Clamp(focus.y, min_y, max_y) : (map.camera_bounds.y + map.camera_bounds.height * 0.5f);
    camera.target = Vector2{ roundf(tx), roundf(ty) };
}

Rectangle GetCameraWorldRect(const Camera2D& camera, int screen_width, int screen_height) {
    return Rectangle{
        camera.target.x - camera.offset.x / camera.zoom,
        camera.target.y - camera.offset.y / camera.zoom,
        screen_width / camera.zoom,
        screen_height / camera.zoom
    };
}

void DrawArenaMap(const ArenaMap& map, const Camera2D& /*camera*/, int /*screen_width*/, int /*screen_height*/) {
    if (!map.loaded) return;

    Rectangle src{ 0.0f, 0.0f, (float)map.texture.width, (float)map.texture.height };
    Rectangle dst{ 0.0f, 0.0f, map.world_width, map.world_height };
    DrawTexturePro(map.texture, src, dst, Vector2{ 0.0f, 0.0f }, 0.0f, WHITE);

    if (map.show_wall_debug) {
        for (const Rectangle& wall : map.walls) {
            DrawRectangleRec(wall, Color{ 255, 0, 0, 70 });
            DrawRectangleLinesEx(wall, 2.0f, RED);
        }
    }
}

bool CollidesWithMap(const ArenaMap& map, Vector2 pos, float radius, int fallback_w = WINDOW_WIDTH, int fallback_h = WINDOW_HEIGHT) {
    if (!map.loaded) {
        return pos.x - radius < 0.0f || pos.x + radius > fallback_w ||
               pos.y - radius < 0.0f || pos.y + radius > fallback_h;
    }

    for (const Rectangle& wall : map.walls) {
        if (CheckCollisionCircleRec(pos, radius, wall)) {
            return true;
        }
    }

    return pos.x - radius < 0.0f || pos.x + radius > map.world_width ||
           pos.y - radius < 0.0f || pos.y + radius > map.world_height;
}

void ResolveCircleMapCollision(const ArenaMap& map, Vector2& pos, float radius, int fallback_w = WINDOW_WIDTH, int fallback_h = WINDOW_HEIGHT) {
    if (!map.loaded) {
        pos.x = Clamp(pos.x, radius, fallback_w - radius);
        pos.y = Clamp(pos.y, radius, fallback_h - radius);
        return;
    }

    for (const Rectangle& wall : map.walls) {
        float cx = Clamp(pos.x, wall.x, wall.x + wall.width);
        float cy = Clamp(pos.y, wall.y, wall.y + wall.height);
        float dx = pos.x - cx;
        float dy = pos.y - cy;
        float dist_sq = dx * dx + dy * dy;

        if (dist_sq < radius * radius && dist_sq > 0.0001f) {
            float dist = sqrtf(dist_sq);
            float overlap = radius - dist;
            pos.x += (dx / dist) * overlap;
            pos.y += (dy / dist) * overlap;
        }
    }

    float min_x = map.floor_bounds.x + radius;
    float max_x = map.floor_bounds.x + map.floor_bounds.width - radius;
    float min_y = map.floor_bounds.y + radius;
    float max_y = map.floor_bounds.y + map.floor_bounds.height - radius;
    if (min_x <= max_x) pos.x = Clamp(pos.x, min_x, max_x);
    if (min_y <= max_y) pos.y = Clamp(pos.y, min_y, max_y);
}

void UpdateArenaCameraFromPlayer(Camera2D& camera, const ArenaMap& map, entt::registry& registry) {
    auto view = registry.view<PlayerComponent, TransformComponent>();
    if (view.begin() != view.end()) {
        Vector2 pos = registry.get<TransformComponent>(*view.begin()).position;
        UpdateArenaCamera(camera, map, pos, WINDOW_WIDTH, WINDOW_HEIGHT);
    }
}

Vector2 FindOffscreenSpawnPos(const ArenaMap& map, const Camera2D& camera, float radius) {
    float min_x = map.floor_bounds.x + radius;
    float max_x = map.floor_bounds.x + map.floor_bounds.width - radius;
    float min_y = map.floor_bounds.y + radius;
    float max_y = map.floor_bounds.y + map.floor_bounds.height - radius;

    if (max_x < min_x) {
        min_x = max_x = map.floor_bounds.x + map.floor_bounds.width * 0.5f;
    }
    if (max_y < min_y) {
        min_y = max_y = map.floor_bounds.y + map.floor_bounds.height * 0.5f;
    }

    Rectangle cam_rect = GetCameraWorldRect(camera, WINDOW_WIDTH, WINDOW_HEIGHT);

    for (int attempt = 0; attempt < 64; attempt++) {
        Vector2 candidate{ RandomFloat(min_x, max_x), RandomFloat(min_y, max_y) };
        if (!CheckCollisionCircleRec(candidate, radius + SPAWN_CAMERA_MARGIN, cam_rect) &&
            !CollidesWithMap(map, candidate, radius, WINDOW_WIDTH, WINDOW_HEIGHT)) {
            return candidate;
        }
    }

    float mid_x = (min_x + max_x) * 0.5f;
    float mid_y = (min_y + max_y) * 0.5f;
    Vector2 candidates[8] = {
        { min_x, min_y }, { max_x, min_y }, { min_x, max_y }, { max_x, max_y },
        { mid_x, min_y }, { mid_x, max_y }, { min_x, mid_y }, { max_x, mid_y }
    };

    Vector2 best = candidates[0];
    float best_dist_sq = -1.0f;
    for (int i = 0; i < 8; i++) {
        if (CollidesWithMap(map, candidates[i], radius, WINDOW_WIDTH, WINDOW_HEIGHT)) continue;
        float d2 = Vector2DistanceSqr(candidates[i], camera.target);
        if (d2 > best_dist_sq) {
            best_dist_sq = d2;
            best = candidates[i];
        }
    }
    return best;
}

void PlayerMovement(entt::registry& registry, float delta_time, const GameSettings& settings) {
    auto view = registry.view<PlayerComponent, VelocityComponent>();
    for (auto e : view) {
        PlayerComponent& p = registry.get<PlayerComponent>(e);
        VelocityComponent& v = registry.get<VelocityComponent>(e);

        if (p.is_dead) {v.velocity = { 0.0f, 0.0f }; continue;} // Stop movement if dead

        Vector2 dir = { 0.0f, 0.0f };
        if (BindDown(settings.keys[ACTION_UP])) dir.y -= 1.0f;
        if (BindDown(settings.keys[ACTION_DOWN])) dir.y += 1.0f;
        if (BindDown(settings.keys[ACTION_LEFT])) dir.x -= 1.0f;
        if (BindDown(settings.keys[ACTION_RIGHT])) dir.x += 1.0f;

        if (Vector2Length(dir) > 0.0f) {
            dir = Vector2Normalize(dir);
        }

        float speed = p.speed;
        p.speed_boost_timer -= delta_time;
        if (p.speed_boost_timer > 0.0f) {
            speed *= SPEED_BOOST_MULTIPLIER;
        }

        v.velocity = Vector2Scale(dir, speed);
    }
}

void PlayerAim(entt::registry& registry, const Camera2D& camera) {
    Vector2 mouse_world = GetScreenToWorld2D(GetMousePosition(), camera);
    auto view = registry.view<PlayerComponent, TransformComponent>();
    for (auto e : view) {
        PlayerComponent& p = registry.get<PlayerComponent>(e);
        if (p.is_dead) continue;
        Vector2 pos = registry.get<TransformComponent>(e).position;
        Vector2 to_mouse = Vector2Subtract(mouse_world, pos);
        if (Vector2LengthSqr(to_mouse) > 1.0f) {
            p.facing = Vector2Normalize(to_mouse);
        }
    }
}

void PlayerShoot(entt::registry& registry, float delta_time, const GameSettings& settings) {
    auto view = registry.view<PlayerComponent>();
    for (auto e : view) {
        PlayerComponent& p = registry.get<PlayerComponent>(e);
        if (p.is_dead || p.player_class != ARCHER) continue; // Only allow shooting for living Archer
        Vector2 pos = registry.get<TransformComponent>(e).position;

        p.shoot_timer -= delta_time;

        if (BindDown(settings.keys[ACTION_ATTACK]) && p.shoot_timer <= 0.0f) {
            for (int i = 0; i < p.projectile_count; i++) {
                float offset = (i - (p.projectile_count - 1) / 2.0f) * SPREAD_ANGLE;
                Vector2 direction = Vector2Rotate(p.facing, offset);
                Vector2 start = Vector2Add(pos, Vector2Scale(direction, PLAYER_RADIUS + BULLET_RADIUS));
                entt::entity arrow = SpawnBullet(registry, start, direction, p.damage);
                if (p.has_ricochet) {
                    registry.emplace<RicochetComponent>(arrow);
                    registry.get<SelfDestructComponent>(arrow).time_left = RICOCHET_LIFETIME;
                }
            }
            p.shoot_timer = p.attack_cooldown;
            p.just_attacked = true;
            audio.play(audio.player_attack);
        }
    }
}

//Melee attack for Knight class
Vector2 GetMeleeCenter(Vector2 player_pos, Vector2 facing) {
    return Vector2Add(player_pos, Vector2Scale(facing, MELEE_RANGE));
}

bool FindNearestEnemyPos(entt::registry& registry, Vector2 from, Vector2& result) {
    bool found = false;
    float best_distance = 0.0f;

    auto enemies = registry.view<EnemyComponent, TransformComponent>();
    for (auto e : enemies) {
        if (registry.all_of<DestroyComponent>(e)) continue;
        Vector2 pos = registry.get<TransformComponent>(e).position;
        float d = Vector2Distance(from, pos);
        if (!found || d < best_distance) {
            found = true;
            best_distance = d;
            result = pos;
        }
    }
    return found;
}

void PlayerMelee(entt::registry& registry, float delta_time, const GameSettings& settings) {
    auto players = registry.view<PlayerComponent, TransformComponent>();
    auto enemies = registry.view<EnemyComponent, TransformComponent, HealthComponent, CircleComponent>();
    auto enemy_bullets = registry.view<EnemyBulletComponent, TransformComponent, CircleComponent>();
    

    for (auto p : players) {
        PlayerComponent& player = registry.get<PlayerComponent>(p);
        if (player.is_dead || player.player_class != KNIGHT) continue;

        player.shoot_timer -= delta_time;
        if (!BindDown(settings.keys[ACTION_ATTACK]) || player.shoot_timer > 0.0f) continue;

        player.shoot_timer = player.attack_cooldown;
        player.just_attacked = true;
        audio.play(audio.player_attack);

        Vector2 center = GetMeleeCenter(registry.get<TransformComponent>(p).position, player.facing);

        for (auto e : enemies) {
            if (registry.all_of<DestroyComponent>(e) || registry.get<EnemyComponent>(e).is_dead) continue;
            
            Vector2 enemy_pos = registry.get<TransformComponent>(e).position;
            float e_radius = registry.get<CircleComponent>(e).radius;

            if(CheckCollisionCircles(center, player.melee_radius, enemy_pos, e_radius)) {
                HurtEnemy(registry, e, player.damage);
            }
        }
        if (player.has_deflect) {
            std::vector<entt::entity> to_deflect;
            for (auto b : enemy_bullets) {
                Vector2 b_pos = registry.get<TransformComponent>(b).position;
                float b_radius = registry.get<CircleComponent>(b).radius;
                if (CheckCollisionCircles(center, player.melee_radius, b_pos, b_radius)) {
                    to_deflect.push_back(b);
                }
            }

            for (auto b : to_deflect) {
                Vector2 b_pos = registry.get<TransformComponent>(b).position;
                Vector2 direction = player.facing;
                Vector2 target;
                if (FindNearestEnemyPos(registry, b_pos, target)) {
                    direction = Vector2Normalize(Vector2Subtract(target, b_pos));
                }

                registry.remove<EnemyBulletComponent>(b);
                if (registry.all_of<CurveComponent>(b)) registry.remove<CurveComponent>(b);
                registry.emplace<BulletComponent>(b, player.damage);
                registry.get<VelocityComponent>(b).velocity = Vector2Scale(direction, BULLET_SPEED);
                registry.get<SelfDestructComponent>(b).time_left = BULLET_LIFETIME;
            }
        }
    }
}

void DrawMeleeHitbox(entt::registry& registry) {
    auto view = registry.view<PlayerComponent, TransformComponent, AnimationComponent>();
    for (auto e : view) {
        const PlayerComponent& p = registry.get<PlayerComponent>(e);
        const AnimationComponent& anim = registry.get<AnimationComponent>(e);
        if (p.player_class != KNIGHT || anim.state != AnimState::ATTACK01 || p.melee_radius <= MELEE_RADIUS) continue;
        Vector2 center = GetMeleeCenter(registry.get<TransformComponent>(e).position, p.facing);
        float angle = atan2f(p.facing.y, p.facing.x) * RAD2DEG;
        DrawRing(center, p.melee_radius - 10.0f, p.melee_radius, angle - 75.0f, angle + 75.0f, 20, Fade(WHITE, 0.7f));
    }
}


void CircleMovement(entt::registry& registry, float delta_time) {
    auto view = registry.view<TransformComponent, VelocityComponent>();
    for (auto e : view) {
        auto& t = registry.get<TransformComponent>(e);
        auto& v = registry.get<VelocityComponent>(e);
        t.position = Vector2Add(t.position, Vector2Scale(v.velocity, delta_time));
    }
}

void ResolveArenaCollisions(entt::registry& registry, const ArenaMap& map) {
    auto view = registry.view<TransformComponent, CircleComponent>(entt::exclude<BulletComponent, EnemyBulletComponent, SpeedPowerupComponent>);
    for (auto e : view) {
        auto& t = registry.get<TransformComponent>(e);
        float r = registry.get<CircleComponent>(e).radius;
        ResolveCircleMapCollision(map, t.position, r, WINDOW_WIDTH, WINDOW_HEIGHT);
    }
}

void ReflectOffMap(const ArenaMap& map, Vector2& pos, Vector2& vel, float radius) {
    for (const Rectangle& wall : map.walls) {
        float cx = Clamp(pos.x, wall.x, wall.x + wall.width);
        float cy = Clamp(pos.y, wall.y, wall.y + wall.height);
        float dx = pos.x - cx;
        float dy = pos.y - cy;
        float dist_sq = dx * dx + dy * dy;
        if (dist_sq >= radius * radius) continue;   // not touching this wall

        Vector2 normal;
        if (dist_sq > 0.0001f) {
            float dist = sqrtf(dist_sq);
            normal = { dx / dist, dy / dist };
            pos.x += normal.x * (radius - dist);
            pos.y += normal.y * (radius - dist);
        } else {
            float d_left = pos.x - wall.x;
            float d_right = wall.x + wall.width - pos.x;
            float d_top = pos.y - wall.y;
            float d_bottom = wall.y + wall.height - pos.y;
            float nearest = std::min(std::min(d_left, d_right), std::min(d_top, d_bottom));

            if (nearest == d_left)       { normal = { -1.0f, 0.0f }; pos.x = wall.x - radius; }
            else if (nearest == d_right) { normal = { 1.0f, 0.0f };  pos.x = wall.x + wall.width + radius; }
            else if (nearest == d_top)   { normal = { 0.0f, -1.0f }; pos.y = wall.y - radius; }
            else                         { normal = { 0.0f, 1.0f };  pos.y = wall.y + wall.height + radius; }
        }

        float velocity_along_normal = Vector2DotProduct(vel, normal);
        if (velocity_along_normal < 0.0f) {
            vel = Vector2Subtract(vel, Vector2Scale(normal, (1.0f + RICOCHET_WALL_ELASTICITY) * velocity_along_normal));
        }
    }
}

void DestroyBulletsOnWalls(entt::registry& registry, const ArenaMap& map) {
    if (!map.loaded) return;

    auto player_bullets = registry.view<BulletComponent, TransformComponent, CircleComponent>();
    for (auto b : player_bullets) {
        TransformComponent& t = registry.get<TransformComponent>(b);
        float r = registry.get<CircleComponent>(b).radius;
        if (CollidesWithMap(map, t.position, r, WINDOW_WIDTH, WINDOW_HEIGHT)) {
            if (registry.all_of<RicochetComponent>(b)) {
                ReflectOffMap(map, t.position, registry.get<VelocityComponent>(b).velocity, r);
            } else {
                registry.emplace_or_replace<DestroyComponent>(b);
            }
        }
    }

    auto enemy_bullets = registry.view<EnemyBulletComponent, TransformComponent, CircleComponent>();
    for (auto b : enemy_bullets) {
        Vector2 pos = registry.get<TransformComponent>(b).position;
        float r = registry.get<CircleComponent>(b).radius;
        if (CollidesWithMap(map, pos, r, WINDOW_WIDTH, WINDOW_HEIGHT)) {
            registry.emplace_or_replace<DestroyComponent>(b);
        }
    }
}

void DrawCircles(entt::registry& registry) {
    auto view = registry.view<TransformComponent, CircleComponent, ColorComponent>(entt::exclude<SpeedPowerupComponent, AnimationComponent, BulletComponent>);
    for (auto e : view) {
        DrawCircleV(registry.get<TransformComponent>(e).position, registry.get<CircleComponent>(e).radius, registry.get<ColorComponent>(e).color);
    }
}

void DrawBullets(entt::registry& registry, const SpriteAssetBank& bank) {
    auto view = registry.view<BulletComponent, TransformComponent, VelocityComponent, CircleComponent, ColorComponent>();
    for (auto e : view) {
        const BulletComponent& bullet = registry.get<BulletComponent>(e);
        Vector2 pos = registry.get<TransformComponent>(e).position;
        Vector2 vel = registry.get<VelocityComponent>(e).velocity;
        float r = registry.get<CircleComponent>(e).radius;
        Color color = registry.get<ColorComponent>(e).color;

        const ProjectileSprite& proj = bank.GetProjectile(bullet.sprite);
        if (proj.loaded && proj.tex.id != 0) {
            float angle = atan2f(vel.y, vel.x) * RAD2DEG;
            Rectangle src{ 0.0f, 0.0f, (float)proj.frameWidth, (float)proj.frameHeight };
            float draw_w = (float)proj.frameWidth * ARROW_SCALE;
            float draw_h = (float)proj.frameHeight * ARROW_SCALE;
            Rectangle dst{ pos.x, pos.y, draw_w, draw_h };
            Vector2 origin{ draw_w * 0.5f, draw_h * 0.5f };
            DrawTexturePro(proj.tex, src, dst, origin, angle, WHITE);
        } else {
            DrawCircleV(pos, r, color);
        }
    }
}

int ClassSelectInput() {
    if (IsKeyPressed(KEY_ONE)) return KNIGHT;
    if (IsKeyPressed(KEY_TWO)) return ARCHER;
    return -1;
}

void DrawPixelButton(Rectangle rect, const char* label, int fontSize, bool hovered, bool pressed) {
    int x = (int)rect.x;
    int y = (int)rect.y + (pressed ? 2 : 0);
    int w = (int)rect.width;
    int h = (int)rect.height;
    int p = 4;

    DrawRectangle(x + 4 * p, y,         w - 8 * p, h,         BLACK);
    DrawRectangle(x + 2 * p, y + p,     w - 4 * p, h - 2 * p, BLACK);
    DrawRectangle(x + p,     y + 2 * p, w - 2 * p, h - 4 * p, BLACK);
    DrawRectangle(x,         y + 3 * p, w,         h - 6 * p, BLACK);

    Color fill = hovered ? Color{ 232, 232, 232, 255 } : Color{ 200, 200, 200, 255 };
    DrawRectangle(x + 4 * p, y + p,     w - 8 * p, h - 2 * p, fill);
    DrawRectangle(x + 2 * p, y + 2 * p, w - 4 * p, h - 4 * p, fill);
    DrawRectangle(x + p,     y + 3 * p, w - 2 * p, h - 6 * p, fill);

    Color highlight = pressed ? Color{ 150, 150, 150, 255 } : Color{ 245, 245, 245, 255 };
    Color shadow    = pressed ? Color{ 235, 235, 235, 255 } : Color{ 140, 140, 140, 255 };
    DrawRectangle(x + 4 * p, y + p,         w - 8 * p, p, highlight);
    DrawRectangle(x + 4 * p, y + h - 2 * p, w - 8 * p, p, shadow);

    int textW = MeasureText(label, fontSize);
    DrawText(label, x + (w - textW) / 2, y + (h - fontSize) / 2, fontSize, BLACK);
}

bool MenuButton(Rectangle rect, const char* label, int fontSize, bool enabled = true) {
    Vector2 mouse = GetMousePosition();
    Vector2 prev_mouse = Vector2Subtract(mouse, GetMouseDelta());
    bool hovered = enabled && CheckCollisionPointRec(mouse, rect);
    bool was_hovered = enabled && CheckCollisionPointRec(prev_mouse, rect);
    bool pressed = hovered && IsMouseButtonDown(MOUSE_BUTTON_LEFT);
    bool clicked = hovered && IsMouseButtonReleased(MOUSE_BUTTON_LEFT);

    if(hovered && !was_hovered){
        audio.play(ui_hover);
    }

    if (clicked) {
        audio.play(ui_click);
    }

    DrawPixelButton(rect, label, fontSize, hovered, pressed);
    return clicked;
}

void DrawPixelPanel(Rectangle rect) {
    int x = (int)rect.x;
    int y = (int)rect.y;
    int w = (int)rect.width;
    int h = (int)rect.height;
    int p = 4;
    DrawRectangle(x, y, w, h, BLACK);
    DrawRectangle(x + p, y + p, w - 2 * p, h - 2 * p, Color{ 200, 200, 200, 255 });
    DrawRectangle(x + p, y + p, w - 2 * p, p, Color{ 245, 245, 245, 255 });
    DrawRectangle(x + p, y + h - 2 * p, w - 2 * p, p, Color{ 140, 140, 140, 255 });
}

void DrawMenuBackground(const Texture2D& bg) {
    if (bg.id != 0) {
        float scale = WINDOW_WIDTH * 1.06f / (float)bg.width;
        float dw = (float)bg.width * scale;
        float dh = (float)bg.height * scale;
        Rectangle src{ 0.0f, 0.0f, (float)bg.width, (float)bg.height };
        Rectangle dst{ (WINDOW_WIDTH - dw) / 2.0f, -WINDOW_HEIGHT * 0.06f, dw, dh };
        DrawTexturePro(bg, src, dst, Vector2{ 0.0f, 0.0f }, 0.0f, WHITE);
    } else {
        ClearBackground(Color{ 30, 30, 46, 255 });
    }
}

void DrawCenteredTitle(const char* text, int y, int size) {
    int x = (WINDOW_WIDTH - MeasureText(text, size)) / 2;
    DrawText(text, x + 4, y + 4, size, Color{ 0, 0, 0, 120 });
    DrawText(text, x, y, size, WHITE);
}

GameState DrawMainMenu(const Texture2D& bg, bool& quit) {
    DrawMenuBackground(bg);
    DrawCenteredTitle("DUNGEON ARENA", 190, 80);

    const float btnW = 310.0f;
    const float btnH = 60.0f;
    const float btnX = (WINDOW_WIDTH - btnW) / 2.0f;

    GameState next = STATE_MAIN_MENU;
    if (MenuButton(Rectangle{ btnX, 325.0f, btnW, btnH }, "START", 36)) {
        next = STATE_CLASS_SELECT;
    }
    if (MenuButton(Rectangle{ btnX, 415.0f, btnW, btnH }, "LEADERBOARD", 28)) {
        next = STATE_LEADERBOARD;
    }
    if (MenuButton(Rectangle{ btnX, 495.0f, btnW, btnH }, "OPTIONS", 36)) {
        next = STATE_OPTIONS;
    }
    if (MenuButton(Rectangle{ btnX, 575.0f, btnW, btnH }, "EXIT", 36)) {
        quit = true;
    }
    return next;
}

float VolumeSlider(Rectangle bounds, float value, bool& dragging, bool enabled) {
    Vector2 mouse = GetMousePosition();
    Rectangle hit{ bounds.x, bounds.y - 8.0f, bounds.width, bounds.height + 16.0f };

    if (!enabled) {
        dragging = false;
    } else {
        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && CheckCollisionPointRec(mouse, hit)) {
            dragging = true;
        }
        if (dragging) {
            if (IsMouseButtonDown(MOUSE_BUTTON_LEFT)) {
                value = Clamp((mouse.x - bounds.x) / bounds.width, 0.0f, 1.0f);
            }
            if (IsMouseButtonReleased(MOUSE_BUTTON_LEFT)) {
                dragging = false;
                if (IsSoundValid(ui_click)) PlaySound(ui_click);
            }
        }
    }

    DrawRectangleRec(bounds, Color{ 55, 55, 55, 255 });
    int fill_w = (int)roundf((bounds.width - 4.0f) * value);
    if (fill_w > 0) {
        DrawRectangle((int)bounds.x + 2, (int)bounds.y + 2, fill_w, (int)bounds.height - 4, Color{ 200, 200, 200, 255 });
    }
    DrawRectangleLinesEx(bounds, 2.0f, BLACK);

    int knob_w = 14;
    int knob_h = (int)bounds.height + 12;
    int knob_x = (int)(bounds.x + value * bounds.width) - knob_w / 2;
    int knob_y = (int)bounds.y - 6;
    DrawRectangle(knob_x, knob_y, knob_w, knob_h, Color{ 225, 225, 225, 255 });
    DrawRectangleLines(knob_x, knob_y, knob_w, knob_h, BLACK);

    return value;
}

bool DrawOptionsScreen(const Texture2D& bg, GameSettings& settings, OptionsUI& ui) {
    DrawMenuBackground(bg);
    DrawRectangle(0, 0, WINDOW_WIDTH, WINDOW_HEIGHT, Color{ 0, 0, 0, 110 });
    DrawCenteredTitle("OPTIONS", 50, 64);

    bool interact = !ui.confirm_reset && (ui.waiting_action == -1);

    DrawText("MASTER VOLUME", 340, 170, 28, WHITE);
    float new_vol = VolumeSlider(Rectangle{ 600.0f, 172.0f, 340.0f, 24.0f }, settings.volume, ui.dragging_volume, interact);
    if (new_vol != settings.volume) {
        settings.volume = new_vol;
        SetMasterVolume(settings.volume);
    }
    DrawText(TextFormat("%d%%", (int)roundf(settings.volume * 100.0f)), 960, 170, 28, WHITE);

    DrawCenteredTitle("KEYBINDS", 235, 32);

    bool started_waiting = false;
    bool was_waiting = (ui.waiting_action != -1);

    for (int i = 0; i < ACTION_COUNT; i++) {
        int y = 290 + i * 56;
        DrawText(ACTION_NAMES[i], 360, y + 10, 26, WHITE);

        const char* key_label = (ui.waiting_action == i) ? "WAITING..." : KeyName(settings.keys[i]);
        if (MenuButton(Rectangle{ 600.0f, (float)y, 240.0f, 46.0f }, key_label, 24, interact)) {
            ui.waiting_action = i;
            ui.pending_mouse = -1;
            started_waiting = true;
            while (GetKeyPressed() != 0) {}
        }

        if (MenuButton(Rectangle{ 860.0f, (float)y, 140.0f, 46.0f }, "CLEAR", 22, interact)) {
            settings.keys[i] = KEY_NULL;
        }
    }

    if (ui.waiting_action != -1) {
        const char* wait_msg = "Press a key or mouse button, ESC to cancel";
        DrawText(wait_msg, (WINDOW_WIDTH - MeasureText(wait_msg, 20)) / 2, 572, 20, YELLOW);

        if (!started_waiting) {
            int k = GetKeyPressed();
            if (k == KEY_ESCAPE) {
                ui.waiting_action = -1;
                ui.pending_mouse = -1;
            } else if (k != 0) {
                for (int j = 0; j < ACTION_COUNT; j++) {
                    if (j != ui.waiting_action && settings.keys[j] == k) {
                        settings.keys[j] = KEY_NULL;
                    }
                }
                settings.keys[ui.waiting_action] = k;
                ui.waiting_action = -1;
                ui.pending_mouse = -1;
            } else if (ui.pending_mouse == -1) {
                for (int mb = MOUSE_BUTTON_LEFT; mb <= MOUSE_BUTTON_BACK; mb++) {
                    if (IsMouseButtonPressed(mb)) {
                        ui.pending_mouse = mb;
                        break;
                    }
                }
            } else if (IsMouseButtonReleased(ui.pending_mouse)) {
                int encoded = EncodeMouseBind(ui.pending_mouse);
                for (int j = 0; j < ACTION_COUNT; j++) {
                    if (j != ui.waiting_action && settings.keys[j] == encoded) {
                        settings.keys[j] = KEY_NULL;
                    }
                }
                settings.keys[ui.waiting_action] = encoded;
                if (IsSoundValid(ui_click)) PlaySound(ui_click);
                ui.waiting_action = -1;
                ui.pending_mouse = -1;
            }
        }
    } else {
        auto key_label = [](int k) -> std::string {
            const char* s = KeyName(k);
            return (s[0] == '\0') ? "-" : s;
        };
        std::string hint = "Move: " + key_label(settings.keys[ACTION_UP]) + " "
            + key_label(settings.keys[ACTION_LEFT]) + " "
            + key_label(settings.keys[ACTION_DOWN]) + " "
            + key_label(settings.keys[ACTION_RIGHT])
            + "   Aim: Mouse   Attack: " + key_label(settings.keys[ACTION_ATTACK])
            + "   Pause: ESC";
        DrawText(hint.c_str(), (WINDOW_WIDTH - MeasureText(hint.c_str(), 20)) / 2, 572, 20, LIGHTGRAY);
    }

    if (MenuButton(Rectangle{ 330.0f, 610.0f, 280.0f, 60.0f }, "DEFAULT", 32, interact)) {
        ui.confirm_reset = true;
    }

    bool leave = false;
    if (MenuButton(Rectangle{ 670.0f, 610.0f, 280.0f, 60.0f }, "BACK", 36, interact)) {
        leave = true;
    }

    if (!was_waiting && ui.waiting_action == -1 && IsKeyPressed(KEY_ESCAPE)) {
        if (ui.confirm_reset) ui.confirm_reset = false;
        else leave = true;
    }

    if (ui.confirm_reset) {
        DrawRectangle(0, 0, WINDOW_WIDTH, WINDOW_HEIGHT, Color{ 0, 0, 0, 150 });
        DrawPixelPanel(Rectangle{ 380.0f, 250.0f, 520.0f, 220.0f });

        const char* q = "Reset keybinds to default?";
        DrawText(q, (WINDOW_WIDTH - MeasureText(q, 28)) / 2, 290, 28, BLACK);
        const char* sub = "This cannot be undone.";
        DrawText(sub, (WINDOW_WIDTH - MeasureText(sub, 20)) / 2, 330, 20, DARKGRAY);

        if (MenuButton(Rectangle{ 440.0f, 390.0f, 180.0f, 56.0f }, "YES", 30)) {
            for (int i = 0; i < ACTION_COUNT; i++) {
                settings.keys[i] = DEFAULT_KEYS[i];
            }
            ui.confirm_reset = false;
        }
        if (MenuButton(Rectangle{ 660.0f, 390.0f, 180.0f, 56.0f }, "NO", 30)) {
            ui.confirm_reset = false;
        }
    }

    return leave;
}

bool DrawLeaderboardScreen(const Texture2D& bg, const Texture2D& icon, const std::vector<LeaderboardEntry>& board) {
    DrawMenuBackground(bg);
    DrawRectangle(0, 0, WINDOW_WIDTH, WINDOW_HEIGHT, Color{ 0, 0, 0, 110 });
    DrawCenteredTitle("LEADERBOARD", 50, 64);

    DrawRectangle(190, 140, 900, 420, Color{ 0, 0, 0, 120 });

    Color hdr_col{ 255, 203, 0, 255 };
    DrawText("RANK", 240, 160, 24, hdr_col);
    DrawText("NAME", 340, 160, 24, hdr_col);
    DrawText("CLASS", 620, 160, 24, hdr_col);
    DrawText("WAVE", 760, 160, 24, hdr_col);
    DrawText("TIME", 860, 160, 24, hdr_col);
    int score_hdr_w = MeasureText("SCORE", 24);
    DrawText("SCORE", 1060 - score_hdr_w, 160, 24, hdr_col);

    if (board.empty()) {
        const char* empty_msg = "No runs yet. Play a game to set a record!";
        DrawText(empty_msg, (WINDOW_WIDTH - MeasureText(empty_msg, 26)) / 2, 330, 26, WHITE);
    } else {
        for (int i = 0; i < (int)board.size() && i < LEADERBOARD_MAX; i++) {
            const LeaderboardEntry& e = board[i];
            int y = 200 + i * 34;

            Color row_col = WHITE;
            if (i == 0) row_col = GOLD;
            else if (i == 1) row_col = LIGHTGRAY;
            else if (i == 2) row_col = Color{ 205, 127, 50, 255 };

            if (i == 0 && icon.id != 0) {
                Rectangle src{ 0.0f, 0.0f, (float)icon.width, (float)icon.height };
                Rectangle dst{ 200.0f, (float)(y - 4), 28.0f, 28.0f };
                DrawTexturePro(icon, src, dst, Vector2{ 0.0f, 0.0f }, 0.0f, WHITE);
            }

            DrawText(TextFormat("#%d", i + 1), 240, y, 24, row_col);
            DrawText(e.name.c_str(), 340, y, 24, row_col);

            int cls = (e.player_class >= 0 && e.player_class <= 1) ? e.player_class : 0;
            DrawText(CLASS_STATS[cls].name, 620, y, 24, row_col);
            DrawText(TextFormat("%d", e.wave), 760, y, 24, row_col);

            int total_secs = std::max(0, (int)e.seconds);
            DrawText(TextFormat("%02d:%02d", total_secs / 60, total_secs % 60), 860, y, 24, row_col);

            const char* score_str = TextFormat("%06d", std::max(0, e.score));
            int sw = MeasureText(score_str, 24);
            DrawText(score_str, 1060 - sw, y, 24, row_col);
        }
    }

    bool back = MenuButton(Rectangle{ 485.0f, 600.0f, 310.0f, 60.0f }, "BACK", 36);
    return back || IsKeyPressed(KEY_ESCAPE);
}

void DrawClassSelect(const PlayerHud& hud, const Texture2D& bg) {
    DrawMenuBackground(bg);
    DrawCenteredTitle("CHOOSE YOUR CLASS", 70, 48);

    const int card_width = 400;
    const int card_height = 380;
    const int gap = 60;
    int start_x = (WINDOW_WIDTH - (2 * card_width + gap)) / 2;
    int y = 170;

    for (int i = 0; i < 2; i++) {
        const ClassStats& c = CLASS_STATS[i];
        int x = start_x + i * (card_width + gap);

        DrawRectangle(x, y, card_width, card_height, Color{ 235, 235, 235, 230 });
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
    DrawText(hint, (WINDOW_WIDTH - MeasureText(hint, 22)) / 2, 590, 22, WHITE);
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
    auto view = registry.view<HealthComponent, TransformComponent, CircleComponent>(entt::exclude<PlayerComponent>);
    for (auto e : view) {
        if (registry.all_of<EnemyComponent>(e) && registry.get<EnemyComponent>(e).is_dead) continue;
        const HealthComponent& health = registry.get<HealthComponent>(e);
        Vector2 pos = registry.get<TransformComponent>(e).position;
        float r = registry.get<CircleComponent>(e).radius;

        int w = (int)std::max(30.0f, r * 2.0f);
        int h = 6;
        int x = (int)(pos.x - w / 2.0f);
        int y = (int)(pos.y - r - 12.0f);

        float ratio = (health.max_hp > 0) ? Clamp((float)health.hp / (float)health.max_hp, 0.0f, 1.0f) : 0.0f;
        int fill_w = (int)roundf(w * ratio);

        DrawRectangle(x, y, w, h, Color{ 55, 55, 55, 255 });
        if (fill_w > 0) {
            DrawRectangle(x, y, fill_w, h, RED);
        }
        DrawRectangleLines(x, y, w, h, BLACK);
    }
}

void DrawSprites(entt::registry& registry, const SpriteAssetBank& bank) {
    auto view = registry.view<AnimationComponent, TransformComponent>();
    std::vector<entt::entity> entities;
    for (auto e : view) {
        entities.push_back(e);
    }
    std::sort(entities.begin(), entities.end(), [&](entt::entity a, entt::entity b) {
        return registry.get<TransformComponent>(a).position.y < registry.get<TransformComponent>(b).position.y;
    });

    for (auto e : entities) {
        const AnimationComponent& anim = registry.get<AnimationComponent>(e);
        Vector2 pos = registry.get<TransformComponent>(e).position;

        const AnimStrip& strip = bank.GetCharacter(anim.character).Get(anim.state);
        if (!strip.loaded) continue;

        int frame = anim.frame % strip.frameCount;
        float cell = (float)strip.frameSize;
        float size = cell * anim.scale;

        Rectangle src = { frame * cell, 0.0f, anim.facing_left ? -cell : cell, cell };
        Rectangle dst = { pos.x, pos.y, size, size };
        Vector2 origin = { size / 2.0f, size / 2.0f }; //center sprite

        DrawTexturePro(strip.tex,src,dst,origin,0.0f,WHITE);
    }
}

void StartStage(entt::registry& registry, StageState& stage, const ArenaMap& map, const Camera2D& camera) {
    stage.spawn_queue.clear();
    stage.spawn_timer = 0.0f;

    int powerup_count = stage.number - 1;
    if (powerup_count > 0) {
        float pad = 60.0f;
        float usable_w = std::max(40.0f, map.floor_bounds.width - pad * 2.0f);
        float min_y = map.floor_bounds.y + pad;
        float max_y = std::max(min_y, map.floor_bounds.y + map.floor_bounds.height - pad);
        float strip_width = usable_w / powerup_count;
        for (int i = 0; i < powerup_count; i++) {
            float x = map.floor_bounds.x + pad + strip_width * i + RandomFloat(0.0f, strip_width);
            float y = RandomFloat(min_y, max_y);
            SpawnSpeedPowerup(registry, Vector2{ x, y });
        }
    }

    if (stage.number == BOSS_STAGE) {
        for (int i = 0; i < BOSS_COUNT; i++) {
            SpawnBoss(registry, FindOffscreenSpawnPos(map, camera, BOSS_RADIUS));
        }
    }

    const StageInfo& info = (stage.number == BOSS_STAGE) ? BOSS_STAGE_MOBS : STAGES[stage.number - 1];
    for (int i = 0; i < info.chasers; i++)   stage.spawn_queue.push_back(ENEMY_CHASER);
    for (int i = 0; i < info.splitters; i++) stage.spawn_queue.push_back(ENEMY_SPLITTER);
    for (int i = 0; i < info.wizards; i++)   stage.spawn_queue.push_back(ENEMY_WIZARD);

    for (int i = (int)stage.spawn_queue.size() - 1; i > 0; i--) {
        int j = GetRandomValue(0, i);
        std::swap(stage.spawn_queue[i], stage.spawn_queue[j]);
    }
}

void UpdateStage(entt::registry& registry, StageState& stage, const ArenaMap& map, const Camera2D& camera, float delta_time) {
    if (stage.won || stage.upgrade_pending) return;

    if (stage.break_timer > 0.0f) {
        stage.break_timer -= delta_time;
        if (stage.break_timer <= 0.0f) {
            stage.number++;
            StartStage(registry, stage, map, camera);
        }
        return;
    }

    if (!stage.spawn_queue.empty()) {
        stage.spawn_timer += delta_time;
        if (stage.spawn_timer >= STAGE_SPAWN_INTERVAL) {
            stage.spawn_timer = 0.0f;

            int type = stage.spawn_queue.back();
            stage.spawn_queue.pop_back();

            float spawn_r = CHASER_RADIUS;
            if (type == ENEMY_SPLITTER) spawn_r = SPLITTER_RADIUS;
            else if (type == ENEMY_WIZARD) spawn_r = WIZARD_RADIUS;

            Vector2 pos = FindOffscreenSpawnPos(map, camera, spawn_r);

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
            stage.upgrade_pending = true;
        }
    }
}

void DrawStageInfo(const StageState& stage) {
    if (stage.number == BOSS_STAGE) {
        const char* bossText = "BOSS STAGE";
        int bx = (WINDOW_WIDTH - MeasureText(bossText, 20)) / 2;
        DrawText(bossText, bx + 2, 70, 20, BLACK);
        DrawText(bossText, bx, 68, 20, ORANGE);
    }

    if (stage.break_timer > 0.0f) {
        const char* text = "STAGE CLEARED";
        int tx = (WINDOW_WIDTH - MeasureText(text, 60)) / 2;
        int ty = WINDOW_HEIGHT / 2 - 30;
        DrawText(text, tx + 2, ty + 2, 60, BLACK);
        DrawText(text, tx, ty, 60, GREEN);
    }

    if (stage.won) {
        const char* text = "YOU WIN";
        int tx = (WINDOW_WIDTH - MeasureText(text, 60)) / 2;
        int ty = WINDOW_HEIGHT / 2 - 30;
        DrawText(text, tx + 2, ty + 2, 60, BLACK);
        DrawText(text, tx, ty, 60, GREEN);
    }
}

void ChaserMovement(entt::registry& registry) {
    auto chasers = registry.view<ChaserComponent, TransformComponent, VelocityComponent>();

    for (auto c : chasers) {
        TransformComponent& t = registry.get<TransformComponent>(c);
        VelocityComponent& v = registry.get<VelocityComponent>(c);
        ChaserComponent& chaser = registry.get<ChaserComponent>(c);

        if (registry.all_of<EnemyComponent>(c) && registry.get<EnemyComponent>(c).is_dead) {
            v.velocity = Vector2Zero();
            continue;
        }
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
        if (registry.all_of<EnemyComponent>(w) && registry.get<EnemyComponent>(w).is_dead) {
            v.velocity = Vector2Zero();
            continue;
        }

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
        if (registry.all_of<EnemyComponent>(w) && registry.get<EnemyComponent>(w).is_dead) continue;

        WizardComponent& wizard = registry.get<WizardComponent>(w);
        wizard.shoot_timer -= delta_time;
        if (wizard.shoot_timer > 0.0f) continue;

        Vector2 pos = registry.get<TransformComponent>(w).position;
        Vector2 target;
        if (!FindNearestPlayer(registry, pos, target)) continue;

        Vector2 direction = Vector2Normalize(Vector2Subtract(target, pos));
        Vector2 start = Vector2Add(pos, Vector2Scale(direction, WIZARD_RADIUS + WIZARD_BULLET_RADIUS));
        SpawnEnemyBullet(registry, start, direction);

        if (registry.all_of<EnemyComponent>(w)) {
            registry.get<EnemyComponent>(w).just_attacked = true;
        }

        wizard.shoot_timer = WIZARD_SHOOT_COOLDOWN;
    }
}

void BossShoot(entt::registry& registry, float delta_time) {
    auto bosses = registry.view<BigWizardComponent>();

    for (auto b : bosses) {
        BigWizardComponent& boss = registry.get<BigWizardComponent>(b);
        boss.shoot_timer -= delta_time;
        if (boss.shoot_timer > 0.0f) continue;

        Vector2 pos = registry.get<TransformComponent>(b).position;   // copied, we create entities below

        for (int i = 0; i < BOSS_BULLET_COUNT; i++) {
            float angle = boss.spin_offset + (2.0f * PI * i) / BOSS_BULLET_COUNT;
            Vector2 direction = { cosf(angle), sinf(angle) };
            Vector2 start = Vector2Add(pos, Vector2Scale(direction, BOSS_RADIUS + WIZARD_BULLET_RADIUS));

            entt::entity bullet = SpawnEnemyBullet(registry, start, direction);
            registry.emplace<CurveComponent>(bullet, BOSS_BULLET_TURN_SPEED);
        }

        boss.spin_offset += BOSS_SPIN_STEP;
        boss.shoot_timer = BOSS_SHOOT_COOLDOWN;
    }
}

void CurveBullets(entt::registry& registry, float delta_time) {
    auto view = registry.view<CurveComponent, VelocityComponent>();
    for (auto e : view) {
        float turn = registry.get<CurveComponent>(e).turn_speed * delta_time;
        VelocityComponent& v = registry.get<VelocityComponent>(e);
        v.velocity = Vector2Rotate(v.velocity, turn);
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
            if (registry.get<EnemyComponent>(e).is_dead) continue;
            Vector2 e_pos = registry.get<TransformComponent>(e).position;
            float e_radius = registry.get<CircleComponent>(e).radius;

            if (CheckCollisionCircles(b_pos, b_radius, e_pos, e_radius)) {
                HurtEnemy(registry, e, bullet.damage);
                registry.emplace_or_replace<DestroyComponent>(b);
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
            EnemyComponent& enemy = registry.get<EnemyComponent>(e);
            if (enemy.is_dead) continue;

            Vector2 e_pos = registry.get<TransformComponent>(e).position;
            float e_radius = registry.get<CircleComponent>(e).radius;

            if (CheckCollisionCircles(p_pos, p_radius, e_pos, e_radius)) {
                if (HurtPlayer(registry, p, 1)) {
                    enemy.just_attacked = true;
                }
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

void ClearAllBullets(entt::registry& registry) {
    auto player_bullets = registry.view<BulletComponent>();
    for (auto e : player_bullets) {
        registry.emplace_or_replace<DestroyComponent>(e);
    }

    auto enemy_bullets = registry.view<EnemyBulletComponent>();
    for (auto e : enemy_bullets) {
        registry.emplace_or_replace<DestroyComponent>(e);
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
        const HealthComponent& health = registry.get<HealthComponent>(p);
        hud.state.hp = static_cast<float>(health.hp);
        hud.state.maxHp = static_cast<float>(health.max_hp);

        if (registry.all_of<ArmorComponent>(p)) {
            const ArmorComponent& armor = registry.get<ArmorComponent>(p);
            hud.state.armor = static_cast<float>(armor.armor);
            hud.state.maxArmor = static_cast<float>(armor.max_armor);
        }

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
        hud.state.armor = 0.0f;
        hud.RemoveStatusEffect("speed_buff");
    }
}

bool IsPlayerAlive(entt::registry& registry) {
    auto view = registry.view<PlayerComponent>();
    for (auto e : view) {
        if (!registry.get<PlayerComponent>(e).is_dead) return true;
    }
    return false;
}

void DrawGameScene(entt::registry& registry, const SpriteAssetBank& sprites, const StageState& stage, const PlayerHud& hud, const ArenaMap& arena, const Camera2D& camera) {
    ClearBackground(ARENA_VOID_COLOR);
    BeginMode2D(camera);
    DrawArenaMap(arena, camera, WINDOW_WIDTH, WINDOW_HEIGHT);
    DrawCircles(registry);
    DrawBullets(registry, sprites);
    DrawPowerups(registry);
    DrawSprites(registry, sprites);
    DrawMeleeHitbox(registry);
    DrawHealth(registry);
    EndMode2D();

    DrawStageInfo(stage);
    hud.Draw(WINDOW_WIDTH, WINDOW_HEIGHT);
}

GameState DrawPauseMenu(entt::registry& registry, const SpriteAssetBank& sprites, const StageState& stage, const PlayerHud& hud, const ArenaMap& arena, const Camera2D& camera, bool& quit) {
    DrawGameScene(registry, sprites, stage, hud, arena, camera);
    DrawRectangle(0, 0, WINDOW_WIDTH, WINDOW_HEIGHT, Color{ 0, 0, 0, 150 });
    DrawCenteredTitle("PAUSED", 140, 64);

    const float btnW = 310.0f;
    const float btnH = 60.0f;
    const float btnX = (WINDOW_WIDTH - btnW) / 2.0f;

    GameState next = STATE_PAUSED;
    if (MenuButton(Rectangle{ btnX, 270.0f, btnW, btnH }, "RESUME", 36)) {
        next = STATE_PLAYING;
    }
    if (MenuButton(Rectangle{ btnX, 355.0f, btnW, btnH }, "OPTIONS", 36)) {
        next = STATE_OPTIONS;
    }
    if (MenuButton(Rectangle{ btnX, 440.0f, btnW, btnH }, "MAIN MENU", 32)) {
        next = STATE_MAIN_MENU;
    }
    if (MenuButton(Rectangle{ btnX, 525.0f, btnW, btnH }, "EXIT", 36)) {
        quit = true;
    }

    if (IsKeyPressed(KEY_ESCAPE)) {
        next = STATE_PLAYING;
    }
    return next;
}

enum UpgradeId { UPGRADE_BULLETS, UPGRADE_DAMAGE, UPGRADE_POTION, UPGRADE_ATTACK_SPEED, UPGRADE_RICOCHET, UPGRADE_WIDE_SWING, UPGRADE_DEFLECT };

struct UpgradeOption {
    UpgradeId id;
    const char* name;
    const char* desc;
};

void BuildUpgradeOptions(PlayerClass player_class, int stage_number, UpgradeOption options[3]) {
    if (player_class == ARCHER && stage_number == RICOCHET_STAGE) {
        options[0] = UpgradeOption{ UPGRADE_RICOCHET, "Ricochet Arrows", "Arrows bounce to\nthe walls" };
    } else if (player_class == ARCHER) {
        options[0] = UpgradeOption{ UPGRADE_BULLETS, "+1 Arrow", "Fire one more arrow\nper shot" };
    } else if (stage_number == DEFLECT_STAGE) {
        options[0] = UpgradeOption{ UPGRADE_DEFLECT, "Deflect", "Your swing sends enemy\nbullets back at them" };
    } else if (stage_number % 2 == 1) {
        options[0] = UpgradeOption{ UPGRADE_WIDE_SWING, "Wider Swing", "Your swing covers\na bigger area" };
    } else {
        options[0] = UpgradeOption{ UPGRADE_DAMAGE, "+1 Damage", "Your swing hits\nharder" };
    }
    options[1] = UpgradeOption{ UPGRADE_POTION, "HP Potion", "Restore all your HP" };
    options[2] = UpgradeOption{ UPGRADE_ATTACK_SPEED, "Attack Speed +1", "Attack faster" };
}

void ApplyUpgrade(entt::registry& registry, UpgradeId id) {
    auto players = registry.view<PlayerComponent, HealthComponent>();
    for (auto e : players) {
        PlayerComponent& p = registry.get<PlayerComponent>(e);
        HealthComponent& health = registry.get<HealthComponent>(e);
        if (p.is_dead) continue;

        switch (id) {
            case UPGRADE_BULLETS:      p.projectile_count += 1; break;
            case UPGRADE_DAMAGE:       p.damage += 1; break;
            case UPGRADE_POTION:       health.hp = health.max_hp; break;
            case UPGRADE_ATTACK_SPEED: p.attack_cooldown = std::max(MIN_ATTACK_COOLDOWN, p.attack_cooldown * ATTACK_SPEED_STEP); break;
            case UPGRADE_RICOCHET:     p.has_ricochet = true; break;
            case UPGRADE_WIDE_SWING:   p.melee_radius = std::min(MAX_MELEE_RADIUS, p.melee_radius + WIDE_SWING_STEP); break;
            case UPGRADE_DEFLECT:      p.has_deflect = true; break;
        }
    }
}

int DrawUpgradeScreen(entt::registry& registry, const SpriteAssetBank& sprites, const StageState& stage, const PlayerHud& hud, const ArenaMap& arena, const Camera2D& camera, const UpgradeOption options[3]) {
    DrawGameScene(registry, sprites, stage, hud, arena, camera);
    DrawRectangle(0, 0, WINDOW_WIDTH, WINDOW_HEIGHT, Color{ 0, 0, 0, 170 });
    DrawCenteredTitle(TextFormat("STAGE %d CLEARED", stage.number), 90, 56);

    const char* sub = "Choose one upgrade";
    DrawText(sub, (WINDOW_WIDTH - MeasureText(sub, 26)) / 2, 165, 26, WHITE);

    const int card_w = 320;
    const int card_h = 260;
    const int gap = 40;
    int start_x = (WINDOW_WIDTH - (3 * card_w + 2 * gap)) / 2;
    int y = 230;
    int pick = -1;

    for (int i = 0; i < 3; i++) {
        int x = start_x + i * (card_w + gap);
        DrawPixelPanel(Rectangle{ (float)x, (float)y, (float)card_w, (float)card_h });
        DrawText(TextFormat("[%d]", i + 1), x + 20, y + 18, 22, DARKGRAY);
        DrawText(options[i].name, x + 20, y + 50, 30, BLACK);
        DrawText(options[i].desc, x + 20, y + 100, 22, DARKGRAY);
        if (MenuButton(Rectangle{ (float)x + 30, (float)y + 180, (float)card_w - 60, 56.0f }, "PICK", 28)) {
            pick = i;
        }
    }

    if (IsKeyPressed(KEY_ONE)) pick = 0;
    if (IsKeyPressed(KEY_TWO)) pick = 1;
    if (IsKeyPressed(KEY_THREE)) pick = 2;
    return pick;
}

bool DrawNameEntryScreen(entt::registry& registry, const SpriteAssetBank& sprites, const StageState& stage, const PlayerHud& hud, const ArenaMap& arena, const Camera2D& camera, std::string& run_name) {
    int c = GetCharPressed();
    while (c > 0) {
        if (c >= 32 && c <= 126 && (int)run_name.size() < NAME_MAX_LEN) {
            run_name.push_back((char)c);
        }
        c = GetCharPressed();
    }
    if (IsKeyPressed(KEY_BACKSPACE) && !run_name.empty()) {
        run_name.pop_back();
    }

    DrawGameScene(registry, sprites, stage, hud, arena, camera);
    DrawRectangle(0, 0, WINDOW_WIDTH, WINDOW_HEIGHT, Color{ 0, 0, 0, 160 });

    const char* title = stage.won ? "YOU WIN" : "GAME OVER";
    Color title_col = stage.won ? Color{ 72, 215, 130, 255 } : RED;
    int tx = (WINDOW_WIDTH - MeasureText(title, 56)) / 2;
    DrawText(title, tx + 3, 153, 56, Color{ 0, 0, 0, 160 });
    DrawText(title, tx, 150, 56, title_col);

    DrawPixelPanel(Rectangle{ 360.0f, 230.0f, 560.0f, 260.0f });

    const char* summary = TextFormat("SCORE: %06d   WAVE: %d", hud.state.score, stage.number);
    DrawText(summary, (WINDOW_WIDTH - MeasureText(summary, 26)) / 2, 250, 26, BLACK);

    const char* label = "NAME YOUR RUN:";
    DrawText(label, (WINDOW_WIDTH - MeasureText(label, 24)) / 2, 295, 24, BLACK);

    DrawRectangle(420, 330, 440, 50, WHITE);
    DrawRectangleLines(420, 330, 440, 50, BLACK);

    DrawText(run_name.c_str(), 432, 340, 30, BLACK);
    if (((int)(GetTime() * 2.0)) % 2 == 0) {
        int name_w = MeasureText(run_name.c_str(), 30);
        DrawText("_", 432 + name_w + 2, 340, 30, BLACK);
    }

    const char* hint = "Press ENTER to save";
    DrawText(hint, (WINDOW_WIDTH - MeasureText(hint, 18)) / 2, 386, 18, DARKGRAY);

    bool save_clicked = MenuButton(Rectangle{ 515.0f, 410.0f, 250.0f, 56.0f }, "SAVE", 32);
    return save_clicked || IsKeyPressed(KEY_ENTER);
}

int main() {
    InitWindow(WINDOW_WIDTH, WINDOW_HEIGHT, "Dungeon Arena");
    InitAudioDevice();
    ChangeDirectory(GetApplicationDirectory()); //just to make sure it finds the Game assets folder no matter where the executable is run from
    SetExitKey(KEY_NULL);
    SetTargetFPS(FPS);

    SpriteAssetBank sprites;
    sprites.LoadAll("Game Assets");

    audio.LoadAll();

    ArenaMap arena;
    LoadArenaMap(arena, "Game Assets/Arena_Map/map.png", WINDOW_WIDTH, WINDOW_HEIGHT);
    Camera2D camera = InitArenaCamera(Vector2{
        arena.floor_bounds.x + arena.floor_bounds.width * 0.5f,
        arena.floor_bounds.y + arena.floor_bounds.height * 0.5f
    }, WINDOW_WIDTH, WINDOW_HEIGHT);

    Texture2D menu_bg = LoadTexture("Game Assets/Arena_Map/blur_map.png");
    if (menu_bg.id != 0) {
        SetTextureFilter(menu_bg, TEXTURE_FILTER_BILINEAR);
    }

    Texture2D top1_icon = LoadTexture("Game Assets/Icons/Card + status Icon/top1leaderboard_icon.png");
    if (top1_icon.id != 0) {
        SetTextureFilter(top1_icon, TEXTURE_FILTER_POINT);
    }

    GameSettings settings;
    LoadSettings(settings);
    SetMasterVolume(settings.volume);

    OptionsUI options_ui;
    std::vector<LeaderboardEntry> leaderboard;
    LoadLeaderboard(leaderboard);

    entt::registry registry;
    GameState state = STATE_MAIN_MENU;
    GameState options_return_state = STATE_MAIN_MENU;
    StageState stage;
    PlayerClass chosen_class = KNIGHT;
    float run_end_timer = 0.0f;
    std::string run_name;
    bool quit = false;

    UpgradeOption upgrade_options[3];

    PlayerHud hud;
    hud.Init("Game Assets");

    while (!WindowShouldClose() && !quit) {
        float delta_time = GetFrameTime();
        bool want_menu_theme = (state == STATE_MAIN_MENU || 
                                state == STATE_CLASS_SELECT || 
                                state == STATE_LEADERBOARD || 
                                (state == STATE_OPTIONS && options_return_state == STATE_MAIN_MENU));
        
        bool want_game_theme = ((state == STATE_PLAYING && IsPlayerAlive(registry) && !stage.won) || 
                                state == STATE_PAUSED || 
                                state == STATE_UPGRADE || 
                                state == STATE_NAME_ENTRY || 
                                (state == STATE_OPTIONS && options_return_state == STATE_PAUSED));
        
        audio.UpdateTheme(want_menu_theme, want_game_theme);
        if (state == STATE_MAIN_MENU) {
            BeginDrawing();
            ClearBackground(Color{ 30, 30, 46, 255 });
            GameState next = DrawMainMenu(menu_bg, quit);
            EndDrawing();

            if (next == STATE_CLASS_SELECT) {
                registry.clear();
                stage = StageState{};
                hud.ClearStatusEffects();
                run_end_timer = 0.0f;
            } else if (next == STATE_OPTIONS) {
                options_return_state = STATE_MAIN_MENU;
            }
            state = next;
            continue;
        }

        if (state == STATE_LEADERBOARD) {
            BeginDrawing();
            ClearBackground(Color{ 30, 30, 46, 255 });
            bool back = DrawLeaderboardScreen(menu_bg, top1_icon, leaderboard);
            EndDrawing();

            if (back) {
                state = STATE_MAIN_MENU;
            }
            continue;
        }

        if (state == STATE_OPTIONS) {
            BeginDrawing();
            ClearBackground(Color{ 30, 30, 46, 255 });
            bool back = DrawOptionsScreen(menu_bg, settings, options_ui);
            EndDrawing();

            if (back) {
                SaveSettings(settings);
                options_ui = OptionsUI{};
                state = options_return_state;
            }
            continue;
        }

        if (state == STATE_PAUSED) {
            BeginDrawing();
            GameState next = DrawPauseMenu(registry, sprites, stage, hud, arena, camera, quit);
            EndDrawing();

            if (next == STATE_OPTIONS) {
                options_return_state = STATE_PAUSED;
            } else if (next == STATE_MAIN_MENU) {
                registry.clear();
                stage = StageState{};
                hud.ClearStatusEffects();
                run_end_timer = 0.0f;
            }
            state = next;
            continue;
        }

        if (state == STATE_CLASS_SELECT) {
            if (IsKeyPressed(KEY_ESCAPE)) {
                state = STATE_MAIN_MENU;
            } else {
                int choice = ClassSelectInput();
                if (choice != -1) {
                    chosen_class = (PlayerClass)choice;
                    Vector2 spawn_pos{
                        arena.floor_bounds.x + arena.floor_bounds.width * 0.5f,
                        arena.floor_bounds.y + arena.floor_bounds.height * 0.5f
                    };
                    entt::entity player = SpawnPlayer(registry, spawn_pos, chosen_class, sprites);
                    UpdateArenaCamera(camera, arena, spawn_pos, WINDOW_WIDTH, WINDOW_HEIGHT);
                    StartStage(registry, stage, arena, camera);
                    hud.state.maxHp = (float)registry.get<HealthComponent>(player).hp;
                    hud.state.hp = hud.state.maxHp;
                    hud.state.maxArmor = static_cast<float>(CLASS_STATS[choice].armor);
                    hud.state.armor = hud.state.maxArmor;
                    hud.state.score = 0;
                    hud.state.elapsedSeconds = 0.0f;
                    hud.state.currentWave = stage.number;
                    hud.state.hero = (choice == ARCHER) ? HeroType::ARCHER : HeroType::SWORDSMAN;
                    hud.ClearStatusEffects();
                    run_end_timer = 0.0f;
                    state = STATE_PLAYING;
                }
            }

            BeginDrawing();
            ClearBackground(Color{ 30, 30, 46, 255 });
            DrawClassSelect(hud, menu_bg);
            EndDrawing();
            continue;
        }

        if (state == STATE_NAME_ENTRY) {
            BeginDrawing();
            bool save = DrawNameEntryScreen(registry, sprites, stage, hud, arena, camera, run_name);
            EndDrawing();

            if (save) {
                size_t first = run_name.find_first_not_of(' ');
                size_t last = run_name.find_last_not_of(' ');
                std::string clean_name = (first == std::string::npos) ? "PLAYER" : run_name.substr(first, last - first + 1);

                leaderboard.push_back(LeaderboardEntry{
                    clean_name,
                    hud.state.score,
                    stage.number,
                    (int)chosen_class,
                    hud.state.elapsedSeconds
                });
                SortLeaderboard(leaderboard);
                SaveLeaderboard(leaderboard);
                state = STATE_MAIN_MENU;
            }
            continue;
        }

        if (state == STATE_UPGRADE) {
            BeginDrawing();
            int pick = DrawUpgradeScreen(registry, sprites, stage, hud, arena, camera, upgrade_options);
            EndDrawing();

            if (pick != -1) {
                ApplyUpgrade(registry, upgrade_options[pick].id);
                stage.upgrade_pending = false;
                stage.break_timer = STAGE_BREAK_TIME;
                state = STATE_PLAYING;
            }
            continue;
        }

        UpdateStage(registry, stage, arena, camera, delta_time);
        if (stage.upgrade_pending) {
            ClearAllBullets(registry);
            BuildUpgradeOptions(chosen_class, stage.number, upgrade_options);
            state = STATE_UPGRADE;
        }
        PlayerMovement(registry, delta_time, settings);
        PlayerAim(registry, camera);
        PlayerShoot(registry, delta_time, settings);
        PlayerMelee(registry, delta_time, settings);
        ChaserMovement(registry);
        WizardMovement(registry);
        WizardShoot(registry, delta_time);
        BossShoot(registry, delta_time);
        CurveBullets(registry, delta_time);
        CircleMovement(registry, delta_time);
        ResolveArenaCollisions(registry, arena);
        UpdateArenaCameraFromPlayer(camera, arena, registry);
        BulletHitEnemy(registry);
        DestroyBulletsOnWalls(registry, arena);
        UpdateInvincibility(registry, delta_time);
        EnemyTouchPlayer(registry);
        EnemyBulletHitPlayer(registry);
        PickupPowerups(registry);
        SelfDestruct(registry, delta_time);
        UpdatePlayerAnimations(registry, sprites, delta_time);
        UpdateEnemyAnimations(registry, sprites, delta_time);
        for (auto e : registry.view<DestroyComponent, EnemyComponent>()) {
            (void)e;
            hud.state.score += 100;
        }
        Destroy(registry);
        SyncHudFromGame(registry, stage, hud);
        if (IsPlayerAlive(registry) && !stage.won) {
            hud.Update(delta_time);
        }

        bool run_ended = !IsPlayerAlive(registry) || stage.won;
        bool pause_pressed = !run_ended && IsKeyPressed(KEY_ESCAPE);

        BeginDrawing();
        DrawGameScene(registry, sprites, stage, hud, arena, camera);

        if (!IsPlayerAlive(registry)) {
            const char* go_text = "GAME OVER";
            int gx = (WINDOW_WIDTH - MeasureText(go_text, 60)) / 2;
            int gy = WINDOW_HEIGHT / 2 - 30;
            DrawText(go_text, gx + 3, gy + 3, 60, BLACK);
            DrawText(go_text, gx, gy, 60, RED);
        }
        EndDrawing();

        if (pause_pressed) {
            state = STATE_PAUSED;
        }

        if (run_ended) {
            run_end_timer += delta_time;
            if (run_end_timer >= RUN_END_DELAY) {
                state = STATE_NAME_ENTRY;
                run_name.clear();
                while (GetCharPressed() != 0) {}
            }
        }
    }

    UnloadArenaMap(arena);
    UnloadTexture(top1_icon);
    UnloadTexture(menu_bg);
    audio.UnloadAll();
    sprites.UnloadAll();
    hud.Unload();
    CloseAudioDevice();
    CloseWindow();
    return 0;
}