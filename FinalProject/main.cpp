#include <raylib.h>
#include <raymath.h>
#include <vector>
#include "entt.hpp"
#include "player_hud.hpp"
#include "sprite_assets.hpp"

const int WINDOW_WIDTH = 1280;
const int WINDOW_HEIGHT = 720;
const float FPS = 60;
const float max_speed = 400.0f;
const float PLAYER_SPEED = 300.0f;
const float PLAYER_RADIUS = 20.0f;

//g++ Main.cpp -o out -std=c++17 -I raylib/ -L raylib/ -lraylib -lopengl32 -lgdi32 -lwinmm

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

//for CHASER enemy thats gonna chase the player instead of mouse
struct MouseAttractorComponent {
    float force;
};

struct SelfDestructComponent {
    float time_left;
};

//for SPLITTER enemy and exploding sticky bullets
struct SplitOnDestroyComponent {
    int count;
};

struct DestroyComponent {};

struct PlayerComponent {
    float speed;
};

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

entt::entity SpawnPlayer(entt::registry& registry, Vector2 position) {
    entt::entity e = registry.create();

    registry.emplace<TransformComponent>(e, position);
    registry.emplace<VelocityComponent>(e, Vector2{ 0.0f, 0.0f });
    registry.emplace<CircleComponent>(e, PLAYER_RADIUS);
    registry.emplace<ColorComponent>(e, BLUE);
    registry.emplace<PlayerComponent>(e, PLAYER_SPEED);

    return e;
}

void PlayerMovement(entt::registry& registry) {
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
        }

        v.velocity = Vector2Scale(dir, p.speed);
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

void Bounce(entt::registry& registry) {
    auto view = registry.view<TransformComponent, VelocityComponent, CircleComponent>();
    for (auto e : view) {
        auto& t = registry.get<TransformComponent>(e);
        auto& v = registry.get<VelocityComponent>(e);
        float r = registry.get<CircleComponent>(e).radius;

        if (t.position.x - r < 0 && v.velocity.x < 0) {
            v.velocity.x *= -1;
        }
        if (t.position.x + r > WINDOW_WIDTH && v.velocity.x > 0) {
            v.velocity.x *= -1;
        }
        if (t.position.y - r < 0 && v.velocity.y < 0) {
            v.velocity.y *= -1;
        }
        if (t.position.y + r > WINDOW_HEIGHT && v.velocity.y > 0) {
            v.velocity.y *= -1;
        }

        t.position.x = Clamp(t.position.x, r, WINDOW_WIDTH - r);
        t.position.y = Clamp(t.position.y, r, WINDOW_HEIGHT - r);
    }
}

void DrawCircles(entt::registry& registry) {
    auto view = registry.view<TransformComponent, CircleComponent, ColorComponent>();
    for (auto e : view) {
        DrawCircleV(registry.get<TransformComponent>(e).position, registry.get<CircleComponent>(e).radius, registry.get<ColorComponent>(e).color);
    }
}


//can be used for wave spawning timer 
/*
void Spawn(entt::registry& registry, float delta_time, float& spawn_timer) {
    spawn_timer += delta_time;
    while (spawn_timer >= spawn_interval) {
        SpawnAsteroid(registry, RandomCenterPosition());
        spawn_timer -= spawn_interval;
    }
}
*/

//can be used for CHASER enemy movement
/*
void MouseAttract(entt::registry& registry, float delta_time) {
    Vector2 mouse = GetMousePosition();
    auto view = registry.view<TransformComponent, VelocityComponent, MouseAttractorComponent>();
    for (auto e : view) {
        TransformComponent& t = registry.get<TransformComponent>(e);
        VelocityComponent& v = registry.get<VelocityComponent>(e);
        MouseAttractorComponent& a = registry.get<MouseAttractorComponent>(e);

        Vector2 to_mouse = Vector2Subtract(mouse, t.position);
        if (Vector2Length(to_mouse) < 1.0f) continue;

        v.velocity = Vector2Add(v.velocity, Vector2Scale(Vector2Normalize(to_mouse), a.force * delta_time));

        if (Vector2Length(v.velocity) > max_speed) {
            v.velocity = Vector2Scale(Vector2Normalize(v.velocity), max_speed);
        }
    }
}
*/

void Destroy(entt::registry& registry) {
    std::vector<entt::entity> to_destroy;
    auto view = registry.view<DestroyComponent>();
    for (auto e : view) {
        to_destroy.push_back(e);
    }

    for (entt::entity e : to_destroy) {
        //death??
        /*
        if (registry.all_of<SplitOnDestroyComponent, TransformComponent>(e)) {
            int count = registry.get<SplitOnDestroyComponent>(e).count;
            Vector2 pos = registry.get<TransformComponent>(e).position;
            for (int i = 0; i < count; i++) {
                SpawnAsteroid(registry, pos);
            }
        }
        */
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

int main() {
    InitWindow(WINDOW_WIDTH, WINDOW_HEIGHT, "Roguelike");
    SetTargetFPS(FPS);

    entt::registry registry;
    float spawn_timer = 0.0f;

    SpawnPlayer(registry, Vector2{ WINDOW_WIDTH / 2.0f, WINDOW_HEIGHT / 2.0f });

    PlayerHud hud;
    hud.Init("Game Assets");
    // Sample status effects to preview buff/debuff indicators (remove once gameplay effects are wired)
    hud.AddStatusEffect("speed_buff", "SPD+", StatusKind::BUFF, 25.0f, Color{ 72, 215, 130, 255 });
    hud.AddStatusEffect("poison_debuff", "PSN", StatusKind::DEBUFF, 18.0f, Color{ 232, 78, 108, 255 });

    while (!WindowShouldClose()) {
        float delta_time = GetFrameTime();

        PlayerMovement(registry);
        CircleMovement(registry, delta_time);
        Bounce(registry);
        SelfDestruct(registry, delta_time);
        Destroy(registry);
        hud.Update(delta_time);

        BeginDrawing();
        ClearBackground(WHITE);
        DrawCircles(registry);
        hud.Draw(WINDOW_WIDTH, WINDOW_HEIGHT);
        DrawText("WASD to move", 16, WINDOW_HEIGHT - 32, 20, DARKGRAY);
        EndDrawing();
    }

    hud.Unload();
    CloseWindow();
    return 0;
}