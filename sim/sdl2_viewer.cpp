// Interactive SDL2 Desktop Simulator for 3d-fish v0.40-v0.50 (ESP32-S3 P1/P2)
// Build: make sdl (requires SDL2 development headers)
// Hotkeys: [0/1/2] blackFloor 0/10/14 | [M] Observer/Keeper | [F/S] Feed float/sink
//          [B] Cycle Boids 0/12/18/20 | [Space] Fountain | [D] Cycle Decor | [Esc] Quit

#include <SDL.h>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <vector>

#include "BoardProfile.h"
#include "EcoBioRenderer.h"
#include "EcoState.h"
#include "EcoBoids.h"
#include "EcoReefScene.h"

int main(int, char **) {
  if (SDL_Init(SDL_INIT_VIDEO) != 0) {
    fprintf(stderr, "SDL_Init failed: %s\n", SDL_GetError());
    return 1;
  }

  constexpr int kW = 240;
  constexpr int kScale = 3;
  SDL_Window *win = SDL_CreateWindow(
      "3d-fish v0.40 S3 Desktop Simulator (240x240)",
      SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
      kW * kScale, kW * kScale, SDL_WINDOW_SHOWN);
  SDL_Renderer *ren = SDL_CreateRenderer(win, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
  SDL_Texture *tex = SDL_CreateTexture(ren, SDL_PIXELFORMAT_RGB565, SDL_TEXTUREACCESS_STREAMING, kW, kW);

  std::vector<uint16_t> fb(kW * kW, 0);
  ecoReef::Scene scene;
  scene.beginHost("whale_shark,neon_shark,manta_ray,arowana,sea_turtle,lionfish,goldfish_veil,clownfish", 2026);
  scene.setDecorId("pure_holo");
  scene.bioCanvas.setBlackFloor(10);
  scene.setBoidCount(18);

  const uint8_t boidSteps[4] = {0, 12, 18, 20};
  int boidIdx = 2;
  int decorIdx = 0;
  bool running = true;
  auto last = std::chrono::steady_clock::now();

  while (running) {
    SDL_Event ev;
    while (SDL_PollEvent(&ev)) {
      if (ev.type == SDL_QUIT) running = false;
      else if (ev.type == SDL_KEYDOWN) {
        switch (ev.key.keysym.sym) {
          case SDLK_ESCAPE: running = false; break;
          case SDLK_0: scene.bioCanvas.setBlackFloor(0); break;
          case SDLK_1: scene.bioCanvas.setBlackFloor(10); break;
          case SDLK_2: scene.bioCanvas.setBlackFloor(14); break;
          case SDLK_m: scene.setEcoMode(scene.getEcoMode() == 0 ? 1 : 0); break;
          case SDLK_f: scene.feed(false); break;
          case SDLK_s: scene.feed(true); break;
          case SDLK_SPACE: scene.triggerFountain(); break;
          case SDLK_b:
            boidIdx = (boidIdx + 1) % 4;
            scene.setBoidCount(boidSteps[boidIdx]);
            break;
          case SDLK_d:
            decorIdx = (decorIdx + 1) % ecoReef::DECOR_COUNT;
            scene.setDecorId(ecoReef::DECORS[decorIdx].id);
            break;
          default: break;
        }
      }
    }

    auto now = std::chrono::steady_clock::now();
    float dt = std::chrono::duration<float>(now - last).count();
    last = now;
    if (dt > 0.05f) dt = 0.05f;

    scene.update(dt, false);
    scene.renderNative(fb.data(), kW, 1.5f, true, 12, 30, true);

    SDL_UpdateTexture(tex, nullptr, fb.data(), kW * sizeof(uint16_t));
    SDL_RenderClear(ren);
    SDL_RenderCopy(ren, tex, nullptr, nullptr);
    SDL_RenderPresent(ren);

    char title[160];
    snprintf(title, sizeof(title),
             "3d-fish v0.40 Sim | Mode:%s Boids:%u Algae:%.2f Floor:%u Decor:%s",
             scene.getEcoMode() == 1 ? "Keeper" : "Observer",
             scene.getBoidCount(), scene.getAlgae(),
             scene.bioCanvas.blackFloor, scene.activeDecorId());
    SDL_SetWindowTitle(win, title);
  }

  SDL_DestroyTexture(tex);
  SDL_DestroyRenderer(ren);
  SDL_DestroyWindow(win);
  SDL_Quit();
  return 0;
}
