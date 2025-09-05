// iengine3d
// Focus: simple code and high rendering speed without unnecessary allocations
// Addiction: SDL2

#include <SDL.h>
#include <vector>
#include <array>
#include <cmath>
#include <chrono>
#include <algorithm>
#include <cstdint>

// === Config ===
static constexpr int SCREEN_W = 960;
static constexpr int SCREEN_H = 540;
static constexpr float FOV = 66.0f;
static constexpr float MOVE_SPEED = 3.5f;
static constexpr float ROT_SPEED = 2.2f;
static constexpr bool VSYNC = false;

static constexpr int MAP_W = 24;
static constexpr int MAP_H = 24;
static const uint8_t WORLD_MAP[MAP_H][MAP_W] = {
    {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1},
    {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
    {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
    {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
    {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
    {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
    {1,0,0,2,2,2,2,2,2,2,2,0,0,0,3,3,3,3,3,3,3,0,0,1},
    {1,0,0,2,0,0,0,0,0,0,2,0,0,0,3,0,0,0,0,0,3,0,0,1},
    {1,0,0,2,0,0,0,0,0,0,2,0,0,0,3,0,0,0,0,0,3,0,0,1},
    {1,0,0,2,0,0,0,0,0,0,2,0,0,0,3,0,0,0,0,0,3,0,0,1},
    {1,0,0,2,2,2,2,2,2,2,2,0,0,0,3,3,3,3,3,3,3,0,0,1},
    {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
    {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
    {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
    {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
    {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
    {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
    {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
    {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
    {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
    {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
    {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
    {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
    {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1},
};

struct Player {
    float x = 12.0f;
    float y = 12.0f;
    float dirX = -1.0f;
    float dirY = 0.0f;
    float planeX;
    float planeY;
    Player() {
        float fovRad = FOV * 3.14159265f / 180.0f;
        float planeMag = std::tan(fovRad * 0.5f);
        planeX = 0.0f;
        planeY = planeMag;// for dir=(-1,0):plane=(0, tan(FOV/2))
    }
};

//textures 64x64
static constexpr int TEX_W = 64;
static constexpr int TEX_H = 64;
static constexpr int TEX_N = 4;
static std::array<uint32_t, TEX_W* TEX_H* TEX_N> g_textures; //ARGB8888

static inline uint32_t packARGB(uint8_t a, uint8_t r, uint8_t g, uint8_t b) {
    return (uint32_t(a) << 24) | (uint32_t(r) << 16) | (uint32_t(g) << 8) | uint32_t(b);
}

static void generate_textures() {
    for (int t = 0; t < TEX_N; ++t) {
        for (int y = 0; y < TEX_H; ++y) {
            for (int x = 0; x < TEX_W; ++x) {
                uint8_t r = 0, g = 0, b = 0;
                switch (t) {
                case 0:
                    r = ((x / 8 + y / 8) % 2) ? 200 : 40;
                    g = ((x / 8 + y / 8) % 2) ? 200 : 40;
                    b = ((x / 8 + y / 8) % 2) ? 200 : 40;
                    break;
                case 1:
                    r = 40; g = 160; b = uint8_t((y * 4) & 255);
                    break;
                case 2:
                    r = uint8_t((x * 4) & 255); g = 120; b = 40;
                    break;
                case 3:
                {
                    int dx = x - 32, dy = y - 32; int d = int(std::sqrt(float(dx * dx + dy * dy)) * 8);
                    r = 40; g = uint8_t((d) & 255); b = 200;
                }
                break;
                }
                g_textures[t * TEX_W * TEX_H + y * TEX_W + x] = packARGB(255, r, g, b);
            }
        }
    }
}

static inline int fast_floor(float v) {
#if defined(SSE2)
    return (int)std::floor(v);
#else
    return(int)(v >= 0 ? (int)v : (int)v - 1);
#endif
}

int main(int, char**) {
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_EVENTS | SDL_INIT_TIMER) != 0) {
        SDL_Log("SDL_Init error: %s", SDL_GetError());
        return 1;
    }

    SDL_Window* win = SDL_CreateWindow("iengine3d", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, SCREEN_W, SCREEN_H, SDL_WINDOW_SHOWN);
    if (!win) { SDL_Log("Window error: %s", SDL_GetError()); return 1; }

    Uint32 rendererFlags = SDL_RENDERER_ACCELERATED | (VSYNC ? SDL_RENDERER_PRESENTVSYNC : 0);
    SDL_Renderer* ren = SDL_CreateRenderer(win, -1, rendererFlags);
    if (!ren) { SDL_Log("Renderer error: %s", SDL_GetError()); return 1; }

    //One streaming texture buffer
    SDL_Texture* frame = SDL_CreateTexture(ren, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STREAMING, SCREEN_W, SCREEN_H);
    if (!frame) { SDL_Log("Texture error:%s", SDL_GetError()); return 1; }

    std::vector<uint32_t> pixels(SCREEN_W * SCREEN_H);
    std::vector<float> zbuffer(SCREEN_W);
    generate_textures();

    Player player;

    //Preliminary calculation of cameraX for each screen column
    std::vector<float> cameraX(SCREEN_W);
    for (int x = 0; x < SCREEN_W; ++x) {
        cameraX[x] = 2.0f * x / float(SCREEN_W) - 1.0;//[-1..1]
    }

    auto last = std::chrono::high_resolution_clock::now();
    bool running = true;
    while (running) {
        //=== Input ===
        SDL_Event e;
        while (SDL_PollEvent(&e)) {
            if (e.type == SDL_QUIT) running = false;
            if (e.type == SDL_KEYDOWN && e.key.keysym.sym == SDLK_ESCAPE) running = false;
        }
        const Uint8* ks = SDL_GetKeyboardState(nullptr);

        //=== dt ===
        auto now = std::chrono::high_resolution_clock::now();
        float dt = std::chrono::duration<float>(now - last).count();
        last = now;

        // === Movement ===
        float move = MOVE_SPEED * dt;
        float rot = ROT_SPEED * dt;

        //Forward/backward movement
        if (ks[SDL_SCANCODE_W]) {
            float nx = player.x + player.dirX * move;
            float ny = player.y + player.dirY * move;
            if (WORLD_MAP[fast_floor(player.y)][fast_floor(nx)] == 0) player.x = nx;
            if (WORLD_MAP[fast_floor(ny)][fast_floor(player.x)] == 0) player.y = ny;
        }
        if (ks[SDL_SCANCODE_S]) {
            float nx = player.x - player.dirX * move;
            float ny = player.y - player.dirY * move;
            if (WORLD_MAP[fast_floor(player.y)][fast_floor(nx)] == 0) player.x = nx;
            if (WORLD_MAP[fast_floor(ny)][fast_floor(player.x)] == 0) player.y = ny;
        }
        if (ks[SDL_SCANCODE_A]) {
            float nx = player.x - player.dirY * move;
            float ny = player.y + player.dirX * move;
            if (WORLD_MAP[fast_floor(player.y)][fast_floor(nx)] == 0) player.x = nx;
            if (WORLD_MAP[fast_floor(ny)][fast_floor(player.x)] == 0) player.y = ny;
        }
        if (ks[SDL_SCANCODE_D]) {
            float nx = player.x + player.dirY * move;
            float ny = player.y - player.dirX * move;
            if (WORLD_MAP[fast_floor(player.y)][fast_floor(nx)] == 0) player.x = nx;
            if (WORLD_MAP[fast_floor(ny)][fast_floor(player.x)] == 0) player.y = ny;
        }
        if (ks[SDL_SCANCODE_Q]) {
            float cosr = std::cos(-rot), sinr = std::sin(-rot);
            float oldDirX = player.dirX; player.dirX = player.dirX * cosr - player.dirY * sinr; player.dirY = oldDirX * sinr + player.dirY * cosr;
            float oldPlaneX = player.planeX; player.planeX = player.planeX * cosr - player.planeY * sinr; player.planeY = oldPlaneX * sinr + player.planeY * cosr;
        }
        if (ks[SDL_SCANCODE_E]) {
            float cosr = std::cos(rot), sinr = std::sin(rot);
            float oldDirX = player.dirX; player.dirX = player.dirX * cosr - player.dirY * sinr; player.dirY = oldDirX * sinr + player.dirY * cosr;
            float oldPlaneX = player.planeX; player.planeX = player.planeX * cosr - player.planeY * sinr; player.planeY = oldPlaneX * sinr + player.planeY * cosr;
        }
        //clear floor(fast fill)
        const uint32_t SKY = packARGB(255, 135, 170, 255);
        const uint32_t FLOOR = packARGB(255, 60, 60, 60);
        int half = SCREEN_H / 2;
        std::fill(pixels.begin(), pixels.begin() + SCREEN_W * half, SKY);
        std::fill(pixels.begin() + SCREEN_W * half, pixels.end(), FLOOR);


        //===Raycasting walls ===
        for (int x = 0; x < SCREEN_W; ++x) {
            float camX = cameraX[x];
            float rayDirX = player.dirX + player.planeX * camX;
            float rayDirY = player.dirY + player.planeY * camX;

            int mapX = fast_floor(player.x);
            int mapY = fast_floor(player.y);

            float deltaDistX = (rayDirX == 0) ? 1e30f : std::fabs(1.0f / rayDirX);
            float deltaDistY = (rayDirY == 0) ? 1e30f : std::fabs(1.0f / rayDirY);

            float sideDistX, sideDistY;
            int stepX, stepY;

            if (rayDirX < 0) { stepX = -1; sideDistX = (player.x - mapX) * deltaDistX; }
            else { stepX = 1; sideDistX = (mapX + 1.0f - player.x) * deltaDistX; }
            if (rayDirY < 0) { stepY = -1; sideDistY = (player.y - mapY) * deltaDistY; }
            else { stepY = 1; sideDistY = (mapY + 1.0f - player.y) * deltaDistY; }

            int hit = 0, side = 0; //side: 0=x, 1=y
            while (!hit) {
                if (sideDistX < sideDistY) { sideDistX += deltaDistX; mapX += stepX; side = 0; }
                else { sideDistY += deltaDistY; mapY += stepY; side = 1; }
                hit = WORLD_MAP[mapY][mapX] > 0;
            }

            float perpWallDist = (side == 0) ? (sideDistX - deltaDistX) : (sideDistY - deltaDistY);
            int lineH = (int)(SCREEN_H / std::max(perpWallDist, 1e-6f));
            int drawStart = std::max(-lineH / 2 + half, 0);
            int drawEnd = std::min(lineH / 2 + half, SCREEN_H - 1);

            //Texture coordinates
            float wallX = (side == 0) ? (player.y + perpWallDist * rayDirY) : (player.x + perpWallDist * rayDirX);
            wallX -= std::floor(wallX);
            int texX = (int)(wallX * TEX_W);
            if ((side == 0 && rayDirX > 0) || (side == 1 && rayDirY < 0)) texX = TEX_W - texX - 1;

            int texId = WORLD_MAP[mapY][mapX];
            texId = (texId - 1) % TEX_N;//1..N - 0..N-1

            float step = float(TEX_H) / lineH;
            float texPos = (drawStart - half + lineH / 2) * step;

            uint32_t* dst = &pixels[drawStart * SCREEN_W + x];
            for (int y = drawStart; y <= drawEnd; ++y) {
                int texY = (int)texPos & (TEX_H - 1); //TEX_H=64 fast wrap
                texPos += step;
                uint32_t col = g_textures[texId * TEX_W * TEX_H + texY * TEX_W + texX];
                if (side == 1) {
                    uint8_t a = (col >> 24) & 255, r = (col >> 16) & 255, g = (col >> 8) & 255, b = col & 255;
                    r = (r >> 1); g = (g >> 1); b = (b >> 1);
                    col = packARGB(a, r, g, b);
                }
                *dst = col; dst += SCREEN_W;
            }
            zbuffer[x] = perpWallDist;//for sprites
        }
        //=== Presennt ===
        void* texPixels; int pitch;
        SDL_LockTexture(frame, nullptr, &texPixels, &pitch);
        std::memcpy(texPixels, pixels.data(), pixels.size() * sizeof(uint32_t));
        SDL_UnlockTexture(frame);

        SDL_RenderClear(ren);
        SDL_RenderCopy(ren, frame, nullptr, nullptr);

        //HUD:FPS
        static float fps = 0.0f; fps = 0.9f * fps + 0.1f * (1.0f / std::max(dt, 1e-6f));
        SDL_RenderPresent(ren);
    }
    SDL_DestroyTexture(frame);
    SDL_DestroyRenderer(ren);
    SDL_DestroyWindow(win);
    SDL_Quit();
    return 0;
}