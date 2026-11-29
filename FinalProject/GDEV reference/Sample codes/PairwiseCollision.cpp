#include <raylib.h>
#include <raymath.h>
#include <vector>

const int WINDOW_WIDTH = 800;
const int WINDOW_HEIGHT = 600;
const float FPS = 60;
const float TIMESTEP = 1 / FPS;
const float FRICTION = 0.5f;
float e = 1.0f;


struct Ball {
    Vector2 position;
    Vector2 acceleration;
    Vector2 velocity;
    
    float mass;
    float inverse_mass;

    float radius;
    Color color;
};


int main() {
    std::vector<Ball> balls;
    balls.emplace_back();
    balls.back().position = {WINDOW_WIDTH / 2, WINDOW_HEIGHT / 2};
    balls.back().radius = 50.0f;
    balls.back().color = RED;
    balls.back().mass = 1.0f;
    balls.back().inverse_mass = 1 / balls.back().mass;
    balls.back().acceleration = Vector2Zero();
    balls.back().velocity = Vector2Zero();

    balls.emplace_back();
    balls.back().position = {200, WINDOW_HEIGHT / 2};
    balls.back().radius = 50.0f;
    balls.back().color = BLUE;
    balls.back().mass = 1.0f;
    balls.back().inverse_mass = 1 / balls.back().mass;
    balls.back().acceleration = Vector2Zero();
    balls.back().velocity = Vector2Zero();

    balls.emplace_back();
    balls.back().position = {600, WINDOW_HEIGHT / 2};
    balls.back().radius = 50.0f;
    balls.back().color = BLUE;
    balls.back().mass = 1.0f;
    balls.back().inverse_mass = 0;
    balls.back().acceleration = Vector2Zero();
    balls.back().velocity = Vector2Zero();

    InitWindow(WINDOW_WIDTH, WINDOW_HEIGHT, "Physics Demo");

    SetTargetFPS(FPS);

    float accumulator = 0;

    while (!WindowShouldClose()) {
        float delta_time = GetFrameTime();
        Vector2 forces = Vector2Zero();

        if(IsKeyDown(KEY_W)) {
            forces = Vector2Add(forces, {0, -100});
        }
        if(IsKeyDown(KEY_A)) {
            forces = Vector2Add(forces, {-100, 0});
        }
        if(IsKeyDown(KEY_S)) {
            forces = Vector2Add(forces, {0, 100});
        }
        if(IsKeyDown(KEY_D)) {
            forces = Vector2Add(forces, {100, 0});
        }

        if(IsKeyPressed(KEY_SPACE)) {
            if(e == 0){
                e = 1.0f;
            }
            else if(e == 1) {
                e = 0.0f;
            }
        }

        balls[0].acceleration = Vector2Scale(forces, balls[0].inverse_mass);
        
        // PHYSICS STEP
        accumulator += delta_time;
        while(accumulator >= TIMESTEP) {
            // Do the following steps for each ball.
            for(size_t i = 0; i <= balls.size(); i++) {
                balls[i].velocity = Vector2Add(balls[i].velocity, Vector2Scale(balls[i].acceleration, TIMESTEP));
                balls[i].velocity = Vector2Subtract(balls[i].velocity, Vector2Scale(balls[i].velocity, FRICTION * balls[i].inverse_mass * TIMESTEP));
                balls[i].position = Vector2Add(balls[i].position, Vector2Scale(balls[i].velocity, TIMESTEP));

                for(size_t j = 0; j <= balls.size(); j++) {
                    if(i == j) {
                        continue;
                    }

                    Vector2 relative_velocity = Vector2Subtract(balls[i].velocity, balls[j].velocity);
                    Vector2 collision_normal = Vector2Subtract(balls[i].position, balls[j].position);

                    float sum_of_radii = balls[i].radius + balls[j].radius;
                    float distance = Vector2Length(collision_normal);

                    if(distance <= sum_of_radii && Vector2DotProduct(collision_normal, relative_velocity) < 0) {
                        float numerator = - (1 + e) * Vector2DotProduct(collision_normal, relative_velocity);
                        float denominator = Vector2DotProduct(collision_normal, collision_normal) * (balls[i].inverse_mass + balls[j].inverse_mass);
                        float impulse = numerator / denominator;

                        balls[i].velocity = Vector2Add(balls[i].velocity, Vector2Scale(collision_normal, impulse * balls[i].inverse_mass));
                        balls[j].velocity = Vector2Subtract(balls[j].velocity, Vector2Scale(collision_normal, impulse * balls[j].inverse_mass));
                    }
                }

                if(balls[i].position.x + balls[i].radius >= WINDOW_WIDTH || balls[i].position.x - balls[i].radius <= 0) {
                    balls[i].velocity.x *= -1;
                }
                if(balls[i].position.y + balls[i].radius >= WINDOW_HEIGHT || balls[i].position.y - balls[i].radius <= 0) {
                    balls[i].velocity.y *= -1;
                }
            }
            accumulator -= TIMESTEP;
        }

        BeginDrawing();
        ClearBackground(WHITE);

        for(size_t i = 0; i <= balls.size(); i++) {
            DrawCircleV(balls[i].position, balls[i].radius, balls[i].color);
        }
        
        EndDrawing();
    }
    CloseWindow();
    return 0;
}