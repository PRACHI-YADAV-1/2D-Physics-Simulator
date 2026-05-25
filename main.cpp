#include <iostream>
#include <vector>
#include <cmath>
#include <algorithm>
#include <SDL2/SDL.h>
#include "imgui.h"
#include "backends/imgui_impl_sdl2.h"
#include "backends/imgui_impl_sdlrenderer2.h"

using namespace std;

struct Body {
    float mass;
    float vx, vy;
    float r;   // radius
    float x, y;
    SDL_Color color;
};

// Function to handle collisions between two balls (elastic)
void handleCollision(Body& b1, Body& b2) {
    float dx = b2.x - b1.x;
    float dy = b2.y - b1.y;
    float dist = sqrt(dx * dx + dy * dy);

    if (dist < b1.r + b2.r && dist > 0.0f) {
        float nx = dx / dist;
        float ny = dy / dist;

        float dvx = b1.vx - b2.vx;
        float dvy = b1.vy - b2.vy;
        float impact = dvx * nx + dvy * ny;
        if (impact > 0) return;

        float m1 = b1.mass, m2 = b2.mass;
        float impulse = (2 * impact) / (m1 + m2);

        b1.vx -= impulse * m2 * nx;
        b1.vy -= impulse * m2 * ny;
        b2.vx += impulse * m1 * nx;
        b2.vy += impulse * m1 * ny;

        float overlap = (b1.r + b2.r - dist) / 2.0f;
        b1.x -= overlap * nx;
        b1.y -= overlap * ny;
        b2.x += overlap * nx;
        b2.y += overlap * ny;
    }
}

// Draw circle with color
void drawCircle(SDL_Renderer* renderer, int cx, int cy, int r, SDL_Color color) {
    SDL_SetRenderDrawColor(renderer, color.r, color.g, color.b, color.a);
    for (int w = -r; w <= r; w++) {
        for (int h = -r; h <= r; h++) {
            if (w * w + h * h <= r * r) {
                SDL_RenderDrawPoint(renderer, cx + w, cy + h);
            }
        }
    }
}

int main(int argc, char* argv[]) {
    if (SDL_Init(SDL_INIT_VIDEO) < 0) {
        cerr << "SDL could not initialize! SDL_Error: " << SDL_GetError() << endl;
        return 1;
    }

    const int WIDTH = 800, HEIGHT = 600;
    SDL_Window* window = SDL_CreateWindow("2D Physics Simulator",
                                          SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
                                          WIDTH, HEIGHT, SDL_WINDOW_SHOWN);
    SDL_Renderer* renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_ACCELERATED);

    // Initialize ImGui
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO(); (void)io;

    ImGui_ImplSDL2_InitForSDLRenderer(window, renderer);
    ImGui_ImplSDLRenderer2_Init(renderer);
    ImGui::StyleColorsDark();

    bool quit = false;
    SDL_Event e;

    vector<Body> bodies;

    // Input variables
    static float mass = 1.0f;
    static float vx = 0.0f;
    static float vy = 0.0f;
    static float radius = 20.0f;
    static char colorName[32] = "Red";

    // Physics settings
    static float gravity = 9.8f;
    static float friction = 0.99f;

    Uint32 last = SDL_GetTicks();

    while (!quit) {
        while (SDL_PollEvent(&e)) {
            ImGui_ImplSDL2_ProcessEvent(&e);
            if (e.type == SDL_QUIT) quit = true;
        }

        Uint32 now = SDL_GetTicks();
        float dt = (now - last) / 1000.0f;
        last = now;

        // Start ImGui frame
        ImGui_ImplSDLRenderer2_NewFrame();
        ImGui_ImplSDL2_NewFrame();
        ImGui::NewFrame();

        // UI Panel
        ImGui::Begin("Control Panel");
        ImGui::Text("Add a new ball:");
        ImGui::InputFloat("Mass", &mass);
        ImGui::InputFloat("Velocity X", &vx);
        ImGui::InputFloat("Velocity Y", &vy);
        ImGui::InputFloat("Radius", &radius);
        ImGui::InputText("Color", colorName, IM_ARRAYSIZE(colorName));

        ImGui::Separator();
        ImGui::SliderFloat("Gravity", &gravity, 0.0f, 20.0f);
        ImGui::SliderFloat("Friction", &friction, 0.90f, 1.0f);

        if (ImGui::Button("Add Ball")) {
            SDL_Color color = {255, 0, 0, 255};
            string c = colorName;
            transform(c.begin(), c.end(), c.begin(), ::tolower);

            if (c == "red") color = {255, 0, 0, 255};
            else if (c == "green") color = {0, 255, 0, 255};
            else if (c == "blue") color = {0, 0, 255, 255};
            else if (c == "yellow") color = {255, 255, 0, 255};
            else if (c == "purple") color = {128, 0, 128, 255};
            else if (c == "orange") color = {255, 165, 0, 255};
            else if (c == "white") color = {255, 255, 255, 255};

            Body b = {mass, vx, vy, radius, WIDTH / 2.0f, HEIGHT / 2.0f, color};
            bodies.push_back(b);
        }

        if (ImGui::Button("Clear All")) {
            bodies.clear();
        }

        ImGui::Text("Ball count: %d", (int)bodies.size());
        ImGui::End();

        // Update physics (ORIGINAL VERSION)
        for (auto& b : bodies) {
            b.vy += gravity * dt;  // apply gravity
            b.x += b.vx * dt;
            b.y += b.vy * dt;

            // bounce off walls
            if (b.x - b.r < 0) { b.x = b.r; b.vx = -b.vx * friction; }
            if (b.x + b.r > WIDTH) { b.x = WIDTH - b.r; b.vx = -b.vx * friction; }
            if (b.y - b.r < 0) { b.y = b.r; b.vy = -b.vy * friction; }
            if (b.y + b.r > HEIGHT) { b.y = HEIGHT - b.r; b.vy = -b.vy * friction; }

            b.vx *= friction;
            b.vy *= friction;
        }

        // Collision handling
        for (size_t i = 0; i < bodies.size(); i++) {
            for (size_t j = i + 1; j < bodies.size(); j++) {
                handleCollision(bodies[i], bodies[j]);
            }
        }

        // Rendering
        SDL_SetRenderDrawColor(renderer, 10, 10, 40, 255);
        SDL_RenderClear(renderer);

        for (auto& b : bodies)
            drawCircle(renderer, (int)b.x, (int)b.y, (int)b.r, b.color);

        // Render ImGui
        ImGui::Render();
        ImGui_ImplSDLRenderer2_RenderDrawData(ImGui::GetDrawData(), renderer);

        SDL_RenderPresent(renderer);
        SDL_Delay(16);
    }

    // Cleanup
    ImGui_ImplSDLRenderer2_Shutdown();
    ImGui_ImplSDL2_Shutdown();
    ImGui::DestroyContext();
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();

    return 0;
}