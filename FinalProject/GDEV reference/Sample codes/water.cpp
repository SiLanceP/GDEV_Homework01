#include <raylib.h>
#include <raymath.h>
#define _USE_MATH_DEFINES
#include <cmath>
#include <iostream>

const int WINDOW_WIDTH = 800;
const int WINDOW_HEIGHT = 600;
const float FPS = 60;
const float TIMESTEP = 1 / FPS; // Sets the timestep to 1 / FPS. But timestep can be any ver small value.
const Vector2 GRAVITY = {0, 200};

struct Ball {
    Vector2 position;
    float radius;
    float volume;
    Color color;

    float mass;
    float inverse_mass;
    Vector2 acceleration;
    Vector2 velocity;
};

struct Water {
    Vector2 aabb_min;
    Vector2 aabb_max;
    float density;
    float b;
    Color color;
};

int main() {
    Ball ball;
    ball.position = {WINDOW_WIDTH / 2, WINDOW_HEIGHT / 2};
    ball.radius = 50.0f;
    ball.color = RED;
    ball.mass = 100.0f;
    ball.inverse_mass = 1 / ball.mass;
    ball.acceleration = Vector2Zero();
    ball.velocity = Vector2Zero();
    ball.volume = (ball.radius * 2) * M_PI;

    Water water;
    water.aabb_min = {0, 400};
    water.aabb_max = {WINDOW_WIDTH, WINDOW_HEIGHT};
    water.density = 200.0f;
    water.b = 10.0f;
    water.color = {102, 191, 255, 100};

    InitWindow(WINDOW_WIDTH, WINDOW_HEIGHT, "Water Simulation");

    SetTargetFPS(FPS);

    float accumulator = 0;

    while (!WindowShouldClose()) {
        float delta_time = GetFrameTime();

        Vector2 forces = Vector2Zero();
        Vector2 gravity_force = Vector2Scale(GRAVITY, ball.mass);

        forces = Vector2Add(forces, gravity_force);

        float Yw = water.aabb_min.y;
        float Yo = ball.position.y + ball.radius;
        
        Vector2 d = Vector2Zero();
        d.y = (Yo - Yw) / (ball.radius * 2);

        d.y = Clamp(d.y, 0, 1);

        Vector2 w_force_left_component = Vector2Negate(Vector2Scale(d, ball.volume * water.density));
        Vector2 w_force_right_component = Vector2Scale(ball.velocity, water.b);

        Vector2 water_force = Vector2Subtract(w_force_left_component, w_force_right_component);

        forces = Vector2Add(forces, water_force);
        std::cout << d.y << std::endl;

        if(IsKeyDown(KEY_A)) {
            forces = Vector2Add(forces, {-1000, 0});
        }
        if(IsKeyDown(KEY_D)) {
            forces = Vector2Add(forces, {1000, 0});
        }

        if(CheckCollisionPointCircle(GetMousePosition(), ball.position, ball.radius)) {
            if(IsMouseButtonDown(MOUSE_BUTTON_LEFT)) {
                ball.position = GetMousePosition();
                forces = Vector2Zero();
            }
        }

        ball.acceleration = Vector2Scale(forces, ball.inverse_mass);

        accumulator += delta_time;
        while(accumulator >= TIMESTEP) {
            // ------ SEMI-IMPLICIT EULER INTEGRATION -------
            // Computes for velocity using v(t + dt) = v(t) + (a(t) * dt)
            ball.velocity = Vector2Add(ball.velocity, Vector2Scale(ball.acceleration, TIMESTEP));
            ball.position = Vector2Add(ball.position, Vector2Scale(ball.velocity, TIMESTEP));

            
            // Negates the velocity at x and y if the object hits a wall. (Basic Collision Detection)
            if(ball.position.x + ball.radius >= WINDOW_WIDTH || ball.position.x - ball.radius <= 0) {
                ball.velocity.x *= -1;
            }
            if(ball.position.y + ball.radius >= WINDOW_HEIGHT || ball.position.y - ball.radius <= 0) {
                ball.velocity.y *= -1;
            }

            accumulator -= TIMESTEP;
        }

        BeginDrawing();
        ClearBackground(WHITE);
        DrawCircleV(ball.position, ball.radius, ball.color);
        DrawRectangleV(water.aabb_min, water.aabb_max, water.color);
        EndDrawing();
    }
    CloseWindow();
    return 0;
}